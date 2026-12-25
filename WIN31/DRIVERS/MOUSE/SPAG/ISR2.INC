code	segment byte public 'CODE'

;
; externals from isr2.asm
;

	extrn	ChipInt:far, BusInt:far, SerInt:far, IBMInt:far
	extrn	IBMHardwareReset:near

	extrn	Offset_BusIODelay1:near, Offset_BusIODelay2:near
	extrn	Offset_BusIODelay3:near, Offset_BusIODelay4:near
	extrn	Offset_BusIODelay5:near, Offset_BusIODelay6:near
	extrn	Offset_BusIODelay7:near, Offset_BusIODelay8:near
	extrn	Offset_SerialIODelay1:near, Offset_SerialIODelay2:near
	extrn	Offset_IntSpaceEnd2:near, OffsetVectSaveRet:near

if	HP
	extrn	HPInt:far
	extrn	OffsetHPVectRet:near
endif	; HP

if	AMSTRAD
	extrn	AmstradInt:far
endif	; AMSTRAD

code	ends
