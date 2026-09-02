/*
 * M1.H -- the game's global variables.
 *
 * M1.C defines every one of these; each is a bss "common" that LINK68 places.
 * Every other module used to repeat the `extern` it happened to need, so a
 * single variable was spelled out in up to five files.  They are declared
 * once here instead.
 *
 * The declarations below carry the SEMANTIC type (`int shadimq[]`), while
 * M1.C defines several of them as raw sized byte blobs (`char shadimq[752]`)
 * because the bss SIZE is what fixes the layout.  That is why M1.C must NOT
 * include this header -- see src/BSS.NOTES.  The grouping below is for
 * readers only: LINK68 places bss commons through a name hash, so neither
 * this order nor M1.C's affects the layout.
 */
#ifndef M1_H
#define M1_H

#include "PLAYER.H"
#include "GAME.H"
#include "OBDEFS.H"		/* OBJECT, TEDINFO + G_*, SELECTED, ... */
#include "GEMDEFS.H"		/* FDB, MFORM + MU_*, WF_*, ARROW, ... */

/* screen, viewport and colour conversion */
extern int	scrreza;			/* screen_rez */
extern int	vscrwof;			/* viewscreen_wind_offset */
extern int	vsflow;				/* viewscreen_floor_height */
extern int	vshalaa;			/* viewscreen_halfwidth */
extern int	vshceac;			/* viewscreen_hcenter */
extern int	vsskyhu;			/* viewscreen_sky_height */
extern int	vscellz;			/* viewscreen_cell_pixels */
extern int	vposez;				/* viewposition_direction */
extern int	vposxy;				/* viewposition_x */
extern int	vposyx;				/* viewposition_y */
extern int	clcnvbm[16];			/* color_cnv_back */
extern int	clcnvfq[16];			/* color_cnv_frame */
extern int	pxy[8];				/* bss 0x2038e */
extern long	scrpts[2];			/* screen_ptr[] */

/*
 * Where the maze generator drops an object.  A game record, not a GEM one --
 * it has nothing to do with the AES OBJECT above.
 */
struct OBJECT_TABLE {
	int	y;
	int	x;
	int	index;
};

/* the maze itself */
extern char	mazedx[4096];			/* maze_datas[64][64], bss 0x49f16 */
extern int	mazesab;			/* maze_size */
extern int	map2df;				/* display_2d_map_flag */
extern char	*mapsmly;
extern char	*mapsmfu;
extern struct OBJECT_TABLE	objtacz[32];	/* 16 players + 16 shots */	/* object_table[], bss 0x2928e */
extern int	rndseex;			/* _random_seed */

/* players, scoring and the game rules */
extern int	ownnume;			/* own_number */
extern int	plyjoyz[PLAYER_MAX_COUNT];	/* player_joy_table[] */
extern int	plydrcu;			/* playerAndDroneCount */
extern int	scortv[16];			/* score_table[] */
extern int	tmscoru[16];			/* team_scores */
extern int	teamflj;			/* team_flag */
extern int	frndfy;				/* friendly_fire */
extern int	machoaa;			/* machines_online */
extern int	nowinag;			/* we_dont_have_a_winner, playerAndDroneCount */
extern int	reloadp;			/* reload_time */
extern int	regenth;			/* regen_time */
extern int	reviver;			/* revive_time */
extern int	revivf;				/* revive_lives */
extern int	usrmci;				/* user_is_midicam */
extern int	mcamplc;			/* midicam_player_count */

/* drone (computer player) steering */
extern int	drontv[3];			/* active_drones_by_type[DRONE_TYPES] */
extern int	drangw[33];			/* drone_angle_table[33] */
extern int	xyspeeu[256][2];		/* xy_speed_table */
extern int	drcai;
extern int	drcanaa;
extern int	drcanaj;
extern int	drcanan;
extern int	drneedn;
extern int	drneedq;
extern int	drneede;
extern int	drneedt;

/* shape / sprite tables and the happiness indicator */
extern int	*shpbaad;			/* shape_ball_ptr */
extern int	*shpfaw;
extern int	shpbhga[24];			/* draw_shape_bodyHeight */
extern int	shpboff[24];			/* draw_shape_bodyImageOffset */
extern int	shpshaa[24];			/* shape_image_shadowHeight */
extern int	shpsoff[24];			/* draw_shape_shadowImageOffset */
extern long	shpfofg[24];			/* draw_shape_faceImageOffset */
extern int	shadimq[752];			/* draw_shadow_img (BODY_SHADOW_BITMAPSIZE*2) */
extern int	shpbz;				/* happy_bodyImageOffset - the happiness-indicator copy, a separate bss word (0x288de) */
extern int	*hqshppe;			/* hquot_shape_ptr */
extern int	hqwofh;				/* happiness_quotient_wind_offset */
extern int	*sintabl;			/* sine_table */

/* sound */
extern int	*sndshoz;			/* sound_shot_ptr */
extern long	sndhit;				/* sound_hit_ptr */

/* AES resource tree, window and VDI blocks */
extern OBJECT		*rscoa[14];		/* rsrc_object_array[], bss 0x4dc88 */
extern OBJECT		*rsctref;		/* rsrc_tree_ptr (unused), bss 0x49df4 */
extern OBJECT		*rscsb;			/* = rsrc_object_array[11] (SETNAME), bss 0x4dcb4 */
extern OBJECT		*rsctev;		/* = rsrc_object_array[9]  (TEAM),  bss 0x4dcac */
extern OBJECT		*rscaboc;		/* = rsrc_object_array[12] (ABOUT), bss 0x4dcb8 */
extern FDB		srcmfh;			/* src_MFDB, bss 0x49eca */
extern FDB		dstmfk;			/* dest_MFDB, bss 0x49ef8 */
extern int	windhab;			/* wind_handle, bss 0x4dcc0 */
extern int	junko;				/* junk (evnt_multi throw-away), bss 0x20ac0 */

/* saved system vectors and raw input state */
extern long	*kbdvbz;			/* Kbdvbase() vector table */
extern long	savclt;				/* [5] clockvec */
extern long	savjoyq;			/* [6] joyvec */
extern long	savkbr;				/* [1] vkbderr */
extern long	savkbv;				/* [8] kbdsys */
extern long	savmii;				/* [0] midivec */
extern long	savmij;				/* [2] vmiderr */
extern long	savmous;			/* [4] mousevec */
extern long	savstaw;			/* [3] statvec */
extern char	joypkth[3];			/* last joystick packet from the IKBD */
extern int	mousehh[3];			/* accumulated mouse packet: buttons, dx, dy */

#endif
