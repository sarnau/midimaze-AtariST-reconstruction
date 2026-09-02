| AUTO-folder batch runner for headless Hatari builds.
| Reads C:\BUILD.TXT lines of the form  PROGPATH|ARGS
| Pexec(0)'s each program, appends 4-byte BE return codes to C:\BUILD.RES,
| creates C:\DONE sentinel, then Pterm0.
| Fully PC-relative; wrapped into a no-reloc PRG by mkprg.py.

	.text
start:
	movel	%sp@(4),%a5		| basepage
	| set own stack FIRST (see gotcha: Mshrink frees the old stack area)
	lea	stktop(%pc),%sp
	| Mshrink(0, basepage, 0x8000)
	movel	#0x8000,%sp@-
	movel	%a5,%sp@-
	clrw	%sp@-
	movew	#0x4a,%sp@-
	trap	#1
	lea	%sp@(12),%sp

	| Dsetdrv(2) -> C:
	movew	#2,%sp@-
	movew	#0x0e,%sp@-
	trap	#1
	addqw	#4,%sp
	| Dsetpath("\")
	pea	rootpath(%pc)
	movew	#0x3b,%sp@-
	trap	#1
	addqw	#6,%sp

	| Fopen("C:\BUILD.TXT", 0)
	clrw	%sp@-
	pea	buildtxt(%pc)
	movew	#0x3d,%sp@-
	trap	#1
	addqw	#8,%sp
	tstl	%d0
	bmi	alldone
	movew	%d0,%d7			| handle

	| Fread(handle, 0x4000, textbuf)
	lea	textbuf(%pc),%a0
	movel	%a0,%sp@-
	movel	#0x4000,%sp@-
	movew	%d7,%sp@-
	movew	#0x3f,%sp@-
	trap	#1
	lea	%sp@(12),%sp
	movel	%d0,%d6			| bytes read
	| Fclose(handle)
	movew	%d7,%sp@-
	movew	#0x3e,%sp@-
	trap	#1
	addqw	#4,%sp

	lea	textbuf(%pc),%a3	| parse pointer
	lea	textbuf(%pc),%a4
	addl	%d6,%a4			| end pointer
	lea	resbuf(%pc),%a6		| result accumulator

nextline:
	cmpl	%a4,%a3
	bcc	writeres
	| skip CR/LF
	moveb	%a3@,%d0
	cmpb	#13,%d0
	beq	skipch
	cmpb	#10,%d0
	beq	skipch
	| line start: path at a3, find '|'
	movel	%a3,%a0			| path start
findbar:
	cmpl	%a4,%a3
	bcc	writeres
	moveb	%a3@,%d0
	cmpb	#'|',%d0
	beq	gotbar
	cmpb	#13,%d0
	beq	badline
	cmpb	#10,%d0
	beq	badline
	addql	#1,%a3
	bra	findbar
badline:
	| malformed line: terminate and skip
	clrb	%a3@+
	bra	nextline
gotbar:
	clrb	%a3@+			| terminate path, a3 -> args
	| build cmdline: length byte + args (until CR/LF/end)
	lea	cmdline(%pc),%a1
	movel	%a1,%a2
	addql	#1,%a1
	clrw	%d1			| length
copyargs:
	cmpl	%a4,%a3
	bcc	argsdone
	moveb	%a3@,%d0
	cmpb	#13,%d0
	beq	argsdone
	cmpb	#10,%d0
	beq	argsdone
	moveb	%a3@+,%a1@+
	addqw	#1,%d1
	bra	copyargs
argsdone:
	clrb	%a1@			| NUL after args
	moveb	%d1,%a2@		| length byte
	| Pexec(0, path=a0, cmdline=a2, env=0)
	clrl	%sp@-
	movel	%a2,%sp@-
	movel	%a0,%sp@-
	clrw	%sp@-
	movew	#0x4b,%sp@-
	trap	#1
	lea	%sp@(16),%sp
	movel	%d0,%a6@+		| store BE return code
	bra	nextline
skipch:
	addql	#1,%a3
	bra	nextline

writeres:
	| Fcreate("C:\BUILD.RES", 0)
	clrw	%sp@-
	pea	buildres(%pc)
	movew	#0x3c,%sp@-
	trap	#1
	addqw	#8,%sp
	tstl	%d0
	bmi	alldone
	movew	%d0,%d7
	| Fwrite(handle, len, resbuf)
	lea	resbuf(%pc),%a0
	movel	%a6,%d0
	subl	%a0,%d0			| byte count
	movel	%a0,%sp@-
	movel	%d0,%sp@-
	movew	%d7,%sp@-
	movew	#0x40,%sp@-
	trap	#1
	lea	%sp@(12),%sp
	movew	%d7,%sp@-
	movew	#0x3e,%sp@-
	trap	#1
	addqw	#4,%sp

alldone:
	| Fcreate("C:\DONE", 0) sentinel + close
	clrw	%sp@-
	pea	donefile(%pc)
	movew	#0x3c,%sp@-
	trap	#1
	addqw	#8,%sp
	tstl	%d0
	bmi	term
	movew	%d0,%sp@-
	movew	#0x3e,%sp@-
	trap	#1
	addqw	#4,%sp
term:
	clrw	%sp@-
	trap	#1

rootpath:
	.asciz	"\\"
buildtxt:
	.asciz	"C:\\BUILD.TXT"
buildres:
	.asciz	"C:\\BUILD.RES"
donefile:
	.asciz	"C:\\DONE"
	.even
cmdline:
	.space	130
textbuf:
	.space	0x4000
resbuf:
	.space	0x400
stk:
	.space	0x800
stktop:
