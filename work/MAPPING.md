# Phase 3: adopt the names/structure from the ANSI-C reconstruction

An independent ANSI-C reconstruction of MIDI Maze exists at
`/Users/sarnau/Desktop/TEMP/src/` (~50 .c files + `globals.h`, heavily
commented). Use it as the source of TRUTH FOR NAMES and as a strong hint for
module grouping.

## HARD LIMIT: 7 SIGNIFICANT CHARACTERS FOR EXTERNAL NAMES
Measured, not assumed:
  - The DRI object symbol entry is 14 bytes with an **8-byte name field**
    (`_timeval` fills it exactly). c168 emits `_` + identifier, so an external
    C identifier has only **7 significant characters**.
  - as68 truncates silently: `abcdefgh_one` and `abcdefgh_two` BOTH become
    `_abcdefg` in the object -> a silent link-time merge, no error.
  - Stock Alcyon also truncated LOCALS and STRUCT FIELDS at 8 chars, and a
    collision only printed "redeclaration" while generating WRONG code (two
    locals sharing one frame slot). We raised the compiler-internal limit
    (`SSIZE` 8 -> 32 in ntools/src/{parser,cgen}/icode.h and cpp/preproc.h);
    re-verified 113/113 byte-exact, so it is byte-neutral. Locals, parameters
    and struct fields may now be long and descriptive.
    (`.bak8` copies of those headers are kept if we ever want stock behaviour.)

**Therefore the ANSI reconstruction's names CANNOT be the original ones.**
171 externs in its globals.h collapse into 18 colliding groups at 7 chars, e.g.
`player_data` + `player_joy_table` -> `_player_`; `screen_rez`, `screen_ptr`,
`screen_flag`, `screen_offs_adr` -> `_screen_`. That source would not link with
the period toolchain. Its long names are the modern author's readable
expansions, not 1986 identifiers.

### Naming policy for this reconstruction
  - EXTERNAL functions and globals: pick a name unique in its first 7 chars,
    derived from the ANSI name, and put the full ANSI name in a comment on the
    declaration and definition. Keep a table at the end of this file.
  - LOCALS, PARAMETERS, STRUCT FIELDS: use the ANSI names verbatim (now legal).
  - After ANY rename, `./verify_all.sh` must still say 0 diffs. A "redeclaration"
    or "external definition syntax" message from c068 means you hit a collision
    — fix the name, never ignore it.

## THE ABSOLUTE RULE
The result must stay byte-exact. Renaming is safe (identifiers never affect
Alcyon codegen), but **run `./verify_all.sh` after every file you touch** and
never leave a module with a non-zero diff. If a "cleanup" changes bytes, revert
it — the byte match wins over cosmetics, always.

Things that DO change bytes, so never "fix" them to match the ANSI source:
  - the declared TYPE of a variable (int/char/long/pointer) and struct field
    OFFSETS and SIZES
  - the ORDER of declarations (drives the .data layout)
  - expression/statement shape (operand order, ternary vs if, casts, `(long)`
    subscripts, unused locals, `default: break;`)
The ANSI source is ANSI C; ours must stay K&R (Alcyon is pre-ANSI). Do not copy
prototypes or ANSI parameter lists.
NOTE `short` and `int` are BOTH 16-bit in Alcyon, so globals.h's `short` and our
`int` are interchangeable — but change one at a time and re-verify.

## What the ANSI source is authoritative for
- function names, parameter names, local names
- global variable names and the `PLAYER_DATA` / `XY_SPEED_TABLE` struct + field
  names, the #defines (DRONE_TARGET/STANDARD/NINJA, PLAYER_MAX_COUNT, colours)
- what the code MEANS (the comments explain the algorithms)

## What it is NOT authoritative for
Its file grouping is *mostly* the original module order — its README says
"in the same order as they are in the linked MIDImaze binary" — and the author
admits moving two functions (`calc_drone_angle_table`, `ask_mouse`).

CORRECTED 2026-09-02: I previously cited `midicam_print_current_player` at
0x169d2 as a third counter-example. That was MY mis-identification — 0x169d2 is
`print_playername`; `midicam_print_current_player` is 0x3a10 and calls it. The
midicam block IS contiguous. So the README's ordering claim has held up
everywhere we have checked, and the only known deviations are the two the
author declares.
Still: **the authoritative module-boundary evidence is the data segment**
(see ASSEMBLY.md) — use the ANSI grouping as a strong hypothesis, the data as
the proof. Note `midicam_print_current_player` (0x3a10) sits after
MISCOUTPUT.C because it depends on bconout_string/bconout_dec_number, which is
itself evidence that link order follows real source order.

## CONFIRMED anchors (verified by behaviour, not assumed)
    0x0004a sub_read_vbclock   (reads *(short*)0x464 into read_vbclock_ret)
    0x0005a read_vbclock       (Supexec(sub_read_vbclock); return the value)
    0x0007e get_midi           (our waitmidi)
    0x000e2 main
    0x001ea setup_game         (our dogame)
    0x003bc calc_drone_angle_table   (README: it sits here, before load_datas)
    0x00480 load_datas         (reads MIDIMAZE.D8A)
    0x00516 init_dirtable      (shifts the direction table <<= 8)
    0x00596 make_draw_list
    0x006a6 init_screen        0x007ee load_color_titlescreen
    0x0086c load_bw_titlescreen 0x008f2 set_screen_offs
    0x00926 switch_screens     0x0099c switch_logbase   0x009fe switch_org_scr
    0x00a26 init_sound         0x00a78 exit_sound
    0x00aba dispatch           0x00ba6 init_end_shape
    0x00bf4 game_loop          (the 7222-byte main loop)
    0x0282a midicam_keyboard_shortcuts
    0x029e6 midicam_find_next_player
    0x02b70 position_midicam_users
    0x02d80 add_one_smily      (score<=5?16:33 ; (score-1)%5*25+1)
    0x03a10 midicam_print_current_player   0x169d2 print_playername
    0x1b4ce.. our PLOT.S   = blit_bw.c / draw_bw.c (hi-res primitives)
    0x1c016.. our COPYPROT.S = copyprot.c
    0x1c2cc.. our ASM2.S   = blit_col.c + draw_col.c + decomp.c
                             + mulsdivs.c + delay.s (low-res + protection)

## PLAYER_DATA (132 bytes) - our field names -> theirs
Our per-function files invented names (d00/f116/...). The real layout is:
      0 ply_y        2 ply_x        4 ply_dir      6 ply_unused_6
      8 ply_unused_8 10 ply_lives  12 ply_refresh 14 ply_hitflag
     16 ply_reload  18 ply_score   20 ply_gunman  22 ply_looser
     24 ply_team    26 dr_type     28 dr_rotateCounter
     30 dr_upRotationCounter       32 dr_joystick 34 dr_isInactive
     36 dr_dir[6]                  48 dr_field[6] {int y; int x;}
     72 dr_fieldIndex              74 dr_fieldResetTimer
     76 dr_targetLocked            78 dr_fireDirection
     80 dr_humanEnemies[18]       116 dr_currentTarget
    118 dr_permanentTarget        120 ply_plist   122 ply_shooty
    124 ply_shootx                126 ply_shootr  128 ply_shoot
    130 ply_slist
NOTE offset 0 is Y and offset 2 is X (we had guessed x,y — names only, no byte
impact). Array is `PLAYER_DATA player_data[16]` (our v28a2c / drones).
dr_type values: 107/108/114 = DRONE_* constants (see globals.h).
Other confirmed globals: `screen_rez` (our rez), `player_joy_table[16]`,
`score_table[16]`, `currently_displayed_notes_score[16]`, `maze_datas[]`.

## Method
1. Read the matching ANSI file(s) for your address range; match each function by
   BEHAVIOUR (sizes, constants, call pattern), not by position alone.
2. Rename in our `src/F<addr>.C`: function name, params, locals, globals,
   struct + fields. Keep our K&R syntax and our declaration order.
3. `./vfunc.sh F<addr>.C 0x<addr>` -> must stay `0 diff bytes`.
4. Record the address -> name mapping you confirmed at the end of this file.

## ANSI file order (from its README = claimed link order)
lowmem.c readmidi.c [MAIN] rungame.c makedraw.c screen.c sound.c dispatch.c
endshape.c maingame.c midicam.c popchart.c moreshap.c notebrd.c savescr.c
miscout.c draw2d.c drone.c aesinit.c master.c prefdlg.c string.c slave.c
midicomm.c rscmisc.c conterm.c loadmaze.c maze_obj.c makelist.c rnd.c
maze_set.c setup.c [JOYSTICKMOUSE] fastmath.c happyind.c draw3d.c drawwall.c
drawshap.c gamelogi.c
Asm-side files (our PLOT.S / ASM2.S): blit_bw.c draw_bw.c calc_tab.c
copyprot.c blit_col.c draw_col.c decomp.c mulsdivs.c delay.s
NOTE `main()` and the joystick/mouse functions (init_input/exit_input/ask_input,
ask_mouse) are in maingame.c in that tree even though the README lists them as
separate modules.

## Address -> name mapping (fill in as confirmed)
See /tmp/myfuncs.txt for all 136 addresses+sizes in order.
GAME1.C (0x4a..0xbf4) DONE — externals renamed unique-in-7, 0 diffs:
  0x4a sub_rdvb(sub_read_vbclock)  0x5a rdvbclk(read_vbclock)
  0x7e getmidi(get_midi)           0xe2 main
  0x1ea setupgm(setup_game)        0x3bc calcdrangtab(calc_drone_angle_table)
  0x480 loaddat(load_datas)        0x516 initdirtab(init_dirtable)
  0x596 mkdrawl(make_draw_list)    0x6a6 initscr(init_screen)
  0x7ee ldcolttl(load_color_titlescreen) 0x86c ldbwttl(load_bw_titlescreen)
  0x8f2 setscroffs(set_screen_offs) 0x926 swscrns(switch_screens)
  0x99c swlogbas(switch_logbase)   0x9fe sworgscr(switch_org_scr)
  0xa26 initsnd(init_sound)        0xa78 exitsnd(exit_sound)
  0xaba dispatc(dispatch)          0xba6 initendshp(init_end_shape)
  globals: vbclkret(read_vbclock_ret) miditmo scrrez(screen_rez)

## TRAP: the reference rstest.rsc is NOT the resource compiled into the game
The ANSI tree ships `rstest.rsc` (+ .h/.rso/.rsh/.rsm/.hrd). It is a LATER or
REBUILT revision, not the bytes in our binary:
  reference rstest.rsc : 223 objects, 15 trees, rssize 6482
  game embedded copy   : 219 objects, 14 trees (OBJECT array data 0x1cfba,
                         219*24 = 5256 bytes, ending exactly at trindex 0x1e442)
Even the first 8 OBJECTs differ in 5 bytes. So for the DATA segment, the
resource must be reproduced from the GAME IMAGE (the original's data
segment, which objcmp.py --data diffs against), never from
rstest.rsc. Use `rstest.h` only for readable tree/object index #defines.
`rstest.h`'s index #defines are only PARTLY usable. **CORRECTED 2026-09-02** —
I earlier claimed they "match exactly"; they do NOT, and an agent caught it:

    rstest.h says   MAZE_SET_NAMES = 20   MAZE_QUIT = 22
    the BINARY has  case 22 = set names   case 20 = quit      (SWAPPED)

Verified directly in src/F14B6E.C's menu dispatch. This is consistent with the
reference .rsc being a different revision (223 objects/15 trees vs the game's
219/14) — object indices shifted between revisions.
=> DO NOT adopt rstest.h's item indices as symbolic names. Use the raw numbers
with a descriptive comment, as F14B6E.C now does. The tree-level constants that
we HAVE cross-checked (RSCTREE_MENU=0, RSCTREE_SLAVE=1,
RSCTREE_MIDIRING_TIMEOUT=2, TITLE_ABOUT=3, TITLE_MAZE=4, MAZE_LOAD=16,
MAZE_RESET_SCORE=17, MAZE_PLAY=19) do agree — but check each one against our
source before using it.

## DRONE.C route planners + move helpers 0x8be0..0x147a8 (F8BE0, FE350, FFC36,
## F1128E, F12B6A, F14476..F14652) and AESINIT.C 0x146d4 — DONE, 0 diffs

### Confirmed address -> ANSI name
    0x08be0 drnplan  drone_sub_ninja_plan      (22384 bytes; "drone_sub_ninja_a"
                                                in the ANSI header comment)
    0x0e350 drnnort  drone_sub_ninja_north
    0x0fc36 drnsout  drone_sub_ninja_south
    0x1128e drneast  drone_sub_ninja_east
    0x12b6a drnwest  drone_sub_ninja_west
    0x14476 drmvdn   drone_move_down    (JOYSTICK_DOWN; never called)
    0x144e2 drmvupr  drone_move_upright (RIGHT|UP, dr_upRotationCounter = 3)
    0x14564 drmvupl  drone_move_upleft  (LEFT|UP,  dr_upRotationCounter = 3)
    0x145e6 drmvup   drone_move_up      (UP)
    0x14652 drturna  drone_turn_around  (RIGHT,    dr_rotateCounter = 15)
    0x146d4 redrwbg  redraw_window_background   (AESINIT.C, not drone code)

Two independent proofs for the five ninja functions:
  (a) the caller F6400 (drone_sub_ninja) issues exactly the ANSI call order
      `plan(n,'w') / north(n,'w') / north(n,'e') / north(n,'w') / south(n,'w')
       / east(n,'n') / east(n,'s')` for its first direction block, and the
      mirrored sequences for the other three;
  (b) the guard conditions and the dr_dir[] constant tuples match one-for-one
      (e.g. north's first branch: `'e' && !canEast && !canNorth && canWest`
      -> WEST, NORTH+256, EAST, SOUTH, -1).

### Short external names used (unique in 7 chars) -> full ANSI name
    plydata  player_data          plyjoyt  player_joy_table
    drchkdi  drone_check_directions        (was f5d4e)
    drtvisn  drone_isTargetIsVisibleNorth  (0x7e06, was f7e06)
    drtviss  drone_isTargetIsVisibleSouth  (0x7f80, was f7f80)
    drtvise  drone_isTargetIsVisibleEast   (0x80fe, was f80fe)
    drtvisw  drone_isTargetIsVisibleWest   (0x827c, was f827c)
    srcmfdb  src_MFDB   (bss 0x49eca, was mfdb1)
    dstmfdb  dest_MFDB  (bss 0x49ef8, was mfdb2)
    pxy      pxy        (bss 0x2038e)
NOTE the 0x7e06/0x7f80/0x80fe/0x827c identifications were derived from the
axis each one scans (F7E06 walks Y-1 = north, F7F80 Y+1 = south, F80FE X+1 =
east) and from the ANSI bodies; F827C itself was not re-verified here.
Likely siblings in the same module: 0x7b36 = drone_aim2target,
0x7cee = drone_delta_into_direction.

### CORRECTIONS to earlier notes in this file / CONVENTIONS.md
  - The direction codes in dr_dir[] are `PLAYER_DIR_*`, NOT what the
    "Pathfinder family" note in CONVENTIONS.md says:
        0x00 NORTH (written `PLAYER_DIR_NORTH+256`, i.e. 256, in dr_dir[])
        0x40 EAST = 64,  0x80 SOUTH = 128,  0xc0 WEST = 192.
  - `f5d4e(n, &fl, &fr, &fd, &fu, ...)` — the four out-flags are in the order
    **canNorth, canSouth, canEast, canWest** (CONVENTIONS.md guessed
    west/east/south/north; that is wrong).
  - The route-builder locals are, in declaration order:
        -2 canNorth  -4 canSouth  -6 canEast  -8 canWest
       -10 playerFieldY -12 playerFieldX
       -14 targetPlayerFieldY -16 targetPlayerFieldX (only one of the two is
           read: X in north/south, Y in east/west; both are always stored)
       -18 unused spare        -20 target_player
    F8BE0 instead has -2..-8 canNorth/South/East/West, -10..-16 four unused
    spares, -18 targetFieldY, -20 targetFieldX, -22 playerFieldY,
    -24 playerFieldX, -26 target_player.
  - PLAYER_DATA offset 0 is ply_y and offset 2 is ply_x, so `(ply_y >> 7)|1`
    is the *row* (playerFieldY).  All five functions compute Y first.

### Byte-neutral source constructs confirmed here (all re-verified 0 diffs)
  - The full `struct PLAYER_DATA` with the nested anonymous
    `struct { int y; int x; } dr_field[6];` compiles identically to the flat
    int fields we had before — constant member-array subscripts fold into the
    plain offset.
  - `#define`d constants and constant expressions fold exactly:
    `MAZE_MAX_SIZE-1` == 63, `PLAYER_DIR_NORTH+256` == 256,
    `JOYSTICK_BUTTON|JOYSTICK_RIGHT|JOYSTICK_UP` == 25,
    `(256/PLAYER_MOTION_ROTATE)/8-1` == 3, `(256/PLAYER_MOTION_ROTATE)/2-1` == 15.
  - Character constants: `wantedDirChar == 'e'` == `== 101`
    ('n'=110, 's'=115, 'e'=101, 'w'=119).

### Where our source differs from the ANSI reconstruction (ours is the
### byte-exact one — do NOT "fix" these)
  - 0x146d4 passes its own `wi_ghandle` argument to `vro_cpyfm()`; the ANSI
    version uses the global `vdi_handle` there.
  - 0x146d4's loop exit is `if (wi_gw_w == 0 && wi_gw_h == 0) break;`
    (the ANSI has `||`).
  - The ninja functions use `else if (canNorth)` where the ANSI shows a plain
    `if (canNorth)`, and `else if (canNorth) { if (drtvisn(...)) ... }` where
    the ANSI folded it into `if (canNorth && drone_isTargetIsVisibleNorth(...))`.

### 0xbf4 .. 0x3bc2 — MAINGAME.C / MIDICAM.C / POPCHART.C / MORESHAPES.C /
### NOTEBOARD.C / SAVESCREEN.C / JOYSTICKMOUSE.C(ask_mouse) / MISCOUTPUT.C
DONE — externals renamed unique-in-7, 0 diffs (16 files, 12238 bytes):
  0x0bf4 gameloop(game_loop)        0x282a mcamkey(midicam_keyboard_shortcuts)
  0x29e6 mcamnxt(midicam_find_next_player)
  0x2b70 posmcam(position_midicam_users)
  0x2d80 add1smi(add_one_smily)     0x3148 flipcsm(flip_crossedsmil_img)
  0x31da initshp(init_some_shp)     0x324c dr1note(draw_one_note_score)
  0x3512 drallnt(draw_all_notes_score) 0x35e0 updnote(update_notes_score)
  0x36ee copyscr(copy_screen)
  0x376a savpscr(save_part_of_screen_for_dialog)
  0x3888 askmous(ask_mouse)         0x3972 bcodec(bconout_dec_number)
  0x39de bcostr(bconout_string)
  0x3a10 mcamprt(midicam_print_current_player)

CORRECTION to the "CONFIRMED anchors" list above: 0x169d2 is NOT
midicam_print_current_player — it is `print_playername(player)` (prints
"(Remote)"/"Target #"/... for one player).  midicam_print_current_player is
0x3a10, and it CALLS 0x169d2.  Suggested short name for 0x169d2: prplynm.

game_loop takes TWO parameters in the original: `game_loop(isSolo, useJoystick)`.
The ANSI tree replaced the second one with the `input_device` global plus
init_input()/exit_input()/ask_input(); the binary just branches on the flag
between init_joystick/init_mouse, exit_joystick/exit_mouse and
ask_joystick/ask_mouse.  Also `ask_joystick` here is `askjoy(1, &button)`
(direction returned, button through the pointer), not the 0-arg ANSI version.
game_loop has two locals with no ANSI counterpart (named spare1/spare2; spare2
is cleared at the top and never read).

The 132-byte PLAYER_DATA struct with the FULL field names from this file
(struct plyrdat / struct dr_fld dr_field[6]) compiles byte-exact — verified in
F0BF4/F29E6/F2B70/F3512.  Use it verbatim in other modules.

Short names introduced for EXTERNAL globals (full ANSI name in brackets):
  scrrez[screen_rez]        scrflag[screen_flag]     scrptr[screen_ptr]
  map2dfl[display_2d_map_flag]  protok[protectionIsValid]
  machonl[machines_online]  plydrcn[playerAndDroneCount]
  usrmcam[user_is_midicam]  ownnum[own_number]
  mcamnum[midicam_player_number]   mcamcnt[midicam_player_count]
  mcamtmr[midicam_timer_counter]   mcamaut[midicam_autoselect_player_flag]
  scnotof[score_notes_wind_offset] popchof[popchart_wind_offset]
  vscrwof[viewscreen_wind_offset]  actdrty[active_drones_by_type]
  dronact[areDronesActiveFlag]     tmnotcl[team_notes_color_table]
  clypbck[color_ply_back]   clypfrm[color_ply_frame]
  clcnvbk[color_cnv_back]   clcnvfr[color_cnv_frame]
  plydata[player_data]      tmflag[team_flag]        randsee[_random_seed]
  curnots[currently_displayed_notes_score]  tmscore[team_scores]
  nowinnr[we_dont_have_a_winner]   coltab[colortable]  sndhit[sound_hit_ptr]
  plyjoy[player_joy_table]  scoretb[score_table]
  loseani[lose_anim]        winani[winner_anim]
  bwfillp[bw_fillpattern_table]    colsetc[col_setcolor_jumptable]
  blinzsh[blinzshape_ptr]   loosesh[loosershape_ptr]
  mazesiz[maze_size]        mcamstp[midicam_start_setup]
  shpbhgt[draw_shape_bodyHeight]   shpboff[draw_shape_bodyImageOffset]
  shpfoff[draw_shape_faceImageOffset]  shpball[shape_ball_ptr]
  shpface[shape_face_ptr]   smilbus[smileybuster_ptr]
  mapsmly[mapsmily_ptr]     mapsmfc[mapsmilyface_ptr]
  smbimg[smileybuster_img]  msmimg[mapsmily_img]     msfimg[mapsmilyface_img]
  savpbuf[save_part_of_screen_for_dialog_buffer]
  mousehd/mousedx/mousedy/mousacc = accumulated IKBD mouse packet + Y
    integrator used by ask_mouse (bss 0x49e38/0x49e3a/0x49e3c, data 0x1cca2);
    no ANSI counterpart (that module is not in the reference tree).

Short names used for functions CALLED from this range but defined elsewhere:
  setscroffs[set_screen_offs] swlogbas[switch_logbase] swscrns[switch_screens]
  mkdrawl[make_draw_list]   getmidi[get_midi]        drsetup[drone_setup]
  dracton[drone_action]     initply[init_all_player] movply[move_player]
  setallp[set_all_player]   getmazd[get_maze_data]   drawlst[draw_list]
  drw2dmp[draw_2Dmap]       setp2dm[set_ply_2Dmap]   drwshap[draw_shape]
  prplynm[print_playername] updhapp[update_happiness_quotient_indicator]
  rscbtnl[rsc_draw_buttonless_dialog]  imgdblw[image_double_width]
  initjoy/exitjoy/askjoy[init_joystick/exit_joystick/ask_joystick]
  initmou/exitmou[init_mouse/exit_mouse]
  blfbxbw[blit_fill_box_bw]        blfbxcl[blit_fill_box_color]
  bldhlbw[blit_draw_hline_bw]      bldhlcl[blit_draw_hline_color]
  bldvlbw[blit_draw_vline_bw]      bldvlcl[blit_draw_vline_color]
  bldshbw[blit_draw_shape_bw]      bldshcl[blit_draw_shape_color]

## MERGE TODOs (byte-exact in isolation, but must be fixed before module merge)
### Aliased globals — same address declared under different names/types
Found by linkcheck.py's global-split pass (the agents helpfully kept the
bss/data address in each comment):
  - bss 0x4dc88 `rsrc_object_array[]` is declared BOTH as
        `long           rscobja[16]`   (F14B6E.C)
        `struct object *rscobja[14]`   (F147A8.C, F14B3E.C, F1719C.C, F17264.C)
    Different element count AND element type. Pick ONE (14 vs 16 matters: the
    game's trindex has 14 trees) and re-verify every user.
  - Individual ELEMENTS of that same array are declared as separate globals:
        `rscteam` bss 0x4dcac = rscobja[9]
        `rscsetn` bss 0x4dcb4 = rscobja[11]
        `rscabou` bss 0x4dcb8 = rscobja[12]
    Fine per-file (bss is reloc-masked) but they overlap the array once merged.
    A constant index folds to an absolute address, so `rscobja[9]` may well be
    byte-identical to `rscteam` — TEST it rather than assuming.
  - data 0x1cf9e is both `struct tedinfo rs_tedi` (F147A8.C) and
        `char *tedtext` (F165C0.C) — the latter aliases rs_tedi.te_ptext,
    which is TEDINFO's first member.
Reconciled already (2026-09-02, all re-verified 0 diffs):
  scoretb->scortab, plyjoy->plyjoyt, mcamcnt->mcamplc, dsbdy12->shpboff,
  colsetj->colsetc, colcnvb/f->clcnvbk/clcnvfr, tmflag->teamflg.

Per-function files each declare their own copy of shared globals. These compile
byte-exact because BSS addresses are reloc-masked, but they must AGREE before
several functions can live in one .c module:
  - `src/F3F56.C` and `src/F40F8.C` declare `plydata[1]` (should be
    `plydata[PLAYER_MAX_COUNT]`). A 1-element array would size the .bss wrong
    once merged. FIX AFTER the 0x3bc2-0x8be0 naming agent finishes.
  - Array-size spelling varies: `plydata[16]` vs `plydata[PLAYER_MAX_COUNT]`.
    Standardise on PLAYER_MAX_COUNT (with the #define) at merge time.
  - Struct tag: normalised to `struct PLAYER_DATA` everywhere (was `plyrdat`
    in 4 files) — done 2026-09-02, re-verified 0 diffs.
  - Several files still declare only the PREFIX of PLAYER_DATA they need
    (e.g. `int d00[2]; int ply_dir; int d06[10]; ...`). That is fine per-file,
    but the merged module needs ONE full 132-byte definition. Offsets and total
    size are load-bearing; field NAMES are not.

## Block 0x147a8 .. 0x17d2c DONE (aesinit/master/prefdlg/string/slave/midicomm/
## rscmisc/conterm/loadmaze/maze_obj/makelist/rnd) — 0 diffs after every rename

The ANSI README's module order is confirmed EXACTLY for this span:
`aesinit.c master.c prefdlg.c string.c slave.c midicomm.c rscmisc.c conterm.c
loadmaze.c maze_obj.c makelist.c rnd.c maze_set.c` — every function lands in
address order with no moved functions.

### CORRECTION to the "CONFIRMED anchors" list above
`0x169d2` is **`print_playername(player)` from midicomm.c**, NOT
`midicam_print_current_player`. The two are easy to confuse because
midicam_print_current_player *calls* print_playername; but 0x169d2 is the one
that walks the RSC name string / prints "(Remote)" / "Target #"+number, which is
print_playername's body verbatim. midicam_print_current_player (VT52 cursor
positioning + `switch_logbase()` twice) is elsewhere and still unlocated.
So midicam.c was NOT split after all — the module order is clean.

### Address -> short external name (full ANSI name in parens)
  0x147a8 initaes(init_aes_window)      0x14b3e exitaes(exit_aes_window)
  0x14b6e mstloop(master_solo_loop)     0x156de rscfrev(rsc_flags_revive)
  0x1579e dopref(do_preference_form)    0x15eb8 updnams(update_names_in_rsc)
  0x15f88 strcpsd(strcpy_srcdst)        0x15fae slvloop(slave_midicam_loop)
  0x165c0 plynmed(playername_edit_dialog)
  0x1680e midsndn(midi_send_playernames)
  0x169d2 prplynm(print_playername)     0x16aec snddats(send_datas)
  0x16e5a rcvdats(receive_datas)
  0x1719c rscbdlg(rsc_draw_buttonless_dialog)
  0x17264 doabout(do_about_dialog)      0x17370 ctsetsh(_conterm_set_shift)
  0x1737e ctclrsh(_conterm_clear_shift)
  0x1738c ctupdsh(_conterm_update_shift_status)
  0x173b8 loadmaz(LoadMaze)             0x17706 getmazd(get_maze_data)
  0x17796 setmazd(set_maze_data)        0x177dc setalpl(set_all_player)
  0x17928 setobj(set_object)
  0x17a76 drmgenl(draw_maze_generate_renderlist)
  0x17cc0 _random(_random)              0x17ce8 _rnd(_rnd)

### Names used for functions OUTSIDE this range (call sites only — adopt these
### when their own block is renamed, or reconcile)
  0x0007e getmidi(get_midi)  [already GAME1.C]
  0x00bf4 gamelop(game_loop)            0x035e0 updnscr(update_notes_score)
  0x036ee cpyscrn(copy_screen)
  0x0376a savscrd(save_part_of_screen_for_dialog)
  0x03972 bcodec(bconout_dec_number)    0x039de bcostr(bconout_string)
  0x146d4 redrwbg(redraw_window_background)   [aesinit.c, 1st function]
  0x17d2c drmsobj(draw_mazes_set_object)      [maze_set.c]
  0x18928 exitjoy(exit_joystick)        0x18aba exitmou(exit_mouse)
  0x18e16 drmswal(draw_mazes_set_wall)  0x18f0a objtclr(objecttable_clear)
  0x1909e objtcov(objecttable_check_view_fully_covered)
  0x19af8 clrdrwl(clear_draw_list)
NOTE GAME1.C still calls f147a8/f14b3e/f14b6e/f15fae/f177dc/f17a76 by their old
fXXXXX names; harmless (each module is compiled+diffed standalone) but should be
reconciled when GAME1.C is next touched.

### Globals renamed in this block (bss/data addr -> short name (ANSI name))
  0x1cdf6 rs_strs(rs_strings[113])      0x1cf9e rs_tedi(rs_tedinfo[0])
  0x1cf9e tedtext(rs_tedinfo[0].te_ptext, aliased as char*)
  0x1cfba rs_obj(rs_object[219])        0x1e442 rs_trin(rs_trindex[14])
  0x1e48c mazldfl(maze_loaded_flag)     0x1e4aa revlivi(revive_lives_rscindices)
  0x1e4b0 rscdron(rsc_drones)           0x1e4b6 drcntup(drone_count_up_rscindices)
  0x1e4bc drcntdn(drone_count_down_rscindices)
  0x1e4c2 drcntnr(drone_count_number_rscindices)
  0x1e4c8 drcntbx(drone_count_box_rscindices)
  0x1e4ce teamgrp(team_group_rscindices[16][4])
  0x1e54e rscplyn(rsc_playername_rscindices[16])
  0x1e56e drtypbr(str_drone_type_br_array + the "-------"/"Player# xx" literals)
  0x1e582 drnames(droneNames = {"Target #","Std.Drone ","Ninja #"})
  0x1ebb0 objkanz(objekt_anz)
  0x1ebb6 alrtrd / 0x1ebba alrtfmt / 0x1ebbe alrthdr(alert_mazefile_header_booboo)
  0x1ebc2 alrtopn("[3][ |Can't open|\"")  0x1ebd6 alrtok("\"][OK]")
  0x1f59c strdrnm(str_drone_name)       0x1f5a0 plynmst(playerNameStrPtr)
  0x2034e scortab(score_table[16])      0x2038e pxy(pxy[8])
  0x2049e teamflg(team_flag)            0x204a2 mazesiz(maze_size)
  0x20ac0 dummy(dummy)                  0x20ac2 reloadt(reload_time)
  0x28a2a regent(regen_time)            0x28a2c plydata(player_data[16])
  0x2928e objtabl(object_table[], {int y,x,index})
  0x49df4 rsctree(rsrc_tree_ptr, unused)
  0x49e3e rndseed(_random_seed)         0x49eba plydrcn(playerAndDroneCount)
  0x49ebe revivet(revive_time)          0x49eca srcmfdb(src_MFDB)
  0x49ee2 ownnum(own_number)            0x49eee machonl(machines_online)
  0x49ef6 frndfir(friendly_fire)        0x49ef8 dstmfdb(dest_MFDB)
  0x49f16 mazedat(maze_datas[4096])     0x4af5e revivel(revive_lives)
  0x4af6c usrmcam(user_is_midicam)      0x4dc88 rscobja(rsrc_object_array[14])
  0x4dcac rscteam(= rsrc_object_array[9],  RSCTREE_TEAM_DIALOG)
  0x4dcb4 rscsetn(= rsrc_object_array[11], RSCTREE_SET_NAME)
  0x4dcb8 rscabou(= rsrc_object_array[12], RSCTREE_ABOUT)
  0x4dcc0 windhnd(wind_handle)
  0x4dccc drontyp(active_drones_by_type[3]; was 3 scalars in F14B6E/F16E5A —
          the array form is byte-identical, verified)
  screen_rez stays `scrrez`, screen_ptr[] stays `scrptr` (GAME1.C names).

### Struct names
`struct object` (AES OBJECT; ob_spec is `long` in F147A8/F14B3E/F14B6E/F156DE and
`char *` in the dialog files — keep per-file, the TYPE is load-bearing),
`struct tedinfo`, `struct mfdb`, `struct PLAYER_DATA` (partial: real field names
for the fields a module touches, `padNN[]` arrays for the rest — keeps every
offset provably identical), `struct OBJECT_TABLE {int y, x, index;}`.

### RSC indices that DIFFER from the ANSI rstest.h — do not copy blindly!
The original binary's menu tree is not the ANSI author's rebuilt one:
  menu title 4 item **22 = "Set Names"** (ANSI: MAZE_SET_NAMES 20)
  menu title 4 item **20 = "Quit"**      (ANSI: MAZE_QUIT 22)
Items 16 (Load), 17 (Reset Score), 19 (Play), title 3 item 7 (About) do match.
Tree indices that DO match: 0 menu, 1 slave, 2 midiring-timeout, 3 terminated,
4 maze-error, 5 mouse-ctrl, 6 joystick-ctrl, 8 play-dialog, 9 team-dialog,
11 set-name, 12 about, 13 midicam.
Also: the original has NO keyboard input device (only ALT-M mouse / ALT-J
joystick); `input_device` is a LOCAL of master_solo_loop/slave_midicam_loop here,
not the global the ANSI source uses.

### Behavioural deltas found (ours is ground truth, the ANSI source has extras)
  - init_aes_window: no `((char*)tree[DUMB_VAL].ob_spec)[1]='0'` patching and no
    `tree` temporary — it writes `rscobja[8]->ob_type = 25` directly.
  - LoadMaze: no "Size of maze is too large" check, no Fclose() on the error
    paths, and it reads the CR/LF unconditionally (two Freads, no `=='\r'` test).
  - set_object: computes `microY = y & 255; microX = x & 255;` and never uses
    them (real dead code in the original, needed for the frame layout).
  - midi_send_playernames returns -1 on a MIDI timeout (ANSI returns void).

## Codegen trap found during renaming (IMPORTANT for anyone adopting ANSI code)
The ANSI source often declares locals in the REVERSE order of the original
(e.g. `int j; int i;`). Copying that order shifts frame offsets and BREAKS the
byte match — it cost two files (F147A8, F156DE) before it was spotted.
=> Take NAMES from the reference, never the declaration ORDER. Our order is
ground truth because it is what reproduces the bytes.

## Where our source is ground truth and the ANSI reference is wrong/different
(documented, deliberately NOT "fixed" — the binary is the authority)
  - RSC menu item indices 20/22 swapped (above).
  - `game_loop(isSolo, useJoystick)` takes 2 args and branches directly between
    init_joystick/init_mouse etc.; the ANSI `input_device` global +
    init_input/exit_input/ask_input do NOT exist in the binary. `input_device`
    is a LOCAL of master_solo_loop / slave_midicam_loop.
  - `ask_joystick(1, &button)` returns the direction and passes the button by
    pointer (ANSI has a 0-arg form).
  - `init_aes_window` has no DUMB_VAL/PLAIN_VAL/NINJA_VAL ob_spec patching.
  - `LoadMaze` has no "maze too large" check, no error-path Fclose(), and reads
    CR/LF unconditionally.
  - `set_object` computes two dead locals (microY/microX) that the frame needs.
  - `midi_send_playernames` returns -1 on timeout.
  - 0x146d4 passes its own handle to vro_cpyfm (ANSI uses vdi_handle) and uses
    `&&` not `||` in its loop exit.
  - The original has no keyboard input device (only ALT-M / ALT-J).
These are real differences between the shipped 1987 binary and the modern
reconstruction — worth reporting to the reference's author.

### DRAW2D + DRONE block 0x3bc2..0x8be0 DONE — 17 modules, 0 diffs
Matched by behaviour against `draw2d.c` and `drone.c` (call pattern, constants,
axis/direction of each scan), not by position.

  0x3bc2 draw2dm(draw_2Dmap)          0x3f56 setply2(set_ply_2Dmap)
  0x40f8 drsetup(drone_setup)         0x4c42 dracton(drone_action)
  0x57fa drmove(drone_move)           0x5d4e drchkdr(drone_check_directions)
  0x5e5e drfindm(drone_sub_findMoveToTarget)
  0x6400 drninja(drone_sub_ninja)     0x77c4 drgenjs(drone_generate_joystickdata)
  0x7b36 draim2t(drone_aim2target)    0x7cee drdlt2d(drone_delta_into_direction)
  0x7e06 drvisno(drone_isTargetIsVisibleNorth)
  0x7f80 drvisso(drone_isTargetIsVisibleSouth)
  0x80fe drvisea(drone_isTargetIsVisibleEast)
  0x827c drviswe(drone_isTargetIsVisibleWest)
  0x83f6 drsetps(drone_set_position)  0x8734 drstand(drone_sub_standard)

NOTE the four line-of-sight scanners are in ANSI file order N,S,E,W (NOT
W,E,S,N): 0x7e06 scans y-1 and rejects `playerFieldY < targetFieldY` = north;
0x7f80 scans y+1 = south; 0x80fe scans x+1 = east; 0x827c scans x-1 = west.
0x7e06/0x7f80 compute targetFieldY before targetFieldX, 0x80fe/0x827c the other
way round — exactly like the ANSI source.

Externals REFERENCED from this block (named here, defined elsewhere):
  0x8be0 drnplan(drone_sub_ninja_plan)   0xe350 drnnort(drone_sub_ninja_north)
  0xfc36 drnsout(drone_sub_ninja_south)  0x1128e drneast(drone_sub_ninja_east)
  0x12b6a drnwest(drone_sub_ninja_west)
    (proved by drone_sub_ninja's fallback chains: fe350 is called where ANSI
     calls _north, ffc36 where it calls _south, f1128e _east, f12b6a _west)
  0x14476 drmvdwn(drone_move_down, joy 2)   0x144e2 drmvupr(drone_move_upright,
  joy 9 + dr_upRotationCounter=3)  0x14564 drmvupl(drone_move_upleft, joy 5)
  0x145e6 drmvfwd(drone_move_up, joy 1)     0x14652 drturna(drone_turn_around,
  joy 8 + dr_rotateCounter=15)
  0x17706 getmazd(get_maze_data)   0x17796 setmazd(set_maze_data)
  0x17928 setobj(set_object)       0x17ce8 _rnd(_rnd)
  0x1b5f2 mulsdiv(muls_divs)
  0x1b4ce blshpbw(blit_draw_shape_bw)   0x1c2cc blshpco(blit_draw_shape_color)
  0x1b634 blhlnbw(blit_draw_hline_bw)   0x1c4c8 blhlnco(blit_draw_hline_color)
  0x1b688 blvlnbw(blit_draw_vline_bw)   0x1c4f2 blvlnco(blit_draw_vline_color)
  0x1b6b2 blfilbw(blit_fill_box_bw)     0x1c51c blfilco(blit_fill_box_color)
    (draw_2Dmap calls blit_draw_hline_bw, so 0x1b634 is it and 0x1b65e must be
     blit_draw_hline_bw_double — CONVENTIONS.md's earlier guess was the other
     way round.)

Globals confirmed in this block (bss addr -> our name (ANSI name)):
  0x28a2c plydata(player_data[16])      0x2036e plyjoyt(player_joy_table[16])
  0x49de6 scrrez(screen_rez)            0x204a2 mazesiz(maze_size)
  0x2049e teamflg(team_flag)            0x4dccc actdrns[3](active_drones_by_type)
  0x204bc colcnvb(color_cnv_back[16])   0x2926e colcnvf(color_cnv_frame[16])
  0x49ec0 mapsmly(mapsmily_ptr)         0x49df0 mapsmfc(mapsmilyface_ptr)
  0x1f108 bwfillp(bw_fillpattern_table) 0x1f154 colsetj(col_setcolor_jumptable)
  0x49e76 drangtb(drone_angle_table[33])
  0x49f14 drcanno(drone_can_north)      0x4d87e drcanso(drone_can_south)
  0x49ec4 drcanea(drone_can_east)       0x4dc86 drcanwe(drone_can_west)
  0x4dd10 drneedn(drone_needs2GoNorth)  0x204a0 drneeds(drone_needs2GoSouth)
  0x4dc84 drneede(drone_needs2GoEast)   0x204dc drneedw(drone_needs2GoWest)
The can/need mapping is pinned twice: by the drone_check_directions argument
order (canNorth,canSouth,canEast,canWest) and by drone_set_position's four
cases (the variable set to 1 names the direction).

PLAYER_DATA: the FULL 132-byte struct (all ANSI field names, incl. the nested
`struct { int y, x; } dr_field[6]`) compiles byte-identically everywhere it was
substituted for the old partial layouts — use it verbatim when merging modules.
`arr[0]`-style members (dr_dir[0], dr_field[0].y) fold to the plain offset.

## linkcheck.py — catches what verify_all.sh CANNOT
`./linkcheck.py` cross-references every called name against every defined name
(scanning .C definitions and .S `.globl` exports) and reports:
  - UNRESOLVED symbols: called but never defined -> the LINK would fail
  - 7-char collisions among definitions -> as68 would silently merge them

This matters because per-function verification masks relocations, so calling a
MISSPELLED external still verifies "0 diff bytes". Running the naming pass with
five parallel agents produced exactly that: 20 near-miss pairs where the caller
and the definition were named differently by different agents, e.g.
  drtvisn/s/e/w (caller) vs drvisno/so/ea/we (definitions)
  drchkdi vs drchkdr, cpyscrn vs copyscr, drw2dmp vs draw2dm,
  gamelop vs gameloop, getmzd vs getmazd, movply vs moveply,
  rscbtnl vs rscbdlg, savscrd vs savpscr, setallp vs setalpl,
  setmzd vs setmazd, setp2dm vs setply2, updhapp vs updhqi,
  updnscr vs updnote, drmswal vs dmsetwl, drmvfwd vs drmvup, rnd vs _rnd
All reconciled 2026-09-02 (renamed to the DEFINITION spelling) and GAME1.C's
remaining fXXXXX placeholders resolved to the real names.
**Run ./linkcheck.py as well as ./verify_all.sh after any naming work.**

## Block 0x17d2c .. 0x1b4ce + PLOT.S + ASM2.S DONE (maze_set / setup /
## joystickmouse / fastmath / happyind / draw3d / drawwall / drawshap /
## gamelogic + both hand-written assembler modules) — 42 modules, 0 diffs

All matched by BEHAVIOUR against the ANSI tree (sizes, constants, call
patterns), not by position.  Note the ANSI first coordinate is always Y and the
second X — several of our earlier per-function files had them the other way
round; the parameter/local names below follow the ANSI (Y,X) order.

### Functions (text addr -> our short name (full ANSI name))
  0x17d2c drmsobj(draw_mazes_set_object)   [maze_set.c]
  0x18290 initply(init_all_player)         0x1845e huntpos(hunt_ply_pos)
                                           [setup.c]
  0x18872 initjoy(init_joystick)           0x18928 exitjoy(exit_joystick)
  0x18970 askjoy(ask_joystick)             0x189d6 joyintr(joyvec handler)
  0x18a18 initmou(init_mouse)              0x18aba exitmou(exit_mouse)
  0x18aee mouintr(mousevec handler)
  0x18b38 dmcalvm(draw_maze_calc_viewmatrix)
  0x18e16 dmsetwl(draw_mazes_set_wall)     0x18f0a objtclr(objecttable_clear)
  0x18f18 objtsw(objecttable_set_wall)
  0x18fe4 objthid(objecttable_check_if_hidden)
  0x1909e objtcov(objecttable_check_view_fully_covered)
  0x190de objtadd(objecttable_add)         0x191ac objtsrc(objecttable_search)
  0x19224 objtsft(objecttable_shift_table)
  0x19316 dmwsect(draw_mazes_wall_intersection)
  0x193c4 dmchkor(draw_mazes_check_order)
  0x19490 dmclipw(draw_mazes_clip_wall)    [drawwall.c]
  0x197ca fastsin(fast_sin)   0x1982e fastcos(fast_cos)  0x19850 rot2d(rotate2d)
                                           [fastmath.c]
  0x198ba inithqs(init_happiness_quotient_shape)
  0x198ea updhqi(update_happiness_quotient_indicator)   [happyind.c]
  0x19af8 clrdrwl(clear_draw_list)         0x19b06 todrawl(to_draw_list)
  0x19ba2 drawlst(draw_list)               0x19de2 calcyxh(calc_yx_to_xh)
  0x19e40 drwvlin(draw_vline)              0x19ee2 drwwall(draw_wall)
                                           [draw3d.c]
  0x1a07c initfsh(init_faces_shapes)       0x1a2e0 initfsb(init_faces_shapes_bw)
  0x1a366 imgdblw(image_double_width)      0x1a3fc drwshap(draw_shape)
                                           [drawshap.c]
  0x1a72e calcsnt(calc_sin_table)          0x1a792 moveply(move_player)
  0x1b0e0 movesht(move_shoot)              [gamelogi.c]

### PLOT.S = blit_bw.c + draw_bw.c + calc_tab.c (0x1b4ce..0x1b930)
  0x1b4ce _bldshbw(blit_draw_shape_bw)     0x1b5f2 _mulsdiv(muls_divs)
  0x1b604 _calccmt(calc_color_mult_tab)    0x1b61c _calcbmt(calc_bw_mult_tab)
  0x1b634 _bldhlbw(blit_draw_hline_bw)
  0x1b65e _bldhlbd(blit_draw_hline_bw_double)
  0x1b688 _bldvlbw(blit_draw_vline_bw)     0x1b6b2 _blfbxbw(blit_fill_box_bw)
  0x1b6ea _blfbxbd(blit_fill_box_bw_double)
  0x1b722 _blclrbw(blit_clear_window_bw)
  internal: 0x1b768 sw_fline(sw_fill_line), 0x1b816 sw_flind(sw_fill_line_double),
            0x1b8de sw_fvlin(sw_fill_vline), bsbw_blt(the 2-line blit2screen)
  The 4 dead bytes after _mulsdiv (`clr d0 / rts`) are part of the original.

### COPYPROT.S = copyprot.c  (0x1c016..0x1c2cc)
### ASM2.S = blit_col.c + draw_col.c + decomp.c + delay.s  (0x1c2cc..)
  0x1c016 _chkprot(check_copy_protection) - PATCHED OUT in the shipped binary:
          `st d0 / rts` overwrites the original `movem.l d1-d7/a0-a6,-(sp)`,
          so the RMP V1.00 weak-bit floppy check below it is unreachable.
  0x1c2cc _bldshcl(blit_draw_shape_color)  0x1c4c8 _bldhlcl(blit_draw_hline_color)
  0x1c4f2 _bldvlcl(blit_draw_vline_color)  0x1c51c _blfbxcl(blit_fill_box_color)
  0x1c554 _blclrcl(blit_clear_window_color)
  0x1c6c0 _decompi(decompress_image_to_screen)  0x1c74e _delayun(delay_unused)
  internal: bsccol0..bsccol15 = blit_draw_shape_color_0..15 (the 16 routines
            col_setcolor_jumptable[] points at), c_fline/c_fvlin/c_pushpx =
            blit_draw_hline_color_asm / _vline_color_asm / c_push_pixel.
  NOTE the "bld*/blfbx*" spelling was chosen because it was already used by the
  majority of the callers; F3BC2/F3F56 (which used blshpbw/blhlnbw/blvlnbw/
  blfilbw) and GAME1.C (a1b604/a1b61c/a1c016/a1c6c0) were reconciled to it.

### Globals introduced in this block (bss/data addr -> name (ANSI name))
  0x1f5a8 viewmat(viewmatrix_delta[9][17][2]; [0]=deltaY, [1]=deltaX)
  0x1f80c tabsize(table_size)      0x1f80e tablist(table_list[][2]; xleft,xright)
  0x1f85e drelcnt(draw_elem_count) 0x1f860 drellst(draw_elem_list[], 12 bytes:
          type, sprite_wallcolor, x, h_shadowOffset, x2_size, h2_color)
  0x1efd6 wandftb(wand_farb_tab; static-in-draw_list in the ANSI source)
  0x1ebde faceshp(face_shape_tab[32]; static-in-draw_mazes_set_object)
  0x1ecb6 hqshpim(hquot_shape_img) 0x49de2 hqshpp(hquot_shape_ptr)
  0x4af3a hqwoffs(happiness_quotient_wind_offset)
  0x49dec vposy(viewposition_y)    0x49dee vposx(viewposition_x)
  0x20ac4 vposdir(viewposition_direction)
  0x4dcc4 vshcent(viewscreen_hcenter)   0x4dd06 vshalfw(viewscreen_halfwidth)
  0x4dcc6 vsskyh(viewscreen_sky_height) 0x2034c vsfloor(viewscreen_floor_height)
  0x49ebc vscellp(viewscreen_cell_pixels)
  0x28a26 sintab(sine_table)       0x4d880 xyspeed(xy_speed_table[256][2];
          [0]=deltaY, [1]=deltaX)
  0x4dcd2 shpbhgt(draw_shape_bodyHeight)    0x288c6 shpboff(..._bodyImageOffset)
  0x2934e shpfoff(..._faceImageOffset)      0x288f6 shpshgt(shape_image_shadowHeight)
  0x49df8 shpsoff(draw_shape_shadowImageOffset)  0x204e0 shadimg(draw_shadow_img)
  0x288de dsbdy12(= draw_shape_bodyImageOffset[12]; addressed as its own global
          by update_happiness_quotient_indicator)
  0x49ee6 sndshot(sound_shot_ptr)
  0x49ec6 kbdvbas(Kbdvbase() table) + the saved vectors
          0x4af16 savmidi[0] 0x4af1a savkber[1] 0x4af1e savmier[2]
          0x4af22 savstat[3] 0x4af26 savmous[4] 0x4af2a savclck[5]
          0x4af2e savjoy[6]  0x4af36 savkbds[8]
  0x1f5a4 joyrdy(packet-ready flag)  0x1f5a6 joyfire(fire-seen flag)
  0x49f0c joypkt(last IKBD joystick packet)  0x1ec1e mousprm(Initmous table)
  0x49e38 mousehd[3] - the mousevec handler writes the accumulated packet as an
          ARRAY; ask_mouse (other block) reads it as mousehd/mousedx/mousedy.
  asm-only: _scroffa(screen_offs_adr), _mult160(mult_color_tab/mult160table),
  _mult80(mult_bw_tab/mult80table), _bmask_d(bmask_d[4]),
  _bmaskdn(bmask_allDown), _bmaskup(bmask_allUp), _bmasksb(bmask_singlebit),
  _bwfillp(bw_fillpattern_table), colsetc(col_setcolor_jumptable).
Reused from the existing registry (spelling adopted, not invented):
  scrrez plydata ownnum nowinnr map2dfl mazesiz plydrcn objkanz teamflg tmscore
  frndfir reloadt regent revivet revivel vscrwof clcnvbk clcnvfr bwfillp colsetc
  shpball shpface sndhit getmazd setmazd setobj _rnd mulsdiv setscroffs
  swlogbas swscrns imgdblw drwshap.

### Naming conflicts found and reconciled while doing this block
  colsetj->colsetc, colcnvb->clcnvbk, colcnvf->clcnvfr (F3F56.C)
  tmflag->teamflg (F0BF4.C, F3512.C, F324C.C — 7 files already used teamflg)
  blfilbw/blfilco, blhlnbw/blhlnco, blvlnbw/blvlnco, blshpbw/blshpco -> the
  bld*/blfbx* family (F3BC2.C, F3F56.C)
  a1b604/a1b61c/a1c016/a1c6c0 -> calccmt/calcbmt/chkprot/decompi (GAME1.C)
STILL SPLIT (not touched, no module in this block uses it):
  score_table is `scoretb` in F0BF4/F35E0 but `scortab` in F14B6E/F15FAE.

### Unmatched / no ANSI counterpart
  The reference tree has NO JOYSTICKMOUSE.C (the README lists it, the file is
  missing), so 0x18872/0x18928/0x18970/0x189d6/0x18a18/0x18aba/0x18aee were
  named from the globals.h prototypes plus behaviour.  Two consequences:
   - `ask_joystick` in the binary is `askjoy(packetIndex, &buttonFlag)`, not the
     0-argument ANSI declaration.
   - the two IKBD interrupt handlers (0x189d6 joyvec, 0x18aee mousevec) have no
     ANSI name at all; joyintr/mouintr are ours.
  The binary also has no init_input/exit_input/ask_input dispatcher (the ANSI
  maingame.c abstraction): game_loop branches on the input flag directly.
  0x18e16 draw_mazes_set_wall falls off the end instead of returning
  objecttable_set_wall()'s result (the value is already in d0) — kept as is,
  adding the `return` changes bytes.
  Spare locals with no ANSI counterpart: F1A07C `spare`, F18F18 `spare`,
  F18290 `s1/s2/s3`, F1A792 `unusedFieldY/unusedFieldX` (computed, never read).

## Naming pass COMPLETE (2026-09-02)
All 113 modules carry real names from the ANSI reference. Checks:
  ./verify_all.sh  -> 113 modules byte-exact, 0 diffs, 114730 bytes
  ./linkcheck.py   -> no unresolved symbols, no 7-char collisions
Remaining reported "splits" are NOT defects:
  - `doubles` (x1/x2/yc in F3BC2.C) — false positive, generic comment word
  - `rs_tedinfo` and `rsrc_object_array` — genuine ALIASING of one address
    under several names/types; documented under MERGE TODOs above, to be
    reconciled when those functions are merged into one module.

## MODULE M1 assembled (src/M1.C) - text 0x4a..0x3bc2, data 0x1c8b6..0x1cdf6
0 text diffs AND 0 data diffs.  Full block-by-block account in ASSEMBLY.md.
Names introduced/settled while merging (all unique in 7 chars):
  coltab   colortable (== GAME1.C's old `pal1`; ONE global, not two)
  clypbck  color_ply_back[16]      clypfrm  color_ply_frame[16]
  sndtab1  the SHOT Dosound script (published as sndshot, bss 0x49ee6)
  sndtab2  the HIT  Dosound script (published as sndhit,  bss 0x49eea)
  shape1   loosershape artwork -> loosesh (bss 0x4af60)
  shape2   blinzshape artwork  -> blinzsh (bss 0x49de8)
  loseani  lose_anim[29]           winani   winner_anim[29]
  smbimg   smileybuster_img[30] (LONGS - twice the artwork, for hi-res)
  msmimg   mapsmily_img[10]        msfimg   mapsmilyface_img[10]
  mousacx  the dead word at data 0x1cca0 (nothing references it; see
           ASSEMBLY.md - `int msfimg[11]` would be byte-identical)
  scroffa  screen_offs_adr - GAME1.C called it `plotbase`; this is the symbol
           PLOT.S/ASM2.S .globl as `_scroffa`, so the rename makes the link
           resolve.  scrwoff = the plain window offset it is built from.
  scrflag  screen_flag (GAME1.C's `scr_idx`)
  vshcent/vshalfw/vsskyh/vsfloor/vscellp, vscrwof/popchof/scnotof/hqwoffs,
  plydrcn, dronact, ownnum, protok, scortab, curnots, drangtb, sintab,
  vposy/vposx/vposdir  - all previously vXXXXX placeholders in GAME1.C,
  each confirmed against the disassembly.
Still un-named in M1.C: `p4dc80` and `p49ef0` (two more pointers into the
MIDIMAZE.D8A image set by load_datas); `handle`/`junk` (the VDI workstation
handle and graf_handle's scratch).
CORRECTION to "the strings block ending at 0x1cde6": M1's data ends at
0x1cdf6 - the 15-space literal of midicam_print_current_player was missed.

## MERGE TODOs from the "Block 0x147a8 .. 0x17d2c" section: RESOLVED 2026-09-02
All of them were settled while building `src/AESINIT.C` (0x146d4..0x1719c,
text 0 diffs AND data 0 diffs) — see ASSEMBLY.md for the evidence.

  - `rscobja`: settled on `struct object *rscobja[14]` (the `long rscobja[16]`
    spelling of F14B6E/F1719C/F17264 compiles to identical bytes; 14 is right
    because trindex has 14 trees). Re-verified in AESINIT.C and RSCMISC.C.
  - `rscteam` (0x4dcac), `rscsetn` (0x4dcb4), `rscabou` (0x4dcb8) really ARE
    elements 9/11/12 of that array, but they stay SEPARATE globals: the game
    addresses them absolutely, and keeping them separate is what reproduces the
    bytes. Their ANSI-name comments now start with `= ` so linkcheck stops
    reporting them as a name split.
  - `struct object` with `long ob_spec` and with `char *ob_spec` coexist as two
    struct tags over one identical 24-byte layout (`struct object` /
    `struct objtext` in AESINIT.C). Both codegen shapes preserved, 0 diffs.
  - `tedtext` (F165C0) is `rs_tedi.te_ptext` aliased as a `char *` global at
    data 0x1cf9e; kept as its own declaration, comment prefixed with `= `.
  - `struct PLAYER_DATA`: the `char pad0[24]; int ply_team; char pad26[106];`
    partial form and the full 132-byte form are interchangeable; AESINIT.C uses
    the partial one, RSCFULL.C the full one, both 0 diffs.
  - `srcmfdb`/`dstmfdb`: `struct mfdb` wins over `int srcmfdb[10]`; the
    vro_cpyfm() call then passes `&srcmfdb, &dstmfdb` — identical bytes.
  - `drtypbr[8]` (F15EB8/F165C0) is really `drtypbr[5]` followed by the
    separate global `drnames[3]` (data 0x1e56e / 0x1e582).

### Data addresses named while reproducing the DATA segment
    0x1cdf6 rs_strs   char *rs_strings[106]  — 92 literals + 14 NULL longs
    0x1e47a rs_frstr  struct { int; char *; } [1] = {0}   (dead RCS filler)
    0x1e480 rs_name   char rs_name[] = "RSTEST.RSC"       (dead)
    0x1e48e           master_solo_loop's switch jump table (menu items 16..22)
    0x1ebb2 alrtopf   char * "[3][ |Can't open|maze file][OK]"  (dead; LoadMaze
                      builds its own alert from alrtopn/alrtok instead)
    0x1ec1e mousprm   char mousprm[4] = { 0, 0, 1, 1 }   (Initmous parameters;
                      the per-function files had it as an UNINITIALISED int[4])
NOTE the three loadmaze alert pointers are at 0x1ebb6/0x1ebba/0x1ebbe as this
file already said, but they are preceded by a FOURTH, unreferenced one at
0x1ebb2 — an earlier note put alrtrd at 0x1ebb6 without accounting for it.

### linkcheck.py improvements (2026-09-02)
  - string literals are stripped before the call scan (the compiled-in GEM
    resource contains English text such as "Copyright (c) 1987", which the
    call regex read as a call to `Copyright`);
  - the global-declaration regex is anchored at column 0, so indented LOCAL
    declarations (F0BF4's `spare1`/`spare2`) no longer produce phantom splits.
Result: no unresolved symbols, no global name splits, no 7-char collisions.
