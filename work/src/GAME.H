/*
 * GAME.H -- the game's own constants, shared between modules.
 *
 * Names and the explanatory notes come from the hand-authored ANSI
 * reconstruction's globals.h; the VALUES are the ones the shipped binary uses,
 * checked at every site before the literal was replaced.  Player, drone,
 * joystick and direction constants live in PLAYER.H; AES/VDI ones come from
 * the Atari DK headers.
 *
 * These are #defines only: nothing here can move a byte.
 */
#ifndef GAME_H
#define GAME_H

/* ---- the maze ---------------------------------------------------------- */
/*
 * MAZE_CELL_SIZE is a power of two and a great deal depends on it -- a maze
 * spans MAZE_CELL_SIZE * MAZE_MAX_SIZE, which must still fit in a signed 16-bit
 * word, and the player width, shot speed and wall distances are all derived
 * from it.  Do not change it.
 */
#define MAZE_MAX_SIZE		64	/* 64x64 fields = 4096 bytes of mazedx */
#define MAZE_CELL_SIZE		256
#define MAZE_FIELD_SHIFT	7	/* 1<<7 == MAZE_CELL_SIZE/2 */
#define MAZE_FIELD_EMPTY	-1	/* also ends ply_plist / ply_slist */
#define MAZE_FIELD_WALL		1

/* ---- screen ------------------------------------------------------------ */
#define SCREEN_BW_WIDTH		640
#define SCREEN_BW_HEIGHT	400
#define SCREEN_BW_PLANES	1
#define SCREEN_COL_WIDTH	320
#define SCREEN_COL_HEIGHT	200
#define SCREEN_COL_PLANES	4
#define SCREEN_SIZE		32000	/* the same either way */

/* ---- ST palette entries, in the order the game sets them up ------------- */
#define COLOR_BLACK_INDEX	0
#define COLOR_SILVER_INDEX	1
#define COLOR_MAGNESIUM_INDEX	2
#define COLOR_BLUE_INDEX	3
#define COLOR_GREY_INDEX	4
#define COLOR_DKGREEN_INDEX	5
#define COLOR_ALUMINIUM_INDEX	6
#define COLOR_STEEL_INDEX	7
#define COLOR_YELLOW_INDEX	8
#define COLOR_ORANGE_INDEX	9
#define COLOR_PURPLE_INDEX	10
#define COLOR_MAGENTA_INDEX	11
#define COLOR_LTBLUE_INDEX	12
#define COLOR_GREEN_INDEX	13
#define COLOR_RED_INDEX		14
#define COLOR_WHITE_INDEX	15

/* ---- what the mode-selection loop returns ------------------------------- */
#define DISPATCH_QUIT		-1
#define DISPATCH_MASTER		0
#define DISPATCH_SLAVE		1
#define DISPATCH_SOLO		2
#define DISPATCH_AUTOMATIC	3
#define DISPATCH_MIDICAM	4

/* ---- MIDI ring commands ------------------------------------------------- */
#define MIDI_COUNT_PLAYERS	128	/* count the machines in the ring */
#define MIDI_RESET_SCORE	129
#define MIDI_TERMINATE_GAME	130	/* the master ended the game */
#define MIDI_SEND_DATA		131	/* follows MIDI_START_GAME: shared state */
#define MIDI_START_GAME		132
#define MIDI_ABOUT		133
#define MIDI_NAME_DIALOG	134
#define MIDI_DEFAULT_TIMEOUT	20	/* VBLs to wait for one byte */

/* ---- preference values set by the play dialog --------------------------- */
#define TIME_RELOAD_FAST	10
#define TIME_RELOAD_SLOW	30
#define TIME_REGEN_FAST		100
#define TIME_REGEN_SLOW		200
#define TIME_REVIVE_FAST	50
#define TIME_REVIVE_SLOW	100
#define GAME_WIN_SCORE		10	/* kills needed to win */
#define MAX_GAME_SCORE		10	/* wins before the table resets to 1 */

/* ---- the 3-D display list ---------------------------------------------- */
#define DRAW_TYPE_WALL		1
#define DRAW_TYPE_PLAYER	2
#define DRAW_TYPE_SHOT		3

/*
 * ---- player sprites -----------------------------------------------------
 *
 * 20 faces: 0 is front-on, 1..9 turn right, 11..19 turn left, and 10 is the
 * blank back of the head.  Because the sprite is round, the 12 rotations
 * facing away all look alike and reuse face 10, which is how 20 faces cover
 * 32 rotation steps.  Face 10 doubles as the shot.
 */
#define BODY_SHAPE_COUNT	24	/* sizes present in the image data */
#define BODY_SHAPE_MAX_SIZE	32	/* 2 pixels tall at 0, 53 at 32 */
#define BODY_SHAPE_FACE_COUNT	20
#define BODY_SHAPE_FRONT_VIEW	0
#define BODY_SHAPE_BACK_VIEW	10
#define BODY_SHAPE_NO_SHADOW	50	/* of 100: behind the sprite, invisible */

#endif
