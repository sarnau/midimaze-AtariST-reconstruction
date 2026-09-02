/*
 * draw2d.c -- the 2-D overview map (text 0x3bc2 .. 0x40f8)
 *
 * Assembled from the per-function files F3BC2.C (draw_2Dmap) and
 * F3F56.C (set_ply_2Dmap).  This module has NO initialised data of its
 * own and no string literals, which is exactly why the game's data
 * segment shows a gap over 0x3bc2..0x147a8 (see ASSEMBLY.md).
 */



#include "M1.H"
#include "PLOT.H"
#include "ASM2.H"

/* colour indices */
#define COLOR_BLACK_INDEX	0
#define COLOR_MAGNESIUM_INDEX	2
#define COLOR_STEEL_INDEX	7

#define MAZE_FIELD_WALL		1	/* marks a wall field */
#define MAZE_FIELD_SHIFT	7	/* 1<<7 == MAZE_CELL_SIZE/2 */

/*
 * BORDER_WIDTH is 3; in hi-res everything is drawn at double size:
 *   MAP_BORDER = screen_rez ? BORDER_WIDTH*2 : BORDER_WIDTH
 *   MAP_WIDTH  = screen_rez ? 320-(BORDER_WIDTH*2)*2-1 : 160-BORDER_WIDTH*2-1
 *   MAP_HEIGHT = screen_rez ? 200-(BORDER_WIDTH*2)*2   : 100-BORDER_WIDTH*2
 */
#define MAP_BORDER	(scrreza ? 6 : 3)
#define MAP_WIDTH	(scrreza ? 307 : 153)
#define MAP_HEIGHT	(scrreza ? 188 : 94)

/* mapsmily_ptr / mapsmilyface_ptr -- char *, so the shape stride is 5*2 bytes */

/*
 * draw_2Dmap -- draw the 2-D overview map of the whole maze
 */
draw2dm()
{
	int y;
	int x;
	int x1;			/* -- also used as y1 in the vertical pass */
	int x2;			/* -- also used as y2 in the vertical pass */
	int yc;			/* -- also used as xc in the vertical pass */

	/* erase map window */
	if (scrreza)
		blfbxbw(MAP_BORDER - 6, MAP_BORDER - 6,
		    MAP_BORDER + MAP_WIDTH + 6,
		    MAP_BORDER + MAP_HEIGHT + 6, COLOR_MAGNESIUM_INDEX);
	else
		blfbxcl(MAP_BORDER - 3, MAP_BORDER - 3,
		    MAP_BORDER + MAP_WIDTH + 3,
		    MAP_BORDER + MAP_HEIGHT + 3, COLOR_STEEL_INDEX);
	for (y = 0; y <= mazesab; y += 2)
		for (x = 1; x < mazesab; x += 2) {
			/* 1st: draw all horizontal maze walls */
			if (getmazd(y, x, 0) == MAZE_FIELD_WALL) {
				yc = MAP_HEIGHT * y / mazesab + MAP_BORDER;
				x1 = MAP_WIDTH * (x - 1) / mazesab + MAP_BORDER;
				x2 = MAP_WIDTH * (x + 1) / mazesab + MAP_BORDER;
				if (scrreza)
					bldhlbw(x1, x2, yc, COLOR_BLACK_INDEX);
				else
					bldhlcl(x1, x2, yc, COLOR_MAGNESIUM_INDEX);
			}
			/* 2nd: draw all vertical maze walls (x1/x2/yc = y1/y2/xc) */
			if (getmazd(y, x, 1) == MAZE_FIELD_WALL) {
				yc = MAP_WIDTH * y / mazesab + MAP_BORDER;
				x1 = MAP_HEIGHT * (x - 1) / mazesab + MAP_BORDER;
				x2 = MAP_HEIGHT * (x + 1) / mazesab + MAP_BORDER;
				if (scrreza)
					bldvlbw(x1, x2, yc, COLOR_BLACK_INDEX);
				else
					bldvlcl(x1, x2, yc, COLOR_MAGNESIUM_INDEX);
			}
		}
}

/*
 * set_ply_2Dmap -- draw one player's shape onto the 2-D map
 */
setply2(player)
int player;
{
	int unused_1, unused_2;		/* spare frame slots */
	int playerY;
	int playerX;
	int posX;
	int posY;

	playerY = plydaar[player].ply_y;
	playerX = plydaar[player].ply_x;
	posX = mulsdiv(MAP_WIDTH, playerX, mazesab << MAZE_FIELD_SHIFT) + MAP_BORDER - 2;
	posY = mulsdiv(MAP_HEIGHT, playerY, mazesab << MAZE_FIELD_SHIFT) + MAP_BORDER + 2;
	if (scrreza)
		/* a 10x10 circle, drawn with the dither pattern of the player.
		 * A face does not work in b/w -- the texture looks really bad. */
		bldshbw(posX - 2, posY + 2, mapsmly + 20, 2, 5, bwfillp[clcnvbm[player]]);
	else {
		/* a 5x5 circle, drawn in the colour of the player */
		bldshcl(posX, posY, mapsmly + 10, 1, 5, colsetc[clcnvbm[player]]);
		/* the eyes and mouth of the player, drawn in the frame colour */
		bldshcl(posX, posY, mapsmfu + 10, 1, 5, colsetc[clcnvfq[player]]);
	}
}
