/*
 * AESINIT.C -- game text 0x146d4..0x1719c, data 0x1cdf6..0x1ebb0
 *
 * One original compilation unit.  The ANSI reconstruction splits it into
 *	aesinit.c master.c prefdlg.c string.c slave.c midicomm.c
 * but the DATA segment proves they are ONE .c file: master_solo_loop's switch
 * jump table (data 0x1e48e) sits BETWEEN the RSC tables (0x1cdf6..0x1e48c)
 * and the prefdlg tables (0x1e4aa..0x1e58e), and all the string literals of
 * init_aes_window, master_solo_loop and print_playername are collected in ONE
 * block at 0x1e58e..0x1ebb0 -- which also holds, FIRST, the 92 literals of
 * rs_strings[], from the RSTEST.RSH included below.  c168 emits a module's
 * string literals in first-use order at the END of that module's data, so all
 * of these functions must be in the same module, and the resource has to be
 * included HERE, ahead of them.
 *
 * The resource itself (219 objects / 14 trees) is RSTEST.RSH; RSTEST.H names
 * its trees and objects.  Both are RSC editor exports -- do not hand-edit
 * them, regenerate from ../../RSC/rstest.rsc.
 */

#include "OSBIND.H"
#include "VDIBIND.H"
#include "RSTEST.H"
extern	int	vro_cpyfm();		/* missing from the 1985 VDIBIND.H */
#include "TOSDEFS.H"
#include "M1.H"

/*
 * The RSC editor's export is written against PORTAB.H's types, but PORTAB.H
 * also #defines DEFAULT as `int`, which collides with the AES object flag
 * DEFAULT (OBDEFS.H) that this module uses -- so define just the three types
 * it needs.  C_UNION resolves itself: the export picks `#define C_UNION(x) x`
 * under __ALCYON__, which cp68 predefines.
 */
#define BYTE	char
#define WORD	int
#define LONG	long

#include "RSTEST.RSH"		/* the compiled-in GEM resource */

int	mazldfl = 0;		/* maze_loaded_flag, data 0x1e48c */

/* ---- uninitialised globals (.bss); order is irrelevant there ---- */
static char	*strdrnm;	/* str_drone_name,   bss 0x1f59c */
static char	*plynmst;	/* playerNameStrPtr, bss 0x1f5a0 */

/* ============ F146D4 (game text 0x146d4) ============ */

/* redraw_window_background */
redrwbg(wi_ghandle)
int wi_ghandle;
{
	int	wi_gfield;
	int	wi_gw_x, wi_gw_y, wi_gw_w, wi_gw_h;

	wind_update(BEG_UPDATE);
	wi_gfield = WF_FIRSTXYWH;
	for (;;) {
		wind_get(wi_ghandle, wi_gfield, &wi_gw_x, &wi_gw_y, &wi_gw_w, &wi_gw_h);
		if (wi_gw_w == 0 && wi_gw_h == 0)
			break;
		pxy[0] = pxy[4] = wi_gw_x;
		pxy[1] = pxy[5] = wi_gw_y;
		pxy[2] = pxy[6] = wi_gw_x + wi_gw_w - 1;
		pxy[3] = pxy[7] = wi_gw_y + wi_gw_h - 1;
		vro_cpyfm(wi_ghandle, S_ONLY, pxy, &srcmfh, &dstmfk);
		wi_gfield = WF_NEXTXYWH;
	}
	wind_update(END_UPDATE);
}

/* ============ F147A8 (game text 0x147a8) ============ */

initaes()			/* init_aes_window */
{
	int	obj;
	int	index;

	rs_object[6].ob_x--;	/* fix the position of the Atari menu title box */
	index = 0;
	rsctref = rs_object;	/* unused */
	/* fix the whole resource tree */
	for (obj = 0; obj < NUM_OBS; obj++) {
		rsrc_obfix(rs_object, obj);
		if (rs_object[obj].ob_type == G_TITLE
		    || rs_object[obj].ob_type == G_STRING
		    || rs_object[obj].ob_type == G_BUTTON)
			rs_object[obj].ob_spec = (long) rs_strings[index++];
		else if (rs_object[obj].ob_type == G_FBOXTEXT)
			index += 3;	/* that is set up further down */
	}
	/* generate an address table for all used trees */
	for (obj = 0; obj < NUM_TREE; obj++)
		rscoa[obj] = &rs_object[rs_trindex[obj]];
	/* the background of the play dialog is transparent */
	rscoa[RSCTREE_PLAY_DIALOG]->ob_type = G_IBOX;
	/* set up the TEDINFO for the set-name dialog */
	rscoa[RSCTREE_SET_NAME][SET_NAME_PLAYER].ob_spec = (long) rs_tedinfo;
	rs_tedinfo[0].te_ptext = rs_strings[rs_tedinfo[0].te_ptext];
	rs_tedinfo[0].te_ptmplt = rs_strings[rs_tedinfo[0].te_ptmplt];
	rs_tedinfo[0].te_pvalid = rs_strings[rs_tedinfo[0].te_pvalid];
	/* show the menu bar */
	menu_bar(rscoa[RSCTREE_MENU], 1);
	/* copy from logbase to Physbase() to restore the background in a redraw */
	srcmfh.fd_addr = scrpts[0];
	dstmfk.fd_addr = Physbase();
	srcmfh.fd_w = dstmfk.fd_w = scrreza ? 640 : 320;
	srcmfh.fd_h = dstmfk.fd_h = scrreza ? 400 : 200;
	srcmfh.fd_wdwidth = dstmfk.fd_wdwidth = scrreza ? 40 : 20;
	srcmfh.fd_stand = dstmfk.fd_stand = 0;
	srcmfh.fd_nplanes = dstmfk.fd_nplanes = scrreza ? 1 : 4;
	pxy[0] = 0;
	pxy[1] = 0;
	pxy[2] = scrreza ? 639 : 319;
	pxy[3] = scrreza ? 399 : 199;
	pxy[4] = 0;
	pxy[5] = 0;
	pxy[6] = scrreza ? 639 : 319;
	pxy[7] = scrreza ? 399 : 199;
	/* create a window; it is larger than the screen to hide the borders */
	windhab = wind_create(0, -1, scrreza ? 18 : 10, scrreza ? 642 : 322,
			      scrreza ? 391 : 191);
	if (windhab < 0) {
		form_alert(1, "[3][ |Can't open| window!][OK]");
		return(-1);
	}
	wind_open(windhab, -1, scrreza ? 18 : 10, scrreza ? 642 : 322,
		  scrreza ? 391 : 191);
	return(0);
}

/* ============ F14B3E (game text 0x14b3e) ============ */

exitaes()			/* exit_aes_window */
{
	wind_close(windhab);
	wind_delete(windhab);
	/* hide the menu bar */
	menu_bar(rscoa[RSCTREE_MENU], 0);
}

/* ============ F14B6E (game text 0x14b6e) ============ */

mstloop(isSolo)			/* master_solo_loop */
int isSolo;
{
	int	i;
	int	j;
	int	dontExitLoop;
	int	menuTitleId;
	int	menuItemId;
	int	pbutton;
	int	buffer[8];
	int	prefReturnCode;
	int	midiByte;
	int	input_device;
	int	key_code;
	int	keyboard_state;
	int	which_events;
	int	returnCode;
	char	filepath[64];
	char	filename[20];
	char	mazePathAndName[100];

	input_device = 1;		/* INPUT_JOYSTICK */
	/* remove all pending key presses */
	while (Bconstat(CON))
		Bconin(CON);
	if (isSolo)
		form_alert(1, "[1][ |This is a|  SOLO| machine.][OK]");
	else
		form_alert(1, "[1][ |This is the|  MASTER| machine.][OK]");
	graf_mouse(ARROW, 0L);
	graf_mouse(M_ON, 0L);
	ownnume = 0;
	usrmci = 0;
	/* defaults for the preferences */
	reloadp = TIME_RELOAD_FAST;
	regenth = TIME_REGEN_FAST;
	reviver = TIME_REVIVE_FAST;
	revivf = 2;
	teamflj = 0;
	drontv[0] = drontv[1] = drontv[2] = 0;	/* no drones */
	/* default path for the file selector used to load a maze */
	i = Dgetdrv();
	filepath[0] = (char) (i + 65);
	filepath[1] = ':';
	Dgetpath(&filepath[2], i + 1);
	for (i = 0; filepath[(long) i]; i++)
		;
	filepath[i++] = '\\';
	filepath[i++] = '*';
	filepath[i++] = '.';
	filepath[i++] = 'M';
	filepath[i++] = 'A';
	filepath[i++] = 'Z';
	filepath[i++] = 0;
	filename[0] = 0;
	/* load a maze, if there is not already one loaded */
	if (mazldfl == 0) {
		if (loadmaz("MIDIMAZE.MAZ", "MIDIMAZE.MAZ") < 0)
			mazldfl = 0;
		else
			mazldfl = 1;
	}
	dontExitLoop = 1;
	while (dontExitLoop) {
		/* remove all pending key presses */
		while (Bconstat(CON))
			Bconin(CON);
		which_events = evnt_multi(MU_KEYBD | MU_MESAG, 0, 0, 0,
					  0, 0, 0, 0, 0,
					  0, 0, 0, 0, 0,
					  buffer,
					  0, 0,
					  &junko, &junko, &junko,
					  &keyboard_state, &key_code, &junko);
		if (which_events & MU_KEYBD) {
			if ((key_code & 255) == 13)
				goto play;
			key_code = (key_code >> 8) | (keyboard_state << 8);
			if (key_code == 2098) {		/* ALT-M */
				input_device = 0;	/* INPUT_MOUSE */
				form_alert(1, "[1][ |Mouse control| selected.][OK]");
			} else if (key_code == 2084) {	/* ALT-J */
				input_device = 1;	/* INPUT_JOYSTICK */
				form_alert(1, "[1][ |Joystick control|  selected.][OK]");
			} else if (key_code == 2067) {	/* ALT-R */
				returnCode = DISPATCH_AUTOMATIC;
				dontExitLoop = 0;
			} else if (key_code == 2079) {	/* ALT-S */
				returnCode = DISPATCH_SLAVE;
				dontExitLoop = 0;
			}
		} else {	/* MU_MESAG: only 2 types were asked for */
			switch (buffer[0]) {
			case MN_SELECTED:
				redrwbg(windhab);
				menuTitleId = buffer[3];
				menuItemId = buffer[4];
				switch (menuTitleId) {
				case TITLE_ABOUT:
					switch (menuItemId) {
					case ABOUT:
						if (isSolo == 0) {
							/* remove all pending MIDI bytes */
							while (Bconstat(MIDI))
								Bconin(MIDI) & 255;
							Bconout(MIDI, MIDI_ABOUT);
							getmidi(MIDI_DEFAULT_TIMEOUT);
						}
						savpscr(1);	/* save_part_of_screen_for_dialog() */
						graf_mouse(M_OFF, 0L);
						redrwbg(windhab);
						graf_mouse(M_ON, 0L);
						form_alert(1, "[2][ |What about it?][tee-hee]");
						rscoa[RSCTREE_ABOUT][ABOUT_WOW].ob_state &= ~(SELECTED | DISABLED);
						rscoa[RSCTREE_ABOUT][ABOUT_WOW].ob_flags |= DEFAULT;
						doabout(RSCTREE_ABOUT);
						break;
					default:
						break;
					}
					menu_tnormal(rscoa[RSCTREE_MENU], TITLE_ABOUT, 1);
					break;
				case TITLE_MAZE:
					switch (menuItemId) {
					case MAZE_LOAD:
						fsel_input(filepath, filename, &pbutton);
						if (pbutton) {
							graf_mouse(HOURGLASS, 0L);
							/*
							 * The usual Atari ST fsel_input() dance:
							 * copy the path into a buffer, ...
							 */
							i = 0;
							j = 0;
							while (mazePathAndName[i++] = filepath[(long) j++])
								;
							/* ...find the last '\' (before the '*.MAZ' filter)... */
							while (--i > 0 && mazePathAndName[i] != '\\')
								;
							i++;	/* move just behind it */
							/* ...and append the filename to the path */
							j = 0;
							while (mazePathAndName[i++] = filename[(long) j++])
								;
							if (loadmaz(mazePathAndName, filename) < 0)
								mazldfl = 0;
							else
								mazldfl = 1;
							graf_mouse(ARROW, 0L);
						}
						break;
					case MAZE_RESET_SCORE:
						if (isSolo == 0) {
							while (Bconstat(MIDI))
								Bconin(MIDI) & 255;
							Bconout(MIDI, MIDI_RESET_SCORE);
							getmidi(MIDI_DEFAULT_TIMEOUT);
						}
						for (i = 0; i < 16; i++)
							scortv[i] = 0;
						graf_mouse(M_OFF, 0L);
						updnote(teamflj ? 4 : plydrcu);	/* update_notes_score() */
						Setscreen(scrpts[1], scrpts[1], -1);
						graf_mouse(M_ON, 0L);
						break;
					case MAZE_SET_NAMES:
						if (isSolo == 0) {
							while (Bconstat(MIDI))
								Bconin(MIDI) & 255;
							Bconout(MIDI, MIDI_NAME_DIALOG);
							if ((midiByte = getmidi(MIDI_DEFAULT_TIMEOUT)) < 0) {
ringerr:
								form_alert(1, "[1][ |MIDI ring|boo-boo][Oh no!]");
								break;
							}
							Bconout(MIDI, 1);
							if ((midiByte = getmidi(MIDI_DEFAULT_TIMEOUT)) < 0)
								goto ringerr;
							Bconout(MIDI, machoaa = midiByte);
							if (getmidi(MIDI_DEFAULT_TIMEOUT) < 0)
								goto ringerr;
							if (machoaa > 16) {
								form_alert(1, "[3][ |Too many|machines|on-line!][Oops]");
								break;
							}
						} else
							machoaa = 1;
						plynmed(isSolo);	/* playername_edit_dialog() */
						break;
					case MAZE_PLAY:
play:
						wind_update(BEG_UPDATE);
						if (mazldfl == 0) {
							form_alert(1, "[3][ |Please load|a maze first][OK]");
							break;
						}
						if (isSolo == 0) {
							while (Bconstat(MIDI))
								Bconin(MIDI) & 255;
							/* count the machines online */
							Bconout(MIDI, MIDI_COUNT_PLAYERS);
							if ((midiByte = getmidi(MIDI_DEFAULT_TIMEOUT)) < 0) {
midierr:
								form_alert(1, "[1][ |MIDI ring|boo-boo][Oh no!]");
								break;
							}
							/* we are the first machine, everybody increments it */
							Bconout(MIDI, 1);
							if ((midiByte = getmidi(MIDI_DEFAULT_TIMEOUT)) < 0)
								goto midierr;
							/* echo the final number to everybody */
							Bconout(MIDI, machoaa = midiByte);
							/* ...and ignore it when it comes back */
							if (getmidi(MIDI_DEFAULT_TIMEOUT) < 0)
								goto midierr;
							if (machoaa > 16) {
								form_alert(1, "[3][ |Too many|machines|on-line!][Oops]");
								break;
							}
						} else
							machoaa = 1;
						prefReturnCode = dopref(rscoa[RSCTREE_PLAY_DIALOG], 16 - machoaa, drontv);
						wind_update(END_UPDATE);
						menu_tnormal(rscoa[RSCTREE_MENU], TITLE_MAZE, 1);
						graf_mouse(M_OFF, 0L);
						redrwbg(windhab);
						if (isSolo == 0) {
							Bconout(MIDI, MIDI_COUNT_PLAYERS);
							if ((midiByte = getmidi(MIDI_DEFAULT_TIMEOUT)) < 0)
								goto midierr;
						}
						if (prefReturnCode < 0) {
							graf_mouse(M_ON, 0L);
							break;
						}
						if (isSolo == 0) {
							Bconout(MIDI, MIDI_START_GAME);
							if (getmidi(MIDI_DEFAULT_TIMEOUT) < 0)
								goto midierr;
						}
						if (isSolo == 0)
							if (snddats() < 0)	/* send_datas() */
								goto midierr;
						/* play the game! */
						midiByte = gameloop(isSolo, input_device);
						/* reset the text colors */
						Bconout(CON, 27);
						Bconout(CON, 98);
						Bconout(CON, scrreza ? 1 : 15);
						Bconout(CON, 27);
						Bconout(CON, 99);
						Bconout(CON, 0);
						/* remove all pending key presses */
						while (Bconstat(CON))
							Bconin(CON);
						copyscr();		/* copy_screen() */
						if (input_device)
							exitjoy();	/* exit_joystick() */
						else
							exitmou();	/* exit_mouse() */
						graf_mouse(M_ON, 0L);
						if (midiByte < 0) {
							if (midiByte == -1)
								form_alert(1, "[3][ |The MIDI ring|has timed out.][Uh-oh]");
							else if (midiByte == -2)
								form_alert(1, "[3][ |Game terminated.][OK]");
							else
								form_alert(1, "[3][ |Guru bu-bu:|(maze too small?)][ok]");
						}
						graf_mouse(M_OFF, 0L);
						updnote(teamflj ? 4 : plydrcu);
						Setscreen(scrpts[1], scrpts[1], -1);
						graf_mouse(M_ON, 0L);
						break;
					case MAZE_QUIT:
						midiByte = form_alert(2, "[2][ |Do you really|wanna quit?][Yeah|Nah]");
						if (midiByte != 1)
							break;
						returnCode = DISPATCH_QUIT;
						dontExitLoop = 0;
						break;
					default:
						break;
					}
					menu_tnormal(rscoa[RSCTREE_MENU], TITLE_MAZE, 1);
					break;
				default:
					break;
				}
				break;
			case WM_REDRAW:
			case WM_TOPPED:
			case WM_NEWTOP:
				graf_mouse(M_OFF, 0L);
				redrwbg(buffer[3]);
				graf_mouse(M_ON, 0L);
				break;
			default:
				break;
			}
		}
	}
	graf_mouse(M_OFF, 0L);
	return(returnCode);
}

/*
 * ---- PREFDLG.C / MIDICOMM.C initialised tables ----
 * These are declared here, AFTER master_solo_loop, because that is where the
 * game's data segment puts them: right behind that function's switch jump
 * table (data 0x1e48e) and in front of the module's string block.
 */

/* how many lives after a revive: 1, 2 or 3 */
int	revlivi[3] = { PREF_1LIFE, PREF_2LIVES, PREF_3LIVES };	/* 0x1e4aa */
/* 3 drone types: how many of each type */
int	rscdron[3] = { 0, 0, 0 };		/* rsc_drones, 0x1e4b0 */
/* 3 drone types: up arrows to increase their numbers */
int	drcntup[3] = { DUMB_UP, PLAIN_UP, NINJA_UP };
/* 3 drone types: down arrows to decrease their numbers */
int	drcntdn[3] = { DUMB_DOWN, PLAIN_DOWN, NINJA_DOWN };
/* 3 drone types: the actual number value */
int	drcntnr[3] = { DUMB_VAL, PLAIN_VAL, NINJA_VAL };
/* 3 drone types: box to redraw the cell */
int	drcntbx[3] = { DUMB_BOX, PLAIN_BOX, NINJA_BOX };

int	teamgrp[16][4] = {		/* team_group_rscindices, 0x1e4ce */
	{ PLAYER_1_TEAM_1, PLAYER_1_TEAM_2, PLAYER_1_TEAM_3, PLAYER_1_TEAM_4 },
	{ PLAYER_2_TEAM_1, PLAYER_2_TEAM_2, PLAYER_2_TEAM_3, PLAYER_2_TEAM_4 },
	{ PLAYER_3_TEAM_1, PLAYER_3_TEAM_2, PLAYER_3_TEAM_3, PLAYER_3_TEAM_4 },
	{ PLAYER_4_TEAM_1, PLAYER_4_TEAM_2, PLAYER_4_TEAM_3, PLAYER_4_TEAM_4 },
	{ PLAYER_5_TEAM_1, PLAYER_5_TEAM_2, PLAYER_5_TEAM_3, PLAYER_5_TEAM_4 },
	{ PLAYER_6_TEAM_1, PLAYER_6_TEAM_2, PLAYER_6_TEAM_3, PLAYER_6_TEAM_4 },
	{ PLAYER_7_TEAM_1, PLAYER_7_TEAM_2, PLAYER_7_TEAM_3, PLAYER_7_TEAM_4 },
	{ PLAYER_8_TEAM_1, PLAYER_8_TEAM_2, PLAYER_8_TEAM_3, PLAYER_8_TEAM_4 },
	{ PLAYER_9_TEAM_1, PLAYER_9_TEAM_2, PLAYER_9_TEAM_3, PLAYER_9_TEAM_4 },
	{ PLAYER_10_TEAM_1, PLAYER_10_TEAM_2, PLAYER_10_TEAM_3, PLAYER_10_TEAM_4 },
	{ PLAYER_11_TEAM_1, PLAYER_11_TEAM_2, PLAYER_11_TEAM_3, PLAYER_11_TEAM_4 },
	{ PLAYER_12_TEAM_1, PLAYER_12_TEAM_2, PLAYER_12_TEAM_3, PLAYER_12_TEAM_4 },
	{ PLAYER_13_TEAM_1, PLAYER_13_TEAM_2, PLAYER_13_TEAM_3, PLAYER_13_TEAM_4 },
	{ PLAYER_14_TEAM_1, PLAYER_14_TEAM_2, PLAYER_14_TEAM_3, PLAYER_14_TEAM_4 },
	{ PLAYER_15_TEAM_1, PLAYER_15_TEAM_2, PLAYER_15_TEAM_3, PLAYER_15_TEAM_4 },
	{ PLAYER_16_TEAM_1, PLAYER_16_TEAM_2, PLAYER_16_TEAM_3, PLAYER_16_TEAM_4 },
};

int	rscplyn[16] = {			/* rsc_playername_rscindices, 0x1e54e */
	PLAYER_1, PLAYER_2, PLAYER_3, PLAYER_4,
	PLAYER_5, PLAYER_6, PLAYER_7, PLAYER_8,
	PLAYER_9, PLAYER_10, PLAYER_11, PLAYER_12,
	PLAYER_13, PLAYER_14, PLAYER_15, PLAYER_16,
};
char	*drtypbr[5] = {			/* str_drone_type_br_array, 0x1e56e */
	"(Target)", "(Standard)", "(Ninja)", "-------", "Player# xx",
};
char	*drnames[3] = { "Target #", "Std.Drone ", "Ninja #" };	/* droneNames, 0x1e582 */

/* ============ F156DE (game text 0x156de) ============ */

rscfrev(tree)			/* rsc_flags_revive */
OBJECT *tree;
{
	int	i, j;

	/* set the buttons for the revive time (Fast/Slow) */
	if (reviver == TIME_REVIVE_FAST) {
		i = REVIVE_FAST;
		j = REVIVE_SLOW;
	} else {
		i = 38;
		j = 39;
	}
	tree[i].ob_state |= SELECTED;
	tree[j].ob_state &= ~1;
	/* set the 3 buttons for the revive lives (1,2,3) */
	for (i = 0; i < 3; i++) {
		if (i + 1 == revivf)
			tree[revlivi[i]].ob_state |= 1;
		else
			tree[revlivi[i]].ob_state &= ~1;
	}
}

/* ============ F1579E (game text 0x1579e) ============ */

dopref(tree, possibleDroneCount, droneCountPtr)	/* do_preference_form */
OBJECT *tree;
int possibleDroneCount;
int *droneCountPtr;
{
	int	i, j, spare, fo_cx, fo_cy, fo_cw, fo_ch, obj_index;

	/* patch the title to hold the number of machine(s) */
	((char *) tree[45].ob_spec)[0] = machoaa < 10 ? ' ' : machoaa / 10 + '0';
	((char *) tree[45].ob_spec)[1] = machoaa % 10 + '0';
	((char *) tree[45].ob_spec)[10] = machoaa == 1 ? ' ' : 's';
	/* set the buttons for the reload time (Fast/Slow) */
	if (reloadp == TIME_RELOAD_FAST) {
		i = RELOAD_FAST;
		j = RELOAD_SLOW;
	} else {
		i = 30;
		j = 29;
	}
	tree[i].ob_state |= SELECTED;
	tree[j].ob_state &= ~1;
	/* set the buttons for the regen time (Fast/Slow) */
	if (regenth == TIME_REGEN_FAST) {
		i = REGEN_FAST;
		j = REGEN_SLOW;
	} else {
		i = 33;
		j = 34;
	}
	tree[i].ob_state |= 1;
	tree[j].ob_state &= ~1;
	/* update the other flags (not sure why this is a subroutine) */
	rscfrev(tree);
	/* reset all drone numbers to 0 if there are too many */
	if (rscdron[0] + rscdron[1] + rscdron[2] > possibleDroneCount)
		for (i = 0; i < 3; i++) {
			rscdron[i] = 0;
			((char *) tree[drcntnr[i]].ob_spec)[0] = ' ';
			((char *) tree[drcntnr[i]].ob_spec)[1] = '0';
		}
again:
	form_center(tree, &fo_cx, &fo_cy, &fo_cw, &fo_ch);
	if (scrreza == 0) {	/* patch the position in color, the dialog is too large */
		tree[0].ob_x = 5;
		fo_cx = 3;
		fo_cy -= 2;
		fo_cw += 4;
		fo_ch += 4;
	}
	form_dial(0, fo_cx, fo_cy, fo_cw, fo_ch, fo_cx, fo_cy, fo_cw, fo_ch);
	objc_draw(tree, 0, 999, fo_cx, fo_cy, fo_cw, fo_ch);
	for (;;) {
		/* do the play dialog */
		obj_index = form_do(tree, 0) & 0x7fff;
		/* deselect the clicked exit button */
		tree[obj_index].ob_state &= ~1;
		/* Yeah/Nah (start or cancel the game) */
		if (obj_index == 49 || obj_index == 48)
			break;
		if (obj_index == PREF_TEAMS) {
			tree[54].ob_state |= 1;		/* select the team button */
			updnams(rscdron);	/* update the names in the team dialog */
			objc_draw(tree, 54, 999, fo_cx, fo_cy, fo_cw, fo_ch);
			graf_mouse(M_OFF, 0L);
			redrwbg(windhab);	/* redraw_window_background() */
			graf_mouse(M_ON, 0L);
			form_center(rsctev, &fo_cx, &fo_cy, &fo_cw, &fo_ch);
			form_dial(0, fo_cx, fo_cy, fo_cw, fo_ch, fo_cx, fo_cy, fo_cw, fo_ch);
			objc_draw(rsctev, 0, 999, fo_cx, fo_cy, fo_cw, fo_ch);
			/* do the team dialog */
			form_do(rsctev, 0);
			/* deselect the exit button of the team dialog */
			rsctev[TEAM_OK].ob_state &= ~SELECTED;
			form_dial(3, fo_cx, fo_cy, fo_cw, fo_ch, fo_cx, fo_cy, fo_cw, fo_ch);
			graf_mouse(M_OFF, 0L);
			redrwbg(windhab);
			graf_mouse(M_ON, 0L);
			goto again;
		}
		/*
		 * This path is only reached when the up/down arrows for the
		 * drones are clicked.  MIDImaze has an auto-repeat on them.
		 */
		for (i = 0; i < 3; i++)
			if (drcntup[i] == obj_index) {
				j = 1;
				break;
			} else if (drcntdn[i] == obj_index) {
				j = -1;
				break;
			}
		/* in/decrement the number of drones */
		rscdron[i] += j;
		/* clip between 0 and the maximum number of drones allowed */
		if (rscdron[i] < 0 || rscdron[0] + rscdron[1] + rscdron[2] > possibleDroneCount) {
			rscdron[i] -= j;	/* do not accept the change */
			Bconout(CON, 7);		/* BELL */
		} else {
			((char *) tree[drcntnr[i]].ob_spec)[0] = rscdron[i] < 10 ? ' ' : rscdron[i] / 10 + '0';
			((char *) tree[drcntnr[i]].ob_spec)[1] = rscdron[i] % 10 + '0';
		}
		/* redraw that number and continue with the dialog seamlessly */
		objc_draw(tree, drcntbx[i], 999, fo_cx, fo_cy, fo_cw, fo_ch);
	}
	form_dial(3, fo_cx, fo_cy, fo_cw, fo_ch, fo_cx, fo_cy, fo_cw, fo_ch);
	if (obj_index == 48)		/* PREF_NAH: do not start a game */
		return(-1);
	/* update all preferences */
	reloadp = (tree[29].ob_state & 1) ? 10 : 30;
	regenth = (tree[34].ob_state & 1) ? 100 : 200;
	reviver = (tree[39].ob_state & 1) ? 50 : 100;
	if (tree[54].ob_state & 1) {	/* is "Teams" selected? */
		teamflj = 1;
		frndfy = rsctev[FRIENDLY_FIRE].ob_state & SELECTED;
		/* assign the players to the teams */
		for (i = 0; i < 16; i++)
			for (j = 0; j < 4; j++)
				if (rsctev[teamgrp[(long) i][(long) j]].ob_state & SELECTED)
					plydaar[i].ply_team = j;
	} else
		teamflj = 0;
	if (tree[PREF_1LIFE].ob_state & SELECTED)
		revivf = 1;
	else if (tree[PREF_2LIVES].ob_state & SELECTED)
		revivf = 2;
	else
		revivf = 3;
	/* return the number of drones requested per type */
	for (i = 0; i < 3; i++)
		droneCountPtr[i] = rscdron[i];
	return(0);
}

/* ============ F15EB8 (game text 0x15eb8) ============ */

updnams(droneList)		/* update_names_in_rsc */
int *droneList;
{
	int	i, mindex, j;

	for (i = machoaa; i < 16; i++)
		strcpsd(drtypbr[3], (char *) rsctev[rscplyn[i]].ob_spec);
	mindex = machoaa;
	for (i = 0; i < 3; i++)		/* iterate over all drone types */
		/* ...and then over the number of drones of that type */
		for (j = 0; droneList[(long) i] > j; j++) {
			strdrnm = (char *) rsctev[rscplyn[mindex]].ob_spec;
			mindex++;
			strcpsd(drtypbr[i], strdrnm);
		}
}

/* ============ F15F88 (game text 0x15f88) ============ */

/*
 * STRING.C -- text 0x15f88
 *
 * Just like ANSI-C strcpy(), except the parameters are swapped.
 */

strcpsd(srcPtr, destPtr)	/* strcpy_srcdst */
char *srcPtr, *destPtr;
{
	while (*destPtr++ = *srcPtr++)
		;
}

/* ============ F15FAE (game text 0x15fae) ============ */

slvloop(isMidicamFlag)		/* slave_midicam_loop */
int isMidicamFlag;
{
	int	i, midiByte, input_device, dontExitLoop, key_code, returnCode,
		spare1, spare2;

	/* draw a window showing whether we are the MIDIcam or a slave */
	if (usrmci = isMidicamFlag)
		rscbdlg(RSCTREE_MIDICAM);
	else
		rscbdlg(RSCTREE_SLAVE);
	/* make sure we get the shift status */
	ctupdsh(1);			/* _conterm_update_shift_status() */
	input_device = 1;		/* INPUT_JOYSTICK */
	dontExitLoop = 1;
	while (1) {
		/* remove all pending MIDI bytes */
		while (Bconstat(MIDI))
			Bconin(MIDI) & 255;
		/* remove all pending key presses */
		while (Bconstat(CON))
			Bconin(CON);
		while (1) {
			/* echo a MIDI event to allow master detection */
			if (Bconstat(MIDI)) {
				if ((midiByte = Bconin(MIDI) & 255) == 0)
					Bconout(MIDI, 0);
				else
					break;
			}
			/* key pressed? */
			if (Bconstat(CON)) {
				/* conterm puts the modifier status in the top bits */
				key_code = (Bconin(CON) >> 16) & 0x7fff;
				if (key_code == 2098) {		/* ALT-M */
					input_device = 0;	/* INPUT_MOUSE */
					redrwbg(windhab);
					rscbdlg(RSCTREE_MOUSE_CTRL);
				} else if (key_code == 2084) {	/* ALT-J */
					input_device = 1;	/* INPUT_JOYSTICK */
					redrwbg(windhab);
					rscbdlg(RSCTREE_JOYSTICK_CTRL);
				} else if (key_code == 2064) {	/* ALT-Q */
					returnCode = DISPATCH_QUIT;
					dontExitLoop = 0;
					break;
				} else if (key_code == 2067) {	/* ALT-R */
					returnCode = DISPATCH_AUTOMATIC;
					dontExitLoop = 0;
					break;
				} else if (key_code == 2079) {	/* ALT-S */
					returnCode = DISPATCH_SOLO;
					dontExitLoop = 0;
					break;
				} else if (key_code == 2094) {	/* ALT-C */
					returnCode = DISPATCH_MIDICAM;
					dontExitLoop = 0;
					break;
				}
			}
		}
		if (dontExitLoop == 0) {
			redrwbg(windhab);
			break;
		}
		/* echo the MIDI byte */
		Bconout(MIDI, midiByte);
		redrwbg(windhab);
		if (midiByte == 133) {			/* MIDI_ABOUT */
			savpscr(1);	/* save_part_of_screen_for_dialog() */
			redrwbg(windhab);
			/* disable the button, the master controls it */
			rscaboc[ABOUT_WOW].ob_state |= DISABLED;
			rscaboc[ABOUT_WOW].ob_state &= ~SELECTED;
			rscaboc[ABOUT_WOW].ob_flags &= ~DEFAULT;
			rscbdlg(RSCTREE_ABOUT);
		} else if (midiByte == 129) {		/* MIDI_RESET_SCORE */
			for (i = 0; i < 16; i++)
				scortv[i] = 0;
			updnote(teamflj ? 4 : plydrcu);	/* update_notes_score() */
			Setscreen(scrpts[1], scrpts[1], -1);
		} else if (midiByte == 128) {		/* MIDI_COUNT_PLAYERS */
			if ((midiByte = getmidi(MIDI_DEFAULT_TIMEOUT)) < 0)
				continue;
			if (usrmci) {
				Bconout(MIDI, midiByte);
				mcamplc = midiByte - 1;
			} else {
				/* store our own number, send a new one on */
				Bconout(MIDI, (ownnume = midiByte) + 1);
			}
			if ((midiByte = getmidi(MIDI_DEFAULT_TIMEOUT)) < 0)
				continue;
			Bconout(MIDI, machoaa = midiByte);
			Bconin(MIDI) & 255;		/* ignore the byte */
			Bconout(MIDI, MIDI_COUNT_PLAYERS);
		} else if (midiByte == 132) {		/* MIDI_START_GAME */
			if (rcvdats() < 0)
				continue;
			/* main loop for the whole game (shared with the master) */
			midiByte = gameloop(0, input_device);
			/* reset the VT52 colors */
			Bconout(CON, 27);
			Bconout(CON, 98);
			Bconout(CON, scrreza ? 1 : 15);
			Bconout(CON, 27);
			Bconout(CON, 99);
			Bconout(CON, 0);
			xbios(37);			/* Vsync() */
			Setcolor(0, 0);
			copyscr();			/* copy_screen() */
			if (input_device)
				exitjoy();		/* exit_joystick() */
			else
				exitmou();		/* exit_mouse() */
			if (midiByte < 0) {
				if (midiByte == -1)
					rscbdlg(RSCTREE_MIDIRING_TIMEOUT);
				else if (midiByte == -2)
					rscbdlg(RSCTREE_GAME_TERMINATED);
				else
					rscbdlg(RSCTREE_MAZE_ERROR);
			}
			updnote(teamflj ? 4 : plydrcu);
			Setscreen(scrpts[1], scrpts[1], -1);
		} else if (midiByte == 134) {		/* MIDI_NAME_DIALOG */
			if ((midiByte = getmidi(MIDI_DEFAULT_TIMEOUT)) < 0)
				continue;
			if (usrmci) {
				Bconout(MIDI, midiByte);
				mcamplc = midiByte - 1;
			} else {
				Bconout(MIDI, (ownnume = midiByte) + 1);
			}
			if ((midiByte = getmidi(MIDI_DEFAULT_TIMEOUT)) < 0)
				continue;
			Bconout(MIDI, machoaa = midiByte);
			if (usrmci) {
				for (i = 0; i < machoaa; i++) {
					Bconout(MIDI, 0);
					Bconin(MIDI) & 255;
				}
				midsndn();	/* midi_send_playernames() */
			} else
				plynmed(0);	/* playername_edit_dialog() */
		}
	}
	ctupdsh(0);
	return(returnCode);
}

/* ============ F165C0 (game text 0x165c0) ============ */

plynmed(isSolo)			/* playername_edit_dialog */
int isSolo;
{
	int	i, spare, fo_cx, fo_cy, fo_cw, fo_ch;

	plynmst = (char *) rsctev[rscplyn[ownnume]].ob_spec;
	strcpsd(plynmst, rs_tedinfo[0].te_ptext);
	/* if the name is not set, put in a placeholder "Player# xx" */
	if (*plynmst == '(' || *plynmst == '-') {
		strcpsd(drtypbr[4], plynmst);
		ownnume++;
		plynmst[8] = (ownnume > 9 ? ownnume / 10 : ownnume % 10) + '0';
		plynmst[9] = ownnume > 9 ? ownnume % 10 + '0' : ' ';
		ownnume--;
	}
	form_center(rscsb, &fo_cx, &fo_cy, &fo_cw, &fo_ch);
	form_dial(0, fo_cx, fo_cy, fo_cw, fo_ch, fo_cx, fo_cy, fo_cw, fo_ch);
	objc_draw(rscsb, 0, 999, fo_cx, fo_cy, fo_cw, fo_ch);
	/* allow the user to enter a new name */
	form_do(rscsb, 0);
	/* deselect the exit button */
	rscsb[SET_NAME_OK].ob_state &= ~SELECTED;
	form_dial(3, fo_cx, fo_cy, fo_cw, fo_ch, fo_cx, fo_cy, fo_cw, fo_ch);
	if (ownnume == 0)
		graf_mouse(M_OFF, 0L);
	redrwbg(windhab);		/* redraw_window_background() */
	if (ownnume == 0)
		graf_mouse(M_ON, 0L);
	/* update the name in the team dialog (which holds the player names) */
	strcpsd(rs_tedinfo[0].te_ptext, plynmst);
	if (isSolo == 0) {
		/* in ring mode wait for all players to be done (no timeout!) */
		for (i = 0; i < machoaa; i++) {
			Bconout(MIDI, 0);
			Bconin(MIDI) & 255;
		}
		/* send the player names around the ring for everybody */
		midsndn();		/* midi_send_playernames() */
	}
}

/* ============ F1680E (game text 0x1680e) ============ */

midsndn()			/* midi_send_playernames */
{
	int	i, j;
	char	*name;

	if (usrmci) {
		/*
		 * The MIDIcam only monitors, it does not actively play, so it
		 * does not send its own name but just echoes all MIDI bytes.
		 */
		i = mcamplc;
		do {
			/* store and echo the name of player #i, zero terminated */
			name = (char *) rsctev[rscplyn[i]].ob_spec;
			j = 0;
			/*
			 * BUG: the timeout check and the name byte share one
			 * signed char.  getmidi() signals a timeout with a
			 * negative return, but so does any name character above
			 * 127 -- an umlaut or any other 8-bit ASCII -- so naming
			 * yourself "Jörg" aborts the whole ring's name exchange.
			 * The fix is to take getmidi()'s result in an int, test
			 * that, and only then store the byte.  Reproduced as
			 * shipped.
			 */
			do {
				name[(long) j] = getmidi(MIDI_DEFAULT_TIMEOUT);
				if (name[(long) j] < 0)
					return(-1);
				Bconout(MIDI, name[(long) j]);
			} while (name[(long) j++]);
			if (--i < 0)
				i = machoaa - 1;
		} while (i != mcamplc);
	} else {
		/* an active player sends its own name to all other players */
		i = ownnume;
		do {
			/* send the name of player #i, zero terminated */
			name = (char *) rsctev[rscplyn[i]].ob_spec;
			j = 0;
			do {
				Bconout(MIDI, name[(long) j]);
			} while (name[(long) j++]);
			if (--i < 0)
				i = machoaa - 1;
			/* receive the name of player #i, zero terminated */
			name = (char *) rsctev[rscplyn[i]].ob_spec;
			j = 0;
			do {
				name[(long) j] = getmidi(MIDI_DEFAULT_TIMEOUT);
				if (name[(long) j] < 0)
					return(-1);
			} while (name[(long) j++]);
		} while (i != ownnume);
	}
}

/* ============ F169D2 (game text 0x169d2) ============ */

prplynm(player)			/* print_playername */
int player;
{
	int	i;
	char	*name;

	if (player < machoaa) {		/* a human player (not a drone) */
		name = (char *) rsctev[rscplyn[player]].ob_spec;
		while (*name) {
			Bconout(CON, *name);
			name++;
		}
	} else if (player >= plydrcu) {
		/* this is always a MIDIcam */
		bcostr("(Remote)");	/* bconout_string() */
	} else {
		/* this has to be a drone; they are always sorted by type */
		player -= machoaa;
		for (i = 0; i < 3; i++) {
			if (drontv[i] > player) {
				name = drnames[i];
				while (*name) {
					Bconout(CON, *name);
					name++;
				}
				bcodec(player + 1);	/* bconout_dec_number() */
				break;
			}
			player -= drontv[i];
		}
	}
}

/* ============ F16AEC (game text 0x16aec) ============ */

snddats()			/* send_datas */
{
	int	i, mazeSizeInBytes, midiByte;

	/* remove all pending MIDI bytes */
	while (Bconstat(MIDI))
		Bconin(MIDI) & 255;
	/* package start */
	Bconout(MIDI, MIDI_SEND_DATA);
	midiByte = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (midiByte < 0)
		return(-1);
	if (midiByte != 131)
		return(-1);
	/* send all player names */
	midsndn();		/* midi_send_playernames() */
	/* size of the maze */
	Bconout(MIDI, mazesab);
	mazesab = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (mazesab < 0)
		return(-1);
	/* several preferences */
	Bconout(MIDI, reloadp);
	reloadp = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (reloadp < 0)
		return(-1);
	Bconout(MIDI, regenth);
	regenth = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (regenth < 0)
		return(-1);
	Bconout(MIDI, reviver);
	reviver = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (reviver < 0)
		return(-1);
	Bconout(MIDI, revivf);
	revivf = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (revivf < 0)
		return(-1);
	/* number of drones per type */
	Bconout(MIDI, drontv[0]);
	midiByte = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (midiByte < 0)
		return(-1);
	Bconout(MIDI, drontv[1]);
	midiByte = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (midiByte < 0)
		return(-1);
	Bconout(MIDI, drontv[2]);
	midiByte = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (midiByte < 0)
		return(-1);
	/*
	 * Transmit all maze bytes.  Data is only expected back after 50 bytes
	 * have been sent; this buffering increases performance.
	 */
	mazeSizeInBytes = 4096;
	for (i = 0; i < mazeSizeInBytes; i++) {
		Bconout(MIDI, mazedx[i]);
		if (i >= 50)
			midiByte = getmidi(MIDI_DEFAULT_TIMEOUT);
		if (midiByte < 0)
			return(-1);
	}
	for (i = 0; i < 50; i++)
		midiByte = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (midiByte < 0)
		return(-1);
	/* team configuration */
	Bconout(MIDI, teamflj);
	for (i = 0; i < 16; i++)
		Bconout(MIDI, plydaar[i].ply_team);
	for (i = 0; i <= 16; i++)
		midiByte = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (midiByte < 0)
		return(-1);
	Bconout(MIDI, frndfy);
	frndfy = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (frndfy < 0)
		return(-1);
	return(0);
}

/* ============ F16E5A (game text 0x16e5a) ============ */

rcvdats()			/* receive_datas */
{
	int	i;
	int	mazeSizeInBytes;
	int	midiByte;

	/* expect a package start */
	midiByte = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (midiByte < 0)
		return(-1);
	if (midiByte != 131)		/* MIDI_SEND_DATA */
		return(-1);
	Bconout(MIDI, MIDI_SEND_DATA);
	/* forward the player names */
	midsndn();			/* midi_send_playernames() */
	/* the maze size */
	mazesab = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (mazesab < 0)
		return(-1);
	Bconout(MIDI, mazesab);
	/* several preferences */
	reloadp = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (reloadp < 0)
		return(-1);
	Bconout(MIDI, reloadp);
	regenth = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (regenth < 0)
		return(-1);
	Bconout(MIDI, regenth);
	reviver = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (reviver < 0)
		return(-1);
	Bconout(MIDI, reviver);
	revivf = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (revivf < 0)
		return(-1);
	Bconout(MIDI, revivf);
	/* number of drones per type */
	drontv[0] = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (drontv[0] < 0)
		return(-1);
	Bconout(MIDI, drontv[0]);
	drontv[1] = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (drontv[1] < 0)
		return(-1);
	Bconout(MIDI, drontv[1]);
	drontv[2] = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (drontv[2] < 0)
		return(-1);
	Bconout(MIDI, drontv[2]);
	/* transmit all maze bytes */
	mazeSizeInBytes = 4096;
	for (i = 0; i < mazeSizeInBytes; i++) {
		midiByte = getmidi(MIDI_DEFAULT_TIMEOUT);
		if (midiByte < 0)
			return(-1);
		Bconout(MIDI, midiByte);
		mazedx[i] = midiByte;
	}
	/* team configuration */
	teamflj = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (teamflj < 0)
		return(-1);
	Bconout(MIDI, teamflj);
	for (i = 0; i < 16; i++) {
		plydaar[i].ply_team = getmidi(MIDI_DEFAULT_TIMEOUT);
		if (plydaar[i].ply_team < 0)
			return(-1);
		Bconout(MIDI, plydaar[i].ply_team);
	}
	frndfy = getmidi(MIDI_DEFAULT_TIMEOUT);
	if (frndfy < 0)
		return(-1);
	Bconout(MIDI, frndfy);
	return(0);
}
