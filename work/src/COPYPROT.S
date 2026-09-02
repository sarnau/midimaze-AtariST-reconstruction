* MIDI Maze - COPYPROT.C (hand-written assembler).
* Covers game text 0x1c016 .. 0x1c2cc -- the first object after the libraries.
*
* check_copy_protection() - the RMP 1.00 "weak bit" floppy copy protection.
*
* Track 0, sector 0 on side 0 is read twice.  The first 6 bytes have to be
* '100004' and the number of set bits in the rest of the sector has to CHANGE
* between the two reads - a genuine disk has unstable (fuzzy) bits, a copy
* reads back identically.  A CRC error (-4) from the FDC is expected and
* tolerated.  Returns -1 (true) on success, 0 on failure.
*
* PATCHED OUT in the shipped binary: the original entry
*   movem.l d1-d7/a0-a6,-(sp)   48e7 7ffe
* has been overwritten by the cracker with
*   st d0 / rts                 50c0 4e75
* so the check always reports success and everything after it is unreachable.
* It is reproduced here exactly as it ships, cracked bytes and all, because
* that is the binary we rebuild.

	.globl	_chkprot		| check_copy_protection

	.text

_chkprot:
	st	d0
	rts

* ---- original protection body (now unreachable) ----
	moveq	#2,d6			| test drive A and B
ccp_drv:
	moveq	#2,d5			| read the sector twice
	move	#25,-(sp)		| Dgetdrv()
	trap	#1
	addq	#2,sp
	move	d0,d7			| use the current drive first
	cmpi	#2,d7
	blt.s	ccp_rdlp
	clr	d7			| loaded from harddisk: search drive A
ccp_rdlp:
	move	#1,-(sp)		| 1 sector
	clr	-(sp)			| side 0
	clr	-(sp)			| track 0
	clr	-(sp)			| sector 0 (the hidden one)
	move	d7,-(sp)		| devno
	clr.l	-(sp)			| reserved
	pea	ccp_buf
	move	#8,-(sp)		| Floprd()
	trap	#14
	add.w	#20,sp
	tst	d0			| E_OK
	beq.s	ccp_vrfy
	cmp	#-4,d0			| E_CRC is expected here
	beq.s	ccp_vrfy
ccp_rtry:
	subq	#1,d6			| out of tries?
	beq.s	ccp_fail		| => protection fail
	moveq	#2,d5			| read the sector twice (again)
	addq	#1,d7			| try the other floppy drive
	cmpi	#2,d7
	bne.s	ccp_rdlp
	clr	d7
	bra.s	ccp_rdlp
ccp_fail:
	clr	d0
	bra.s	ccp_ret

* version banner embedded in the protection code
	.ascii	"RMP  V1.00  31-July-86"

ccp_vrfy:
	clr	d0			| d0 = number of set bits
	lea	ccp_buf,a0
	lea	ccp_mgc,a1
	cmpm.l	(a0)+,(a1)+		| first 4 signature bytes
	bne.s	ccp_rtry
	cmpm	(a0)+,(a1)+		| last 2 signature bytes
	bne.s	ccp_rtry
	move	#505,d1			| 506 remaining bytes
ccp_byte:
	moveq	#7,d2
	move.b	(a0)+,d3
ccp_bit:
	asr	#1,d3
	bcc.s	ccp_bit2
	addq	#1,d0
ccp_bit2:
	dbf	d2,ccp_bit
	dbf	d1,ccp_byte
	subq	#1,d5			| already read twice?
	beq.s	ccp_chk			| yes: compare the bit counters
	move	d0,d4			| remember the first pass count
	bra	ccp_rdlp
ccp_chk:
	sub	d4,d0			| same number of bits set?
	beq.s	ccp_rtry		| => that is a fail!
	st	d0			| bit counter changed => success
ccp_ret:
	movem.l	(sp)+,d1-d7/a0-a6
	rts

* 512 byte buffer for the protection sector
ccp_buf:
	.ds.b	512

* expected first six bytes of the protection sector
ccp_mgc:
	.ascii	"100004"
