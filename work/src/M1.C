/*
 * M1.C - the first C module of the link (text 0x0004a..0x03bc2,
 *        data 0x1c8b6..0x1cdf6).
 *
 * In the ANSI reconstruction this one .c file is split into
 *   lowmem.c readmidi.c [main] rungame.c makedraw.c screen.c sound.c
 *   dispatch.c endshape.c maingame.c midicam.c popchart.c moreshap.c
 *   notebrd.c savescr.c miscout.c
 * The data segment proves they are ONE compilation unit: the initialised
 * tables, the two switch jump tables and the module-final string block are
 * emitted in one uninterrupted run (see ASSEMBLY.md).
 *
 * BIOS/XBIOS shorthands used below:
 *   Bconstat(CON)/Bconin(CON)/Bconout(CON, c) = Bconstat/Bconin/Bconout on CON
 *   Bconstat(MIDI)/Bconin(MIDI)/Bconout(MIDI, c) = the same on MIDI
 *   Setcolor(p, c) = Setcolor, Random() = Random, Dosound(p) = Dosound,
 *   xbios(37) = Vsync
 * VT52: ESC Y row+32 col+32 = cursor, ESC b c = fg colour, ESC c c = bg colour
 */
#include "OSBIND.H"
#include "VDIBIND.H"
#include "GEMDEFS.H"		/* M_OFF/M_ON for graf_mouse() */
#include "RSTEST.H"
/*
 * The 1985 VDIBIND.H predates the virtual-workstation and raster-op bindings,
 * so it declares v_clrwk() but not these three.  They are in the VDIBIND
 * library we link against all the same.
 */
extern	int	v_opnvwk();
extern	int	v_clsvwk();
#include "TOSDEFS.H"
#include "PLAYER.H"
#include "GAME.H"
#include "PLOT.H"
#include "ASM2.H"

#define PLAYER_DATA_OWNER	/* M1.C defines plydaar[] */

struct dr_fld {			/* one planned field of a ninja drone */
	int	y;
	int	x;
};

/* ------------------------------------------------------------------ */
/* data 0x1c8b6: the Atari ST hardware palette of the game (3 bits/gun) */
int	coltab[16] = {		/* colortable -- ST palette, one nibble per gun:
				 * 0x0RGB, each component 0..7 */
	0x0000, 0x0566, 0x0455, 0x0227,
	0x0444, 0x0122, 0x0344, 0x0233,
	0x0770, 0x0740, 0x0403, 0x0707,
	0x0057, 0x0060, 0x0700, 0x0777,
};

/* data 0x1c8d6: only 8 distinct pen colours, so players 8..15 repeat them
   and are told apart by their frame colour below */
int	clypbck[16] = {		/* color_ply_back */
	8, 3, 9, 13, 11, 12, 10, 15,
	8, 3, 9, 13, 11, 12, 10, 15,
};
/* data 0x1c8f6 */
int	clypfrm[16] = {		/* color_ply_frame */
	0, 0, 0, 0, 0, 0, 0, 0,
	10, 11, 10, 11, 10, 10, 11, 10,
};
/* data 0x1c916 */
int	tmnotcl[4] = { 8, 3, 9, 13 };	/* team_notes_color_table */

/* data 0x1c91e: per view direction  dy, dx, dy2, dx2, sy, sx, swap */
int	dirtab[8][7] = {
	{ -7, -7,  1,  9, -1,  1, 0 },
	{  8,  8, -8,  0,  1, -1, 1 },
	{ -7,  8,  9,  0,  1,  1, 1 },
	{  8, -7,  0,  9,  1,  1, 0 },
	{  8,  8,  0, -8,  1, -1, 0 },
	{ -7, -7,  9,  1, -1,  1, 1 },
	{  8, -7, -8,  1, -1, -1, 1 },
	{ -7,  8,  1, -8, -1, -1, 0 },
};

/* ------------------------------------------------------------------ */
/* uninitialised globals (.bss) */
static int	vbclkret;	/* read_vbclock_ret   (bss 0x1f598) */
static int	miditmo;	/* midi timeout stamp (bss 0x1f59a) */

/* ------------------------------------------------------------------ */
/* THE .bss COMMON BLOCK.
 * LINK68 allocates commons by walking a 32-bucket chained hash table
 * (bucket = ((sum of the 8 symbol-name bytes) & 62) >> 1), bucket 0..31,
 * each chain in the order the symbol was first seen with a non-zero size.
 * M1.O is the first game object on the link line, so declaring EVERY common
 * here, in this order, fixes the whole chain order; every other module
 * declares them "extern".  See src/BSS.NOTES.
 * Sizes are the exact gaps between consecutive bss addresses in the game. */
int	intin[128];             /* vdi_intin; bucket 0, bss 0x2024c */
int	vsflow;                 /* viewscreen_floor_height; bucket 0, bss 0x2034c */
int	scortv[16];             /* score_table; bucket 0, bss 0x2034e */
int	plyjoyz[16];            /* player_joy_table; bucket 0, bss 0x2036e */
char	pxy[16];                /* vro_cpyfm_pxy; bucket 0, bss 0x2038e */
int	intout[128];            /* vdi_intout; bucket 1, bss 0x2039e */
int	teamflj;                /* team_flag; bucket 1, bss 0x2049e */
int	drneedq;                /* drone_needs_south; bucket 1, bss 0x204a0 */
int	mazesab;                /* maze_size; bucket 1, bss 0x204a2 */
/* c            24  bucket  1  bss 0x204a4  (AESBIND/VDIBIND) */
int	clcnvbm[16];            /* color_cnv_back; bucket 2, bss 0x204bc */
int	drneedt;                /* drone_needs_west; bucket 2, bss 0x204dc */
int	mcamaut;                /* midicam_autoselect_player_flag; bucket 3, bss 0x204de */
char	shadimq[1504];          /* shadow_image; bucket 3, bss 0x204e0 */
int	junko;                  /* graf_handle_scratch; bucket 3, bss 0x20ac0 */
int	reloadp;                /* reload_time; bucket 3, bss 0x20ac2 */
int	vposez;                 /* viewposition_direction; bucket 3, bss 0x20ac4 */
char	scrbufb[32256];         /* screen_buffer; bucket 3, bss 0x20ac6 */
int	shpboff[12];            /* draw_shape_bodyImageOffset; bucket 3, bss 0x288c6 */
char	shpbz[24];              /* happy_bodyImageOffset; bucket 3, bss 0x288de */
char	shpshaa[48];            /* shape_image_shadowHeight; bucket 3, bss 0x288f6 */
int	ptsin[128];             /* vdi_ptsin; bucket 6, bss 0x28926 */
char	*sintabl;               /* sine_table; bucket 6, bss 0x28a26 */
int	regenth;                /* regen_time; bucket 6, bss 0x28a2a */
struct PLAYER_DATA	plydaar[16]; /* player_data; bucket 6, bss 0x28a2c */
int	dronacv;                /* areDronesActiveFlag; bucket 6, bss 0x2926c */
int	clcnvfq[16];            /* color_cnv_frame; bucket 6, bss 0x2926e */
char	objtacz[192];           /* object_table; bucket 6, bss 0x2928e */
long	shpfofg[24];            /* draw_shape_faceImageOffset; bucket 6, bss 0x2934e */
int	ptsout[128];            /* vdi_ptsout; bucket 7, bss 0x293ae */
int	curnoag[16];            /* currently_displayed_notes_score; bucket 7, bss 0x294ae */
char	d8a_bq[133354];         /* d8a_buffer; bucket 7, bss 0x294ce */
/* global       30  bucket  8  bss 0x49db8  (AESBIND/VDIBIND) */
int	handll;                 /* vdi_handle; bucket 9, bss 0x49dd6 */
int	nowinag;                /* we_dont_have_a_winner; bucket 9, bss 0x49dd8 */
int	d8a_fq;                 /* d8a_file_handle; bucket 9, bss 0x49dda */
int	scrwoff;                /* current; bucket 12, bss 0x49ddc */
char	*smilbum;               /* smileybuster_ptr; bucket 12, bss 0x49dde */
long	hqshppe;                /* hquot_shape_ptr; bucket 12, bss 0x49de2 */
int	scrreza;                /* screen_rez; bucket 12, bss 0x49de6 */
char	*blinzsh;               /* blinzshape_ptr; bucket 12, bss 0x49de8 */
int	vposyx;                 /* viewposition_y; bucket 12, bss 0x49dec */
int	vposxy;                 /* viewposition_x; bucket 12, bss 0x49dee */
char	*mapsmfu;               /* mapsmilyface_ptr; bucket 12, bss 0x49df0 */
long	rsctref;                /* rsrc_tree; bucket 12, bss 0x49df4 */
char	shpsoff[48];            /* draw_shape_shadowImageOffset; bucket 12, bss 0x49df8 */
int	map2df;                 /* display_2d_map_flag; bucket 12, bss 0x49e28 */
char	sndsavj[14];            /* sound_save; bucket 12, bss 0x49e2a */
int	mousehh;                /* mouse_head; bucket 12, bss 0x49e38 */
int	mousedl;                /* mouse_delta_x; bucket 12, bss 0x49e3a */
int	mousedm;                /* mouse_delta_y; bucket 12, bss 0x49e3c */
int	rndseex;                /* _random_seed; bucket 12, bss 0x49e3e */
/* control       8  bucket 16  bss 0x49e40  (AESBIND/VDIBIND) */
/* int_in       32  bucket 16  bss 0x49e48  (AESBIND/VDIBIND) */
/* int_out      14  bucket 16  bss 0x49e68  (AESBIND/VDIBIND) */
int	drangw[33];             /* drone_angle_table; bucket 17, bss 0x49e76 */
int	scrfli;                 /* screen_flag; bucket 17, bss 0x49eb8 */
int	plydrcu;                /* playerAndDroneCount; bucket 17, bss 0x49eba */
int	vscellz;                /* viewscreen_cell_pixels; bucket 17, bss 0x49ebc */
int	reviver;                /* revive_time; bucket 17, bss 0x49ebe */
char	*mapsmly;               /* mapsmily_ptr; bucket 17, bss 0x49ec0 */
int	drcai;                  /* drone_can_east; bucket 17, bss 0x49ec4 */
long	kbdvbz;                 /* kbdvbase_ptr; bucket 17, bss 0x49ec6 */
char	srcmfh[20];             /* src_MFDB; bucket 17, bss 0x49eca */
/* ad_c          4  bucket 19  bss 0x49ede  (AESBIND/VDIBIND) */
int	ownnume;                /* own_number; bucket 20, bss 0x49ee2 */
int	mcamk;                  /* midicam_player_number; bucket 20, bss 0x49ee4 */
char	*sndshoz;               /* sound_shot_ptr; bucket 20, bss 0x49ee6 */
char	*sndhit;                /* sound_hit_ptr; bucket 20, bss 0x49eea */
int	machoaa;                /* machines_online; bucket 20, bss 0x49eee */
char	*shpfaw;                /* shape_face_ptr; bucket 20, bss 0x49ef0 */
int	vscrwof;                /* viewscreen_wind_offset; bucket 20, bss 0x49ef4 */
int	frndfy;                 /* friendly_fire; bucket 20, bss 0x49ef6 */
char	dstmfk[20];             /* dest_MFDB; bucket 20, bss 0x49ef8 */
long	joypkth;                /* joystick_packet; bucket 20, bss 0x49f0c */
int	popcho;                 /* popchart_screen_offset; bucket 20, bss 0x49f10 */
int	scnotos;                /* score_notes_screen_offset; bucket 20, bss 0x49f12 */
int	drcanaa;                /* drone_can_north; bucket 20, bss 0x49f14 */
char	mazedx[4096];           /* maze_datas; bucket 20, bss 0x49f16 */
long	savmii;                 /* saved_midivec; bucket 20, bss 0x4af16 */
long	savkbr;                 /* saved_vkbderr; bucket 20, bss 0x4af1a */
long	savmij;                 /* saved_vmiderr; bucket 20, bss 0x4af1e */
long	savstaw;                /* saved_statvec; bucket 20, bss 0x4af22 */
long	savmous;                /* saved_mousevec; bucket 22, bss 0x4af26 */
long	savclt;                 /* saved_clockvec; bucket 22, bss 0x4af2a */
long	savjoyq;                /* saved_joyvec; bucket 22, bss 0x4af2e */
long	savmots;                        /* saved motorvec: kbdvbase[7], the one
					   IKBD vector the game never hooks */ /* bucket 22, bss 0x4af32 */
long	savkbv;                 /* saved_kbdsys; bucket 22, bss 0x4af36 */
int	hqwofh;                 /* happiness_quotient_wind_offset; bucket 22, bss 0x4af3a */
int	tmscoru[4];             /* team_scores; bucket 22, bss 0x4af3c */
/* gl_apid       2  bucket 23  bss 0x4af44  (AESBIND/VDIBIND) */
int	contrl[12];             /* vdi_contrl; bucket 24, bss 0x4af46 */
int	revivf;                 /* revive_lives; bucket 24, bss 0x4af5e */
char	*looseo;                /* loosershape_ptr; bucket 24, bss 0x4af60 */
/* addr_in       8  bucket 24  bss 0x4af64  (AESBIND/VDIBIND) */
int	usrmci;                 /* user_is_midicam; bucket 25, bss 0x4af6c */
int	savpbw[5256];           /* save_part_buffer; bucket 25, bss 0x4af6e */
int	drcanaj;                /* drone_can_south; bucket 25, bss 0x4d87e */
char	xyspeeu[1024];          /* xy_speed_table; bucket 25, bss 0x4d880 */
char	*shpbaad;               /* shape_ball_ptr; bucket 25, bss 0x4dc80 */
int	drneede;                /* drone_needs_east; bucket 27, bss 0x4dc84 */
int	drcanan;                /* drone_can_west; bucket 27, bss 0x4dc86 */
char	rscoa[36];              /* rsrc_object_array; bucket 27, bss 0x4dc88 */
long	rsctev;                 /* rsrc_team_tree; bucket 27, bss 0x4dcac */
long	rscun2;                         /* an RSC tree/object pointer nothing in
					   the binary references (size from gap) */ /* bucket 30, bss 0x4dcb0 */
long	rscsb;                  /* rsrc_setname_tree; bucket 30, bss 0x4dcb4 */
long	rscaboc;                /* rsrc_about_tree; bucket 30, bss 0x4dcb8 */
long	rscun3;                 /* rsc_unreferenced_3; bucket 30, bss 0x4dcbc */
int	windhab;                /* wind_handle; bucket 30, bss 0x4dcc0 */
int	protoi;                 /* protection_is_valid; bucket 30, bss 0x4dcc2 */
int	vshceac;                /* viewscreen_hcenter; bucket 30, bss 0x4dcc4 */
int	vsskyhu;                /* viewscreen_sky_height; bucket 30, bss 0x4dcc6 */
int	mcamplc;                /* midicam_player_count; bucket 30, bss 0x4dcc8 */
int	mcamtaj;                /* midicam_timer_counter; bucket 30, bss 0x4dcca */
int	drontv[3];              /* active_drones_by_type; bucket 30, bss 0x4dccc */
int	shpbhga[24];            /* draw_shape_bodyHeight; bucket 30, bss 0x4dcd2 */
/* addr_ou       4  bucket 30  bss 0x4dd02  (AESBIND/VDIBIND) */
int	vshalaa;                /* viewscreen_halfwidth; bucket 31, bss 0x4dd06 */
long	scrpts[2];              /* screen_ptr; bucket 31, bss 0x4dd08 */
int	drneedn;                /* drone_needs_north; bucket 31, bss 0x4dd10 */

/* The .D8A file is 66742 bytes, but the buffer is far larger: it doubles as
 * the decompression target.  Its true extent, 0x294ce..0x49f16 in the original
 * bss, is 133704 bytes -- confirmed by the two pointers into it at +130 and
 * +3302 and by the next independent symbol (the maze array) at 0x49f16. */

/* data 0x1c98e: Dosound() script for the shot */
/* Dosound scripts: a byte stream of <register>,<value> pairs, with
 * 0x80/0x81 command bytes and 0xff terminators -- Dosound(...) reads
 * bytes, so these are char arrays, not words. */
char	sndtab1[196] = {		/* the shot */
	0x07, 0x34, 0x08, 0x00, 0x09, 0x00, 0x01, 0x00,
	0x03, 0x00, 0x00, 0x96, 0x08, 0x0f, 0x06, 0x04,
	0x02, 0xc8, 0x09, 0x0f, 0x82, 0x01, 0x00, 0x82,
	0x08, 0x0e, 0x06, 0x06, 0x02, 0xb4, 0x09, 0x0e,
	0x82, 0x01, 0x00, 0x8c, 0x08, 0x0d, 0x06, 0x08,
	0x02, 0xbe, 0x09, 0x0d, 0x82, 0x01, 0x00, 0x78,
	0x08, 0x0c, 0x06, 0x0a, 0x02, 0xaa, 0x09, 0x0c,
	0x82, 0x01, 0x00, 0x82, 0x08, 0x0b, 0x06, 0x0c,
	0x02, 0xb4, 0x09, 0x0b, 0x82, 0x01, 0x00, 0x6e,
	0x08, 0x0a, 0x06, 0x0e, 0x02, 0xa0, 0x09, 0x0a,
	0x82, 0x01, 0x00, 0x78, 0x08, 0x09, 0x06, 0x10,
	0x02, 0xaa, 0x09, 0x09, 0x82, 0x01, 0x00, 0x64,
	0x08, 0x08, 0x06, 0x12, 0x02, 0x96, 0x09, 0x08,
	0x82, 0x01, 0x00, 0x6e, 0x08, 0x07, 0x06, 0x14,
	0x02, 0xa0, 0x09, 0x07, 0x82, 0x01, 0x00, 0x5a,
	0x08, 0x06, 0x06, 0x16, 0x02, 0x8c, 0x09, 0x06,
	0x82, 0x01, 0x00, 0x64, 0x08, 0x05, 0x06, 0x18,
	0x02, 0x96, 0x09, 0x05, 0x82, 0x01, 0x00, 0x50,
	0x08, 0x04, 0x06, 0x1a, 0x02, 0x82, 0x09, 0x04,
	0x82, 0x01, 0x00, 0x5a, 0x08, 0x03, 0x06, 0x1c,
	0x02, 0x8c, 0x09, 0x03, 0x82, 0x01, 0x00, 0x46,
	0x08, 0x02, 0x06, 0x1e, 0x02, 0x78, 0x09, 0x02,
	0x82, 0x01, 0x00, 0x50, 0x08, 0x01, 0x06, 0x1f,
	0x02, 0x82, 0x09, 0x01, 0x82, 0x01, 0x08, 0x00,
	0x09, 0x00, 0x82, 0x00,
};
/* data 0x1ca52: Dosound() script for "you were hit" */
char	sndtab2[18] = {		/* the hit */
	0x07, 0x36, 0x08, 0x10, 0x00, 0xff, 0x01, 0x0f,
	0x06, 0x1f, 0x0b, 0x00, 0x0c, 0x10, 0x0d, 0x00,
	0x82, 0x00,
};

/* ================================================================== */
/* LOWMEM.C */

/*
 * BUG (the infamous MIDI-ring timeout).  This reads only the LOW 16 BITS of
 * the VBL clock, from 0x464, where the full 32-bit counter is at 0x462.  Every
 * time the low word wraps -- once every 65536 VBLs, about 18 minutes at 60 Hz
 * -- a timeout comparison in getmidi() sees the clock run backwards and fires
 * early, dropping the MIDI ring for no reason.  Reading the long at 0x462
 * would fix it.  Reproduced as shipped.
 */
sub_rdvb()			/* sub_read_vbclock (runs in supervisor mode) */
{
	vbclkret = *((int *) 0x464);
}

rdvbclk()			/* read_vbclock */
{
	xbios(38, sub_rdvb);
	return(vbclkret);
}

/* ================================================================== */
/* READMIDI.C */

/*
 * get_midi(timeout) - wait up to `timeout` VBLs for one MIDI byte.
 * Returns the byte (0..255) or -1 on timeout.
 */
getmidi(t)			/* get_midi */
int t;
{
	miditmo = rdvbclk() + t;
	for (;;) {
		if (Bconstat(MIDI))
			return(Bconin(MIDI) & 255);
		if (!((rdvbclk() - miditmo) & 0x8000))
			return(-1);
	}
}

/* ================================================================== */
/* main() - open a VDI workstation, save the palette, play, restore. */

main()
{
	int work_in[11];
	int work_out[57];
	int old_col[16];
	int i, j;

	appl_init();
	graf_mouse(M_OFF, 0L);
	handll = graf_handle(&junko, &junko, &junko, &junko);
	for (i = 0; i < 10; i++)
		work_in[i] = 1;
	work_in[10] = 2;
	v_opnvwk(work_in, &handll, work_out);
	v_clrwk(handll);
	for (i = 0; i < 16; i++)
		old_col[i] = Setcolor(i, -1);
	setupgm();
	v_clrwk(handll);
	Setpallete(old_col);
	v_clsvwk(handll);
	appl_exit();
}

/* ================================================================== */
/* RUNGAME.C */

setupgm()			/* setup_game */
{
	int i;

	scrreza = Getrez();
	if (scrreza == 1) {
		form_alert(1, "[3][ |Please run in|LOW resolution|or HIGH res.][OK]");
		return;
	}
	vshceac = scrreza ? 160 : 80;
	vshalaa = scrreza ? 160 : 80;
	vsskyhu = scrreza ? 100 : 50;
	vsflow = scrreza ? 100 : 50;
	vscellz = scrreza ? 40 : 20;
	vscrwof = scrreza ? 8004 : 8008;
	popcho = scrreza ? 10608 : 10656;
	scnotos = scrreza ? 1648 : 1696;
	hqwofh = scrreza ? 2592 : 2624;
	calccmt();
	calcbmt();
	if (initscr() < 0)
		return;
	if (loaddat() < 0)
		return;
	initfsh();
	initshp();
	inithqs();
	initendshp();
	calcsnt();
	initdirtab();
	initsnd();
	calcdrangtab();
	dronacv = 0;
	for (i = 0; i < 16; i++) {
		scortv[i] = 0;
		curnoag[i] = -1;
	}
	plydrcu = 1;
	dispatc();
	exitaes();
	sworgscr();
	exitsnd();
}

calcdrangtab()			/* calc_drone_angle_table */
{
	int i;
	int a;
	int b;

	for (i = 0; i <= 32; i++)
		drangw[i] = -1;
	for (i = 32; i >= 0; i--) {
		a = 1000;
		b = 0;
		rot2d(&a, &b, i);
		drangw[mulsdiv(32, b, a)] = i;
	}
	for (i = 0; i <= 32; i++)
		if (drangw[i] == -1)
			drangw[i] = drangw[i - 1];
}

loaddat()			/* load_datas */
{
	if (Fread(d8a_fq, 66742L, d8a_bq) != 66742) {
		sworgscr();
		form_alert(1, "[3][ |Boo-boo|reading|MIDIMAZE.D8A][OK]");
		Fclose(d8a_fq);
		return(-1);
	}
	Fclose(d8a_fq);
	sintabl = d8a_bq;
	shpbaad = &d8a_bq[130];
	shpfaw = &d8a_bq[3302];
	return(0);
}

/* ================================================================== */
/* MAKEDRAW.C */

initdirtab()			/* init_dirtable */
{
	int i;

	for (i = 0; i < 8; i++) {
		dirtab[i][0] <<= 8;
		dirtab[i][1] <<= 8;
		dirtab[i][2] <<= 8;
		dirtab[i][3] <<= 8;
	}
}

mkdrawl(a, b, c)		/* make_draw_list */
int a, b, c;
{
	int v;

	vposyx = a;
	vposxy = b;
	vposez = c;
	v = (c >> 5) & 7;
	dmcalvm(a & 255, b & 255, dirtab[v][0], dirtab[v][1], dirtab[v][2], dirtab[v][3], dirtab[v][6], c);
	setalpl();
	drmgenl(a, b, dirtab[v][4], dirtab[v][5], dirtab[v][6], v & 1);
}

/* ================================================================== */
/* SCREEN.C */

initscr()			/* init_screen */
{
	register int i;
	register int *dst, *src;

	setscroffs(vscrwof);
	scrpts[scrfli = 0] = ((long) scrbufb + 255) & 0xffffff00;
	scrpts[1] = Physbase();
	if (initaes() < 0)
		return(-1);
	protoi = chkprot();
	d8a_fq = Fopen("MIDIMAZE.D8A", 0);
	if (d8a_fq < 0) {
		sworgscr();
		form_alert(1, "[3][ |Boo-boo|opening|MIDIMAZE.D8A][OK]");
		return(-1);
	}
	if ((scrreza ? ldbwttl() : ldcolttl()) < 0)
		return(-1);
	swscrns();
	dst = (int *) scrpts[scrfli];
	src = (int *) scrpts[scrfli ^ 1];
	for (i = 0; i < 16000; i++)
		*dst++ = *src++;
	Setscreen(scrpts[1], scrpts[1], -1);
	scrfli = 0;
	savpscr(0);
	return(0);
}

ldcolttl()			/* load_color_titlescreen */
{
	Setpallete(coltab);
	Fread(d8a_fq, 20598L, d8a_bq);
	decompi(d8a_bq, scrpts[scrfli]);
	Fread(d8a_fq, 23138L, d8a_bq);
	return(0);
}

ldbwttl()			/* load_bw_titlescreen */
{
	xbios(37);
	Setcolor(0, 0);
	Fread(d8a_fq, 20598L, d8a_bq);
	Fread(d8a_fq, 23138L, d8a_bq);
	decompi(d8a_bq, scrpts[scrfli]);
	return(0);
}

setscroffs(n)			/* set_screen_offs */
int n;
{
	scrwoff = n;
	scroffa = scrpts[scrfli] + scrwoff;
}

swscrns()			/* switch_screens */
{
	scrfli ^= 1;
	scroffa = scrpts[scrfli] + scrwoff;
	Setscreen(scrpts[scrfli], scrpts[scrfli ^ 1], -1);
}

swlogbas()			/* switch_logbase */
{
	scrfli ^= 1;
	scroffa = scrpts[scrfli] + scrwoff;
	Setscreen(scrpts[scrfli], -1L, -1);
}

sworgscr()			/* switch_org_scr */
{
	Setscreen(scrpts[1], scrpts[1], -1);
}

/* ================================================================== */
/* SOUND.C */

initsnd()			/* init_sound */
{
	int i;

	for (i = 0; i < 14; i++)
		sndsavj[i] = Giaccess(0, i);
	sndshoz = sndtab1;
	sndhit = sndtab2;
}

exitsnd()			/* exit_sound */
{
	int i;

	for (i = 0; i < 14; i++)
		Giaccess(sndsavj[i], i | 128);
}

/* ================================================================== */
/* DISPATCH.C - the switch jump table below emits at data 0x1ca64 */

dispatc()			/* dispatch */
{
	int cmd;

	cmd = 3;
	do {
		switch (cmd) {
		case -1:
			break;
		case 0:
			cmd = mstloop(0);
			break;
		case 1:
			cmd = slvloop(0);
			break;
		case 2:
			cmd = mstloop(1);
			break;
		case 3:
			while (Bconstat(MIDI))
				Bconin(MIDI) & 255;
			Bconout(MIDI, 0);
			ownnume = getmidi(MIDI_DEFAULT_TIMEOUT);
			cmd = (ownnume != 0);
			break;
		case 4:
			cmd = slvloop(1);
		}
	} while (cmd != -1);
}

/* ================================================================== */
/* ENDSHAPE.C */

/* data 0x1ca7c: the tongue shown to the loser (2 words x 9 rows, b/w)
   X_______________ _X______________
   XXX____________X XX______________
   XXXXXXXX_XXXXXXX XX______________
   XXXXXXXX_XXXXXXX X_______________
   _XXXXXXXXXXXXXXX ________________
   __XXXXXXXXXXXXXX ________________
   ___XXXXXXXXXXXX_ ________________
   ____XXXXXXXXX___ ________________
   ______XXXXX_____ ________________
   NOTE: the hand-drawn art in the reference tree (endshape.c) drops one
   pixel in rows 3 and 8; the rows above are decoded from the binary. */
char	shape1[] = {
	0x80, 0x00, 0x40, 0x00, 0xe0, 0x01, 0xc0, 0x00,
	0xff, 0x7f, 0xc0, 0x00, 0xff, 0x7f, 0x80, 0x00,
	0x7f, 0xff, 0x00, 0x00, 0x3f, 0xff, 0x00, 0x00,
	0x1f, 0xfe, 0x00, 0x00, 0x0f, 0xf8, 0x00, 0x00,
	0x03, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
/* data 0x1cac4: the eyelashes of the winner's blink (1 word x 6 rows)
   X_____________X_
   XX___________XX_
   _XX_________XX__
   X_XXXXXXXXXXX_X_
   __X_X_X_X_X_X___
   ____X_X_X_X_____ */
char	shape2[] = {
	0x80, 0x02, 0xc0, 0x06, 0x60, 0x0c, 0xbf, 0xfa,
	0x2a, 0xa8, 0x0a, 0xa0, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

initendshp()			/* init_end_shape */
{
	looseo = shape1;
	blinzsh = shape2;
	if (scrreza) {
		imgdblw(looseo, 18L);
		imgdblw(blinzsh, 6L);
	}
}

/* ================================================================== */
/* MAINGAME.C */

/* data 0x1cadc: shake left/right twice */
int	loseani[29] = {		/* lose_anim */
	0, 1, 2, 3, 3, 2, 1, 0, 19, 18, 17, 17, 18, 19,
	0, 1, 2, 3, 3, 2, 1, 0, 19, 18, 17, 17, 18, 19,
	0,
};
/* data 0x1cb16: turn around once */
int	winani[29] = {		/* winner_anim */
	0, 0, 0, 19, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10,
	10, 10, 10, 10, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1,
	0,
};

/*
 * game_loop(isSolo, useJoystick)
 * useJoystick picks the input device; the ANSI reconstruction replaced it
 * with the input_device global plus init_input()/exit_input()/ask_input().
 * Returns 0 (SUCCESS), -1 (MIDI failure), -2 (game terminated) or
 * -3 (maze too small for all players).
 */
gameloop(isSolo, useJoystick)	/* game_loop */
int isSolo, useJoystick;
{
	int currentScore;
	int i, j, k;
	int tempVar;
	int joystickDirection;
	int spare1;		/* spare frame slot (no ANSI counterpart) */
	int playerIndex;
	int spare2;		/* never read, but still cleared below */
	int midiCamRotateIndex;
	int savedDisplay_2d_map_flag;
	int joystickButton;
	int lastJoystickButton;
	int bwColorFlag;

	playerIndex = 0;
	spare2 = 0;
	midiCamRotateIndex = 0;
	lastJoystickButton = 0;
	bwColorFlag = 0;	/* flashing screen, when the player was hit */
	scrfli = 0;
	map2df = 0;		/* 2D map is off */
	if (protoi == 0) {
		/* this will trigger a crash further down, because of a negative
		   array index. The second one is useless: it is set to the
		   correct value a few lines below anyway. */
		machoaa = -2;
		plydrcu = -2;
	}
	if (usrmci) {
		ownnume = 0;
		mcamtaj = 50;
		mcamaut = 1;
	}
	/* reset the scores for the current game */
	setscroffs(scnotos);
	for (i = 0; i < 16; i++)
		dr1note(i, -1);
	setscroffs(vscrwof);
	plydrcu = drontv[0] + drontv[1] + drontv[2] + machoaa;
	dronacv = (plydrcu > machoaa);
	/* define the player/team colors */
	if (scrreza) {
		for (i = 0; i < 4; i++)
			tmnotcl[i] = i + 3;	/* COLOR_BLUE_INDEX.. */
	}
	for (i = 0; i < plydrcu; i++) {
		clcnvbm[i] = scrreza ? i + 3 : clypbck[i];
		clcnvfq[i] = scrreza ? 0 : clypfrm[i];
	}
	/* assign the drone types */
	j = machoaa;
	for (k = 0; k < 3; k++)
		for (i = 0; drontv[k] > i; i++) {
			switch (k) {
			case 0:
				plydaar[j].dr_type = DRONE_TARGET;
				break;
			case 1:
				plydaar[j].dr_type = DRONE_STANDARD;
				break;
			case 2:
				plydaar[j].dr_type = DRONE_NINJA;
				break;
			}
			j++;
		}
	/* set the drone colors in team mode */
	if (teamflj) {
		for (i = 0; i < plydrcu; i++) {
			clcnvbm[i] = tmnotcl[plydaar[i].ply_team];
			clcnvfq[i] = 0;
		}
	}
	/* for the MIDIcam we set simpler colors - these cams are invisible */
	if (usrmci) {
		for (i = plydrcu; i < 16; i++) {
			clcnvbm[i] = clcnvfq[i] = scrreza ? 2 : 7;
			plydaar[i].ply_hitflag = 0;
		}
	}
	/* configure all drones */
	drsetup(machoaa);
	if (ownnume == 0 && usrmci == 0) {
		if (isSolo == 0) {	/* network play */
			/* the master generates a 16-bit random number, which is
			   shared with all players as a common seed */
			Bconout(MIDI, Random());
			rndseex = getmidi(MIDI_DEFAULT_TIMEOUT);
			if (rndseex < 0)
				return(-1);
			Bconout(MIDI, Random());
			tempVar = getmidi(MIDI_DEFAULT_TIMEOUT);
			if (tempVar < 0)
				return(-1);
			rndseex = (rndseex << 8) + tempVar;
		} else {
			/* a solo player just generates one random number seed */
			rndseex = (Random() << 8) + Random();
		}
	} else {
		/* a slave receives the random generator seed from the master */
		rndseex = getmidi(MIDI_DEFAULT_TIMEOUT);
		if (rndseex < 0)
			return(-1);
		Bconout(MIDI, rndseex);
		tempVar = getmidi(MIDI_DEFAULT_TIMEOUT);
		if (tempVar < 0)
			return(-1);
		Bconout(MIDI, tempVar);
		rndseex = (rndseex << 8) + tempVar;
	}
	/* initialize all player/drone structures and place them in the maze */
	if (initply(plydrcu, dronacv) == 0)
		return(-3);	/* maze too small for all players */
	if (usrmci)
		posmcam();	/* find good start positions for the MIDIcams */
	/* reset team scores */
	if (teamflj) {
		for (i = 0; i < 4; i++)
			tmscoru[i] = curnoag[i] = -1;
		for (i = 0; i < plydrcu; i++)
			tmscoru[plydaar[i].ply_team] = 0;
	}
	currentScore = 0;
	nowinag = 1;		/* reset once we have a player/team who won */
	/* erase the window with all kills */
	setscroffs(popcho);
	if (scrreza)
		blfbxbw(0, 0, 242, 74, 0);
	else
		blfbxcl(0, 0, 121, 37, 0);
	swlogbas();
	if (scrreza)
		blfbxbw(0, 0, 242, 74, 0);
	else
		blfbxcl(0, 0, 121, 37, 0);
	if (usrmci) {
		/* print an inverted MIDIcam into the "kills window", which is
		   not used for the MIDIcam */
		Bconout(CON, 27);
		Bconout(CON, 'Y');
		Bconout(CON, ')');		/* row 9 */
		Bconout(CON, (scrreza ? 48 : 24) + 32);
		Bconout(CON, 27);
		Bconout(CON, 'c');
		Bconout(CON, scrreza ? 1 : 15);
		Bconout(CON, 27);
		Bconout(CON, 'b');
		Bconout(CON, 0);
		bcostr(" M I D I C A M ");
		swlogbas();
		Bconout(CON, 27);
		Bconout(CON, 'Y');
		Bconout(CON, ')');
		Bconout(CON, (scrreza ? 48 : 24) + 32);
		Bconout(CON, 27);
		Bconout(CON, 'c');
		Bconout(CON, scrreza ? 1 : 15);
		Bconout(CON, 27);
		Bconout(CON, 'b');
		Bconout(CON, 0);
		bcostr(" M I D I C A M ");
		swlogbas();
	}
	/* draw the live status */
	setscroffs(vscrwof);
	updhqi();
	/* draw the scoreboard */
	setscroffs(vscrwof);
	drallnt(teamflj ? 4 : plydrcu);
	/* draw the maze at the start with all players visible */
	setscroffs(vscrwof);
	draw2dm();
	for (i = 0; i < plydrcu; i++)
		setply2(i);
	/* 5s delay to allow the player to see the map */
	for (i = 0; (scrreza ? 350 : 300) > i; i++)
		xbios(37);
	if (useJoystick)
		initjoy();
	else
		initmou();
	/* remove all pending key presses */
	while (Bconstat(CON))
		Bconin(CON);
	if (usrmci)
		mcamprt();	/* show the currently tracked user */
	/* main loop till the game is over */
	for (;;) {
		/* did the current player get hit? */
		if (plydaar[ownnume].ply_hitflag) {
			Dosound(sndhit);
			if (scrreza) {
				/* flash the background color */
				xbios(37);
				Setcolor(0, 1);		/* invert color */
				bwColorFlag = 1;
			} else {
				/* flash in the color of the one who hit us */
				Setcolor(0, coltab[clcnvbm[plydaar[ownnume].ply_gunman]]);
			}
		} else {
			if (scrreza) {
				if (bwColorFlag) {
					bwColorFlag = 0;
					Setcolor(0, 0);
				}
			} else {
				Setcolor(0, 0);	/* reset background to black */
			}
		}
		/* update the score board, if necessary */
		drallnt(teamflj ? 4 : plydrcu);
		/* maze map requested? */
		if (map2df) {
			draw2dm();
			if (usrmci) {
				/* the MIDIcam always shows all players */
				for (i = 0; i < plydrcu; i++)
					if (plydaar[i].ply_lives > 0)
						setply2(i);
			} else {
				/* only show our own player (while we are alive) */
				if (plydaar[ownnume].ply_lives > 0)
					setply2(ownnume);
				else
					/* if dead, show all the others as well */
					for (i = 0; i < plydrcu; i++)
						if (plydaar[i].ply_lives > 0)
							setply2(i);
			}
			swscrns();
			setalpl();	/* draw_list() was not called */
		} else {
			/* is the player actually alive? */
			if (plydaar[ownnume].ply_lives > 0) {
				/* then the 3D maze has to be drawn */
				mkdrawl(plydaar[ownnume].ply_y, plydaar[ownnume].ply_x, plydaar[ownnume].ply_dir);
				drawlst();
				/* the crosshair - only visible once reloaded;
				   a MIDIcam player never has one */
				if (plydaar[ownnume].ply_reload == 0 && usrmci == 0) {
					swlogbas();
					if (scrreza) {
						bldvlbw(99, 101, 158, 0);
						bldvlbw(99, 101, 162, 0);
						bldhlbw(159, 161, 98, 0);
						bldhlbw(159, 161, 102, 0);
					} else {
						bldvlcl(50, 51, 78, clcnvbm[ownnume]);
						bldvlcl(50, 51, 80, clcnvbm[ownnume]);
						bldvlcl(49, 49, 79, clcnvbm[ownnume]);
						bldvlcl(52, 52, 79, clcnvbm[ownnume]);
					}
					swlogbas();
				}
			} else {
				/* player is dead: draw the shape of the shooter */
				if (scrreza) {
					blfbxbw(0, 0, 319, 201, 1);
					drwshap(96, 64, 0, 100, plydaar[ownnume].ply_gunman);
				} else {
					blfbxcl(0, 0, 159, 100, 7);
					drwshap(48, 32, 0, 50, plydaar[ownnume].ply_gunman);
				}
				/* ...and some nice greetings */
				Bconout(CON, 27);
				Bconout(CON, 'Y');
				Bconout(CON, '\'');	/* row 7 */
				Bconout(CON, (scrreza ? 15 : 3) + 32);
				Bconout(CON, 27);
				Bconout(CON, 'b');
				Bconout(CON, 0);
				Bconout(CON, 27);
				Bconout(CON, 'c');
				Bconout(CON, scrreza ? 1 : 7);
				prplynm(plydaar[ownnume].ply_gunman);
				bcostr(" says:");
				Bconout(CON, 27);
				Bconout(CON, 'Y');
				Bconout(CON, '1');	/* row 17 */
				Bconout(CON, (scrreza ? 15 : 3) + 32);
				Bconout(CON, 27);
				Bconout(CON, 'b');
				Bconout(CON, 0);
				Bconout(CON, 27);
				Bconout(CON, 'c');
				Bconout(CON, scrreza ? 1 : 7);
				bcostr("\"Have a nice day!\"");
				swscrns();
				setalpl();	/* draw_list() was not called */
			}
		}
		/* update the score, if necessary */
		if (usrmci == 0 && plydaar[ownnume].ply_score != currentScore)
			add1smi(++currentScore, plydaar[ownnume].ply_looser);
		/* stop, if a winner has been identified */
		if (nowinag == 0)
			break;
		/* the MIDIcam players auto-rotate slowly by 90 degrees
		   (they sit on a fixed position) */
		if (usrmci) {
			midiCamRotateIndex++;
			for (i = plydrcu; i < 16; i++)
				plydaar[i].ply_dir += (midiCamRotateIndex & 64) ? -1 : 1;
		}
		mcamk = ownnume;
		/* get joystick/mouse input */
		if (useJoystick) {
			joystickDirection = askjoy(1, &joystickButton);
			if (usrmci == 0)
				plyjoyz[i = ownnume] = (joystickButton << 4) | joystickDirection;
		} else if (usrmci == 0)
			plyjoyz[i = ownnume] = askmous();
		if (usrmci) {
			/* with the button toggle between 2D and 3D map */
			if (lastJoystickButton == 0 && joystickButton != 0) {
				map2df ^= 1;
				mcamaut = 0;
			}
			lastJoystickButton = joystickButton;
			/* up/down switches between the active players */
			if (joystickDirection & 1) {
				if (++ownnume >= 16)
					ownnume = 0;
				mcamaut = map2df = 0;
			}
			if (joystickDirection & 2) {
				if (--ownnume < 0)
					ownnume = 15;
				mcamaut = map2df = 0;
			}
			/* left/right returns to auto-selection of a player */
			if (joystickDirection & 12) {
				mcamaut = 1;
				mcamtaj = 0;
			}
			/* further keyboard shortcuts used by the MIDIcam */
			mcamkey();
		} else {
			/* regular player (not a MIDIcam) */
			if (Bconstat(CON)) {
				joystickDirection = Bconin(CON) & 255;
				if (joystickDirection == ' ')
					map2df ^= 1;	/* toggle 2D/3D map */
				else if (joystickDirection == 27 && ownnume == 0)
					plyjoyz[i] = 130;	/* MIDI_TERMINATE_GAME */
				/* remove all pending key presses */
				while (Bconstat(CON))
					Bconin(CON);
			}
		}
		if (usrmci) {
			/* forward all MIDI bytes through our MIDIcam machine */
			i = mcamplc;
			do {
				plyjoyz[i] = getmidi(MIDI_DEFAULT_TIMEOUT);
				if (plyjoyz[i] < 0)
					return(-1);
				Bconout(MIDI, plyjoyz[i]);
				if (--i < 0)
					i = machoaa - 1;
			} while (i != mcamplc);
		} else if (isSolo == 0) {
			/* forward all joystick/key presses to all other machines
			   in the MIDI ring */
			do {
				Bconout(MIDI, plyjoyz[i]);
				if (--i < 0)
					i = machoaa - 1;
				plyjoyz[i] = getmidi(30);
				if (plyjoyz[i] < 0)
					return(-1);
			} while (i != ownnume);
		}
		/* move the drones */
		for (i = machoaa; i < plydrcu; i++)
			dracton(i);
		/* reset the "player got hit" flags */
		for (i = 0; i < plydrcu; i++)
			plydaar[i].ply_hitflag = 0;
		if (plyjoyz[0] == MIDI_TERMINATE_GAME) {
			Setcolor(0, 0);		/* reset background color */
			if (usrmci == 0 && ownnume == 0) {
				/* the master/solo player wants to quit */
				swlogbas();
				if (useJoystick)
					exitjoy();
				else
					exitmou();
				i = form_alert(1, "[1][ |Game suspended.| Continue?][Yeah|Nah]");
				if (useJoystick)
					initjoy();
				else
					initmou();
				swlogbas();
				if (isSolo)
					if (i != 1)	/* "Nah" */
						return(-2);
					else
						goto resume;
				/* send continue or terminate to all slaves */
				Bconout(MIDI, i == 1 ? 132 : 130);
				i = getmidi(MIDI_DEFAULT_TIMEOUT);
				if (i < 0)
					return(-1);
			} else {
				/* show a buttonless dialog on the slaves */
				copyscr();
				rscbdlg(RSCTREE_SUSPENDED);
				/* forward the master's answer (no timeout here) */
				i = Bconin(MIDI) & 255;
				Bconout(MIDI, i);
				copyscr();
				swlogbas();
			}
			if (i != 132)			/* MIDI_START_GAME */
				return(-2);		/* => game terminated */
resume:
			/* remove the input from the master, because
			   MIDI_TERMINATE_GAME is not a valid joystick command */
			plyjoyz[0] = 0x00;
		}
		/* save the flag, because move_player() might reset it.
		   This is only needed for the MIDIcam. */
		savedDisplay_2d_map_flag = map2df;
		/* move the player and all shots. Every loop starts with a
		   different player, so that player #0 does not always shoot
		   first. */
		i = playerIndex;
		do {
			tempVar = moveply(i, plyjoyz[i], dronacv);
			if (tempVar < 0)	/* could not be positioned */
				return(-3);
			if (nowinag == 0)
				break;
			if (--i < 0)
				i = plydrcu - 1;
		} while (i != playerIndex);
		playerIndex++;
		if (playerIndex == plydrcu)
			playerIndex = 0;
		if (usrmci)
			map2df = savedDisplay_2d_map_flag;
	}
	Setcolor(0, 0);		/* reset background color */
	for (i = 0; i < 10; i++)	/* 0.15s delay */
		xbios(37);
	/* play the win/lost animation */
	for (i = 0; i < plydrcu; i++)
		if ((teamflj ? tmscoru[plydaar[i].ply_team] : plydaar[i].ply_score)
		    == GAME_WIN_SCORE) {
			for (j = 0; j < 29; j++) {
				if (scrreza) {
					blfbxbw(0, 0, 319, 201, 1);
					drwshap(96, 64, (teamflj ? plydaar[ownnume].ply_team == plydaar[i].ply_team : ownnume == i) ? winani[j] : loseani[j], 100, i);
				} else {
					blfbxcl(0, 0, 159, 100, 7);
					drwshap(48, 32, (teamflj ? plydaar[ownnume].ply_team == plydaar[i].ply_team : ownnume == i) ? winani[j] : loseani[j], 50, i);
				}
				Bconout(CON, 27);
				Bconout(CON, 'Y');
				Bconout(CON, '\'');	/* row 7 */
				Bconout(CON, (scrreza ? 15 : 3) + 32);
				Bconout(CON, 27);
				Bconout(CON, 'b');
				Bconout(CON, 0);
				Bconout(CON, 27);
				Bconout(CON, 'c');
				Bconout(CON, scrreza ? 1 : 7);
				if (teamflj)
					if (plydaar[ownnume].ply_team == plydaar[i].ply_team)
						bcostr(" Your team wins!");
					else
						bcostr(" Your team loses!");
				else if (ownnume == i)
					bcostr("    You win!");
				else {
					prplynm(i);
					bcostr(" wins!");
				}
				Bconout(CON, 27);
				Bconout(CON, 'Y');
				Bconout(CON, '1');	/* row 17 */
				Bconout(CON, (scrreza ? 15 : 3) + 32);
				Bconout(CON, 27);
				Bconout(CON, 'b');
				Bconout(CON, 0);
				Bconout(CON, 27);
				Bconout(CON, 'c');
				Bconout(CON, scrreza ? 1 : 7);
				bcostr("\"Have a nice day!\"");
				swscrns();
				xbios(37);	/* slight delay for the animation */
				if (scrreza == 0)
					xbios(37);
			}
			break;
		}
	/* increment the overall won-game score (per player or per team) */
	if (teamflj) {
		if (++scortv[plydaar[i].ply_team] > 10)
			scortv[plydaar[i].ply_team] = 1;
	} else {
		if (++scortv[i] > 10)
			scortv[i] = 1;
	}
	/* is the player the winner or part of a winning team? */
	if (teamflj ? plydaar[ownnume].ply_team == plydaar[i].ply_team : ownnume == i) {
		swlogbas();
		/* blink with the eye */
		if (scrreza) {
			blfbxbw(170, 58, 189, 97, clcnvbm[i]);
			bldshbw(164, 86, blinzsh + 24, 2, 6, bwfillp[clcnvfq[i]]);
		} else {
			blfbxcl(85, 29, 94, 48, clcnvbm[i]);
			bldshcl(82, 43, blinzsh + 12, 1, 6, colsetc[clcnvfq[i]]);
		}
		swlogbas();
		for (j = 0; j < 10; j++)	/* 0.15s delay */
			xbios(37);
		/* restore the normal shape without the eyelashes */
		if (scrreza)
			drwshap(96, 64, 0, 100, i);
		else
			drwshap(48, 32, 0, 50, i);
		swscrns();
		for (i = 0; (scrreza ? 127 : 109) > i; i++)	/* 1.8s delay */
			xbios(37);
	} else {
		swlogbas();
		/* show the tongue to the looser */
		if (scrreza)
			bldshbw(142, 145, looseo + 72, 4, 9, bwfillp[2]);
		else
			bldshcl(71, 72, looseo + 36, 2, 9, colsetc[14]);
		swlogbas();
		for (i = 0; (scrreza ? 140 : 120) > i; i++)	/* 2s delay */
			xbios(37);
	}
	/* update the team scoreboard */
	updnote(teamflj ? 4 : plydrcu);
	/* remove all pending key presses */
	while (Bconstat(CON))
		Bconin(CON);
	return(0);
}

/* ================================================================== */
/* MIDICAM.C - the switch jump table below emits at data 0x1cb50 */

/*
 * midicam_keyboard_shortcuts() - the MIDIcam supports several key presses
 * to jump around.
 */
mcamkey()			/* midicam_keyboard_shortcuts */
{
	int key;
	int newDisplay2DMapFlag;

	if (Bconstat(CON)) {
		mcamaut = 0;	/* do not automatically switch between players */
		newDisplay2DMapFlag = 0;	/* map is off if a key was pressed */
		switch (key = Bconin(CON) & 255) {
		case '0':
			ownnume = 9;
			break;
		case '1':
			ownnume = 0;
			break;
		case '2':
			ownnume = 1;
			break;
		case '3':
			ownnume = 2;
			break;
		case '4':
			ownnume = 3;
			break;
		case '5':
			ownnume = 4;
			break;
		case '6':
			ownnume = 5;
			break;
		case '7':
			ownnume = 6;
			break;
		case '8':
			ownnume = 7;
			break;
		case '9':
			ownnume = 8;
			break;
		case ')':			/* Shift-9 */
			ownnume = 9;
			break;
		case '!':			/* Shift-1 */
			ownnume = 10;
			break;
		case '@':			/* Shift-2 */
			ownnume = 11;
			break;
		case '#':			/* Shift-3 */
			ownnume = 12;
			break;
		case '$':			/* Shift-4 */
			ownnume = 13;
			break;
		case '%':			/* Shift-5 */
			ownnume = 14;
			break;
		case '^':			/* Shift-6 */
			ownnume = 15;
			break;
		case ' ':			/* space toggles the 2D map */
			newDisplay2DMapFlag = (map2df == 0);
			break;
		default:			/* any other key */
			mcamaut = 1;	/* automatically switch between players */
			mcamtaj = 0;	/* reset the player switch timer */
			newDisplay2DMapFlag = map2df;	/* leave the flag alone */
		}
		/* remove all pending key presses */
		while (Bconstat(CON))
			Bconin(CON);
		map2df = newDisplay2DMapFlag;	/* update the 2D map display */
	}
	/* automatically find a player to follow? */
	if (mcamaut) {
		ownnume = mcamnxt();	/* midicam_find_next_player */
	}
	/* if the player changes, show the name and update the smily status */
	if (ownnume != mcamk) {
		mcamprt();	/* midicam_print_current_player */
		updhqi();	/* update_happiness_quotient_indicator */
	}
}

/*
 * midicam_find_next_player() - automatically pick a new player to follow
 * with the MIDIcam after a certain time.
 * Random() is Random(); "& 32767" masks away the sign, we only want
 * positive numbers.
 */
mcamnxt()			/* midicam_find_next_player */
{
	int i;
	int anyPlayerAliveFlag;

	/* if the player died and the 2D map is not displayed, set the switch
	   timer all the way down */
	if (plydaar[ownnume].ply_lives <= 0 && map2df == 0 && mcamtaj > 5)
		mcamtaj = 5;
	/* decrement the switch timer, just return if it has not expired */
	mcamtaj--;
	if (mcamtaj > 0)
		return(ownnume);
	mcamtaj = 50;		/* reload it */
	/* show the map, if not already displayed */
	if (map2df == 0) {
		map2df = 1;
		return(ownnume);
	}
	map2df = 0;
	/* check if there is a single player/drone that is alive */
	anyPlayerAliveFlag = 0;
	for (i = 0; i < plydrcu; i++)
		anyPlayerAliveFlag |= (plydaar[i].ply_lives > 0);
	if (anyPlayerAliveFlag && (Random() & 1)) {	/* 50:50 chance hit? */
		/* then pick the first non-dead random player */
		while (1) {
			i = ((int) Random() & 32767) % plydrcu;
			if (i >= 0 && i < plydrcu && plydaar[i].ply_lives > 0)
				return(i);
		}
	}
	else {
		/* nobody alive or 50:50 chance missed => pick any random
		   player/drone (dead or alive) */
		if (plydrcu == 16)
			return(((int) Random() & 32767) % plydrcu);
		return(((int) Random() & 32767) % (16 - plydrcu) + plydrcu);
	}
}

/* data 0x1cbe8: default positions for the MIDIcam: dY, dX, viewing direction */
int	mcamstp[4][3] = {	/* midicam_start_setup */
	{ -1,  0, PLAYER_DIR_SOUTHEAST },
	{  0, -1, PLAYER_DIR_NORTHEAST },
	{  1,  0, PLAYER_DIR_NORTHWEST },
	{  0,  1, PLAYER_DIR_SOUTHWEST },
};

/*
 * position_midicam_users() - find a good start position for all the MIDIcam
 * positions. The MIDIcam positions are players behind the last player or
 * drone; they are invisible in the game.
 * Random() is Random(); _rnd() is deliberately NOT used here, because the
 * MIDIcam can not be synchronized over the network - that would screw up the
 * random generator for all players.
 */
posmcam()			/* position_midicam_users */
{
	int midicam;
	int fieldY;
	int fieldX;
	int wallCount;
	int notdone;
	int randDir;

	for (midicam = plydrcu; midicam < 16; midicam++) {
		do {
			/* get a random field; it is always at an odd position */
			fieldY = (int) (Random() & 32767) % mazesab | 1;
			fieldX = (int) (Random() & 32767) % mazesab | 1;
			/* count the walls around the proposed starting position */
			wallCount = 0;
			if (getmazd(fieldY - 1, fieldX, 0) == 1)
				wallCount++;
			if (getmazd(fieldY, fieldX - 1, 0) == 1)
				wallCount++;
			if (getmazd(fieldY + 1, fieldX, 0) == 1)
				wallCount++;
			if (getmazd(fieldY, fieldX + 1, 0) == 1)
				wallCount++;
			/* do not position the MIDIcam into an open or a closed space */
		} while (wallCount == 0 || wallCount == 4);
		/* find a nice starting viewing direction for the MIDIcam */
		notdone = 1;
		while (notdone) {
			randDir = (int) (Random() & 32767) & 3;
			/* check the field in that direction; if it is a wall, the
			   camera is moved closer to it for a better view */
			if (getmazd(mcamstp[randDir][0] + fieldY, mcamstp[randDir][1] + fieldX, 0) == 1) {
				plydaar[midicam].ply_y = (fieldY << MAZE_FIELD_SHIFT) + mcamstp[randDir][0] * 120;
				plydaar[midicam].ply_x = (fieldX << MAZE_FIELD_SHIFT) + mcamstp[randDir][1] * 120;
				plydaar[midicam].ply_dir = mcamstp[randDir][2];
				/* avoid a dead MIDIcam (it can't be killed anyway) */
				plydaar[midicam].ply_lives = PLAYER_MAX_LIVES;
				notdone = 0;
			}
		}
	}
}

/* ================================================================== */
/* POPCHART.C - manages the pop chart (the table of the kills) */

/*
 * add_one_smily(score, shotPlayer) - add a shot smily to the pop chart.
 * Two rows of faces, filled from top-left to bottom-right; a score 0..10
 * is valid.
 */
add1smi(score, shotPlayer)	/* add_one_smily */
int score, shotPlayer;
{
	int x;
	int y;
	int imageOffset;
	int imageWidth;
	int imageHeight;
	int *imageMask;

	y = (score <= 5) ? 16 : 33;
	x = (score - 1) % 5 * 25 + 1;
	if (scrreza) {
		x <<= 1;
		y <<= 1;
	}
	/* size of the shape (0..23 is possible; 16 => 13 lines high) */
	score = 16;
	imageWidth = scrreza ? 2 : 1;	/* width in words */
	imageHeight = shpbhga[score];
	imageOffset = shpboff[score];
	imageMask = (int *) (shpbaad + (long) imageOffset * 2);
	setscroffs(popcho);
	/* draw the smiley in its player color into both screen buffers */
	if (scrreza)
		bldshbw(x, y, imageMask, imageWidth, imageHeight, bwfillp[clcnvbm[shotPlayer]]);
	else
		bldshcl(x, y, imageMask, imageWidth, imageHeight, colsetc[clcnvbm[shotPlayer]]);
	swlogbas();
	if (scrreza)
		bldshbw(x, y, imageMask, imageWidth, imageHeight, bwfillp[clcnvbm[shotPlayer]]);
	else
		bldshcl(x, y, imageMask, imageWidth, imageHeight, colsetc[clcnvbm[shotPlayer]]);
	/* draw the face into the smiley, then the red crossed shape over it -
	   again into both screen buffers */
	imageMask = (int *) (shpfaw + shpfofg[score] * 2);
	if (scrreza) {
		bldshbw(x, y, imageMask, imageWidth, imageHeight, bwfillp[clcnvfq[shotPlayer]]);
		bldshbw(x - 2, y + 2, smilbum + 120, 4, 15, bwfillp[2]);
	} else {
		bldshcl(x, y, imageMask, imageWidth, imageHeight, colsetc[clcnvfq[shotPlayer]]);
		bldshcl(x - 1, y + 1, smilbum + 60, 2, 15, colsetc[14]);
	}
	swlogbas();
	if (scrreza) {
		bldshbw(x, y, imageMask, imageWidth, imageHeight, bwfillp[clcnvfq[shotPlayer]]);
		bldshbw(x - 2, y + 2, smilbum + 120, 4, 15, bwfillp[2]);
	} else {
		bldshcl(x, y, imageMask, imageWidth, imageHeight, colsetc[clcnvfq[shotPlayer]]);
		bldshcl(x - 1, y + 1, smilbum + 60, 2, 15, colsetc[14]);
	}
	setscroffs(vscrwof);
}

/* ================================================================== */
/* MORESHAPES.C - artwork for the shapes used in the pop chart / notes board */

/* data 0x1cc00; the second half is the room image_double_width() needs
   to expand the 2-word-wide image into a 4-word-wide one for hi-res.
   ______XXXXXX____ ________________
   ____XXXXXXXXXX__ ________________
   __XXXXX____XXXXX ________________
   _XXX_________XXX X_______________
   _XX_________XX_X X_______________
   XX_________XX___ XX______________
   XX_______XXX____ XX______________
   XX______XXX_____ XX______________
   XX_____XXX______ XX______________
   XX____XXX_______ XX______________
   _XX___XX_______X X_______________
   _XXXXXX_______XX X_______________
   __XXXX______XXXX ________________
   ____XXXXXXXXXX__ ________________
   ______XXXXXX____ ________________ */
long	smbimg[30] = {		/* smileybuster_img */
	0x03f00000, 0x0ffc0000, 0x3e1f0000, 0x70078000, 0x600d8000,
	0xc018c000, 0xc070c000, 0xc0e0c000, 0xc1c0c000, 0xc380c000,
	0x63018000, 0x7e038000, 0x3c0f0000, 0x0ffc0000, 0x03f00000,
};
/* data 0x1cc78: small ball for the notes board (1 word x 5, room for 2 x 5)
   _XXX____________
   XXXXX___________
   XXXXX___________
   XXXXX___________
   _XXX____________ */
int	msmimg[10] = {		/* mapsmily_img */
	0x7000, 0xf800, 0xf800, 0xf800, 0x7000,
};
/* data 0x1cc8c: minimal face for the notes board (1 word x 5)
   ________________
   _X_X____________
   ________________
   _XXX____________
   ________________ */
int	msfimg[10] = {		/* mapsmilyface_img */
	0x0000, 0x5000, 0x0000, 0x7000,
};

/*
 * flip_crossedsmil_img() - the crossed smiley in the score board accidentally
 * had the cross in the wrong direction. This code flips the 18 left pixels.
 * The reason for this is probably to avoid touching the artwork again.
 */
flipcsm()			/* flip_crossedsmil_img */
{
	int i;
	int bits;
	long orgBitMask;
	long newBitMask;
	long *imageMaskPtr;

	imageMaskPtr = smbimg;
	for (i = 0; i < 15; i++) {
		orgBitMask = imageMaskPtr[i];
		newBitMask = 0;
		for (bits = 0; bits < 18; bits++) {
			newBitMask >>= 1;
			if (orgBitMask & 0x80000000)
				newBitMask |= 0x80000000;
			else
				newBitMask &= 0x7fffffff;
			orgBitMask <<= 1;
		}
		imageMaskPtr[i] = newBitMask;
	}
}

/*
 * init_some_shp() - flip the crossed-smiley artwork and publish the pointers.
 * In hi-res every image word has to be doubled.
 */
initshp()			/* init_some_shp */
{
	flipcsm();		/* flip_crossedsmil_img */
	smilbum = (char *) smbimg;
	mapsmly = (char *) msmimg;
	mapsmfu = (char *) msfimg;
	if (scrreza) {
		imgdblw(smilbum, 30L);	/* image_double_width */
		imgdblw(mapsmly, 5L);
		imgdblw(mapsmfu, 5L);
	}
}

/* ================================================================== */
/* NOTEBOARD.C - the score board with the note lines */

/*
 * draw_one_note_score(player, score) - draw the note head/score for a
 * specific player. Also handles erasing the previous position.
 */
dr1note(player, score)		/* draw_one_note_score */
int player, score;
{
	int x;
	int y;
	int i;

	x = player * 7 + 4;
	y = 35 - curnoag[player] * 3;
	if (scrreza) {
		x <<= 1;	/* double the values for b/w */
		y <<= 1;
		y++;
	}
	/* existing score being displayed? */
	if (curnoag[player] >= 0)
		for (i = 0; i < 2; i++) {	/* both screen buffers need updating */
			/* erase area of the player with black */
			if (scrreza)
				blfbxbw(x, y - 9, x + 9, y, 0);
			else
				blfbxcl(x, y - 4, x + 4, y, 0);
			/* redraw the score lines, if necessary */
			if (curnoag[player] & 1) {
				if (scrreza) {
					bldhlbw(x, x + 9, y - 4, 1);
					bldhlbw(x, x + 9, y - 5, 1);
				} else
					bldhlcl(x, x + 4, y - 2, 15);
			}
			swlogbas();
		}
	/* save new position in the score table */
	curnoag[player] = score;
	/* new position of the note head (player) in the score table */
	y = 35 - score * 3;
	if (scrreza)
		y = y + y + 1;
	/* is the score reset? (no player score on this position) */
	if (score >= 0)
		/* draw the note head twice (into both screen buffers) */
		for (i = 0; i < 2; i++) {
			if (scrreza)
				bldshbw(x, y, mapsmly + 20, 2, 5, bwfillp[teamflj ? tmnotcl[player] : clcnvbm[player]]);
			else {
				bldshcl(x, y, mapsmly + 10, 1, 5, colsetc[teamflj ? tmnotcl[player] : clcnvbm[player]]);
				bldshcl(x, y, mapsmfu + 10, 1, 5, colsetc[teamflj ? 0 : clcnvfq[player]]);
			}
			swlogbas();
		}
}

/*
 * draw_all_notes_score(playerCount) - update all scores for all players/teams
 * and redraw them if necessary.
 */
drallnt(playerCount)		/* draw_all_notes_score */
int playerCount;
{
	int i;

	setscroffs(scnotos);
	for (i = 0; i < playerCount; i++) {
		if (teamflj) {
			if (tmscoru[i] != curnoag[i])
				dr1note(i, tmscoru[i]);
		} else {
			if (plydaar[i].ply_score != curnoag[i])
				dr1note(i, plydaar[i].ply_score);
		}
	}
	setscroffs(vscrwof);
}

/*
 * update_notes_score(playerCount) - animate the score table to show the
 * overall game score. This happens e.g. at the end of a game.
 */
updnote(playerCount)		/* update_notes_score */
int playerCount;
{
	int i;
	int notdone;

	setscroffs(scnotos);
	for (;;) {
		notdone = 0;	/* set if any score still needs changing */
		for (i = 0; i < playerCount; i++) {
			if (scortv[i] > curnoag[i]) {
				/* score has to be increased */
				dr1note(i, curnoag[i] + 1);
				notdone = 1;
			} else if (scortv[i] < curnoag[i]) {
				/* score has to be decreased */
				dr1note(i, curnoag[i] - 1);
				notdone = 1;
			}
		}
		if (!notdone)
			break;	/* leave when nothing changed */
		Bconout(CON, 7);	/* BELL sound */
		for (i = 0; i < 10; i++)	/* ~0.15s delay */
			xbios(37);		/* Vsync */
	}
	setscroffs(vscrwof);
}

/* ================================================================== */
/*
 * SAVESCREEN.C - restore/save the screen (or areas of it). Used in the
 * context of AES, which doesn't support double buffering.
 */

/*
 * copy_screen() - copy the currently visible screen onto the double buffer
 * and switch both to the same. Used outside of the game loop to be able to
 * show AES dialogs.
 */
copyscr()			/* copy_screen */
{
	register int i;
	register int *src, *dest;

	src = (int *) scrpts[scrfli ^ 1];	/* copy from current Physbase */
	dest = (int *) scrpts[scrfli];		/* to current Logbase */
	for (i = 0; i < 16000; i++)
		*dest++ = *src++;
	Setscreen(scrpts[1], scrpts[1], -1);	/* Setscreen: original Physbase */
	if (!scrfli)
		swlogbas();	/* only called to update screen_offs_adr */
}

/*
 * save_part_of_screen_for_dialog(saveFlag) - save/restore two screen areas:
 * the viewscreen and the pop chart. Used when AES dialogs are shown, to be
 * able to restore them afterwards. Especially the pop chart can't be restored
 * otherwise, because the kills are not saved anywhere.
 *   saveFlag = 0 => store the areas, saveFlag != 0 => restore the areas
 * saveAreas[n] = { offset, lines, words }.
 */
savpscr(saveFlag)		/* save_part_of_screen_for_dialog */
int saveFlag;
{
	int saveAreas[2][3];
	register int areaIndex, lineIndex, wordIndex, bufferIndex;
	register int *scrPtr;

	/* area for the viewscreen */
	saveAreas[0][0] = vscrwof;
	saveAreas[0][1] = scrreza ? 202 : 101;
	saveAreas[0][2] = scrreza ? 20 : 40;

	/* area for the pop chart */
	saveAreas[1][0] = popcho;
	saveAreas[1][1] = scrreza ? 76 : 38;
	saveAreas[1][2] = scrreza ? 16 : 32;

	bufferIndex = 0;
	for (areaIndex = 0; areaIndex < 2; areaIndex++) {
		scrPtr = (int *) (scrpts[0] + saveAreas[areaIndex][0]);
		for (lineIndex = 0; lineIndex < saveAreas[areaIndex][1]; lineIndex++) {
			for (wordIndex = 0; wordIndex < saveAreas[areaIndex][2]; wordIndex++) {
				if (saveFlag == 0)
					savpbw[bufferIndex++] = scrPtr[wordIndex];
				else
					scrPtr[wordIndex] = savpbw[bufferIndex++];
			}
			/* line width in words */
			scrPtr += (long) (scrreza ? 40 : 80);
		}
	}
}

/* ================================================================== */
/*
 * JOYSTICKMOUSE.C - mouse input, converted into joystick data for simplicity.
 * (The ANSI reconstruction only declares ask_mouse(); its body lives in the
 *  joystick/mouse module there, so the local/variable names below are ours.)
 *
 * The IKBD relative mouse packet is accumulated by the mousevec handler:
 *   mousehd = header 0xf8..0xfb (-8..-5): bit0 = right button, bit1 = left
 *   mousedx = accumulated X movement, mousedy = accumulated Y movement
 * mousacc integrates Y so that holding the mouse forward keeps walking.
 */
/* data 0x1cca0: a second, DEAD zero-initialised word sits here in the
   original - nothing in the whole binary references it (verified against
   every relocation).  X is used raw above, so the most likely explanation is
   an abandoned X accumulator that was left in the source. Its two bytes are
   load-bearing: without them the module's string block starts two bytes low. */
int	mousacx = 0;		/* data 0x1cca0 - never referenced */
int	mousacc = 0;		/* data 0x1cca2 */

/*
 * ask_mouse() - return the joystick bitmask (JOYSTICK_UP/DOWN/LEFT/RIGHT/BUTTON)
 */
askmous()			/* ask_mouse */
{
	int deltaX;
	int joystickData;

	joystickData = 0;
	deltaX = mousedl;
	mousacc += mousedm;
	mousedl = mousedm = 0;
	if (deltaX > 5)
		joystickData |= JOYSTICK_RIGHT;
	else if (deltaX < -5)
		joystickData |= JOYSTICK_LEFT;
	if (mousehh == -5 || mousehh == -7)	/* right button: stop walking */
		mousacc = 0;
	if (mousacc > 100)
		mousacc = 100;
	else if (mousacc < -100)
		mousacc = -100;
	if (mousacc > 20)
		joystickData |= JOYSTICK_DOWN;
	else if (mousacc < -20)
		joystickData |= JOYSTICK_UP;
	if (mousehh == -5 || mousehh == -6)	/* left button = fire */
		joystickData |= JOYSTICK_BUTTON;
	return(joystickData);
}

/* ================================================================== */
/* MISCOUTPUT.C - misc ASCII character output */

/*
 * bconout_dec_number(num) - print an integer number into the console
 */
bcodec(num)			/* bconout_dec_number */
int num;
{
	if (num < 0) {
		Bconout(CON, '-');
		num = -num;
	}
	if (num > 9)
		bcodec(num / 10);
	Bconout(CON, num % 10 + '0');
}

/*
 * bconout_string(str) - print a string into the console
 */
bcostr(str)			/* bconout_string */
char *str;
{
	while (*str) {
		Bconout(CON, *str);
		str++;
	}
}

/* ================================================================== */
/* MIDICAM.C (continued - it needs bconout_string/bconout_dec_number) */

/*
 * midicam_print_current_player() - print the currently monitored player
 * into the pop chart area for the MIDIcam.
 * Uses the VT52 escapes: ESC Y row+32 col+32 (cursor), ESC b col (foreground),
 * ESC c col (background).
 */
mcamprt()			/* midicam_print_current_player */
{
	int i;

	for (i = 0; i < 2; i++) {	/* both screen buffers need updating */
		Bconout(CON, 27);
		Bconout(CON, 'Y');
		Bconout(CON, '*');		/* row 10 */
		Bconout(CON, (scrreza ? 48 : 24) + 32);
		Bconout(CON, 27);
		Bconout(CON, 'b');
		Bconout(CON, scrreza ? 1 : 15);	/* SILVER / WHITE */
		Bconout(CON, 27);
		Bconout(CON, 'c');
		Bconout(CON, 0);			/* BLACK */
		/* erase the area for the player name with 15 spaces */
		bcostr("               ");
		Bconout(CON, 27);
		Bconout(CON, 'Y');
		Bconout(CON, '*');
		Bconout(CON, (scrreza ? 48 : 24) + 32);
		bcodec(ownnume + 1);
		Bconout(CON, ':');
		prplynm(ownnume);
		swlogbas();
	}
}
