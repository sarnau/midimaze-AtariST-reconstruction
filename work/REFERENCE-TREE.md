# Using the ANSI-C reference tree

`~/Desktop/TEMP/src` is a hand-authored ANSI-C reconstruction of MIDI Maze.  It
is where the names, structures and much of the commentary in this source came
from -- but it describes the GAME, not this BINARY, and the two disagree in
places that matter.  This is what it may and may not be trusted for.

The per-block progress log that made up most of this file is in git history.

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
(see LAYOUT.md) — use the ANSI grouping as a strong hypothesis, the data as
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

## The reference tree's rstest.rsc was a LATER revision (now fixed)

It carried 223 objects / 15 trees against the shipped 219 / 14, an extra
"Compiled by Alcyon" line in the About box, menu entries one character wider,
and -- the dangerous part -- the Names and Quit menu items SWAPPED.  Building
against its rstest.h would have wired both menu handlers to the wrong item.

That folder has since been regenerated from the binary (see ../RSC/mkrsc.py and
its README), so the .rsc, .rsh, .h and .rsm there now describe the shipped
resource.  src/RSTEST.RSH and src/RSTEST.H are the exports actually compiled in.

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

