data	segment word public 'DATA'

;
; external data from egaint10.asm
;

	extrn	egaint10DataStart:near, egaint10DataSize:abs
	extrn	egaint10CodeStart:near
	extrn	old_screen_2:byte, screen_buffer_2:byte
	extrn	CheckSumStart:word, EgaDataStart:near, OffsetInt10Ret:near

ife	IBM
	extrn	PatchStart2:near
endif	; NOT IBM

data	ends

code	segment byte public 'CODE'

;
; external procedures from egaint10.asm
;

	extrn	ChangeRegs:proc, Int10Routine:far, DestroyAllVideo:byte

code	ends
