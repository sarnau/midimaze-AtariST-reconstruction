# Bugs in MIDI Maze

Defects in the **original 1987 game**, found while reconstructing it. None of
them is fixed here: this tree exists to rebuild `MIDIMAZE.PRG` byte for byte,
so every one is reproduced exactly as it shipped. Each is annotated at its site
in the source; this file is the index.

Addresses are into the game's text segment, so they can be checked against a
disassembly of the shipped binary.

Two of these (the MIDI timeout and the umlaut abort) are player-visible and
were reported by people who played the game in 1987.

---

## 1. The MIDI-ring timeout — `sub_read_vbclock`

`src/M1.C`, `sub_rdvb()`, game text **0x4a** (used by `getmidi()` at 0x7e)

```c
vbclkret = *((int *) 0x464);        /* 16 bits */
```

The VBL clock is a **32-bit** counter at `0x462`; `0x464` is its low word. The
timeout in `getmidi()` then does

```c
miditmo = rdvbclk() + t;
if (!((rdvbclk() - miditmo) & 0x8000))   /* sign of a 16-bit difference */
    return(-1);
```

Every 65536 VBLs — about **18 minutes** at 60 Hz — the low word wraps, the
16-bit difference changes sign at the wrong moment and the timeout fires
immediately. A MIDI ring that had been running fine drops for no reason.

This is the infamous MIDI-ring timeout. Reading the long at `0x462` fixes it,
which is what the ANSI reference tree does under `BUGFIX_MIDI_TIMEOUT`.

**Effect:** player-visible. Random ring drops in long sessions.

---

## 2. An umlaut in a player name kills the name exchange

`src/AESINIT.C`, `midsndn()`, game text **0x1680e**

```c
name[j] = getmidi(20);
if (name[j] < 0)        /* meant to catch a timeout */
    return(-1);
```

`getmidi()` returns the byte in 0..255, or −1 on timeout. The result is stored
in a **signed char** and *then* tested, so any character above 127 — ä, ö, ü,
é, anything 8-bit — is indistinguishable from a timeout and aborts the whole
ring's name exchange.

The fix is one temporary: take the result in an `int`, test that, and only then
store the byte.

**Effect:** player-visible. A player naming themselves "Jörg" breaks name
exchange for everyone.

---

## 3. Division by zero on a horizontal wall

`src/DRAW3D.C`, `drwwall()`, game text **0x19ee2**

```c
slope = ((x2 - x1) << 4) / (h2 - h1);
```

A wall seen exactly edge-on has `h2 == h1`, so this divides by zero. The 68000
traps it and TOS's handler simply returns, leaving the quotient undefined —
harmless on an Atari ST, which is presumably why it was never noticed.

It is *not* harmless anywhere that faults on integer division by zero, which is
why the reference tree guards it with `if (h2 == h1) return;`.

**Effect:** none on real hardware; a crash on a port.

---

## 4. The player-collision push is unstable

`src/GAMELOGI.C`, `moveply()`, game text **0x1a792**

When two players overlap, the code pushes them apart by the overlap distance.
Two problems:

* The push is applied without checking where the player lands, so it can shove
  someone **into a neighbouring maze field** — including a closed box.
* A player who did not move at all can be pushed by one who did.

The function itself acknowledges the first: it ends with an "emergency check"
that counts the walls around the player and, if all four are walls, teleports
them somewhere else in the maze via `huntpos()`. Legitimate movement cannot put
a player inside a wall, so that check exists **only** to undo this bug.

**Effect:** player-visible. Occasional teleports after a collision.

---

## 5. A drone can pick another drone as its target

`src/DRONE.C`, `drstand()`, game text **0x8734**

```c
if (plydaar[player].ply_hitflag
    && (plydaar[gunman].dr_type != DRONE_NINJA ||
        plydaar[gunman].dr_type != DRONE_STANDARD))
```

The comment above it says *"only humans will be a target"*, so the intent is
"the gunman is not a ninja **and** not a standard drone". Written with `||` the
condition can never be false — a value cannot equal both constants — so the
guard collapses to just `ply_hitflag`.

A standard drone shot by another drone therefore adopts that drone as its
target, which the surrounding code was explicitly written to prevent.

**Effect:** drones fight each other instead of hunting players.

---

## 6. Target test runs before the "no target" test

`src/DRONE.C`, `dracton()`, game text **0x4c42**

The code dereferences `plydaar[target_player]` before checking whether
`target_player` is −1. On an Atari ST index −1 merely reads the 132 bytes in
front of the array, so it produces a junk comparison rather than a fault.

**Effect:** harmless on an ST, a wild read anywhere else.

---

## 7. Duplicated branch with an impossible index

`src/DRONE.C`, `drninja()`, game text **0x6400**

Two arms of the same `if`/`else` contain identical code, but the `else` arm is
reached only when `dr_fieldIndex == 0`, so its `fieldIndex - 1` is **−1**. The
copied block was evidently never adjusted for the branch it was pasted into.

**Effect:** reads `dr_dir[-1]` / `dr_field[-1]`, i.e. neighbouring fields of the
same player record.

---

# Latent — wrong as written, harmless as used

These are not misbehaving in the shipped game, but only because of a property
of the data that nothing enforces. They are the ones to look at first if the
game is ever ported or extended.

## 8. Enemy list scanned with the wrong index

`src/DRONE.C`, `dracton()`, game text **0x4c42**

```c
for (i = 0; plydaar[player].dr_humanEnemies[i] != -1; i++) {
    if (plydaar[i].ply_lives > 0 …)                  /* indexes by POSITION */
        plydaar[player].dr_currentTarget =
            plydaar[player].dr_humanEnemies[i];       /* assigns the VALUE */
```

The loop tests player `i` but assigns enemy-list entry `i`. Those are only the
same thing while the list is the identity map — which it is, because the solo
setup fills it as `humanSoloPlayerList[j] = j`, and this branch is guarded by
`!teamflj`. Change how the list is built and the scan starts testing the wrong
player.

## 9. Terminator written at a stale index for target drones

`src/DRONE.C`, `drsetup()`, game text **0x40f8**

The `-1` terminator is written **outside** the `if` that fills the list, so for
a `DRONE_TARGET` (which never gets a list) it lands at whatever index the
previous drone's fill loop left behind. The slots before it keep their zeroed
bss contents, so such a drone reads as having a list of "player 0" repeated.

Target drones never fire, so nothing acts on it. `team0Index` is zeroed before
the loop, so the first drone is well defined.

## 10. Storage aliased across separately declared variables

Two places write past a variable into the one the linker happened to put next:

* `mousehh` is one word, but `RSCMAZE.C` writes `mousehh[0..2]` — reaching
  `mousedl` (bss 0x49e3a) and `mousedm` (0x49e3c), which is exactly the 3-word
  IKBD mouse packet. Deliberate, and it works.
* `rscoa` reserves 9 pointers, but `initrsc()` fills 14. Entries 9, 11 and 12
  land on `rsctev`, `rscsb` and `rscaboc` (bss 0x4dcac, 0x4dcb4, 0x4dcb8) —
  the three trees that also have their own names. Again deliberate.

Both depend on bss commons landing adjacently in a particular order. LINK68
places commons through a **name hash**, not declaration order, so this is a
property of the link, not of the source. See `src/BSS.NOTES`.

---

# Not bugs

Things that look wrong and are not:

* `rs_object[6].ob_x--` in `initrsc()` — a deliberate one-pixel nudge of the
  Atari menu title box.
* `mazedx` indexed as `mazedx[(y << 6) + (long) x]` rather than `[y][x]` — the
  cast is load-bearing; see the comment above `getmazd()` in `src/RSCMAZE.C`.
* The many `unused_N` locals — the original allocated stack slots it never
  used, and they must stay to keep the frame layout.
* `delay_unused()` in `src/ASM2.S` — dead code in the shipped binary.
* `alrtopf` / `alrtrd` in `src/RSCMAZE.C` — dead data; `loadmaz()` builds its
  "can't open" alert from `alrtopn`/`alrtok` instead.
