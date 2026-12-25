code	segment byte public 'CODE'

;
; externals from init.asm
;

	extrn	ms$init:proc, MaxSerPort:abs, VHRPut:near

ife	IBM

ifdef	V820
	extrn	SwitchTable:word, fSwitchFound:byte, SearchMouseType:word
	extrn	bad_swt:byte, off_swt:byte, hor_swt:byte, vrt_swt:byte
	extrn	fNotSupported:byte
else	; NOT V820
	extrn	SwitchTable:word, SerPortNum:byte, fSwitchFound:byte
	extrn	BusPortNum:byte, InPortNum:byte, fPS2:byte, bad_swt:byte
	extrn	off_swt:byte, msx_swt:byte, hor_swt:byte, vrt_swt:byte
endif	; NOT V820

	extrn	dbl_swt:byte, int_swt:byte, pro_swt:byte, msk_swt:byte
	extrn	nar_swt:byte, fMouseInstalled:byte
	extrn	ori_swt:byte, but_swt:byte

ifndef	V820
	extrn	emm_swt:byte
	extrn	HiMem_swt:byte
endif	; NOT V820

endif	; NOT IBM

if	HP
	extrn	CheckGenius:near, Abort:near, ThrowAwayCode:byte

if	comdrv
	extrn	ExitCode:byte
endif	; comdrv

endif	; HP

ifdef	Arabic
	extrn	ThrowAwayCode:byte
endif	; Arabic

if	comdrv
	extrn	int33stub:far, int2fstub:far, int10stub:far, HWintStub:far

ifdef	LCD
	extrn	TimerStub:far
endif	; LCD
endif	; comdrv

ifdef	V820
	extrn	SerPortParms:byte
endif	; V820

code	ends
