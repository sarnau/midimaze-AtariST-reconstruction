/*
 * AESINIT.C -- game text 0x146d4..0x1719c, data 0x1cdf6..0x1ebb0
 *
 * One original compilation unit.  The ANSI reconstruction splits it into
 *	aesinit.c master.c prefdlg.c string.c slave.c midicomm.c
 * but the DATA segment proves they are ONE .c file: master_solo_loop's switch
 * jump table (data 0x1e48e) sits BETWEEN the RSC tables (0x1cdf6..0x1e48c)
 * and the prefdlg tables (0x1e4aa..0x1e58e), and all the string literals of
 * init_aes_window, master_solo_loop and print_playername are collected in ONE
 * block at 0x1e58e..0x1ebb0 -- which also holds, FIRST, the 92 literals of the
 * rs_strings[] initializer at the top of this file.  c168 emits a module's
 * string literals in first-use order at the END of that module's data, so all
 * of these functions must be in the same module.
 *
 * Everything from "rs_" down to rs_name is the compiled-in GEM resource
 * (RSTEST.RSC, 219 objects / 14 trees).  It is byte-for-byte the resource in
 * the shipped binary; the rstest.rsc in the ANSI reference tree is a LATER
 * revision (223 objects / 15 trees) and must not be used.
 */

#include "OSBIND.H"
#include "VDIBIND.H"
#include "RSCDEFS.H"
extern	int	vro_cpyfm();		/* missing from the 1985 VDIBIND.H */
#include "TOSDEFS.H"
#include "M1.H"

/*
 * The same OBJECT, but with ob_spec declared as the char * it really is for
 * the G_STRING/G_BUTTON/G_FBOXTEXT objects the dialog code walks.  The type
 * is load-bearing (it drives the addressing mode), so both spellings have to
 * survive the merge -- as two struct tags over one identical 24-byte layout.
 */

char	*rs_strs[106] = {		/* rs_strings[], data 0x1cdf6 */
	" \016\017 ", " MAZE ", "  About MIDImaze... ", "--------------------",
	"1", "2", "3", "4", "5", "6", " Load... ", " Reset score",
	"-------------", " Play..!", " Quit", "-------------", " Names...",
	"This is a", "SLAVE", "machine.", "Boo-boo:", "The MIDI ring",
	"has timed out.", "Game terminated by the",
	"bozo on the master machine.", "Guru bu-bu:", "(maze too small?)",
	"Mouse control", "selected.", "Joystick control", "selected.", "You are",
	"Number __", "Select Drones:", "Very", "Not so", "Dumb", " Dumb", "Dumb",
	" 0", " 0", " 0", "Plain", "Reload Time:", "Fast", "Slow", "Regen Time:",
	"Slow", "Fast", "Revive:", "Slow", "Fast", "Revive with:", "1 Life",
	"2 Lives", "3 Lives", "00 Machines on-line", "Nah", "Yeah!", "Singles",
	"Teams", "Player # 1", "Player # 2", "Player # 3", "Player # 4",
	"Player # 5", "Player # 6", "Player # 7", "Player # 8", "Player # 9",
	"Player #10", "Player #11", "Player #12", "Player #13", "Player #14",
	"Player #15", "Player #16", "O-Tay!", "Friendly Fire", "The game is",
	"suspended.", "Player #xx", "Name: __________", "nnnnnnnnnn", "OK",
	"MIDIMAZE 1.0", "Copyright (c) 1987", "XANTH F/X",
	"All rights reserved.", "Wow!", "This is a", "MIDICAM", 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
};

TEDINFO		rs_tedi = {		/* rs_tedinfo[0], data 0x1cf9e */
	81L, 82L, 83L,
	3, 6, 2, 4480, 0, -1, 11, 17,
};

OBJECT		rs_obj[219] = {		/* rs_object[], data 0x1cfba */
	{ -1, 1, 5, 25, 0, 0, 0L, 0, 0, 90, 25 },
	{ 5, 2, 2, 20, 0, 0, 4352L, 0, 0, 90, 513 },
	{ 1, 3, 4, 25, 0, 0, 0L, 2, 0, 10, 769 },
	{ 4, -1, -1, 32, 0, 0, 0L, 0, 0, 4, 769 },
	{ 2, -1, -1, 32, 0, 0, 1L, 4, 0, 6, 769 },
	{ 0, 6, 15, 25, 0, 0, 0L, 0, 769, 80, 19 },
	{ 15, 7, 14, 20, 0, 0, 0x00ff1100L, 2, 0, 20, 8 },
	{ 8, -1, -1, 28, 0, 0, 2L, 0, 0, 20, 1 },
	{ 9, -1, -1, 28, 0, 8, 3L, 0, 1, 20, 1 },
	{ 10, -1, -1, 28, 0, 0, 4L, 0, 2, 20, 1 },
	{ 11, -1, -1, 28, 0, 0, 5L, 0, 3, 20, 1 },
	{ 12, -1, -1, 28, 0, 0, 6L, 0, 4, 20, 1 },
	{ 13, -1, -1, 28, 0, 0, 7L, 0, 5, 20, 1 },
	{ 14, -1, -1, 28, 0, 0, 8L, 0, 6, 20, 1 },
	{ 6, -1, -1, 28, 0, 0, 9L, 0, 7, 20, 1 },
	{ 5, 16, 22, 20, 0, 0, 0x00ff1100L, 6, 0, 13, 7 },
	{ 17, -1, -1, 28, 0, 0, 10L, 0, 0, 13, 1 },
	{ 18, -1, -1, 28, 0, 0, 11L, 0, 2, 13, 1 },
	{ 19, -1, -1, 28, 0, 8, 12L, 0, 1, 13, 1 },
	{ 20, -1, -1, 28, 0, 0, 13L, 0, 4, 13, 1 },
	{ 21, -1, -1, 28, 0, 0, 14L, 0, 6, 13, 1 },
	{ 22, -1, -1, 28, 0, 8, 15L, 0, 5, 13, 1 },
	{ 15, -1, -1, 28, 32, 0, 16L, 0, 3, 13, 1 },
	{ -1, 1, 3, 20, 0, 16, 0x00021100L, 0, 0, 12, 5 },
	{ 2, -1, -1, 28, 0, 0, 17L, 1, 1, 9, 1 },
	{ 3, -1, -1, 28, 0, 0, 18L, 3, 2, 5, 1 },
	{ 0, -1, -1, 28, 32, 0, 19L, 2, 3, 8, 1 },
	{ -1, 1, 3, 20, 0, 16, 0x00021100L, 0, 0, 17, 5 },
	{ 2, -1, -1, 28, 0, 0, 20L, 2, 1, 9, 1 },
	{ 3, -1, -1, 28, 0, 0, 21L, 2, 2, 13, 1 },
	{ 0, -1, -1, 28, 32, 0, 22L, 2, 3, 14, 1 },
	{ -1, 1, 2, 20, 0, 16, 0x00021100L, 0, 0, 29, 4 },
	{ 2, -1, -1, 28, 0, 0, 23L, 3, 1, 22, 1 },
	{ 0, -1, -1, 28, 32, 0, 24L, 1, 2, 27, 1 },
	{ -1, 1, 2, 20, 0, 16, 0x00021100L, 0, 0, 19, 4 },
	{ 2, -1, -1, 28, 0, 0, 25L, 3, 1, 267, 1 },
	{ 0, -1, -1, 28, 32, 0, 26L, 1, 2, 785, 257 },
	{ -1, 1, 2, 20, 0, 16, 0x00021100L, 0, 0, 15, 4 },
	{ 2, -1, -1, 28, 0, 0, 27L, 1, 1, 781, 1 },
	{ 0, -1, -1, 28, 32, 0, 28L, 3, 2, 9, 1 },
	{ -1, 1, 2, 20, 0, 16, 0x00021100L, 0, 0, 18, 4 },
	{ 2, -1, -1, 28, 0, 0, 29L, 1, 1, 1040, 1 },
	{ 0, -1, -1, 28, 32, 0, 30L, 5, 2, 9, 1 },
	{ -1, 1, 2, 20, 0, 16, 0x00021100L, 0, 0, 12, 4 },
	{ 2, -1, -1, 28, 0, 0, 31L, 2, 1, 1031, 1 },
	{ 0, -1, -1, 28, 32, 0, 32L, 1, 2, 9, 1 },
	{ -1, 1, 50, 20, 0, 0, 4352L, 0, 0, 1574, 532 },
	{ 46, 2, 2, 25, 0, 0, 0x00fe2100L, 0, 0, 28, 532 },
	{ 1, 3, 45, 25, 0, 8, 0x00021100L, 0, 0, 28, 532 },
	{ 26, 4, 25, 25, 0, 0, 0x02021100L, 1, 779, 26, 8 },
	{ 5, -1, -1, 28, 0, 0, 33L, 6, 1280, 14, 1 },
	{ 6, -1, -1, 28, 0, 0, 34L, 2, 2, 4, 1 },
	{ 7, -1, -1, 28, 0, 0, 35L, 1298, 2, 6, 1 },
	{ 8, -1, -1, 28, 0, 0, 36L, 2, 3, 4, 1 },
	{ 9, -1, -1, 28, 0, 0, 37L, 19, 3, 6, 1 },
	{ 10, -1, -1, 28, 0, 0, 38L, 11, 3, 4, 1 },
	{ 15, 11, 13, 25, 0, 0, 4352L, 2, 516, 4, 3 },
	{ 12, -1, -1, 27, 64, 0, 0x01ff1100L, 0, 0, 4, 1 },
	{ 13, -1, -1, 27, 64, 0, 0x02ff1100L, 0, 2, 4, 1 },
	{ 10, 14, 14, 20, 0, 0, 0x00ff1100L, 0, 1, 4, 1 },
	{ 13, -1, -1, 28, 0, 0, 39L, 1, 0, 2, 1 },
	{ 20, 16, 18, 25, 0, 0, 4352L, 11, 516, 4, 3 },
	{ 17, -1, -1, 27, 64, 0, 0x01ff1100L, 0, 0, 4, 1 },
	{ 18, -1, -1, 27, 64, 0, 0x02ff1100L, 0, 2, 4, 1 },
	{ 15, 19, 19, 20, 0, 0, 0x00ff1100L, 0, 1, 4, 1 },
	{ 18, -1, -1, 28, 0, 0, 40L, 1, 0, 2, 1 },
	{ 25, 21, 23, 25, 0, 0, 4352L, 20, 516, 4, 3 },
	{ 22, -1, -1, 27, 64, 0, 0x01ff1100L, 0, 0, 4, 1 },
	{ 23, -1, -1, 27, 64, 0, 0x02ff1100L, 0, 2, 4, 1 },
	{ 20, 24, 24, 20, 0, 0, 0x00ff1100L, 0, 1, 4, 1 },
	{ 23, -1, -1, 28, 0, 0, 41L, 1, 0, 2, 1 },
	{ 3, -1, -1, 28, 0, 0, 42L, 1034, 2, 5, 1 },
	{ 45, 27, 35, 25, 0, 0, 0x00021100L, 1, 2, 1561, 776 },
	{ 28, -1, -1, 28, 0, 0, 43L, 2, 1, 12, 1 },
	{ 31, 29, 30, 25, 0, 0, 4352L, 15, 1, 10, 1 },
	{ 30, -1, -1, 26, 17, 1, 44L, 0, 0, 4, 1 },
	{ 28, -1, -1, 26, 17, 0, 45L, 261, 0, 4, 1 },
	{ 32, -1, -1, 28, 0, 0, 46L, 3, 2, 11, 1 },
	{ 35, 33, 34, 25, 0, 0, 4352L, 15, 2, 10, 1 },
	{ 34, -1, -1, 26, 17, 0, 47L, 261, 0, 4, 1 },
	{ 32, -1, -1, 26, 17, 1, 48L, 0, 0, 4, 1 },
	{ 26, 36, 41, 25, 0, 0, 4352L, 1, 3, 24, 5 },
	{ 37, -1, -1, 28, 0, 0, 49L, 6, 0, 7, 1 },
	{ 40, 38, 39, 25, 0, 0, 4352L, 14, 0, 10, 1 },
	{ 39, -1, -1, 26, 17, 0, 50L, 261, 0, 4, 1 },
	{ 37, -1, -1, 26, 17, 1, 51L, 0, 0, 4, 1 },
	{ 41, -1, -1, 28, 0, 0, 52L, 7, 2, 12, 1 },
	{ 35, 42, 44, 25, 0, 0, 4352L, 1, 4, 22, 1 },
	{ 43, -1, -1, 26, 17, 0, 53L, 0, 0, 6, 1 },
	{ 44, -1, -1, 26, 17, 1, 54L, 7, 0, 7, 1 },
	{ 41, -1, -1, 26, 17, 0, 55L, 15, 0, 7, 1 },
	{ 2, -1, -1, 26, 1, 0, 56L, 1028, 1536, 19, 1 },
	{ 50, 47, 47, 25, 0, 0, 0x00fe2100L, 1565, 271, 8, 516 },
	{ 46, 48, 49, 25, 0, 8, 0x00011100L, 256, 0, 1799, 516 },
	{ 49, -1, -1, 26, 5, 0, 57L, 1, 1026, 1541, 257 },
	{ 47, -1, -1, 26, 7, 0, 58L, 1792, 1280, 6, 257 },
	{ 0, 51, 51, 25, 0, 0, 0x00fe2100L, 285, 1034, 1289, 1539 },
	{ 50, 52, 52, 25, 0, 8, 0x00011100L, 256, 0, 1033, 1539 },
	{ 51, 53, 54, 25, 0, 0, 4352L, 1280, 1024, 264, 1282 },
	{ 54, -1, -1, 26, 17, 1, 59L, 256, 256, 8, 1 },
	{ 52, -1, -1, 26, 113, 0, 60L, 256, 1281, 8, 1 },
	{ -1, 1, 102, 20, 0, 0, 0x00011100L, 0, 0, 18, 22 },
	{ 26, 2, 20, 20, 0, 0, 4352L, 1, 1, 16, 4 },
	{ 8, 3, 7, 25, 0, 0, 4352L, 0, 0, 783, 1 },
	{ 4, -1, -1, 28, 0, 0, 61L, 0, 0, 10, 1 },
	{ 5, -1, -1, 20, 17, 1, 0x00029100L, 11, 0, 1, 1 },
	{ 6, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 7, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 2, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 14, 9, 13, 25, 0, 0, 4352L, 0, 1, 15, 1 },
	{ 10, -1, -1, 28, 0, 0, 62L, 0, 0, 10, 1 },
	{ 11, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 12, -1, -1, 20, 17, 1, 0x00026100L, 268, 0, 1, 1 },
	{ 13, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 8, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 20, 15, 19, 25, 0, 0, 4352L, 0, 2, 15, 1 },
	{ 16, -1, -1, 28, 0, 0, 63L, 0, 0, 10, 1 },
	{ 17, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 18, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 19, -1, -1, 20, 17, 1, 0x0002a100L, 525, 0, 1, 1 },
	{ 14, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 1, 21, 25, 25, 0, 0, 4352L, 0, 3, 15, 1 },
	{ 22, -1, -1, 28, 0, 0, 64L, 0, 0, 10, 1 },
	{ 23, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 24, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 25, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 20, -1, -1, 20, 17, 1, 0x0002f100L, 782, 0, 1, 1 },
	{ 51, 27, 45, 20, 0, 0, 4352L, 1, 5, 16, 4 },
	{ 33, 28, 32, 25, 0, 0, 4352L, 0, 0, 15, 1 },
	{ 29, -1, -1, 28, 0, 0, 65L, 0, 0, 10, 1 },
	{ 30, -1, -1, 20, 17, 1, 0x00029100L, 11, 0, 1, 1 },
	{ 31, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 32, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 27, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 39, 34, 38, 25, 0, 0, 4352L, 0, 1, 783, 1 },
	{ 35, -1, -1, 28, 0, 0, 66L, 0, 0, 10, 1 },
	{ 36, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 37, -1, -1, 20, 17, 1, 0x00026100L, 268, 0, 1, 1 },
	{ 38, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 33, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 45, 40, 44, 25, 0, 0, 4352L, 0, 2, 783, 1 },
	{ 41, -1, -1, 28, 0, 0, 67L, 0, 0, 10, 1 },
	{ 42, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 43, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 44, -1, -1, 20, 17, 1, 0x0002a100L, 525, 0, 1, 1 },
	{ 39, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 26, 46, 50, 25, 0, 0, 4352L, 0, 3, 783, 1 },
	{ 47, -1, -1, 28, 0, 0, 68L, 0, 0, 10, 1 },
	{ 48, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 49, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 50, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 45, -1, -1, 20, 17, 1, 0x0002f100L, 782, 0, 1, 1 },
	{ 76, 52, 70, 20, 0, 0, 4352L, 1, 9, 16, 4 },
	{ 58, 53, 57, 25, 0, 0, 4352L, 0, 0, 783, 1 },
	{ 54, -1, -1, 28, 0, 0, 69L, 0, 0, 10, 1 },
	{ 55, -1, -1, 20, 17, 1, 0x00029100L, 11, 0, 1, 1 },
	{ 56, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 57, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 52, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 64, 59, 63, 25, 0, 0, 4352L, 0, 1, 783, 1 },
	{ 60, -1, -1, 28, 0, 0, 70L, 0, 0, 10, 1 },
	{ 61, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 62, -1, -1, 20, 17, 1, 0x00026100L, 268, 0, 1, 1 },
	{ 63, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 58, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 70, 65, 69, 25, 0, 0, 4352L, 0, 2, 783, 1 },
	{ 66, -1, -1, 28, 0, 0, 71L, 0, 0, 10, 1 },
	{ 67, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 68, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 69, -1, -1, 20, 17, 1, 0x0002a100L, 525, 0, 1, 1 },
	{ 64, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 51, 71, 75, 25, 0, 0, 4352L, 0, 3, 783, 1 },
	{ 72, -1, -1, 28, 0, 0, 72L, 0, 0, 10, 1 },
	{ 73, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 74, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 75, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 70, -1, -1, 20, 17, 1, 0x0002f100L, 782, 0, 1, 1 },
	{ 101, 77, 95, 20, 0, 0, 4352L, 1, 13, 16, 4 },
	{ 83, 78, 82, 25, 0, 0, 4352L, 0, 0, 783, 1 },
	{ 79, -1, -1, 28, 0, 0, 73L, 0, 0, 10, 1 },
	{ 80, -1, -1, 20, 17, 1, 0x00029100L, 11, 0, 1, 1 },
	{ 81, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 82, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 77, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 89, 84, 88, 25, 0, 0, 4352L, 0, 1, 783, 1 },
	{ 85, -1, -1, 28, 0, 0, 74L, 0, 0, 10, 1 },
	{ 86, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 87, -1, -1, 20, 17, 1, 0x00026100L, 268, 0, 1, 1 },
	{ 88, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 83, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 95, 90, 94, 25, 0, 0, 4352L, 0, 2, 783, 1 },
	{ 91, -1, -1, 28, 0, 0, 75L, 0, 0, 10, 1 },
	{ 92, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 93, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 94, -1, -1, 20, 17, 1, 0x0002a100L, 525, 0, 1, 1 },
	{ 89, -1, -1, 20, 17, 0, 0x0002f100L, 782, 0, 1, 1 },
	{ 76, 96, 100, 25, 0, 0, 4352L, 0, 3, 783, 1 },
	{ 97, -1, -1, 28, 0, 0, 76L, 0, 0, 10, 1 },
	{ 98, -1, -1, 20, 17, 0, 0x00029100L, 11, 0, 1, 1 },
	{ 99, -1, -1, 20, 17, 0, 0x00026100L, 268, 0, 1, 1 },
	{ 100, -1, -1, 20, 17, 0, 0x0002a100L, 525, 0, 1, 1 },
	{ 95, -1, -1, 20, 17, 1, 0x0002f100L, 782, 0, 1, 1 },
	{ 102, -1, -1, 26, 7, 0, 77L, 5, 20, 8, 1 },
	{ 0, -1, -1, 26, 33, 0, 78L, 2, 18, 13, 1 },
	{ -1, 1, 2, 20, 0, 16, 0x00021100L, 0, 0, 14, 4 },
	{ 2, -1, -1, 28, 0, 0, 79L, 1, 1, 11, 257 },
	{ 0, -1, -1, 28, 32, 0, 80L, 2, 2, 10, 1 },
	{ -1, 1, 2, 20, 0, 16, 0x00021100L, 0, 0, 21, 5 },
	{ 2, -1, -1, 30, 8, 0, 0L, 2, 1, 17, 1 },
	{ 0, -1, -1, 26, 39, 0, 84L, 16, 3, 3, 1 },
	{ -1, 1, 5, 20, 0, 16, 0x00021100L, 0, 0, 27, 8 },
	{ 2, -1, -1, 28, 0, 0, 85L, 7, 1, 12, 1 },
	{ 3, -1, -1, 28, 0, 0, 86L, 4, 2, 18, 1 },
	{ 4, -1, -1, 28, 0, 0, 87L, 9, 3, 9, 1 },
	{ 5, -1, -1, 28, 0, 0, 88L, 3, 4, 20, 1 },
	{ 0, -1, -1, 26, 39, 0, 89L, 11, 6, 5, 1 },
	{ -1, 1, 2, 20, 0, 16, 0x00021100L, 0, 0, 13, 4 },
	{ 2, -1, -1, 28, 0, 0, 90L, 2, 1, 9, 1 },
	{ 0, -1, -1, 28, 32, 0, 91L, 3, 2, 7, 1 },
};

long	rs_trin[14] = {			/* rs_trindex[], data 0x1e442 */
	0, 23, 27, 31, 34, 37, 40, 43, 46, 101, 204, 207, 210, 216
};

/*
 * The RCS-generated tail: an all-zero { int; char *; } record (rs_frstr) and
 * the name of the resource file it came from.  Neither is referenced by any
 * code -- they are dead data 0x1e47a..0x1e48c in the shipped binary.
 */
struct rs_free {
	int	junko;
	char	*string;
};
struct rs_free	rs_frstr[1] = { 0 };	/* data 0x1e47a */
char	rs_name[] = "RSTEST.RSC";	/* data 0x1e480 */

int	mazldfl = 0;		/* maze_loaded_flag, data 0x1e48c */

/* ---- uninitialised globals (.bss); order is irrelevant there ---- */
static char	*strdrnm;	/* str_drone_name,   bss 0x1f59c */
static char	*plynmst;	/* playerNameStrPtr, bss 0x1f5a0 */

/* ================= F146D4 (game text 0x146d4) ================= */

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

/* ================= F147A8 (game text 0x147a8) ================= */

initaes()			/* init_aes_window */
{
	int	obj;
	int	index;

	rs_obj[6].ob_x--;	/* fix the position of the Atari menu title box */
	index = 0;
	rsctref = rs_obj;	/* unused */
	/* fix the whole resource tree */
	for (obj = 0; obj < 219; obj++) {
		rsrc_obfix(rs_obj, obj);
		if (rs_obj[obj].ob_type == 32		/* G_TITLE */
		    || rs_obj[obj].ob_type == 28	/* G_STRING */
		    || rs_obj[obj].ob_type == 26)	/* G_BUTTON */
			rs_obj[obj].ob_spec = (long) rs_strs[index++];
		else if (rs_obj[obj].ob_type == 30)	/* G_FBOXTEXT */
			index += 3;	/* that is set up further down */
	}
	/* generate an address table for all used trees */
	for (obj = 0; obj < 14; obj++)
		rscoa[obj] = &rs_obj[rs_trin[obj]];
	/* the background of the play dialog is transparent */
	rscoa[RSCTREE_PLAY_DIALOG]->ob_type = G_IBOX;
	/* set up the TEDINFO for the set-name dialog */
	rscoa[RSCTREE_SET_NAME][SET_NAME_PLAYER].ob_spec = (long) &rs_tedi;
	rs_tedi.te_ptext = rs_strs[rs_tedi.te_ptext];
	rs_tedi.te_ptmplt = rs_strs[rs_tedi.te_ptmplt];
	rs_tedi.te_pvalid = rs_strs[rs_tedi.te_pvalid];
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

/* ================= F14B3E (game text 0x14b3e) ================= */

exitaes()			/* exit_aes_window */
{
	wind_close(windhab);
	wind_delete(windhab);
	/* hide the menu bar */
	menu_bar(rscoa[RSCTREE_MENU], 0);
}

/* ================= F14B6E (game text 0x14b6e) ================= */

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
	reloadp = 10;			/* TIME_RELOAD_FAST */
	regenth = 100;			/* TIME_REGEN_FAST */
	reviver = 50;			/* TIME_REVIVE_FAST */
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
		if (which_events & 1) {			/* MU_KEYBD */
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
				returnCode = 3;		/* DISPATCH_AUTOMATIC */
				dontExitLoop = 0;
			} else if (key_code == 2079) {	/* ALT-S */
				returnCode = 1;		/* DISPATCH_SLAVE */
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
							Bconout(MIDI, 133);	/* MIDI_ABOUT */
							getmidi(20);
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
							Bconout(MIDI, 129);	/* MIDI_RESET_SCORE */
							getmidi(20);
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
							Bconout(MIDI, 134);	/* MIDI_NAME_DIALOG */
							if ((midiByte = getmidi(20)) < 0) {
ringerr:
								form_alert(1, "[1][ |MIDI ring|boo-boo][Oh no!]");
								break;
							}
							Bconout(MIDI, 1);
							if ((midiByte = getmidi(20)) < 0)
								goto ringerr;
							Bconout(MIDI, machoaa = midiByte);
							if (getmidi(20) < 0)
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
						wind_update(1);		/* BEG_UPDATE */
						if (mazldfl == 0) {
							form_alert(1, "[3][ |Please load|a maze first][OK]");
							break;
						}
						if (isSolo == 0) {
							while (Bconstat(MIDI))
								Bconin(MIDI) & 255;
							/* count the machines online */
							Bconout(MIDI, 128);	/* MIDI_COUNT_PLAYERS */
							if ((midiByte = getmidi(20)) < 0) {
midierr:
								form_alert(1, "[1][ |MIDI ring|boo-boo][Oh no!]");
								break;
							}
							/* we are the first machine, everybody increments it */
							Bconout(MIDI, 1);
							if ((midiByte = getmidi(20)) < 0)
								goto midierr;
							/* echo the final number to everybody */
							Bconout(MIDI, machoaa = midiByte);
							/* ...and ignore it when it comes back */
							if (getmidi(20) < 0)
								goto midierr;
							if (machoaa > 16) {
								form_alert(1, "[3][ |Too many|machines|on-line!][Oops]");
								break;
							}
						} else
							machoaa = 1;
						prefReturnCode = dopref(rscoa[RSCTREE_PLAY_DIALOG], 16 - machoaa, drontv);
						wind_update(0);		/* END_UPDATE */
						menu_tnormal(rscoa[RSCTREE_MENU], TITLE_MAZE, 1);
						graf_mouse(M_OFF, 0L);
						redrwbg(windhab);
						if (isSolo == 0) {
							Bconout(MIDI, 128);
							if ((midiByte = getmidi(20)) < 0)
								goto midierr;
						}
						if (prefReturnCode < 0) {
							graf_mouse(M_ON, 0L);
							break;
						}
						if (isSolo == 0) {
							Bconout(MIDI, 132);	/* MIDI_START_GAME */
							if (getmidi(20) < 0)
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
						returnCode = -1;	/* DISPATCH_QUIT */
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

/* ================= F156DE (game text 0x156de) ================= */

rscfrev(tree)			/* rsc_flags_revive */
OBJECT *tree;
{
	int	i, j;

	/* set the buttons for the revive time (Fast/Slow) */
	if (reviver == 50) {		/* TIME_REVIVE_FAST */
		i = 39;			/* REVIVE_FAST */
		j = 38;			/* REVIVE_SLOW */
	} else {
		i = 38;
		j = 39;
	}
	tree[i].ob_state |= 1;		/* SELECTED */
	tree[j].ob_state &= ~1;
	/* set the 3 buttons for the revive lives (1,2,3) */
	for (i = 0; i < 3; i++) {
		if (i + 1 == revivf)
			tree[revlivi[i]].ob_state |= 1;
		else
			tree[revlivi[i]].ob_state &= ~1;
	}
}

/* ================= F1579E (game text 0x1579e) ================= */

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
	if (reloadp == 10) {		/* TIME_RELOAD_FAST */
		i = 29;			/* RELOAD_FAST */
		j = 30;			/* RELOAD_SLOW */
	} else {
		i = 30;
		j = 29;
	}
	tree[i].ob_state |= 1;		/* SELECTED */
	tree[j].ob_state &= ~1;
	/* set the buttons for the regen time (Fast/Slow) */
	if (regenth == 100) {		/* TIME_REGEN_FAST */
		i = 34;			/* REGEN_FAST */
		j = 33;			/* REGEN_SLOW */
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
		if (obj_index == 54) {		/* PREF_TEAMS */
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
	if (tree[42].ob_state & 1)		/* PREF_1LIFE */
		revivf = 1;
	else if (tree[43].ob_state & 1)		/* PREF_2LIVES */
		revivf = 2;
	else
		revivf = 3;
	/* return the number of drones requested per type */
	for (i = 0; i < 3; i++)
		droneCountPtr[i] = rscdron[i];
	return(0);
}

/* ================= F15EB8 (game text 0x15eb8) ================= */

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

/* ================= F15F88 (game text 0x15f88) ================= */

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

/* ================= F15FAE (game text 0x15fae) ================= */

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
					returnCode = -1;	/* DISPATCH_QUIT */
					dontExitLoop = 0;
					break;
				} else if (key_code == 2067) {	/* ALT-R */
					returnCode = 3;		/* DISPATCH_AUTOMATIC */
					dontExitLoop = 0;
					break;
				} else if (key_code == 2079) {	/* ALT-S */
					returnCode = 2;		/* DISPATCH_SOLO */
					dontExitLoop = 0;
					break;
				} else if (key_code == 2094) {	/* ALT-C */
					returnCode = 4;		/* DISPATCH_MIDICAM */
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
			if ((midiByte = getmidi(20)) < 0)
				continue;
			if (usrmci) {
				Bconout(MIDI, midiByte);
				mcamplc = midiByte - 1;
			} else {
				/* store our own number, send a new one on */
				Bconout(MIDI, (ownnume = midiByte) + 1);
			}
			if ((midiByte = getmidi(20)) < 0)
				continue;
			Bconout(MIDI, machoaa = midiByte);
			Bconin(MIDI) & 255;		/* ignore the byte */
			Bconout(MIDI, 128);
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
			if ((midiByte = getmidi(20)) < 0)
				continue;
			if (usrmci) {
				Bconout(MIDI, midiByte);
				mcamplc = midiByte - 1;
			} else {
				Bconout(MIDI, (ownnume = midiByte) + 1);
			}
			if ((midiByte = getmidi(20)) < 0)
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

/* ================= F165C0 (game text 0x165c0) ================= */

plynmed(isSolo)			/* playername_edit_dialog */
int isSolo;
{
	int	i, spare, fo_cx, fo_cy, fo_cw, fo_ch;

	plynmst = (char *) rsctev[rscplyn[ownnume]].ob_spec;
	strcpsd(plynmst, rs_tedi.te_ptext);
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
	strcpsd(rs_tedi.te_ptext, plynmst);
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

/* ================= F1680E (game text 0x1680e) ================= */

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
			do {
				name[(long) j] = getmidi(20);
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
				name[(long) j] = getmidi(20);
				if (name[(long) j] < 0)
					return(-1);
			} while (name[(long) j++]);
		} while (i != ownnume);
	}
}

/* ================= F169D2 (game text 0x169d2) ================= */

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

/* ================= F16AEC (game text 0x16aec) ================= */

snddats()			/* send_datas */
{
	int	i, mazeSizeInBytes, midiByte;

	/* remove all pending MIDI bytes */
	while (Bconstat(MIDI))
		Bconin(MIDI) & 255;
	/* package start */
	Bconout(MIDI, 131);	/* MIDI_SEND_DATA */
	midiByte = getmidi(20);
	if (midiByte < 0)
		return(-1);
	if (midiByte != 131)
		return(-1);
	/* send all player names */
	midsndn();		/* midi_send_playernames() */
	/* size of the maze */
	Bconout(MIDI, mazesab);
	mazesab = getmidi(20);
	if (mazesab < 0)
		return(-1);
	/* several preferences */
	Bconout(MIDI, reloadp);
	reloadp = getmidi(20);
	if (reloadp < 0)
		return(-1);
	Bconout(MIDI, regenth);
	regenth = getmidi(20);
	if (regenth < 0)
		return(-1);
	Bconout(MIDI, reviver);
	reviver = getmidi(20);
	if (reviver < 0)
		return(-1);
	Bconout(MIDI, revivf);
	revivf = getmidi(20);
	if (revivf < 0)
		return(-1);
	/* number of drones per type */
	Bconout(MIDI, drontv[0]);
	midiByte = getmidi(20);
	if (midiByte < 0)
		return(-1);
	Bconout(MIDI, drontv[1]);
	midiByte = getmidi(20);
	if (midiByte < 0)
		return(-1);
	Bconout(MIDI, drontv[2]);
	midiByte = getmidi(20);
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
			midiByte = getmidi(20);
		if (midiByte < 0)
			return(-1);
	}
	for (i = 0; i < 50; i++)
		midiByte = getmidi(20);
	if (midiByte < 0)
		return(-1);
	/* team configuration */
	Bconout(MIDI, teamflj);
	for (i = 0; i < 16; i++)
		Bconout(MIDI, plydaar[i].ply_team);
	for (i = 0; i <= 16; i++)
		midiByte = getmidi(20);
	if (midiByte < 0)
		return(-1);
	Bconout(MIDI, frndfy);
	frndfy = getmidi(20);
	if (frndfy < 0)
		return(-1);
	return(0);
}

/* ================= F16E5A (game text 0x16e5a) ================= */

rcvdats()			/* receive_datas */
{
	int	i;
	int	mazeSizeInBytes;
	int	midiByte;

	/* expect a package start */
	midiByte = getmidi(20);
	if (midiByte < 0)
		return(-1);
	if (midiByte != 131)		/* MIDI_SEND_DATA */
		return(-1);
	Bconout(MIDI, 131);
	/* forward the player names */
	midsndn();			/* midi_send_playernames() */
	/* the maze size */
	mazesab = getmidi(20);
	if (mazesab < 0)
		return(-1);
	Bconout(MIDI, mazesab);
	/* several preferences */
	reloadp = getmidi(20);
	if (reloadp < 0)
		return(-1);
	Bconout(MIDI, reloadp);
	regenth = getmidi(20);
	if (regenth < 0)
		return(-1);
	Bconout(MIDI, regenth);
	reviver = getmidi(20);
	if (reviver < 0)
		return(-1);
	Bconout(MIDI, reviver);
	revivf = getmidi(20);
	if (revivf < 0)
		return(-1);
	Bconout(MIDI, revivf);
	/* number of drones per type */
	drontv[0] = getmidi(20);
	if (drontv[0] < 0)
		return(-1);
	Bconout(MIDI, drontv[0]);
	drontv[1] = getmidi(20);
	if (drontv[1] < 0)
		return(-1);
	Bconout(MIDI, drontv[1]);
	drontv[2] = getmidi(20);
	if (drontv[2] < 0)
		return(-1);
	Bconout(MIDI, drontv[2]);
	/* transmit all maze bytes */
	mazeSizeInBytes = 4096;
	for (i = 0; i < mazeSizeInBytes; i++) {
		midiByte = getmidi(20);
		if (midiByte < 0)
			return(-1);
		Bconout(MIDI, midiByte);
		mazedx[i] = midiByte;
	}
	/* team configuration */
	teamflj = getmidi(20);
	if (teamflj < 0)
		return(-1);
	Bconout(MIDI, teamflj);
	for (i = 0; i < 16; i++) {
		plydaar[i].ply_team = getmidi(20);
		if (plydaar[i].ply_team < 0)
			return(-1);
		Bconout(MIDI, plydaar[i].ply_team);
	}
	frndfy = getmidi(20);
	if (frndfy < 0)
		return(-1);
	Bconout(MIDI, frndfy);
	return(0);
}
