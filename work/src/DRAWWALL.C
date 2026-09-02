/*
 * DRAWWALL.C -- game text 0x18b38..0x197ca
 *
 * The 3-D wall pipeline: turn the player's position and viewing direction
 * into a list of visible, clipped wall segments for DRAW3D.C to rasterise.
 *
 * dmcalvm() builds a 9x17 view matrix of cell-unit offsets around the player,
 * dmsetwl() feeds one maze wall through it, and the objt* group maintains
 * tablist[], a sorted set of covered x-spans used to drop walls that are
 * already hidden and to stop early once the view is fully covered.
 *
 * The ANSI reconstruction calls this file drawwalls.c; the function names in
 * the trailing comments are its.
 */

#include "M1.H"

static int	viewmat[9][17][2];	/* viewmatrix_delta */
static int	tabsize;		/* table_size */
static int	tablist[20][2];		/* table_list; [0]=xleft, [1]=xright */

/* ============ F18B38 (game text 0x18b38) ============ */

/*
 * viewmatrix_delta[depth][width]; home is (7,7).  Holds the distance from
 * home in cell units (MAZE_CELL_SIZE * field); negative values are in front
 * of and left of home.  [..][..][0] = deltaY, [..][..][1] = deltaX.
 */

/*
 * Calculate a viewmatrix in cell units based on the sub-positioning of a
 * viewpoint inside a field.
 */
dmcalvm(microY, microX, minYOffset, minXOffset, maxYOffset, maxXOffset, isFlipped, dir)
int microY, microX, minYOffset, minXOffset, maxYOffset, maxXOffset, isFlipped, dir;
{
	int minYDelta, minXDelta, maxYDelta, maxXDelta;
	register int k, j2, j, i;

	/* set the 4 corners of our view field */
	viewmat[0][0][0] = minYDelta = minYOffset - microY;
	viewmat[0][0][1] = minXDelta = minXOffset - microX;
	viewmat[8][16][0] = maxYDelta = maxYOffset - microY;
	viewmat[8][16][1] = maxXDelta = maxXOffset - microX;
	if (isFlipped == 0) {
		viewmat[8][0][0] = maxYDelta;
		viewmat[8][0][1] = minXDelta;
		viewmat[0][16][0] = minYDelta;
		viewmat[0][16][1] = maxXDelta;
	} else {
		viewmat[8][0][0] = minYDelta;
		viewmat[8][0][1] = maxXDelta;
		viewmat[0][16][0] = maxYDelta;
		viewmat[0][16][1] = minXDelta;
	}
	/* now rotate the corners by our viewing direction */
	rot2d(&viewmat[0][0][0], &viewmat[0][0][1], dir);
	rot2d(&viewmat[8][0][0], &viewmat[8][0][1], dir);
	rot2d(&viewmat[0][16][0], &viewmat[0][16][1], dir);
	rot2d(&viewmat[8][16][0], &viewmat[8][16][1], dir);
	/* interpolate the columns in the first and the last row */
	for (i = 8; i; i >>= 1)
		for (j = i; j < 16; j += i + i) {
			viewmat[0][j][0] = (viewmat[0][j - i][0] + viewmat[0][j + i][0]) >> 1;
			viewmat[0][j][1] = (viewmat[0][j - i][1] + viewmat[0][j + i][1]) >> 1;
			viewmat[8][j][0] = (viewmat[8][j - i][0] + viewmat[8][j + i][0]) >> 1;
			viewmat[8][j][1] = (viewmat[8][j - i][1] + viewmat[8][j + i][1]) >> 1;
		}
	/* and then the cells in between to complete the matrix */
	for (j = 0; j <= 16; j++)
		for (j2 = 4; j2; j2 >>= 1)
			for (k = j2; k < 8; k += j2 + j2) {
				viewmat[k][(long) j][0] = (viewmat[k - j2][(long) j][0] + viewmat[k + j2][(long) j][0]) >> 1;
				viewmat[k][(long) j][1] = (viewmat[k - j2][(long) j][1] + viewmat[k + j2][(long) j][1]) >> 1;
			}
}

/* ============ F18E16 (game text 0x18e16) ============ */

/*
 * Add a 3D wall to the objecttable.  The wall is given in relative distance
 * to the viewing position (0,0) as full field offsets.
 * For horizontal walls x1p==x2p and y1p==y2p+1, for vertical walls
 * x1p==x2p+1 and y1p==y2p.  color selects one of two shades (color screen
 * only): vertical walls get a different shade than horizontal ones.
 */
dmsetwl(y1p, x1p, y2p, x2p, color, leftRightFlag)	/* draw_mazes_set_wall */
int y1p, x1p, y2p, x2p, color, leftRightFlag;
{
	int y1, x1, y2, x2;

	/* distance relative to the viewing position; negative is front/left */
	y1 = viewmat[y1p][(long) x1p][0];
	x1 = viewmat[y1p][(long) x1p][1];
	y2 = viewmat[y2p][(long) x2p][0];
	x2 = viewmat[y2p][(long) x2p][1];
	if (dmclipw(&y1, &x1, &y2, &x2)) {
		/* visible (and clipped): convert into screen x and height */
		calcyxh(&y1, &x1);
		calcyxh(&y2, &x2);
		objtsw(y1, x1, y2, x2, color, leftRightFlag);
	} else
		return(1);		/* wall not drawn */
}

/* ============ F18F0A (game text 0x18f0a) ============ */

objtclr()				/* objecttable_clear */
{
	tabsize = 0;
}

/* ============ F18F18 (game text 0x18f18) ============ */

/*
 * Add a wall to the draw list.  This has to be done front-to-back.
 * Does the clipping detection.
 */
objtsw(x1, h1, x2, h2, color, leftRightFlag)	/* objecttable_set_wall */
int x1, h1, x2, h2, color, leftRightFlag;
{
	int spare;
	int xleft, xright;

	/* sort x1 and x2 */
	if (x1 <= x2) {
		xleft = x1;
		xright = x2;
	} else {
		xleft = x2;
		xright = x1;
	}
	/* depending on whether we draw left or right of the centerline */
	if (leftRightFlag) {
		/* is everything from 0 to the right side already covered? */
		if (objthid(0, xright))
			return(1);	/* then don't draw the wall */
	} else if (objthid(xleft, vshceac + vshalaa))
		return(1);
	/* only add the wall if it is not hidden */
	if (objthid(xleft, xright) == 0) {
		objtadd(xleft, xright);
		todrawl(1, color, x1, h1, x2, h2);
	}
	return(0);			/* wall will be drawn */
}

/* ============ F18FE4 (game text 0x18fe4) ============ */

objthid(xleft, xright)			/* objecttable_check_if_hidden */
int xleft, xright;
{
	int i, ret, fullWidth;

	/* full width of the viewing area */
	fullWidth = vshceac + vshalaa - 1;
	if (xright < 0)			/* right of the left border? */
		return(1);		/* object is invisible */
	if (xleft > fullWidth)		/* left of the right border? */
		return(1);
	/* clipping to the viewing area */
	if (xleft < 0)
		xleft = 0;
	if (xright > fullWidth)
		xright = fullWidth;
	/* is the object already hidden behind another one? */
	ret = 0;
	for (i = 0; i < tabsize; i++)
		if (tablist[i][0] <= xleft && tablist[i][1] >= xright) {
			ret = 1;
			break;
		}
	return(ret);
}

/* ============ F1909E (game text 0x1909e) ============ */

/*
 * Check if a single object covers the full view, because then we are done.
 * That is the case if only one (merged) object is left, starting at 0 and
 * spanning the full width.
 */
objtcov()				/* objecttable_check_view_fully_covered */
{
	return(tabsize == 1 && tablist[0][0] == 0 && vshceac + vshalaa == tablist[0][1]);
}

/* ============ F190DE (game text 0x190de) ============ */

objtadd(xleft, xright)			/* objecttable_add */
int xleft, xright;
{
	int xleftIndex, xrightIndex, foundxleftFlag, foundxrightFlag;
	int newxleft, newxright;

	/* is the left coordinate in the table? */
	xleftIndex = objtsrc(xleft, 0, &foundxleftFlag);
	/* is the right coordinate in the table (start at our left position)? */
	xrightIndex = objtsrc(xright, xleftIndex, &foundxrightFlag);
	/* if the left one was found use its left value, else our new one */
	newxleft = foundxleftFlag ? tablist[xleftIndex][0] : xleft;
	if (foundxrightFlag) {
		/* use the old right one as our match */
		newxright = tablist[xrightIndex][1];
		/* fold all entries [xleftIndex:xrightIndex-1] into one */
		objtsft(xleftIndex, xrightIndex - 1);
	} else {
		newxright = xright;
		/* add an entry at xleftIndex, move the rest of the table up */
		objtsft(xleftIndex + 1, xrightIndex - 1);
	}
	/* new larger entry ranging from [newxleft:newxright] */
	tablist[xleftIndex][0] = newxleft;
	tablist[xleftIndex][1] = newxright;
}

/* ============ F191AC (game text 0x191ac) ============ */

/* Search the (sorted) table_list[] whether x1 is within an existing segment */
objtsrc(x1, startIndex, pFoundFlag)	/* objecttable_search */
int x1, startIndex;
int *pFoundFlag;
{
	int i;

	*pFoundFlag = 0;		/* no match found */
	for (i = startIndex; i < tabsize; i++) {
		if (tablist[i][0] > x1) {	/* left already past x1 => no hit */
			break;
		} else if (tablist[i][1] >= x1) {	/* x1 inside the segment? */
			*pFoundFlag = 1;
			break;
		}
	}
	return(i);
}

/* ============ F19224 (game text 0x19224) ============ */

/* Remove (or insert) entries in the table_list[] */
objtsft(lowerIndex, upperIndex)		/* objecttable_shift_table */
int lowerIndex, upperIndex;
{
	int width;

	width = upperIndex - lowerIndex + 1;
	if (width > 0) {
		/* copy from upperIndex down, dropping [lowerIndex:upperIndex] */
		for (upperIndex++; upperIndex < tabsize; lowerIndex++, upperIndex++) {
			tablist[lowerIndex][0] = tablist[upperIndex][0];
			tablist[lowerIndex][1] = tablist[upperIndex][1];
		}
		tabsize = lowerIndex;
	} else if (width < 0) {
		/* shift everything up, creating one new entry at lowerIndex */
		for (upperIndex = tabsize; upperIndex >= lowerIndex; upperIndex--) {
			tablist[upperIndex][0] = tablist[upperIndex - 1][0];
			tablist[upperIndex][1] = tablist[upperIndex - 1][1];
		}
		tabsize++;
	}
}

/* ============ F19316 (game text 0x19316) ============ */

/*
 * Calculate the intersection of 2 vectors, used to clip the walls.
 *
 * The viewport has a 90 degree field of view: 45 degrees to the left and 45
 * to the right.  Anything outside is clipped to exactly the intersection of
 * that line with the wall.
 *
 * The first vector is the wall itself: y1,x1 - y2,x2.  The second starts at
 * 0,0 and is defined by the slope (only -1, 1 and 0 are possible).  The
 * player _always_ looks down (y of visible walls is negative).
 *
 *  slope =  1: 45 degrees to the "left" of our field of view (y == x)
 *  slope = -1: 45 degrees to the "right" of our field of view (y == -x)
 *  slope =  0: on the Y axis - where would an extended wall hit our view axis
 *
 * Returns 1 if the calculation made sense, 0 if there is no intersection.
 */
dmwsect(y1, x1, y2, x2, slope, py, px)	/* draw_mazes_wall_intersection */
int y1, x1, y2, x2, slope;
int *py, *px;
{
	register int deltaX, deltaY, diff;
	register long divisor;

	deltaY = y1 - y2;		/* delta of the wall in Y */
	deltaX = x2 - x1;		/* delta of the wall in X */
	divisor = y1 * deltaX;
	divisor += x1 * deltaY;		/* y1*(x2-x1) + x1*(y1-y2) */
	if (slope == 1) {		/* 45 degrees to the left */
		if (diff = deltaX + deltaY) {	/* avoid a division by zero */
			*py = *px = divisor / diff;
			return(1);
		}
	} else if (slope == -1) {	/* 45 degrees to the right */
		if (diff = deltaY - deltaX) {	/* avoid a division by zero */
			*py = -(*px = divisor / diff);
			return(1);
		}
	} else if (deltaX) {		/* slope 0: where does it hit the Y axis? */
		*py = divisor / deltaX;
		return(1);
	}
	return(0);
}

/* ============ F193C4 (game text 0x193c4) ============ */

/* Check that y1,x1 < y2,x2 < y3,x3 or y3,x3 > y2,x2 > y1,x1 */
dmchkor(y1, x1, y2, x2, y3, x3)		/* draw_mazes_check_order */
int y1, x1, y2, x2, y3, x3;
{
	int yCoordOkFlag, xCoordOkFlag;

	yCoordOkFlag = (y1 <= y3) ? (y1 <= y2 && y2 <= y3) : (y3 <= y2 && y2 <= y1);
	xCoordOkFlag = (x1 <= x3) ? (x1 <= x2 && x2 <= x3) : (x3 <= x2 && x2 <= x1);
	return(yCoordOkFlag && xCoordOkFlag);
}

/* ============ F19490 (game text 0x19490) ============ */

/*
 * Check if a wall is visible and - if necessary - clip it to the viewport.
 * The viewport spans 90 degrees, so 45 degrees left and right of the main
 * viewing axis.
 *
 * Y1/X1 and Y2/X2 are in cell units.  Negative values are front/left,
 * positive values back/right.
 */
dmclipw(py1, px1, py2, px2)		/* draw_mazes_clip_wall */
int *py1, *px1, *py2, *px2;
{
	int xy1InViewFlag, xy2InViewFlag, y, x, tmp;

	/* is Y1/X1 within a 90 degree angle in front of the player? */
	xy1InViewFlag = (*px1 >= 0) ? (*py1 < -*px1) : (*py1 < *px1);
	/* same test for Y2/X2 */
	xy2InViewFlag = (*px2 >= 0) ? (*py2 < -*px2) : (*py2 < *px2);
	if (xy1InViewFlag && xy2InViewFlag)
		return(1);		/* draw the wall */
	else if (xy1InViewFlag == 0 && xy2InViewFlag == 0) {
		/* wall fully outside of the 90 degree angle? */
		if (*px1 * *px2 >= 0)	/* X1 and X2 have the same sign? */
			return(0);	/* ignore the wall, it is too far out */
		else {
			/*
			 * Where does the wall hit our viewing axis?  If that is
			 * behind us we look "along" the wall just outside of the
			 * field of view and it does not need to be drawn.
			 */
			if (dmwsect(*py1, *px1, *py2, *px2, 0, &y, &x)) {
				if (y >= 0)	/* at our level or behind us? */
					return(0);
				else {
					/* make sure x1,y1 is smaller than x2,y2 */
					if (*px1 > *px2) {
						tmp = *py1;
						*py1 = *py2;
						*py2 = tmp;
						tmp = *px1;
						*px1 = *px2;
						*px2 = tmp;
					}
					/* clip the left side of the wall */
					if (dmwsect(*py1, *px1, *py2, *px2, 1, &y, &x)) {
						*py1 = y;
						*px1 = x;
					}
					/* clip the right side of the wall */
					if (dmwsect(*py1, *px1, *py2, *px2, -1, &y, &x)) {
						*py2 = y;
						*px2 = x;
					}
					return(1);	/* draw the wall */
				}
			} else
				return(0);	/* wall is not visible */
		}
	} else {
		/* only part of the wall is outside of our 90 degree angle */
		if (xy2InViewFlag) {
			/* swap, so that only Y2/X2 is going to be clipped */
			tmp = *py1;
			*py1 = *py2;
			*py2 = tmp;
			tmp = *px1;
			*px1 = *px2;
			*px2 = tmp;
		}
		/* try to shorten the right side; only store if it worked */
		if (dmwsect(*py1, *px1, *py2, *px2, 1, &y, &x) &&
		    dmchkor(*py1, *px1, y, x, *py2, *px2)) {
			*py2 = y;
			*px2 = x;
		}
		/* try to shorten the left side; only store if it worked */
		if (dmwsect(*py1, *px1, *py2, *px2, -1, &y, &x) &&
		    dmchkor(*py1, *px1, y, x, *py2, *px2)) {
			*py2 = y;
			*px2 = x;
		}
		return(1);		/* draw the wall */
	}
}
