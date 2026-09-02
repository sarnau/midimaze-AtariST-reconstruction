/* DRAW3D.C - the 3-D display list and the wall/sprite rasteriser */

#include "M1.H"

struct DRAW_ELEM {
	int	type;			/* 0  DRAW_TYPE_WALL/PLAYER/SHOT */
	int	sprite_wallcolor;	/* 2  sprite shape or wall color */
	int	x;			/* 4  x position */
	int	h_shadowOffset;		/* 6  height or shadowOffset */
	int	x2_size;		/* 8  2nd x or size of the shape */
	int	h2_color;		/* 10 2nd height or the color of the shape */
};

static int	drelcnt;		/* draw_elem_count (bss 0x1f85e) */
static struct DRAW_ELEM	drellst[100];	/* draw_elem_list  (bss 0x1f860) */
/* in color there are two different wall colors, for the X and the Y axis */
int	wandftb[2] = { 2, 6 };		/* wand_farb_tab, DATA 0x1efd6 */

/* Empty the list of items to draw */
clrdrwl()				/* clear_draw_list */
{
	drelcnt = 0;
}

/*
 * Add an item to draw, this has to happen front-to-back!  The list is
 * drawn back-to-front to deal with overlapping objects correctly.
 */
todrawl(type, sprite_wallcolor, x, h_shadowOffset, x2_size, h2_color)	/* to_draw_list */

int type, sprite_wallcolor, x, h_shadowOffset, x2_size, h2_color;
{
	drellst[drelcnt].type = type;
	drellst[drelcnt].sprite_wallcolor = sprite_wallcolor;
	drellst[drelcnt].x = x;
	drellst[drelcnt].h_shadowOffset = h_shadowOffset;
	drellst[drelcnt].x2_size = x2_size;
	drellst[drelcnt].h2_color = h2_color;
	drelcnt++;
}

/* render all objects onto the screen */
drawlst()				/* draw_list */
{
	int x1, h1, x2, h2;

	/* no color in b/w */
	if (scrreza) {
		wandftb[0] = 2;
		wandftb[1] = 2;
	}
	/* erase the whole window */
	if (scrreza)
		blclrbw();		/* blit_clear_window_bw */
	else
		blclrcl();		/* blit_clear_window_color */
	/* draw all the items, the list has to be ordered (back to front) */
	while (drelcnt > 0) {
		drelcnt--;
		if (drellst[drelcnt].type == 1) {
			drwwall(x1 = drellst[drelcnt].x, h1 = drellst[drelcnt].h_shadowOffset,
				x2 = drellst[drelcnt].x2_size, h2 = drellst[drelcnt].h2_color,
				wandftb[drellst[drelcnt].sprite_wallcolor]);
			drwvlin(x1, h1);
			drwvlin(x2, h2);
		} else if (drellst[drelcnt].type == 2) {
			drwshap(drellst[drelcnt].x, drellst[drelcnt].x2_size,
				drellst[drelcnt].sprite_wallcolor, drellst[drelcnt].h_shadowOffset,
				drellst[drelcnt].h2_color);
		} else if (drellst[drelcnt].type == 3) {
			/* a shot is the player seen from behind: no face, just the frame */
			drwshap(drellst[drelcnt].x, drellst[drelcnt].x2_size, 10,
				drellst[drelcnt].h_shadowOffset, drellst[drelcnt].h2_color);
		}
	}
	/* show the screen to the user */
	swscrns();			/* switch_screens */
}

/*
 * Convert the distance coordinate of a wall point into screen coordinates.
 * BTW: y is always negative! That is why the height has a negative sign.
 */
calcyxh(pinY_outX, pinX_outH)		/* calc_yx_to_xh */
int *pinY_outX, *pinX_outH;
{
	register int newX, newH;

	newX = mulsdiv(*pinX_outH, vshalaa, *pinY_outX);
	newH = (vscellz << 8) / *pinY_outX;
	*pinY_outX = -newX + vshceac;
	*pinX_outH = -newH;
}

/* Draw the vertical lines that define the walls */
drwvlin(x, h)				/* draw_vline */
int x, h;
{
	/* vertical line outside of the window? */
	if (vshceac - vshalaa < x && vshceac + vshalaa - 1 > x) {
		/* limit the length to the window height */
		if (h > vsflow)
			h = vsflow;
		if (scrreza)
			bldvlbw(vsskyhu - h, vsskyhu + h, x, 0);
		else
			bldvlcl(vsskyhu - h, vsskyhu + h, x, 0);
	}
}

/*
 * Draw a wall element, which is always an isosceles trapezoid turned by
 * 90 degrees: a rectangle plus two mirrored, identical triangles above and
 * below.  And that is exactly how it is drawn.
 *
 * 50  = WALL_MAX_HEIGHT / WALL_CENTER_OFFSET (viewscreen_sky_height)
 * 160 = VIEWPORT_WIDTH (viewscreen_hcenter + viewscreen_halfwidth)
 */
drwwall(x1, h1, x2, h2, color)		/* draw_wall */
int x1, h1, x2, h2, color;
{
	register int endX, slope, xe;

	/* for b/w the resolution is cut in half */
	if (scrreza) {
		h1 >>= 1;
		h2 >>= 1;
	}
	/* make sure h2 > h1, so the slope of the diagonal is always positive */
	if (h1 > h2) {
		endX = h1;
		h1 = h2;
		h2 = endX;
		endX = x1;
		x1 = x2;
		x2 = endX;
	}
	/* limit the width */
	if (x1 == 160)
		x1--;
	if (x2 == 160)
		x2--;
	/* clip the height to the height of the horizon */
	if (h1 > 50)
		h1 = 50;
	/* draw a box as a wall (without the slope) */
	if (scrreza)
		blfbxbd(x1, 50 - h1, x2, h1 + 50, color);
	else
		blfbxcl(x1, 50 - h1, x2, h1 + 50, color);
	/*
	 * A horizontal wall has h2 == h1, so this divides by zero.  The 68000
	 * traps it, but TOS's handler just returns, leaving the quotient
	 * undefined -- harmless in practice, which is why the original never
	 * guarded it.  Any port to a machine that faults on integer division
	 * by zero needs an `if (h2 == h1) return;` here.
	 */
	/* slope of the diagonal, multiplied by 16 for 4 bits of "fraction" */
	slope = ((x2 - x1) << 4) / (h2 - h1);
	endX = (x1 << 4) + (slope >> 1) + 8;
	while (++h1 <= h2) {
		if (h1 > 50)		/* top of the window area reached? */
			break;
		xe = endX >> 4;
		/* the wall is mirrored around the horizon line */
		if (scrreza) {
			bldhlbd(x2, xe, 50 - h1, color);
			bldhlbd(x2, xe, h1 + 50, color);
		} else {
			bldhlcl(x2, xe, 50 - h1, color);
			bldhlcl(x2, xe, h1 + 50, color);
		}
		endX += slope;
	}
}
