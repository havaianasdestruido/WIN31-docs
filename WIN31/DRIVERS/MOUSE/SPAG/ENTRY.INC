entry	segment byte public 'ENTRY'

;
; E X T E R N A L S externals from mouse entry code
;

if      comdrv
	extrn	com_parms:byte, parm_count:byte, pEnvSeg:word

ifndef	V820
	extrn	my_stack:near
endif	; NOT V820

else	; sysdrv
	extrn	attrib:word, ptrsav:dword, strategy:far, ms$entry:far
	extrn	ThrowAwayAll:near
	extrn	int33stub:far, int2fstub:far, int10stub:far, HWintStub:far

ifdef	LCD
	extrn	TimerStub:far
endif	; LCD

if	AMSTRAD
	extrn	KeyboardStub:far
endif	; AMSTRAD
endif	; sysdrv

entry	ends
