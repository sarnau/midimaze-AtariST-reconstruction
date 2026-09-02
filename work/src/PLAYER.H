/*
 * PLAYER.H -- the per-player state record, shared by every module that
 * touches player_data[].
 *
 * 132 bytes.  The offsets are load-bearing: they are what the original
 * binary addresses, so field sizes and order must not change.  Field NAMES
 * are free (they never reach the object file).
 *
 * The shared array is declared here too (see the bottom of this file), but
 * ONLY as `extern`.  Its DEFINITION stays in M1.C: LINK68 fixes a bss symbol's
 * address at the point the first non-zero-size entry for that name is seen, so
 * moving the definition would move the array and break byte-identity.
 * See src/BSS.NOTES before touching any of that.
 */
#ifndef PLAYER_H
#define PLAYER_H

#define PLAYER_MAX_COUNT	16

/* drone types (dr_type) */
#define DRONE_TARGET	'r'		/* #114 Very Dumb (never fires a shot) */
#define DRONE_STANDARD	'l'		/* #108 Plain Dumb */
#define DRONE_NINJA	'k'		/* #107 Not so Dumb */

#define PLAYER_MAX_TEAMS	4	/* the team dialog is hard-coded for 4 */
#define PLAYER_MAX_LIVES	3
#define PLAYER_MOTION_SPEED	32	/* pixels per step, forward */
#define PLAYER_MOTION_ROTATE	8	/* direction units per step */

/* joystick bits */
#define JOYSTICK_UP		0x01
#define JOYSTICK_DOWN		0x02
#define JOYSTICK_LEFT		0x04
#define JOYSTICK_RIGHT		0x08
#define JOYSTICK_BUTTON		0x10

/* viewing/moving directions (ply_dir, dr_dir[]) */
#define PLAYER_DIR_NORTH	0x00
#define PLAYER_DIR_NORTHEAST	0x20
#define PLAYER_DIR_EAST		0x40
#define PLAYER_DIR_SOUTHEAST	0x60
#define PLAYER_DIR_SOUTH	0x80
#define PLAYER_DIR_SOUTHWEST	0xa0
#define PLAYER_DIR_WEST		0xc0
#define PLAYER_DIR_NORTHWEST	0xe0

struct PLAYER_DATA {
	int	ply_y;			/*   0 Y coordinate of the player */
	int	ply_x;			/*   2 X coordinate of the player */
	int	ply_dir;		/*   4 viewing/moving direction (0..255) */
	int	ply_unused_6;		/*   6 never read/written to */
	int	ply_unused_8;		/*   8 never read/written to */
	int	ply_lives;		/*  10 negative, if the player is dead */
	int	ply_refresh;		/*  12 >0: revive/refresh, gain another life */
	int	ply_hitflag;		/*  14 the player got hit by a shot */
	int	ply_reload;		/*  16 timer to reload after shooting */
	int	ply_score;		/*  18 score of this player */
	int	ply_gunman;		/*  20 index of the player who shot us */
	int	ply_looser;		/*  22 player that got shot by us */
	int	ply_team;		/*  24 team number, if teams are active (0..3) */
	int	dr_type;		/*  26 DRONE_TARGET/STANDARD/NINJA */
	int	dr_rotateCounter;	/*  28 idle movement / 180-degree turn timer */
	int	dr_upRotationCounter;	/*  30 up-left/up-right corner timer */
	int	dr_joystick;		/*  32 generated joystick position */
	int	dr_isInactive;		/*  34 no move and no pending move */
	int	dr_dir[6];		/*  36 planned move directions (ninja only) */
	struct {
		int	y;
		int	x;
	}	dr_field[6];		/*  48 planned move fields (ninja only) */
	int	dr_fieldIndex;		/*  72 index into dr_dir[]/dr_field[] */
	int	dr_fieldResetTimer;	/*  74 give-up timer for the plan */
	int	dr_targetLocked;	/*  76 a target is in sight, fire at it */
	int	dr_fireDirection;	/*  78 only set, never read */
	int	dr_humanEnemies[18];	/*  80 -1 terminated list of all humans */
	int	dr_currentTarget;	/* 116 <0: none, else the tracked player */
	int	dr_permanentTarget;	/* 118 fallback target, fixed before the game */
	int	ply_plist;		/* 120 next player/shot in this maze field */
	int	ply_shooty;		/* 122 Y coordinate of the current shot */
	int	ply_shootx;		/* 124 X coordinate of the current shot */
	int	ply_shootr;		/* 126 direction of the current shot */
	int	ply_shoot;		/* 128 != 0, if a shot is active */
	int	ply_slist;		/* 130 next player/shot in this maze field */
};

/*
 * The one shared instance.  M1.C defines it; every other module gets this
 * `extern`.  M1.C suppresses it with PLAYER_DATA_OWNER so that its own
 * definition -- and therefore the array's .bss address -- stays exactly where
 * it is.
 */
#ifndef PLAYER_DATA_OWNER
extern struct PLAYER_DATA	plydaar[PLAYER_MAX_COUNT];	/* player_data[] */
#endif

#endif
