code	segment byte public 'CODE'

;
; externals from mouse.asm
;

	extrn	int_10:far, int_2f:far
	extrn	StartOfCode:near
	extrn	OffsetAfterInt10Chain:near, OffsetAfterInt2FChain:near
	extrn	int_33_entry:far
	extrn	HandleBasic:far

ifdef	LCD
	extrn	int_08_entry:far
endif	; LCD

if	VMMouse
	extrn	OffsetWin2F:near
endif	; VMMouse

code	ends
