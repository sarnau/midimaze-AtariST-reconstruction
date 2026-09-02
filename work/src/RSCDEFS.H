/*
 * RSCDEFS.H -- symbolic indices into the compiled-in GEM resource.
 *
 * The tree numbers index rscoa[] (and rs_trin[]); the object numbers are
 * TREE-RELATIVE, i.e. what you subscript a tree pointer with -- rscoa[8][10],
 * rsctev[101], rscsb[2].
 *
 * PROVENANCE.  The names come from an rstest.h emitted by ORCS 2.18 for a
 * LATER revision of RSTEST.RSC (223 objects / 15 trees; the shipped game has
 * 219 / 14).  They are NOT adopted on faith: every constant below was checked
 * against the resource actually linked into the binary, by matching the
 * object's (ob_next, ob_head, ob_tail, ob_type) at that index and, for string
 * objects, resolving the string the game's own fix-up loop assigns to it.
 * 131 names verified; the ones that did not survive are listed at the bottom.
 *
 * Two are DELIBERATELY different from rstest.h -- see MAZE_QUIT below.
 */
#ifndef RSCDEFS_H
#define RSCDEFS_H

/* ---- trees: index into rscoa[] ---------------------------------------- */
#define RSCTREE_MENU			 0
#define RSCTREE_SLAVE			 1
#define RSCTREE_MIDIRING_TIMEOUT	 2
#define RSCTREE_GAME_TERMINATED		 3
#define RSCTREE_MAZE_ERROR		 4
#define RSCTREE_MOUSE_CTRL		 5
#define RSCTREE_JOYSTICK_CTRL		 6
#define RSCTREE_NUMBER_XX		 7
#define RSCTREE_PLAY_DIALOG		 8
#define RSCTREE_TEAM_DIALOG		 9
#define RSCTREE_SUSPENDED		10
#define RSCTREE_SET_NAME		11
#define RSCTREE_ABOUT			12
#define RSCTREE_MIDICAM			13

/* ---- RSCTREE_MENU ------------------------------------------------------ */
#define TITLE_ABOUT			 3
#define TITLE_MAZE			 4
#define ABOUT				 7	/* "  About MIDImaze... " */
#define MAZE_LOAD			16	/* " Load... " */
#define MAZE_RESET_SCORE		17	/* " Reset score" */
#define MAZE_PLAY			19	/* " Play..!" */
/*
 * CORRECTED against the binary.  rstest.h has SET_NAMES=20 and QUIT=22; in the
 * shipped resource those two menu entries are the other way round -- item 20's
 * string is " Quit" and item 22's is " Names...".  (The later revision swapped
 * them, which is also why objects 17..22 differ in ob_y there.)  Taking
 * rstest.h's values unchanged would have silently mislabelled both handlers.
 */
#define MAZE_QUIT			20	/* " Quit" */
#define MAZE_SET_NAMES			22	/* " Names..." */

/* ---- RSCTREE_PLAY_DIALOG ----------------------------------------------- */
#define DUMB_BOX			10	/* DRONE_TARGET   cell */
#define DUMB_UP				11
#define DUMB_DOWN			12
#define DUMB_VAL			14
#define PLAIN_BOX			15	/* DRONE_STANDARD cell */
#define PLAIN_UP			16
#define PLAIN_DOWN			17
#define PLAIN_VAL			19
#define NINJA_BOX			20	/* DRONE_NINJA    cell */
#define NINJA_UP			21
#define NINJA_DOWN			22
#define NINJA_VAL			24
#define RELOAD_FAST			29
#define RELOAD_SLOW			30
#define REGEN_SLOW			33
#define REGEN_FAST			34
#define REVIVE_SLOW			38
#define REVIVE_FAST			39
#define PREF_1LIFE			42
#define PREF_2LIVES			43
#define PREF_3LIVES			44
#define PREF_TITLE			45
#define PREF_NAH			48
#define PREF_OK				49
#define PREF_SINGLES			53
#define PREF_TEAMS			54

/* ---- RSCTREE_TEAM_DIALOG ----------------------------------------------- */
#define PLAYER_1			 3
#define PLAYER_1_TEAM_1			 4
#define PLAYER_1_TEAM_2			 5
#define PLAYER_1_TEAM_3			 6
#define PLAYER_1_TEAM_4			 7
#define PLAYER_2			 9
#define PLAYER_2_TEAM_1			10
#define PLAYER_2_TEAM_2			11
#define PLAYER_2_TEAM_3			12
#define PLAYER_2_TEAM_4			13
#define PLAYER_3			15
#define PLAYER_3_TEAM_1			16
#define PLAYER_3_TEAM_2			17
#define PLAYER_3_TEAM_3			18
#define PLAYER_3_TEAM_4			19
#define PLAYER_4			21
#define PLAYER_4_TEAM_1			22
#define PLAYER_4_TEAM_2			23
#define PLAYER_4_TEAM_3			24
#define PLAYER_4_TEAM_4			25
#define PLAYER_5			28
#define PLAYER_5_TEAM_1			29
#define PLAYER_5_TEAM_2			30
#define PLAYER_5_TEAM_3			31
#define PLAYER_5_TEAM_4			32
#define PLAYER_6			34
#define PLAYER_6_TEAM_1			35
#define PLAYER_6_TEAM_2			36
#define PLAYER_6_TEAM_3			37
#define PLAYER_6_TEAM_4			38
#define PLAYER_7			40
#define PLAYER_7_TEAM_1			41
#define PLAYER_7_TEAM_2			42
#define PLAYER_7_TEAM_3			43
#define PLAYER_7_TEAM_4			44
#define PLAYER_8			46
#define PLAYER_8_TEAM_1			47
#define PLAYER_8_TEAM_2			48
#define PLAYER_8_TEAM_3			49
#define PLAYER_8_TEAM_4			50
#define PLAYER_9			53
#define PLAYER_9_TEAM_1			54
#define PLAYER_9_TEAM_2			55
#define PLAYER_9_TEAM_3			56
#define PLAYER_9_TEAM_4			57
#define PLAYER_10			59
#define PLAYER_10_TEAM_1		60
#define PLAYER_10_TEAM_2		61
#define PLAYER_10_TEAM_3		62
#define PLAYER_10_TEAM_4		63
#define PLAYER_11			65
#define PLAYER_11_TEAM_1		66
#define PLAYER_11_TEAM_2		67
#define PLAYER_11_TEAM_3		68
#define PLAYER_11_TEAM_4		69
#define PLAYER_12			71
#define PLAYER_12_TEAM_1		72
#define PLAYER_12_TEAM_2		73
#define PLAYER_12_TEAM_3		74
#define PLAYER_12_TEAM_4		75
#define PLAYER_13			78
#define PLAYER_13_TEAM_1		79
#define PLAYER_13_TEAM_2		80
#define PLAYER_13_TEAM_3		81
#define PLAYER_13_TEAM_4		82
#define PLAYER_14			84
#define PLAYER_14_TEAM_1		85
#define PLAYER_14_TEAM_2		86
#define PLAYER_14_TEAM_3		87
#define PLAYER_14_TEAM_4		88
#define PLAYER_15			90
#define PLAYER_15_TEAM_1		91
#define PLAYER_15_TEAM_2		92
#define PLAYER_15_TEAM_3		93
#define PLAYER_15_TEAM_4		94
#define PLAYER_16			96
#define PLAYER_16_TEAM_1		97
#define PLAYER_16_TEAM_2		98
#define PLAYER_16_TEAM_3		99
#define PLAYER_16_TEAM_4	       100
#define TEAM_OK			       101
#define FRIENDLY_FIRE		       102

/* ---- RSCTREE_SET_NAME -------------------------------------------------- */
#define SET_NAME_PLAYER			 1	/* G_FBOXTEXT, uses rs_tedi */
#define SET_NAME_OK			 2

/* ---- RSCTREE_ABOUT ----------------------------------------------------- */
#define ABOUT_WOW			 5	/* "Wow!" button */

/*
 * NOT ADOPTED -- present in rstest.h, wrong or absent for the shipped binary:
 *
 *   ABOUT_COMPILER  6   the later revision has a seventh object in the ABOUT
 *                       tree; here object 216 is already the root of
 *                       RSCTREE_MIDICAM, a G_BOX, not a string.
 *   RSCTREE_KEYBOARD_CTRL 14   that tree does not exist -- the game has 14
 *                       trees, 0..13.
 *
 * RSCTREE_MIDICAM is kept: the TREE index 13 is right, even though its root
 * object is 216 here and 217 in rstest.h (the extra ABOUT object shifts it).
 */

#endif
