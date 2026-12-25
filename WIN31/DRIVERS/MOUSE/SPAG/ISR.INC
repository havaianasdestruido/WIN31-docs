code	segment byte public 'CODE'

;
; externals from isr.asm
;

	extrn	IntSpaceEnd:byte, Ack_8259:near
	extrn	MouseInterruptHandler:far

ifndef	V820
if	comdrv
	extrn	SetupMemory:near, RestoreMemory:near
endif	; comdrv
endif	; NOT V820

if	VMMouse
	extrn	Skip_Ack_8259:near
endif	; VMMouse

code	ends
