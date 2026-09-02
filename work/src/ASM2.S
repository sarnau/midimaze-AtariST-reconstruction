* MIDI Maze - BLIT_COL.C / DRAW_COL.C / DECOMP.C / DELAY.S
* (hand-written assembler).  Covers game text 0x1c2cc .. 0x1c75a.
* (the copy protection that used to open this module now lives in COPYPROT.S)
*
* The colour screen is a 320x200x4 plane-interleaved ST bitmap, 160 bytes per
* row, addressed through _scroffa (screen_offs_adr).  A "group" is 8 bytes =
* 16 pixels x 4 planes.
*
* _mult160 (bss 0x1fd10) - mult_color_tab: row -> byte offset, stride 160
* _bmask_d (data 0x1efda) - bmask_d[4], plane-pair fill patterns by colour bits
* _bmaskdn (data 0x1efea) - bmask_allDown[16],  left-edge masks  (x & 15)
* _bmaskup (data 0x1f00a) - bmask_allUp[16],    right-edge masks (x & 15)
* _bmasksb (data 0x1f02a) - bmask_singlebit[16], single pixel masks

	.globl	_bldshcl		| blit_draw_shape_color
	.globl	_bldhlcl		| blit_draw_hline_color
	.globl	_bldvlcl		| blit_draw_vline_color
	.globl	_blfbxcl		| blit_fill_box_color
	.globl	_blclrcl		| blit_clear_window_color
	.globl	_decompi		| decompress_image_to_screen
	.globl	_delayun		| delay_unused
	.globl	_scroffa		| screen_offs_adr
	.globl	_mult160		| mult_color_tab (mult160table)
	.globl	_bmask_d		| bmask_d
	.globl	_bmaskdn		| bmask_allDown
	.globl	_bmaskup		| bmask_allUp
	.globl	_bmasksb		| bmask_singlebit

	.text


*
* blit_draw_shape_color(x, y, imageMask, widthInWords, height, colorFuncPtr)
*
* Blits a shifted 1-bit sprite silhouette into all four planes.  colorFuncPtr
* points at one of the blit_draw_shape_color_N routines below, which decides
* per plane whether the silhouette is OR'd in or AND'd out - that selects the
* colour the sprite is drawn in.  The imageMask points _behind_ the last line,
* because shapes are drawn from the last line up.
*
_bldshcl:
	link	a6,#0
	movem.l	d3-d7,-(sp)
	move.l	_scroffa,a0
	move	10(a6),d2		| y
	add	d2,d2
	lea	_mult160,a2
	move	0(a2,d2.w),d2
	lea	0(a0,d2.w),a1		| scrPtr
	move.l	20(a6),a2		| colorFuncPtr
	move.l	12(a6),a0		| imageMask
	move	18(a6),d5		| height
	subq	#1,d5
	move	8(a6),d2		| x
	move	d2,d4
	andi	#15,d2			| pixelBitOffset
	asr	#4,d4
	add	16(a6),d4		| + widthInWords
	asl	#3,d4			| -> byte offset (8 bytes per group)
	move	d4,8(a6)		| xWordOffset
	subq	#1,16(a6)
	cmp	#8,d2
	bgt	bsco_big
bsco_row:
	move	8(a6),d4		| xoffs
	move	16(a6),d3		| width
	clr	d1			| imageMaskLeftoverBits
bsco_wrd:
	move	-(a0),d0
	swap	d0
	move	d1,d0
	lsr.l	d2,d0
	bsr	bsco_blt
	subq	#8,d4
	move	(a0),d1
	dbf	d3,bsco_wrd
	lsr	d2,d1
	move	d1,d0
	bsr	bsco_blt
	sub.w	#160,a1			| up one line
	dbf	d5,bsco_row
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

* pixelBitOffset > 8: shift left by 16-n instead
bsco_big:
	neg	d2
	add	#16,d2
bsco_brw:
	move	8(a6),d4
	move	16(a6),d3
	clr.l	d0
	clr	d1
bsco_bwd:
	move	-(a0),d0
	asl.l	d2,d0
	or	d1,d0
	bsr	bsco_blt
	clr	d0
	swap	d0
	move	d0,d1
	subq	#8,d4
	dbf	d3,bsco_bwd
	move	d1,d0
	bsr	bsco_blt
	sub.w	#160,a1
	dbf	d5,bsco_brw
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

* blit2screen: validate that xoffs is inside the line, then dispatch to the
* colour writer.  d0 = orMask, d6 = andMask (~d0), d4 = byte column, a1 = row
bsco_blt:
	tst	d4
	blt	bsco_end
	cmp	#80,d4
	bge	bsco_end
	move	d0,d6
	not	d6
	jmp	(a2)
bsco_end:
	rts

*
* blit_draw_shape_color_0 .. _15 - "write the silhouette in colour N".
* Offsets 0/2/4/6 are planes 0/1/2/3.  A plane whose colour bit is set gets
* the silhouette OR'd in, otherwise it is masked out with the andMask.
* col_setcolor_jumptable[] holds the address of each of them.
*
bsccol0:
	and	d6,6(a1,d4.w)
	and	d6,4(a1,d4.w)
	and	d6,2(a1,d4.w)
	and	d6,0(a1,d4.w)
	rts
bsccol1:
	and	d6,6(a1,d4.w)
	and	d6,4(a1,d4.w)
	and	d6,2(a1,d4.w)
	or	d0,0(a1,d4.w)
	rts
bsccol2:
	and	d6,6(a1,d4.w)
	and	d6,4(a1,d4.w)
	or	d0,2(a1,d4.w)
	and	d6,0(a1,d4.w)
	rts
bsccol3:
	and	d6,6(a1,d4.w)
	and	d6,4(a1,d4.w)
	or	d0,2(a1,d4.w)
	or	d0,0(a1,d4.w)
	rts
bsccol4:
	and	d6,6(a1,d4.w)
	or	d0,4(a1,d4.w)
	and	d6,2(a1,d4.w)
	and	d6,0(a1,d4.w)
	rts
bsccol5:
	and	d6,6(a1,d4.w)
	or	d0,4(a1,d4.w)
	and	d6,2(a1,d4.w)
	or	d0,0(a1,d4.w)
	rts
bsccol6:
	and	d6,6(a1,d4.w)
	or	d0,4(a1,d4.w)
	or	d0,2(a1,d4.w)
	and	d6,0(a1,d4.w)
	rts
bsccol7:
	and	d6,6(a1,d4.w)
	or	d0,4(a1,d4.w)
	or	d0,2(a1,d4.w)
	or	d0,0(a1,d4.w)
	rts
bsccol8:
	or	d0,6(a1,d4.w)
	and	d6,4(a1,d4.w)
	and	d6,2(a1,d4.w)
	and	d6,0(a1,d4.w)
	rts
bsccol9:
	or	d0,6(a1,d4.w)
	and	d6,4(a1,d4.w)
	and	d6,2(a1,d4.w)
	or	d0,0(a1,d4.w)
	rts
bsccol10:
	or	d0,6(a1,d4.w)
	and	d6,4(a1,d4.w)
	or	d0,2(a1,d4.w)
	and	d6,0(a1,d4.w)
	rts
bsccol11:
	or	d0,6(a1,d4.w)
	and	d6,4(a1,d4.w)
	or	d0,2(a1,d4.w)
	or	d0,0(a1,d4.w)
	rts
bsccol12:
	or	d0,6(a1,d4.w)
	or	d0,4(a1,d4.w)
	and	d6,2(a1,d4.w)
	and	d6,0(a1,d4.w)
	rts
bsccol13:
	or	d0,6(a1,d4.w)
	or	d0,4(a1,d4.w)
	and	d6,2(a1,d4.w)
	or	d0,0(a1,d4.w)
	rts
bsccol14:
	or	d0,6(a1,d4.w)
	or	d0,4(a1,d4.w)
	or	d0,2(a1,d4.w)
	and	d6,0(a1,d4.w)
	rts
bsccol15:
	or	d0,6(a1,d4.w)
	or	d0,4(a1,d4.w)
	or	d0,2(a1,d4.w)
	or	d0,0(a1,d4.w)
	rts

*
* blit_draw_hline_color(x1, x2, y, col)
*
_bldhlcl:
	link	a6,#0
	movem.l	d3-d7,-(sp)
	move	8(a6),d0		| x1
	move	10(a6),d1		| x2
	move	12(a6),d2		| y
	move	14(a6),d3		| col
	move.l	_scroffa,a0
	bsr	c_fline
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

*
* blit_draw_vline_color(y1, y2, x, col)
*
_bldvlcl:
	link	a6,#0
	movem.l	d3-d7,-(sp)
	move	8(a6),d0		| y1
	move	10(a6),d1		| y2
	move	12(a6),d2		| x
	move	14(a6),d3		| col
	move.l	_scroffa,a0
	bsr	c_fvlin
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

*
* blit_fill_box_color(x1, y1, x2, y2, col) - a stack of horizontal lines
*
_blfbxcl:
	link	a6,#0
	movem.l	d3-d7,-(sp)
	move	8(a6),d0		| x1
	move	12(a6),d1		| x2
	move	16(a6),d3		| col
	move.l	_scroffa,a0
	move	10(a6),d2		| y1
bxco_lop:
	bsr	c_fline
	addq	#1,10(a6)
	move	10(a6),d2
	cmp	14(a6),d2		| y2
	ble	bxco_lop
	movem.l	(sp)+,d3-d7
	unlk	a6
	rts

*
* blit_clear_window_color() - paint the 160 pixel wide playfield: 50 rows of
* colour 3 (planes 0+1) over 51 rows of colour 7 (planes 0+1+2).  The right
* half of every 160 byte row is skipped.
*
_blclrcl:
	move.l	_scroffa,a0
	moveq	#-1,d2
	moveq	#49,d0
clco_row:
	moveq	#4,d1
clco_grp:
	move.l	d2,(a0)+		| planes 0,1 set
	clr.l	(a0)+			| planes 2,3 clear
	move.l	d2,(a0)+
	clr.l	(a0)+
	dbf	d1,clco_grp
	add.w	#80,a0
	dbf	d0,clco_row
	moveq	#50,d0
clco_rw2:
	moveq	#9,d1
clco_gr2:
	move	d2,(a0)+		| plane 0 set
	move.l	d2,(a0)+		| planes 1,2 set
	clr	(a0)+			| plane 3 clear
	dbf	d1,clco_gr2
	add.w	#80,a0
	dbf	d0,clco_rw2
	rts

*
* blit_draw_hline_color_asm - horizontal span in all four planes.
* d0 = x1, d1 = x2, d2 = y, d3 = col, a0 = screen base
*
c_fline:
	cmp	d0,d1
	bge	chl_ns
	exg	d0,d1
chl_ns:
	add	d2,d2
	lea	_mult160,a2
	move	0(a2,d2.w),d2
	move	d0,d4
	lsr	#4,d4
	asl	#3,d4			| group -> byte offset
	add	d4,d2
	lea	0(a0,d2.w),a1		| scrPtr
	move	d0,d4
	lsr	#4,d4
	move	d1,d2
	lsr	#4,d2
	sub	d4,d2			| number of whole groups spanned
	subq	#1,d2
	bge	chl_mul
	move	d0,d4			| single group: combine both edge masks
	andi	#15,d4
	add	d4,d4
	lea	_bmaskdn,a2
	move	0(a2,d4.w),d5
	move	d1,d4
	andi	#15,d4
	asl	#1,d4
	lea	_bmaskup,a2
	and	0(a2,d4.w),d5
	jmp	chl_app
chl_mul:
	move	d0,d4			| left edge group
	andi	#15,d4
	add	d4,d4
	lea	_bmaskdn,a2
	move	0(a2,d4.w),d5
	bsr	chl_app
	subq	#1,d2
	bmi	chl_rgt
	lea	_bmask_d,a2		| solid interior: two longs per group
	move	d3,d4			| col
	andi	#3,d4
	asl	#2,d4
	move.l	0(a2,d4.w),d6		| plane12 = bmask_d[col & 3]
	move	d3,d4			| col
	andi	#12,d4
	move.l	0(a2,d4.w),d7		| plane34 = bmask_d[col >> 2]
chl_lop:
	move.l	d6,(a1)+
	move.l	d7,(a1)+
	dbf	d2,chl_lop
chl_rgt:
	move	d1,d4			| right edge group
	andi	#15,d4
	add	d4,d4
	lea	_bmaskup,a2
	move	0(a2,d4.w),d5
chl_app:
	move	d5,d6			| orMask -> andMask
	not	d6
* c_push_pixel: write the mask into all four planes, a1 += 8
c_pushpx:
	btst	#0,d3			| col
	beq	chl_p0c
	or	d5,(a1)+
	bra	chl_p1
chl_p0c:
	and	d6,(a1)+
chl_p1:
	btst	#1,d3
	beq	chl_p1c
	or	d5,(a1)+
	bra	chl_p2
chl_p1c:
	and	d6,(a1)+
chl_p2:
	btst	#2,d3
	beq	chl_p2c
	or	d5,(a1)+
	bra	chl_p3
chl_p2c:
	and	d6,(a1)+
chl_p3:
	btst	#3,d3
	beq	chl_p3c
	or	d5,(a1)+
	rts
chl_p3c:
	and	d6,(a1)+
	rts

*
* blit_draw_vline_color_asm - vertical line in all four planes.
* d0 = y1, d1 = y2, d2 = x, d3 = col, a0 = screen base
*
c_fvlin:
	cmp	d0,d1
	bge	cvl_ns
	exg	d0,d1
cvl_ns:
	sub	d0,d1			| row count - 1
	add	d0,d0
	lea	_mult160,a2
	move	0(a2,d0.w),d0
	move	d2,d4
	lsr	#1,d4
	andi	#-8,d4			| group start within the row
	add	d0,d4
	lea	0(a0,d4.w),a1		| scrPtr
	andi	#15,d2
	add	d2,d2
	lea	_bmasksb,a2
	move	0(a2,d2.w),d5		| orMask
	move	d5,d6
	not	d6			| andMask
cvl_lop:
	bsr	c_pushpx		| writes 4 planes, a1 += 8
	add.w	#152,a1			| ... so 152 more reaches the next row
	dbf	d1,cvl_lop
	rts

*
* decompress_image_to_screen(bytesW, screenPtrW)
*
* Expand a compressed title screen.  The trick is that it runs DOWN the screen,
* not across: in a 320x200x4 picture a plane word usually resembles the word
* below it more than the one beside it, so vertical runs are longer.  The
* screen is assumed to be erased first, which is what lets a skip emit nothing.
*
* File layout (all big-endian):
*	WORD	number of words of image data (not used here)
*	WORD	number of bytes in the control table; half of that is the
*		outer loop counter, since each entry is a byte PAIR
*	control table, repeated:
*		BYTE	run   - pixel words to store down the current column
*		BYTE	skip  - rows to step over before the next run
*	image data: WORDs, consumed in order by the runs
*
* The destination advances a2 by 160 per row (one full 4-plane line) and wraps
* back to the top of the next column after 200 rows.
*
_decompi:
	move.l	4(sp),a0		| bytesW
	move.l	8(sp),a2		| screenPtrW
	move.l	a3,-(sp)
	lea	_mult160,a3
	move	#200,d2			| linesLeft in this column
	addq.l	#2,a0			| skip the image word count
	move	(a0)+,d0		| byteCount
	lea	0(a0,d0.w),a1		| start of the image data
	asr	#1,d0			| -> word count
	bra	dec_strt
dec_loop:
	clr	d1
	move.b	(a0)+,d1		| numberOflines
	sub	d1,d2			| does it fit into the remaining lines?
	bgt	dec_run			| => yes
	bra	dec_ovfl
dec_cpy1:
	move	(a1)+,(a2)
	lea	160(a2),a2		| 160 bytes per line
dec_run:
	dbf	d1,dec_cpy1
	bra	dec_skip
* the run crosses the bottom of the screen: emit the tail of this column,
* wrap to the top of the next one and emit the rest
dec_ovfl:
	add	d1,d2
	sub	d2,d1
	bra	dec_tail
dec_cpy2:
	move	(a1)+,(a2)
	lea	160(a2),a2
dec_tail:
	dbf	d2,dec_cpy2
	move	#200,d2
	sub	d1,d2
	lea	-31998(a2),a2		| back to the top, one word to the right
	bra	dec_head
dec_cpy3:
	move	(a1)+,(a2)
	lea	160(a2),a2
dec_head:
	dbf	d1,dec_cpy3
dec_skip:
	clr	d1
	move.b	(a0)+,d1		| numberOfSkippedlines
	sub	d1,d2			| any lines left?
	bls	dec_sovf
dec_skp2:
	add	d1,d1
	move	0(a3,d1.w),d1		| lines -> byte offset
	lea	0(a2,d1.w),a2
dec_strt:
	dbf	d0,dec_loop
	move.l	(sp)+,a3
	rts
dec_sovf:
	add	#200,d2			| skip to the next column
	lea	-31998(a2),a2
	bra	dec_skp2

*
* delay_unused() - a delay of maybe 100 cycles.  Delays like this were used
* when programming hardware registers directly, but this one is never called.
*
_delayun:
	move.l	d0,-(sp)
	moveq	#1,d0
dly_lop:
	dbf	d0,dly_lop
	move.l	(sp)+,d0
	rts

*
* ---------------------------------------------------------------------------
* BLIT_COL.C data - game data 0x1f154 (the last data in the program).
*
* col_setcolor_jumptable[16]: the C code picks the entry for the wanted
* colour and hands it to blit_draw_shape_color() as its last argument.
*
	.globl	_colsetc		| col_setcolor_jumptable

	.data
_colsetc:
	.dc.l	bsccol0
	.dc.l	bsccol1
	.dc.l	bsccol2
	.dc.l	bsccol3
	.dc.l	bsccol4
	.dc.l	bsccol5
	.dc.l	bsccol6
	.dc.l	bsccol7
	.dc.l	bsccol8
	.dc.l	bsccol9
	.dc.l	bsccol10
	.dc.l	bsccol11
	.dc.l	bsccol12
	.dc.l	bsccol13
	.dc.l	bsccol14
	.dc.l	bsccol15
