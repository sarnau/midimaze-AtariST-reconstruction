/*
 * RSCMAZE.C -- one original compilation unit, game text 0x1719c..0x18b38,
 * game data 0x1ebb0..0x1ecb6.
 *
 * It holds what the ANSI reconstruction splits into
 *	rscmisc.c conterm.c loadmaze.c maze_obj.c makelist.c rnd.c
 *	maze_set.c setup.c [joystickmouse.c]
 * The DATA segment proves they are ONE object: c168 emits a module's string
 * literals in one block at the END of that module's data, and the four
 * maze-file alert strings that the pointer table at 0x1ebb2..0x1ebc2
 * (loadmaze.c) points at live at 0x1ec22..0x1ecb6 -- i.e. BEHIND
 * face_shape_tab (0x1ebde, maze_set.c) and the Initmous parameter block
 * (0x1ec1e, joystickmouse.c).  Only one compilation unit can produce that
 * layout.  Verified: text 6556 bytes / 0 diffs, data 262 bytes / 0 diffs.
 *
 * Declaration order of the initialised data (= the data segment order):
 *	objkanz, alrtopf, alrtrd, alrtfmt, alrthdr, alrtopn[], alrtok[],
 *	faceshp[32], mousprm[4], <string literals>
 *
 * Assembled from src/RSCMISC.C + src/MAZE_SET.C + src/SETUP.C +
 * src/JOYMOUSE.C, which stay on disk as the per-file building blocks.
 */

#include "OSBIND.H"
#include "TOSDEFS.H"
#include "M1.H"

extern		ctsetsh(), ctclrsh();

/* ---- initialised data, in the order of the game's DATA segment ---- */
int	objkanz = 0;		/* objekt_anz, data 0x1ebb0 */
/* dead data: LoadMaze builds its "can't open" alert from alrtopn/alrtok */
char	*alrtopf = "[3][ |Can't open|maze file][OK]";	/* data 0x1ebb2 */
char	*alrtrd  = "[3][ |Error reading|maze file][OK]";	/* data 0x1ebb6 */
char	*alrtfmt = "[3][ |Maze file|format boo-boo][Who cares?]";	/* 0x1ebba */
char	*alrthdr = "[3][ |Maze file|header boo-boo][OK]";	/* 0x1ebbe */
char	alrtopn[] = "[3][ |Can't open|\"";	/* data 0x1ebc2 */
char	alrtok[] = "\"][OK]";			/* data 0x1ebd6 */

/* ============ F1719C (game text 0x1719c) ============ */

rscbdlg(treeIndex)		/* rsc_draw_buttonless_dialog */
int treeIndex;
{
	int	fo_cx, fo_cy, fo_cw, fo_ch;

	form_center(rscoa[treeIndex], &fo_cx, &fo_cy, &fo_cw, &fo_ch);
	form_dial(FMD_START, fo_cx, fo_cy, fo_cw, fo_ch, fo_cx, fo_cy, fo_cw, fo_ch);
	objc_draw(rscoa[treeIndex], ROOT, 999, fo_cx, fo_cy, fo_cw, fo_ch);
	form_dial(FMD_FINISH, fo_cx, fo_cy, fo_cw, fo_ch, fo_cx, fo_cy, fo_cw, fo_ch);
}

/* ============ F17264 (game text 0x17264) ============ */

doabout(treeIndex)		/* do_about_dialog */
int treeIndex;
{
	int	fo_cx, fo_cy, fo_cw, fo_ch;

	form_center(rscoa[treeIndex], &fo_cx, &fo_cy, &fo_cw, &fo_ch);
	form_dial(FMD_START, fo_cx, fo_cy, fo_cw, fo_ch, fo_cx, fo_cy, fo_cw, fo_ch);
	objc_draw(rscoa[treeIndex], ROOT, 999, fo_cx, fo_cy, fo_cw, fo_ch);
	form_do(rscoa[treeIndex], 0);
	form_dial(FMD_FINISH, fo_cx, fo_cy, fo_cw, fo_ch, fo_cx, fo_cy, fo_cw, fo_ch);
	graf_mouse(M_OFF, 0L);
	redrwbg(windhab);	/* redraw_window_background() */
	graf_mouse(M_ON, 0L);
}

/* ============ F17370 (game text 0x17370) ============ */

/*
 * CONTERM.C -- text 0x17370
 *
 * Cause Bconin() to return the current value of Kbshift in bits 24..31.
 */

ctsetsh()			/* _conterm_set_shift */
{
	*((char *) 0x484) |= 8;
}

/* ============ F1737E (game text 0x1737e) ============ */

/*
 * CONTERM.C -- text 0x1737e
 *
 * Reset to default.
 */

ctclrsh()			/* _conterm_clear_shift */
{
	*((char *) 0x484) &= 0xf7;
}

/* ============ F1738C (game text 0x1738c) ============ */

ctupdsh(setFlag)		/* _conterm_update_shift_status */
int setFlag;
{
	xbios(38, setFlag ? ctsetsh : ctclrsh);	/* Supexec() */
}

/* ============ F173B8 (game text 0x173b8) ============ */

loadmaz(pathname, filename)	/* LoadMaze */
char *pathname, *filename;
{
	int	fieldY;
	int	fieldX;
	int	fhandle;
	int	error;
	char	lineBuf[66];
	char	tmp;
	char	alertBuf[64];

	error = 0;
	fhandle = Fopen(pathname, 0);
	if (fhandle < 0) {
		/* build an alert text containing the filename */
		fieldY = 0;
		fieldX = 0;
		while (alertBuf[fieldY++] = alrtopn[fieldX++])
			;
		fieldY--;
		fieldX = 0;
		while (alertBuf[fieldY++] = filename[(long) fieldX++])
			;
		fieldY--;
		fieldX = 0;
		while (alertBuf[fieldY++] = alrtok[fieldX++])
			;
		form_alert(1, alertBuf);
		return(-1);
	}
	/* the first 2 bytes are the size of the maze as ASCII digits */
	Fread(fhandle, 1L, &tmp);
	if (tmp < '0' || tmp > '9') {
		form_alert(1, alrthdr);
		return(-3);
	}
	mazesab = (tmp - '0') * 10;
	Fread(fhandle, 1L, &tmp);
	if (tmp < '0' || tmp > '9') {
		form_alert(1, alrthdr);
		return(-3);
	}
	mazesab += tmp - '0';
	/* read over the CR/LF (a MAZ file is an Atari ST text file) */
	Fread(fhandle, 1L, &tmp);
	Fread(fhandle, 1L, &tmp);
	for (fieldY = 0; fieldY <= MAZE_MAX_SIZE - 1; fieldY++) {
		/* one line of the MAZ (+3 for the final 'X' and the CR/LF) */
		if (fieldY <= mazesab)
			if (Fread(fhandle, (long) mazesab + 3, lineBuf) != (long) mazesab + 3) {
				form_alert(1, alrtrd);
				return(-2);
			}
		for (fieldX = 0; fieldX <= MAZE_MAX_SIZE - 1; fieldX++) {
			if (fieldY <= mazesab && fieldX <= mazesab) {
				/* odd coordinates must be an empty space '.', else the maze is defect */
				if ((fieldY & 1) && (fieldX & 1) && lineBuf[fieldX] != '.')
					error = 1;
				if (lineBuf[fieldX] == 'X')		/* a wall */
					setmazd(fieldY, fieldX, 1);
				else if (lineBuf[fieldX] == '.')	/* an empty space */
					setmazd(fieldY, fieldX, -1);
				else					/* an unknown character */
					error = 1;
			} else	/* everything outside the maze is filled with 1x1 boxes */
				setmazd(fieldY, fieldX, (fieldY & fieldX & 1) ? -1 : 1);
		}
	}
	Fclose(fhandle);
	if (error)
		form_alert(1, alrtfmt);
	return(0);
}

/* ============ F17706 (game text 0x17706) ============ */

/*
 * mazedx IS 64x64 -- but it CANNOT be declared `char mazedx[64][64]`.
 *
 * The size would be right (4096 either way, so the bss common does not move),
 * and `mazedx[fieldY][fieldX]` reads far better than the flat index below.
 * It generates different code, though:
 *
 *	mazedx[(fieldY << 6) + (long) fieldX]	mazedx[fieldY][fieldX]
 *	    move    R0,R8			    ext.l   R0
 *	    move    10(R14),R9			    move    10(R14),R1
 *	    add.l   R9,R8			    ext.l   R1
 *						    add.l   R1,R0
 *						    move.l  R0,R8
 *
 * A two-dimensional subscript makes Alcyon sign-extend both indices to long
 * before it scales the row, so each of the three access sites here and in
 * setmazd() below grows an ext.l pair and everything after them shifts.
 *
 * The flat form with the explicit (long) cast does not sign-extend: the cast
 * is what lets the compiler move the word straight into a long register.  So
 * that cast is load-bearing, not decoration -- and since the original binary
 * carries no ext.l here, the ORIGINAL source cannot have used a [64][64]
 * array either.  It was a flat char[4096], indexed exactly like this.
 *
 * (A second reason: AESINIT.C walks the same array linearly over all 4096
 * bytes to ship the maze over MIDI, which a 2-D declaration would force
 * through a cast as well.)
 */

getmazd(fieldY, fieldX, flipped)	/* get_maze_data */
int fieldY, fieldX, flipped;
{
	/*
	 * The area outside of the maze returns 1x1 boxes.  These boxes make it
	 * easy to detect illegal fields, in case a player ends up on one.
	 */
	if (fieldY < 0 || fieldY > MAZE_MAX_SIZE - 1
	    || fieldX < 0 || fieldX > MAZE_MAX_SIZE - 1)
		return((fieldY & fieldX & 1) ? -1 : 1);
	else
		return(flipped == 0 ? mazedx[(fieldY << 6) + (long) fieldX]
				    : mazedx[(fieldX << 6) + (long) fieldY]);
}

/* ============ F17796 (game text 0x17796) ============ */

setmazd(fieldY, fieldX, val)	/* set_maze_data */
int fieldY, fieldX, val;
{
	if (fieldY >= 0 && fieldY <= MAZE_MAX_SIZE - 1
	    && fieldX >= 0 && fieldX <= MAZE_MAX_SIZE - 1)
		mazedx[(fieldY << 6) + (long) fieldX] = val;
}

/* ============ F177DC (game text 0x177dc) ============ */

setalpl()			/* set_all_player */
{
	int	i;

	/* remove all objects from the maze */
	while (objkanz > 0) {
		objkanz--;
		setmazd(objtacz[objkanz].y, objtacz[objkanz].x, -1);
	}
	/* set all players and their shots */
	for (i = 0; i < plydrcu; i++) {
		/* only position players that are alive or still "got shot" */
		if (plydaar[i].ply_lives > 0 || plydaar[i].ply_hitflag) {
			setobj(i, plydaar[i].ply_y, plydaar[i].ply_x);
			plydaar[i].ply_plist = -1;
		}
		/* if the player has a shot in the air, set that one as well */
		if (plydaar[i].ply_shoot > 0) {
			setobj(i + 16, plydaar[i].ply_shooty, plydaar[i].ply_shootx);
			plydaar[i].ply_slist = -1;
		}
	}
}

/* ============ F17928 (game text 0x17928) ============ */

setobj(newObjectIndex, y, x)	/* set_object */
int newObjectIndex, y, x;
{
	int	fieldY, fieldX, microY, microX, mazaFieldData, nextObject;

	fieldY = (y >> MAZE_FIELD_SHIFT) | 1;
	fieldX = (x >> MAZE_FIELD_SHIFT) | 1;
	microY = y & 255;		/* computed, but never used */
	microX = x & 255;		/* computed, but never used */
	mazaFieldData = getmazd(fieldY, fieldX, 0);
	if (mazaFieldData == -1) {	/* field is empty? */
		/* we can just put it into that field */
		setmazd(fieldY, fieldX, newObjectIndex);
		objtacz[objkanz].y = fieldY;
		objtacz[objkanz].x = fieldX;
		objtacz[objkanz].index = newObjectIndex;
		objkanz++;
	} else {
		/* otherwise find the end of the object list */
		for (;;) {
			if (mazaFieldData < 16)
				nextObject = plydaar[mazaFieldData].ply_plist;
			else
				nextObject = plydaar[mazaFieldData - 16].ply_slist;
			if (nextObject == -1)
				break;
			mazaFieldData = nextObject;
		}
		/* append to the end of the list */
		if (mazaFieldData < 16)
			plydaar[mazaFieldData].ply_plist = newObjectIndex;
		else
			plydaar[mazaFieldData - 16].ply_slist = newObjectIndex;
	}
}

/* ============ F17A76 (game text 0x17a76) ============ */

/*
 * MAKE_RENDERLIST.C -- text 0x17a76
 *
 * Rendering example always uses North for simplicity.  In the other cases the
 * variables simply have different values because the maze is rotated; the
 * algorithm does not change (fieldOffsetY = -1, fieldOffsetX = 1, flip = 0).
 *
 * We start with the fields in front of the player and move up to 8 fields
 * away.  If at any point the whole view is covered, the algorithm stops.
 */

drmgenl(y, x, fieldOffsetY, fieldOffsetX, flip, leftRightFlag)
int y, x;
int fieldOffsetY;		/* +1/-1 */
int fieldOffsetX;		/* +1/-1 */
int flip;			/* 0/1 */
int leftRightFlag;		/* 0/1 */
{
	register int	fieldFY, fieldFX, viewingDistance, viewingWidth;
	int		_fieldY, _fieldX, fieldY, fieldX;

	objtclr();		/* objecttable_clear() */
	clrdrwl();		/* clear_draw_list() */
	_fieldY = (y >> MAZE_FIELD_SHIFT) | 1;
	_fieldX = (x >> MAZE_FIELD_SHIFT) | 1;
	if (flip == 0) {
		fieldY = _fieldY;
		fieldX = _fieldX;
	} else {
		fieldY = _fieldX;
		fieldX = _fieldY;
	}
	/* from the very front to the back, up to 8 fields (= 4 maze blocks) */
	fieldFY = fieldY;
	for (viewingDistance = 7; viewingDistance >= 0; viewingDistance--) {
		/* walls running towards the horizon on and left of the centre line */
		viewingWidth = 7;	/* maximum of 8 fields to the left */
		fieldFX = fieldX;	/* start: current field of the player */
		do {
			/* 1. the actual field (can only hold a player or a shot) */
			drmsobj(fieldFY, fieldFX, flip);
			fieldFX -= fieldOffsetX;
			/* 2. walls one field to the left */
			if (getmazd(fieldFY, fieldFX, flip) == 1
			    && dmsetwl(viewingDistance, viewingWidth, viewingDistance + 1, viewingWidth, flip, leftRightFlag ^ 1))
				break;	/* wall invisible after clipping anyway */
			if (objtcov())
				break;
			/* 3. next field, a player/shot again */
			fieldFX -= fieldOffsetX;
		} while (--viewingWidth >= 0);

		/* walls running towards the horizon right of the centre line */
		viewingWidth = 8;	/* maximum of 8 fields to the right */
		fieldFX = fieldX + fieldOffsetX;	/* field right of the player */
		for (;;) {
			/* 1. walls one field to the right */
			if (getmazd(fieldFY, fieldFX, flip) == 1
			    && dmsetwl(viewingDistance, viewingWidth, viewingDistance + 1, viewingWidth, flip, leftRightFlag))
				break;	/* wall invisible after clipping anyway */
			if (objtcov())
				break;
			if (viewingWidth == 16)
				break;
			/* 2. next field: a player/shot, render it */
			fieldFX += fieldOffsetX;
			drmsobj(fieldFY, fieldFX, flip);
			/* 3. next field is a wall again */
			fieldFX += fieldOffsetX;
			viewingWidth++;
		}

		/* walls parallel to the horizon left of the centre line */
		fieldFY += fieldOffsetY;
		fieldFX = fieldX;	/* start: current field of the player */
		for (viewingWidth = 7; viewingWidth >= 0; viewingWidth--) {
			if (getmazd(fieldFY, fieldFX, flip) == 1
			    && dmsetwl(viewingDistance, viewingWidth, viewingDistance, viewingWidth + 1, flip ^ 1, leftRightFlag ^ 1))
				break;
			if (objtcov())
				break;
			fieldFX -= fieldOffsetX + fieldOffsetX;
		}

		/* walls parallel to the horizon right of the centre line */
		fieldFX = fieldX + fieldOffsetX + fieldOffsetX;
		for (viewingWidth = 8; viewingWidth < 16; viewingWidth++) {
			if (getmazd(fieldFY, fieldFX, flip) == 1
			    && dmsetwl(viewingDistance, viewingWidth, viewingDistance, viewingWidth + 1, flip ^ 1, leftRightFlag))
				break;
			if (objtcov())
				break;
			fieldFX += fieldOffsetX + fieldOffsetX;
		}
		fieldFY += fieldOffsetY;

		if (objtcov())
			break;
	}
}

/* ============ F17CC0 (game text 0x17cc0) ============ */

_random()
{
	rndseex = 130253L + rndseex * 6907;
	return(rndseex);
}

/* ============ F17CE8 (game text 0x17ce8) ============ */

/*
 * RND.C -- text 0x17ce8
 *
 * Only ever called with two different values: 256 or maze_size.  Because of
 * the loop below 256 returns immediately, which leaves the call that looks
 * for a new player position in the maze as the only real user.
 */

_rnd(maxVal)
int maxVal;
{
	int	randVal;
	int	maxUnscaledVal;

	/* avoid an expensive modulo operation */
	maxUnscaledVal = 256 / maxVal * maxVal;
	/* random 8-bit value; the middle bits give a better distribution */
	while ((randVal = (_random() >> 4) & 255) >= maxUnscaledVal)
		;
	return(randVal % maxVal);
}

/* MAZE_SET.C - draw_mazes_set_object() */

/* 32 faces for every 11.25 degrees (256/32 = 8) */
int	faceshp[32] = {			/* face_shape_tab */
	 0, 19, 18, 17, 16, 15, 14, 13,
	12, 11, 10, 10, 10, 10, 10, 10,
	10, 10, 10, 10, 10, 10,  9,  8,
	 7,  6,  5,  4,  3,  2,  1,  0,
};

/*
 * Render players and shots in a given field.  There is no clipping
 * optimization: all objects in a cell are drawn (back to front).
 */
drmsobj(cellFY, cellFX, flip)		/* draw_mazes_set_object */
int cellFY, cellFX, flip;
{
	int distance;
	int xOffset;
	int size;
	int y;
	int x;
	int spriteID;
	int player;
	int objCount;
	int nextObject;
	int i;
	int j;
	/* up to 10 objects in one field */
	struct {
		int	distance;
		int	xOffset;
		int	player;
	} objects[10];

	/* build a list of all objects in that cell, already rotated */
	objCount = 0;
	player = getmazd(cellFY, cellFX, flip);
	while (player != -1) {
		/*
		 * One maze cell chains both players and their shots: index
		 * 0..15 is a player, 16..31 is that player's shot.
		 */
		if (player < PLAYER_MAX_COUNT) {
			y = plydaar[player].ply_y;
			x = plydaar[player].ply_x;
			nextObject = plydaar[player].ply_plist;
		} else {			/* a shot */
			nextObject = player - PLAYER_MAX_COUNT;
			y = plydaar[nextObject].ply_shooty;
			x = plydaar[nextObject].ply_shootx;
			nextObject = plydaar[nextObject].ply_slist;
		}
		distance = y - vposyx;
		xOffset = x - vposxy;
		rot2d(&distance, &xOffset, vposez);
		objects[objCount].distance = distance;
		objects[objCount].xOffset = xOffset;
		objects[objCount].player = player;
		objCount++;
		if (objCount >= 10)
			break;
		player = nextObject;
	}
	/* sort the array by distance (bubble sort, at most 10 elements) */
	for (i = objCount - 1; i > 0; i--)
		for (j = 0; j < i; j++)
			if (objects[j].distance > objects[j + 1].distance) {
				nextObject = objects[j].distance;
				objects[j].distance = objects[j + 1].distance;
				objects[j + 1].distance = nextObject;
				nextObject = objects[j].xOffset;
				objects[j].xOffset = objects[j + 1].xOffset;
				objects[j + 1].xOffset = nextObject;
				nextObject = objects[j].player;
				objects[j].player = objects[j + 1].player;
				objects[j + 1].player = nextObject;
			}
	/* add all objects in the list to our draw list */
	while (objCount > 0) {
		objCount--;
		player = objects[objCount].player;
		distance = objects[objCount].distance;
		xOffset = objects[objCount].xOffset;
		if (player < PLAYER_MAX_COUNT) {
			/* never draw our own shape or anything behind us */
			if (player != ownnume && distance < 0) {
				if ((size = -4000 / distance) < 1)
					size = 1;
				if (size > 32)
					size = 32;
				if (scrreza)
					size <<= 1;
				y = vshceac - mulsdiv(xOffset, vshalaa, distance);
				if (objthid(y - size, y + size - 1) == 0) {
					/*
					 * viewing angle between the player and our
					 * viewposition, compensated by the xOffset.
					 */
					spriteID = plydaar[player].ply_dir - 128 - vposez + (xOffset << 5) / distance;
					spriteID = faceshp[(spriteID >> 3) & 31];
					/* the shadow offset is below the sky horizon */
					x = vsskyhu + 1 - (vscellz << 8) / distance;
					todrawl(2, spriteID, y - size, x, size,
					       plydaar[player].ply_hitflag ? plydaar[player].ply_gunman : player);
				}
			}
		} else {		/* a shot */
			player -= 16;
			/* the shot is rotated again, although it already is in the list */
			distance = plydaar[player].ply_shooty - vposyx;
			xOffset = plydaar[player].ply_shootx - vposxy;
			rot2d(&distance, &xOffset, vposez);
			/* ignore a shot that is behind the player */
			if (distance < 0 && ((xOffset >= 0 && -distance >= xOffset) || (xOffset < 0 && distance <= xOffset))) {
				if ((size = -1000 / distance) == 0)
					size = 1;
				if (size > 32)
					size = 32;
				if (scrreza)
					size <<= 1;
				y = vshceac - mulsdiv(xOffset, vshalaa, distance);
				x = vsskyhu + 1 - (vscellz << 8) / distance;
				if (objthid(y - size, y + size - 1) == 0)
					todrawl(3, 0, y - size, x, size, player);
			}
		}
	}
}

/* SETUP.C - init_all_player(), hunt_ply_pos() */

/*
 * At game start initialize all player variables and position them in the maze.
 */
initply(playerCount, isDrone)		/* init_all_player */
int playerCount, isDrone;
{
	int i, j;
	int s1, s2, s3;

	plydrcu = nowinag = playerCount;
	/* remove all objects from the maze */
	for (i = 1; i <= MAZE_MAX_SIZE - 1; i += 2)
		for (j = 1; j <= MAZE_MAX_SIZE - 1; j += 2)
			setmazd(i, j, -1);
	objkanz = 0;			/* no objects in any cell */
	/* remove all lives */
	for (i = 0; i < plydrcu; i++)
		plydaar[i].ply_lives = 0;
	/* find a position for all players and drones */
	for (i = 0; i < plydrcu; i++) {
		if (huntpos(i) == 0)
			return(0);	/* maze too small for all players */
		/* defaults for the start of the game */
		plydaar[i].ply_lives = PLAYER_MAX_LIVES;
		plydaar[i].ply_refresh = 0;
		plydaar[i].ply_shoot = 0;
		plydaar[i].ply_reload = 0;
		plydaar[i].ply_score = 0;
		plydaar[i].ply_hitflag = 0;
		if (isDrone) {
			plydaar[i].dr_rotateCounter = 0;
			plydaar[i].dr_upRotationCounter = 0;
			plydaar[i].dr_joystick = 0;
			plydaar[i].dr_dir[0] = 0;
			plydaar[i].dr_targetLocked = 0;
			plydaar[i].dr_isInactive = 0;
			plydaar[i].dr_fieldResetTimer = 0;
		}
	}
	return(1);
}

/* player_data */

/*
 * Find a new position in the maze for a given player.  Called at init and
 * after a player died - and also when the collision code triggers its bug
 * and a player ends up in a closed square.  If the maze is too small for all
 * players it returns 0 (and the game ends).
 */
huntpos(player)				/* hunt_ply_pos */
int player;
{
	int tries, fieldY, fieldX, wallCount, noValidPositionFound;
	int i, deltaY, deltaX, dir, distance;

	noValidPositionFound = 1;	/* so far: nothing found */
	for (tries = 0; tries < 666 && noValidPositionFound; tries++) {
		/* pick a random field */
		fieldY = _rnd(mazesab) | 1;
		fieldX = _rnd(mazesab) | 1;
		if (getmazd(fieldY, fieldX, 0) == -1) {	/* is the field free? */
			/* count the walls around this field */
			wallCount = 0;
			if (getmazd(fieldY - 1, fieldX, 0) == 1)
				wallCount++;
			if (getmazd(fieldY, fieldX - 1, 0) == 1)
				wallCount++;
			if (getmazd(fieldY + 1, fieldX, 0) == 1)
				wallCount++;
			if (getmazd(fieldY, fieldX + 1, 0) == 1)
				wallCount++;
			if (wallCount != 4) {	/* not surrounded by walls */
				noValidPositionFound = 0;	/* found one! */
				plydaar[player].ply_y = fieldY << MAZE_FIELD_SHIFT;
				plydaar[player].ply_x = fieldX << MAZE_FIELD_SHIFT;
				/*
				 * Minimum distance to the next player/drone:
				 * 5 full fields at try 0, down to 0 after 20 tries.
				 */
				distance = (5 - tries / 20) << 8;
				for (i = 0; i < plydrcu; i++) {
					if (player != i && plydaar[i].ply_lives > 0) {
						deltaY = plydaar[i].ply_y - plydaar[player].ply_y;
						if (deltaY < 0)
							deltaY = -deltaY;
						deltaX = plydaar[i].ply_x - plydaar[player].ply_x;
						if (deltaX < 0)
							deltaX = -deltaX;
						if (deltaY < distance || deltaX < distance) {
							noValidPositionFound = 1;
							break;
						}
					}
				}
			}
		}
	}
	/* nothing found => this is a fatal fail for MIDImaze */
	if (noValidPositionFound)
		return(0);
	/* position the player into the maze */
	setobj(player, plydaar[player].ply_y, plydaar[player].ply_x, 0);
	plydaar[player].ply_plist = -1;
	/* find a random direction */
	dir = _rnd(256) & 248;
	if (dir < 64)
		dir = PLAYER_DIR_NORTH;
	else if (dir < 128)
		dir = PLAYER_DIR_EAST;
	else if (dir < 192)
		dir = PLAYER_DIR_SOUTH;
	else
		dir = PLAYER_DIR_WEST;
	plydaar[player].ply_dir = dir;
	/* setup the drone variables */
	if (plydaar[player].dr_type == DRONE_NINJA
	    || plydaar[player].dr_type == DRONE_STANDARD
	    || plydaar[player].dr_type == DRONE_TARGET) {
		switch (plydaar[player].dr_type) {
		case DRONE_NINJA:
			plydaar[player].dr_dir[0] = 0;
			plydaar[player].dr_fieldIndex = 0;
			plydaar[player].dr_fieldResetTimer = 0;
		case DRONE_STANDARD:
			plydaar[player].dr_targetLocked = 0;
			plydaar[player].dr_isInactive = 0;
		case DRONE_TARGET:
			plydaar[player].dr_rotateCounter = 0;
			plydaar[player].dr_upRotationCounter = 0;
			plydaar[player].dr_joystick = 0;
			break;
		default:
			break;
		}
	}
	return(1);
}

/* JOYSTICKMOUSE.C - joystick and mouse input through the IKBD vectors */
/* (the ANSI reference tree lists this module but the file is missing, so the
   names below are ours, derived from globals.h and from the behaviour) */

extern int	joyintr();		/* the joyvec interrupt handler */
extern int	mouintr();		/* the mousevec interrupt handler */

/* saved copies of the IKBD vectors */
static int	joyrdy;			/* packet-ready flag  (bss 0x1f5a4) */
static int	joyfire;		/* fire-seen flag     (bss 0x1f5a6) */
/* Initmous() parameter block: relative mode, both scale factors 1 */
char	mousprm[4] = { 0, 0, 1, 1 };	/* DATA 0x1ec1e */

initjoy()				/* init_joystick */
{
	kbdvbz = (long *) Kbdvbase();
	savmii = kbdvbz[0];
	savkbr = kbdvbz[1];
	savmij = kbdvbz[2];
	savstaw = kbdvbz[3];
	savmous = kbdvbz[4];
	savclt = kbdvbz[5];
	savjoyq = kbdvbz[6];
	savkbv = kbdvbz[8];
	kbdvbz[6] = (long) joyintr;
	Bconout(IKBD, 21);			/* 0x15: joystick event reporting */
	joyfire = 1;
	joyrdy = 0;
}

exitjoy()				/* exit_joystick */
{
	Bconout(IKBD, 26);			/* 0x1a: disable joysticks */
	kbdvbz[6] = savjoyq;
	Initmous(1, mousprm, kbdvbz[4]);
}

/*
 * Ask the IKBD for the joystick state and wait for the interrupt handler to
 * deliver the packet.  Returns the requested packet byte; *pButtonFlag is
 * set to 1 when the fire button is down.
 */
askjoy(packetIndex, pButtonFlag)	/* ask_joystick */
int packetIndex;
int *pButtonFlag;
{
	Bconout(IKBD, 22);			/* 0x16: interrogate joysticks */
	while (joyrdy == 0)
		;
	joyrdy = 0;
	if (joypkth[1] & 128) {		/* fire button */
		joyfire = 0;
		*pButtonFlag = 1;
	} else
		*pButtonFlag = 0;
	return(joypkth[packetIndex]);
}

/* Called from the IKBD joyvec with a pointer to the 2 byte joystick packet */
joyintr(packetPtr)			/* joystick interrupt handler */
char *packetPtr;
{
	int i;

	if (joyrdy == 0) {
		for (i = 0; i < 2; i++)
			joypkth[i] = *(i + packetPtr);
		joyrdy = 1;
	}
}

initmou()				/* init_mouse */
{
	kbdvbz = (long *) Kbdvbase();
	savmii = kbdvbz[0];
	savkbr = kbdvbz[1];
	savmij = kbdvbz[2];
	savstaw = kbdvbz[3];
	savmous = kbdvbz[4];
	savclt = kbdvbz[5];
	savjoyq = kbdvbz[6];
	savkbv = kbdvbz[8];
	kbdvbz[4] = (long) mouintr;
	mousehh[1] = mousehh[2] = 0;
}

exitmou()				/* exit_mouse */
{
	kbdvbz[4] = savmous;
	Initmous(1, mousprm, kbdvbz[4]);
}

/*
 * Called from the IKBD mousevec with a pointer to the 3 byte mouse packet.
 * The button state replaces the old one, the relative movement accumulates
 * until ask_mouse() picks it up.
 */
mouintr(packetPtr)			/* mouse interrupt handler */
char *packetPtr;
{
	int i;

	mousehh[0] = packetPtr[0];
	for (i = 1; i < 3; i++)
		mousehh[i] += packetPtr[(long) i];
}
