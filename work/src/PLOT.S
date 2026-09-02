* MIDI Maze - BLIT_BW.C / DRAW_BW.C / CALC_TAB.C (hand-written assembler).
* Covers game text 0x1b4ce .. 0x1b930.
*
* The b/w screen is a 640x400x1 bitmap, 80 bytes per line, addressed through
* _scroffa (screen_offs_adr).  Shapes and filled areas are drawn "double":
* one source line covers two screen lines with a dither pattern, which gives
* the same proportions as the 320x200x4 colour screen.
*
* _mult80  (bss 0x1ff10) - mult_bw_tab:    y -> byte offset, stride 80  (400)
* _mult160 (bss 0x1fd10) - mult_color_tab: y -> byte offset, stride 160 (256)
* _bwfillp (data 0x1f108) - bw_fillpattern_table[19], 5 words of dither each
* _bmaskdn (data 0x1efea) - bmask_allDown[16],  left-edge masks  (x & 15)
* _bmaskup (data 0x1f00a) - bmask_allUp[16],    right-edge masks (x & 15)
* _bmasksb (data 0x1f02a) - bmask_singlebit[16], single pixel masks

	.globl	_bldshbw		| blit_draw_shape_bw
	.globl	_mulsdiv		| muls_divs
	.globl	_calccmt		| calc_color_mult_tab
	.globl	_calcbmt		| calc_bw_mult_tab
	.globl	_bldhlbw		| blit_draw_hline_bw
	.globl	_bldhlbd		| blit_draw_hline_bw_double
	.globl	_bldvlbw		| blit_draw_vline_bw
	.globl	_blfbxbw		| blit_fill_box_bw
	.globl	_blfbxbd		| blit_fill_box_bw_double
	.globl	_blclrbw		| blit_clear_window_bw
	.globl	_scroffa		| screen_offs_adr
	.globl	_mult160		| mult_color_tab  (mult160table)
	.globl	_mult80			| mult_bw_tab     (mult80table)
	.globl	_bwfillp		| bw_fillpattern_table
	.globl	_bmaskdn		| bmask_allDown
	.globl	_bmaskup		| bmask_allUp

	.text

*
* blit_draw_shape_bw(x, y, imageMask, widthInWords, halfHeight, ditherTable)
*
* The imageMask points _behind_ the last line, because shapes are drawn from
* the last line up.  A b/w image has twice the horizontal pixels but the same
* vertical ones, so every source line is drawn dithered into two screen lines.
*
_bldshbw:
	link	a6,#-2
	movem.l	d3-d7,-(sp)
	move.l	_scroffa,a0
	move	10(a6),d2		| y
	add	d2,d2
	move	d2,-2(a6)
	lea	_mult80,a2
	move	0(a2,d2.w),d2
	lea	0(a0,d2.w),a1		| scrPtr
	move.l	20(a6),a2		| ditherTable
	move.l	12(a6),a0		| imageMask
	move	18(a6),d5		| halfHeight
	subq	#1,d5
	move	8(a6),d2		| x
	move	d2,d4
	andi	#15,d2			| pixelBitOffset
	asr	#4,d4
	add	16(a6),d4		| + widthInWords
	add	d4,d4
	move	d4,8(a6)		| xWordOffset
	subq	#1,16(a6)
	cmp	#8,d2
	bgt	bsbw_big
bsbw_row:
	move	8(a6),d4		| xoffs
	move	16(a6),d3		| width
	move	-2(a6),d6
	andi	#6,d6
	move	2(a2,d6.w),d7		| ditherOne  = ditherTable[(y&3)+1]
	move	0(a2,d6.w),d6		| ditherTwo  = ditherTable[(y&3)+0]
	move	d5,-(sp)
	clr	d1			| imageMaskLeftoverBits
bsbw_wrd:
	move	-(a0),d0
	swap	d0
	move	d1,d0
	lsr.l	d2,d0
	bsr	bsbw_blt
	subq	#2,d4
	move	(a0),d1
	dbf	d3,bsbw_wrd
	lsr	d2,d1
	move	d1,d0
	bsr	bsbw_blt
	subq	#2,d4
	sub.w	#160,a1			| up by two b/w lines
	subq	#4,-2(a6)		| y -= 2
	move	(sp)+,d5
	dbf	d5,bsbw_row
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

* pixelBitOffset > 8: shift left by 16-n instead
bsbw_big:
	neg	d2
	add	#16,d2
bsbw_brw:
	move	8(a6),d4
	move	16(a6),d3
	move	-2(a6),d6
	andi	#6,d6
	move	2(a2,d6.w),d7
	move	0(a2,d6.w),d6
	move	d5,-(sp)
	clr.l	d0
	clr	d1
bsbw_bwd:
	move	-(a0),d0
	asl.l	d2,d0
	or	d1,d0
	bsr	bsbw_blt
	clr	d0
	swap	d0
	move	d0,d1
	subq	#2,d4
	dbf	d3,bsbw_bwd
	move	d1,d0
	bsr	bsbw_blt
	sub.w	#160,a1
	subq	#4,-2(a6)
	move	(sp)+,d5
	dbf	d5,bsbw_brw
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

* blit2screen: validate that xoffs is inside the line and set 16 pixels in
* two lines.  Example:
*    screen data    11111111 11111111
*    dither mask    10101010 10101010
*    eor d7,d5  ->  01010101 01010101
*    shape mask     00001111 11110000
*    and d0,d5  ->  00000101 01010000
*    end result     11111010 10101111
bsbw_blt:
	tst	d4
	blt	bsbw_end
	cmp	#40,d4
	bge	bsbw_end
	move	0(a1,d4.w),d5
	eor	d7,d5
	and	d0,d5
	eor	d5,0(a1,d4.w)
	move	-80(a1,d4.w),d5
	eor	d6,d5
	and	d0,d5
	eor	d5,-80(a1,d4.w)
bsbw_end:
	rts

*
* muls_divs(a, b, c) - return a * b / c, with a 32-bit intermediate result
*
_mulsdiv:
	move	4(sp),d0
	muls	6(sp),d0
	divs	8(sp),d0
	rts

	clr	d0
	rts

*
* calc_color_mult_tab() - *160 table (colour screen line width), 256 entries.
* Large enough to multiply any byte by 160, although the screen is only 200
* lines tall.
*
_calccmt:
	lea	_mult160,a0
	clr	d0
	move	#255,d1
cct_lop:
	move	d0,(a0)+
	add	#160,d0
	dbf	d1,cct_lop
	rts

*
* calc_bw_mult_tab() - *80 table (b/w screen line width), 400 entries,
* because the b/w screen is 400 lines tall.
*
_calcbmt:
	lea	_mult80,a0
	clr	d0
	move	#399,d1
bmt_lop:
	move	d0,(a0)+
	add	#80,d0
	dbf	d1,bmt_lop
	rts

*
* blit_draw_hline_bw(x1, x2, y, col)
*
_bldhlbw:
	link	a6,#0
	movem.l	d3-d7,-(sp)
	move	8(a6),d0		| x1
	move	10(a6),d1		| x2
	move	12(a6),d2		| y
	move	14(a6),d3		| col
	move.l	_scroffa,a0
	bsr	sw_fline
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

*
* blit_draw_hline_bw_double(x1, x2, y, col)
*
_bldhlbd:
	link	a6,#0
	movem.l	d3-d7,-(sp)
	move	8(a6),d0		| x1
	move	10(a6),d1		| x2
	move	12(a6),d2		| y
	move	14(a6),d3		| col
	move.l	_scroffa,a0
	bsr	sw_flind
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

*
* blit_draw_vline_bw(y1, y2, x, col)
*
_bldvlbw:
	link	a6,#0
	movem.l	d3-d7,-(sp)
	move	8(a6),d0		| y1
	move	10(a6),d1		| y2
	move	12(a6),d2		| x
	move	14(a6),d3		| col
	move.l	_scroffa,a0
	bsr	sw_fvlin
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

*
* blit_fill_box_bw(x1, y1, x2, y2, col) - a stack of single hlines
*
_blfbxbw:
	link	a6,#0
	movem.l	d3-d7,-(sp)
	move	8(a6),d0		| x1
	move	12(a6),d1		| x2
	move	16(a6),d3		| col
	move.l	_scroffa,a0
	move	10(a6),d2		| y1
bxbw_lop:
	bsr	sw_fline
	addq	#1,10(a6)
	move	10(a6),d2
	cmp	14(a6),d2		| y2
	ble	bxbw_lop
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

*
* blit_fill_box_bw_double(x1, y1, x2, y2, col) - a stack of double hlines
*
_blfbxbd:
	link	a6,#0
	movem.l	d3-d7,-(sp)
	move	8(a6),d0		| x1
	move	12(a6),d1		| x2
	move.l	_scroffa,a0
	move	10(a6),d2		| y1
bxbd_lop:
	move	16(a6),d3		| col
	bsr	sw_flind
	addq	#1,10(a6)
	move	10(a6),d2
	cmp	14(a6),d2		| y2
	ble	bxbd_lop
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

*
* blit_clear_window_bw() - paint the playfield: 100 lines of white sky, then
* 51 double-lines of a 010101 grey floor.  Only the left 640 pixels of each
* line are touched.
*
_blclrbw:
	move.l	_scroffa,a0
	moveq	#99,d0
	moveq	#-1,d2
clbw_row:
	moveq	#9,d1
clbw_wrd:
	move.l	d2,(a0)+
	dbf	d1,clbw_wrd
	add.w	#40,a0
	dbf	d0,clbw_row
	moveq	#50,d0
clbw_drw:
	moveq	#9,d1
clbw_d1:
	move.l	d2,(a0)+
	dbf	d1,clbw_d1
	add.w	#40,a0
	eori.l	#-1431655766,d2		| ^ 0xAAAAAAAA
	moveq	#9,d1
clbw_d2:
	move.l	d2,(a0)+
	dbf	d1,clbw_d2
	add.w	#40,a0
	eori.l	#-1431655766,d2
	dbf	d0,clbw_drw
	rts

*
* sw_fill_line - one horizontal b/w line.
* d0 = x1, d1 = x2, d2 = y, d3 = col, a0 = screen base
*
sw_fline:
	lea	_bwfillp,a2
	move	d3,d7			| col
	asl	#2,d7
	move.l	0(a2,d7.w),a2		| bw_fillpattern_table[col]
	move	d2,d7
	add	d7,d7
	andi	#6,d7
	move	2(a2,d7.w),d7		| patternMask = pattern[1 + (y & 3)]
	cmp	d0,d1
	bge	blbw_ns
	exg	d0,d1
blbw_ns:
	add	d2,d2
	lea	_mult80,a2
	move	0(a2,d2.w),d2
	move	d0,d4
	lsr	#4,d4
	asl	#1,d4
	add	d4,d2
	lea	0(a0,d2.w),a1		| scrPtr
	move	d0,d4
	lsr	#4,d4
	move	d1,d2
	lsr	#4,d2
	sub	d4,d2
	subq	#1,d2			| countWordCount
	bge	blbw_mul
	move	d0,d4			| single word: combine both edge masks
	andi	#15,d4
	add	d4,d4
	lea	_bmaskdn,a2
	move	0(a2,d4.w),d5
	move	d1,d4
	andi	#15,d4
	asl	#1,d4
	lea	_bmaskup,a2
	and	0(a2,d4.w),d5
	bra	blbw_app
blbw_mul:
	move	d0,d4			| left edge
	andi	#15,d4
	add	d4,d4
	lea	_bmaskdn,a2
	move	0(a2,d4.w),d5
	bsr	blbw_app
	bra	blbw_tst
blbw_lop:
	move	d7,(a1)+
blbw_tst:
	dbf	d2,blbw_lop
	move	d1,d4			| right edge
	andi	#15,d4
	add	d4,d4
	lea	_bmaskup,a2
	move	0(a2,d4.w),d5
* push_pixel: apply patternMask d7 through pixelMask d5, then advance a1
blbw_app:
	move	(a1),d6
	eor	d7,(a1)
	and	d5,(a1)
	eor	d6,(a1)+
	rts

*
* sw_fill_line_double - one horizontal line drawn into two b/w screen lines
* with two dither patterns.
* d0 = x1, d1 = x2, d2 = y, d3 = col, a0 = screen base
*
sw_flind:
	lea	_bwfillp,a2
	move	d3,d7			| col
	asl	#2,d7
	move.l	0(a2,d7.w),a2		| bw_fillpattern_table[col]
	add	d2,d2
	move	d2,d7
	addq	#1,d7
	add	d7,d7
	andi	#6,d7
	move	0(a2,d7.w),d3		| patternMask1 = pattern[0 + (y & 3)]
	move	2(a2,d7.w),d7		| patternMask2 = pattern[1 + (y & 3)]
	cmp	d0,d1
	bge	blbd_ns
	exg	d0,d1
blbd_ns:
	lea	_mult160,a2		| two b/w lines = one *160 step
	move	0(a2,d2.w),d2
	move	d0,d4
	lsr	#4,d4
	asl	#1,d4
	add	d4,d2
	lea	0(a0,d2.w),a1		| scrPtr
	move	d0,d4
	lsr	#4,d4
	move	d1,d2
	lsr	#4,d2
	sub	d4,d2
	subq	#1,d2			| countWordCount
	bge	blbd_mul
	move	d0,d4			| single word: combine both edge masks
	andi	#15,d4
	add	d4,d4
	lea	_bmaskdn,a2
	move	0(a2,d4.w),d5
	move	d1,d4
	andi	#15,d4
	asl	#1,d4
	lea	_bmaskup,a2
	and	0(a2,d4.w),d5
	bra	blbd_app
blbd_mul:
	move	d0,d4			| left edge
	andi	#15,d4
	add	d4,d4
	lea	_bmaskdn,a2
	move	0(a2,d4.w),d5
	bsr	blbd_app
	bra	blbd_tst
blbd_lop:
	move	d7,80(a1)
	move	d3,(a1)+
blbd_tst:
	dbf	d2,blbd_lop
	move	d1,d4			| right edge
	andi	#15,d4
	add	d4,d4
	lea	_bmaskup,a2
	move	0(a2,d4.w),d5
* push_double_pixel: both screen lines, then advance a1
blbd_app:
	move	(a1),d6
	eor	d3,(a1)
	and	d5,(a1)
	eor	d6,(a1)
	add.w	#80,a1
	move	(a1),d6
	eor	d7,(a1)
	and	d5,(a1)
	eor	d6,(a1)+
	sub.w	#80,a1
	rts

*
* sw_fill_vline - one vertical b/w line.
* d0 = y1, d1 = y2, d2 = x, d3 = col, a0 = screen base
*
sw_fvlin:
	cmp	d0,d1
	bge	blvl_ns
	exg	d0,d1
blvl_ns:
	sub	d0,d1
	add	d0,d0
	lea	_mult80,a2
	move	0(a2,d0.w),d0
	move	d2,d4
	lsr	#3,d4
	andi	#-2,d4
	add	d0,d4
	lea	0(a0,d4.w),a1		| scrWordPtr
	andi	#15,d2
	add	d2,d2
	lea	_bmasksb,a2
	move	0(a2,d2.w),d5		| orMask
	move	d5,d6
	not	d6			| andMask
blvl_lop:
	btst	#0,d3			| col
	beq	blvl_clr
	or	d5,(a1)
	bra	blvl_nxt
blvl_clr:
	and	d6,(a1)
blvl_nxt:
	add.w	#80,a1
	dbf	d1,blvl_lop
	rts

*
* ---------------------------------------------------------------------------
* CALC_TAB.C data - game data 0x1efda .. 0x1f154.
*
* Both multiplication tables are filled at run time by _calccmt / _calcbmt,
* so they are plain commons; everything below is initialised data.
* _bmask_d is only read by the COLOUR blitter (ASM2.S) but lives here,
* which is what puts it in front of the three b/w masks in the data segment.
*
	.globl	_bmask_d		| bmask_d
	.globl	_bmasksb		| bmask_singlebit

	.bss
* mult_color_tab[256] - bss 0x1fd10
_mult160:
	.ds.b	512
* mult_bw_tab[400] - bss 0x1ff10
_mult80:
	.ds.b	800
* screen_offs_adr - bss 0x20230 (a PLOT.S static, not a common)
_scroffa:
	.ds.b	4

	.data

* colour pairs for a solid fill: bmask_d[colourbits & 3]
_bmask_d:
	.dc.l	$00000000,$ffff0000,$0000ffff,$ffffffff
* left edge: keep everything from bit (x & 15) downwards
_bmaskdn:
	.dc.w	$ffff,$7fff,$3fff,$1fff,$0fff,$07ff,$03ff,$01ff
	.dc.w	$00ff,$007f,$003f,$001f,$000f,$0007,$0003,$0001
* right edge: keep everything up to bit (x & 15)
_bmaskup:
	.dc.w	$8000,$c000,$e000,$f000,$f800,$fc00,$fe00,$ff00
	.dc.w	$ff80,$ffc0,$ffe0,$fff0,$fff8,$fffc,$fffe,$ffff
* a single pixel at bit (x & 15)
_bmasksb:
	.dc.w	$8000,$4000,$2000,$1000,$0800,$0400,$0200,$0100
	.dc.w	$0080,$0040,$0020,$0010,$0008,$0004,$0002,$0001

* The 19 dither patterns, 5 words each (4 screen lines + a wrap-around copy
* of the first one).  0 = black, 1 = white, 2..15 = the colour approximations,
* 16..18 = the extra patterns used by the dithering code.
bwfpat:
	.dc.w	$0000,$0000,$0000,$0000,$0000	| 0
	.dc.w	$ffff,$ffff,$ffff,$ffff,$ffff	| 1
	.dc.w	$aaaa,$5555,$aaaa,$5555,$aaaa	| 2
	.dc.w	$0000,$ffff,$0000,$ffff,$0000	| 3
	.dc.w	$aaaa,$aaaa,$aaaa,$aaaa,$aaaa	| 4
	.dc.w	$1111,$8888,$4444,$2222,$1111	| 5
	.dc.w	$8888,$1111,$2222,$4444,$8888	| 6
	.dc.w	$4444,$8888,$4444,$2222,$4444	| 7
	.dc.w	$0000,$8888,$5555,$2222,$0000	| 8
	.dc.w	$4444,$2222,$5555,$aaaa,$4444	| 9
	.dc.w	$0000,$cccc,$cccc,$0000,$0000	| 10
	.dc.w	$9249,$cccc,$6666,$3333,$9249	| 11
	.dc.w	$6666,$cccc,$9999,$3333,$6666	| 12
	.dc.w	$8888,$ffff,$8888,$8888,$8888	| 13
	.dc.w	$0000,$eeee,$0000,$7777,$0000	| 14
	.dc.w	$0000,$4444,$eeee,$4444,$0000	| 15
	.dc.w	$2222,$8888,$aaaa,$aaaa,$2222	| 16
	.dc.w	$0000,$4444,$aaaa,$4444,$0000	| 17
	.dc.w	$3333,$cccc,$cccc,$3333,$3333	| 18

* bw_fillpattern_table[19] - one pointer per pattern
_bwfillp:
	.dc.l	bwfpat+0
	.dc.l	bwfpat+10
	.dc.l	bwfpat+20
	.dc.l	bwfpat+30
	.dc.l	bwfpat+40
	.dc.l	bwfpat+50
	.dc.l	bwfpat+60
	.dc.l	bwfpat+70
	.dc.l	bwfpat+80
	.dc.l	bwfpat+90
	.dc.l	bwfpat+100
	.dc.l	bwfpat+110
	.dc.l	bwfpat+120
	.dc.l	bwfpat+130
	.dc.l	bwfpat+140
	.dc.l	bwfpat+150
	.dc.l	bwfpat+160
	.dc.l	bwfpat+170
	.dc.l	bwfpat+180
