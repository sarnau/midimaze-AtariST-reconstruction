/*
 * PLOT.H -- tables defined by the assembler module PLOT.S.
 *
 * PLOT.S owns the storage (see the .globl block there); C modules that index
 * these tables declare them through this header.
 */
#ifndef PLOT_H
#define PLOT_H

extern long	bwfillp[];	/* bw_fillpattern_table */
extern long	scroffa;	/* screen_offs_adr - a PLOT.S static (bss 0x20230) */

#endif
