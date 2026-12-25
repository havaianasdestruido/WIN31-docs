code	segment byte public 'CODE'

;
; externals from function.asm
;
	extrn	call0:proc	; Initialize Mouse
 	extrn	call1:proc	; Show Mouse Cursor
	extrn	call2:proc	; Hide Cursor
	extrn	call3:proc	; Get Mouse Location
	extrn	call4:proc	; Set Mouse Location
	extrn	call5:proc	; Get Button Press Info
	extrn	call6:proc	; Get Button Release Info
	extrn	call7:proc	; Set Upper Left Screen Limit
	extrn	call8:proc	; Set Bottom Right Screen Limit
	extrn	call9:proc	; Set Mouse Graphics Cursor
	extrn	call10:proc	; Set Mouse Text Cursor
	extrn	call11:proc	; Get Mickey Counts
	extrn	call12:proc	; Set User Interrupt Mask
;	extrn	call13:proc	; Enable Light Pen Mode
;	extrn	call14:proc	; Disable Light Pen Mode
	extrn	call15:proc	; Set Mickey To Pixel Ratio
	extrn	call16:proc	; Set Conditional On-Off

	extrn	call18:proc	; ?

;	extrn	call20:proc	; Set User Interrupt Vector
;	extrn	call21:proc	; Query Save State Storage Requirements
;	extrn	call22:proc	; Save State
;	extrn	call23:proc	; Restore State
;	extrn	call24:proc	; Set Alt User Interrupt Mask
;	extrn	call25:proc	; Get Alt User Interrupt Vector
;	extrn	call26:proc	; Set Sensitivity
;	extrn	call27:proc	; Get Sensitvity
;	extrn	call28:proc	; Set Mouse Interrupt Rate
;	extrn	call29:proc	; Set CRT Page Number for Display
;	extrn	call30:proc	; Get CRT Page Number for Display
;	extrn	call31:proc	; Disable Mouse Driver
;	extrn	call32:proc	; Enable Mouse Driver
	extrn	call33:proc	; Software Reset
;	extrn	call34:proc	; Set Foreign Language Number
;	extrn	call35:proc	; Get Foreign Language Number
;	extrn	call36:proc	; Get Version Mouse
	extrn	MouseEnable:proc
	extrn	GetVersion:proc
	extrn	redraw_cursor:near

	extrn	emulation_on:proc
	extrn	emulation_off:proc
	extrn	ReservedFunction:proc
	extrn	SwapUserVect:proc
	extrn	RestorMseState:proc
	extrn	SetMseSpeed:proc
	extrn	GetCRTPage:proc
	extrn	SetLanguage:proc
	extrn	GetMseStateLen:proc
	extrn	GetMseState:proc
	extrn	SetMseRate:proc
	extrn	GetAltUserVect:proc
	extrn	GetMseSpeed:proc
	extrn	MouseDisable:proc
	extrn	GetLanguage:proc
	extrn	reset_mouse:proc
	extrn	SetCRTPage:proc	

	extrn	Offset_Int10Routine:near, Offset_IntSpaceEnd1:near

ifdef	LCD
	extrn	MakeBlackCursor:near, MakeXORCursor:near
	extrn	ResetMouseDefaults:near, reset_LCD:near
endif	; LCD

if	VMMouse
	extrn	SkipVMRestoreScreen:near
endif	; VMMouse

code	ends
