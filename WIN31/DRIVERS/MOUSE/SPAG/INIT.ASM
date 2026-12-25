;-------------------------------------------------------------------------
; This driver has been modified to accommodate Sprite (Hardware Cursor)
; supported by Chips And Technologies, Inc. 82C452 VGA.
; If SPRITE is defined at assembly time, Sprite code will be generated.
; Undefine SPRITE, to get software cursor driver.
;
; Chips and Technologies, Inc. 1989
;-------------------------------------------------------------------------

;-------------------------------------------------------------------------
; This driver has been modified to accommodate VIDEO7 (Hardware Cursor)
; supported by VIDEO Seven, Inc. Fastwrite & VRAM VGA.
; If VIDEO7 is defined at assembly time, VIDEO7 code will be generated.
; Undefine VIDEO7, to get software cursor driver.
;
; Cameron Ferroni w-camf 11/06/1989
;-------------------------------------------------------------------------

;-----------------------------------------------------------------------------
;
; Mouse Driver Module:	INIT.INC
;
;    init.inc:		Mouse hardware initialization, command line parsing.
;			Sets up the appropriate ISR handler based on mouse
;			type.  This code is 'removed' from memory after 
;			init is done.
;
;    Internal Functions:
;		ms$init
;		EnableMouse
;		FndMseHdw
;		InitQuad
;		FindSerMouse
;		MoveIntCode
;		Check3270
;		InitMouse
;		ChkSykhawk
;		ChkGenius
;		ChkGAD
;		DisplayMessage
;		scan_switch
;		UnLoadMouse
;		ChkMenu
;		SetSwitch
;		ParseSwitch
;		Parse0to100Num
;		ParseInteger
;		ParseLang
;		
;-----------------------------------------------------------------------------

;
; I N C L U D E S
;

	include equates.inc
	include structs.inc
	include macros.inc

	include entry.inc
	include mousevar.inc
	include mouse.inc
	include function.inc
	include local.inc
	include isr.inc
	include cursor.inc
	include	parse.inc
	include	setmasks.inc

if	HP
	include	hpinit.inc
	include hpbios.inc
endif	; HP

	include	egaint10.inc
	include sprite2.inc
	include video7.inc
	include isr2.inc
	include mousestr.inc
	include	newfunc.inc
	include	mouseini.inc

ifdef	Arabic
	include	aramouse.inc
endif	; Arabic

code	segment	byte public 'CODE'

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

;
; P U B L I C S
;

	public	ms$init, MaxSerPort, VHRPut

ife	IBM
	public	fSwitchFound, fMouseInstalled, SwitchTable

ifdef	V820
	public	SearchMouseType
else	; NOT V820
	public	SerPortNum, BusPortNum, InPortNum, fPS2, msx_swt
endif	; NOT V820

	public	bad_swt, off_swt, hor_swt, vrt_swt
	public	dbl_swt, int_swt, pro_swt, msk_swt, nar_swt
	public	ori_swt, but_swt

ifdef	V820
	public	fNotSupported
else	; NOT V820
	public	emm_swt
	public	HiMem_swt
endif	; NOT V820

endif	; NOT IBM

if	HP
	public	CheckGenius, Abort, ThrowAwayCode

if	comdrv
	public	ExitCode
endif	; comdrv

endif	; HP

ifdef	Arabic
	public	ThrowAwayCode
endif	; Arabic

ifdef	DEBUG
	public	ThrowAwayCode, DisplayMessage
	public	SerPortParms, HandleCtrlBreak, ChkSkyhawk, TestLoop
	public	FindSerMouse, FindChipInt, CheckHercules, ChkGenius
	public	CheckSprite, CheckID
	public	CheckVideo7
endif	; DEBUG

if	comdrv
	public	int33stub, int2fstub, int10stub, HWintStub

ifdef	LCD
	public	TimerStub
endif	; LCD

if	AMSTRAD
	public	Keyboardstub
endif	; AMSTRAD
endif	; comdrv

ifdef	V820
	public	SerPortParms
endif	; V820

;*****************************************************************************
;
;  M O U S E   I N I T I A L I Z A T I O N
;
;*****************************************************************************

;
;  The general flow of initializing the mouse goes as follows:
;
;  Disable Cntrl-Break
;  Display Init Msg
;  Determine If Mouse Already Installed
;    YES - Display Already Installed Msg
;          Parse and Process the Command Line
;	   Exit
;  Parse and Process the Command Line
;  Determine Type of Mouse Hardware (e.g. Port Number)
;  Move the Mouse Interrupt Handler Code to Common Entry Point
;  Reset the Mouse
;  Save Interrupt Vector at Mouse Interrupt Location
;  Reset Mouse Interrupt Vector
;  Determine Type of Video Card Present
;  Save Interrupt 10 (display interface vector)
;  Reset Interrupt 10 Vector
;  Save Interrupt 33 (mouse interface vector)
;  Reset Interrupt 33 Vector
;  Clean Up Memory and Ports
;  Display Mouse Installed
;  Terminate and Stay Resident
;

StartOfDisposableCode	label	near

;
; V A R I A B L E S
;
; These variables are here because they are only used at initialization
; and can be thrown away with the initialization code after installation
;
; These variables support the serial mouse
;

SerPortParms	label	word
;		<Port address, IRQ number, Enable mask>
	SerPort	<3f8h, 0ch, 11101111b>
	SerPort	<2f8h, 0bh, 11110111b>
	SerPort	<3e8h, 0ch, 11101111b>
	SerPort	<2e8h, 0bh, 11110111b>

MaxSerPort	equ	($ - SerPortParms) / (SIZE SerPort)

SerPortEndFlag	dw	0		; Indicates end of table

.errnz		($ - SerPortParms) - ((MaxSerPort * SIZE SerPort) + 2)

InstalledDriverSeg	dw	0	; Segment of already installed driver
InstalledDriverOff	dw	0	; Offset of already installed driver

if	sysdrv
ThrowAwayCode	dw	offset MOUSE:ThrowAwayAll	; Assume error exit
else	; NOT sysdrv
ThrowAwayCode	dw	offset MOUSE:DestroyAllVideo	; Assume error exit
ExitCode	db	SuccessfulInstall	; Function 4ch exit code
endif	; NOT sysdrv

if	IBM
IBMMessage	dw	0		; Offset for error with IBM mouse
else	; NOT IBM
ifdef	V820
SearchMouseType	dw	FindAllMice	; Type of mouse to search for (ALL)
else	; NOT V820
SerPortNum	db	0		; COM port for serial mouse
BusPortNum	db	0		; Port for bus or InPort mouse
InPortNum	db	0		; Port for InPort mouse
fPS2		db	false		; TRUE if PS/2 switch found
WINDIR_string	db	"windir="
LEN_WINDIR	equ	7
endif	; NOT V820

;*****************************************************************************
;*****************************************************************************
;command line switches cause this data structure to be modified
;	if any are non-zero then the switch value should be copied
;	into the appropriate Mouse driver state variable. If bad_swt
;	is non-zero, the program should exit with the appropriate
;	error message.
;

bad_swt		db	FALSE		; Bad switch on command line flag
off_swt		db	FALSE		; User specified MOUSE OFF

ifndef	V820
msx_swt		db	FALSE		; MSX flag
endif	; NOT V820

hor_swt		db	0FFh		; x_scale_num(0-100)
vrt_swt		db	0FFh		; y_scale_num(0-100)
dbl_swt		db	0FFh		; thresh_num(0-100)
int_swt		db	0FFh		; int_rate(0-4)
pro_swt		db	0		; non-zero if /P (profile) switch used
msk_swt		db	FALSE		; TRUE if /M (mask override) used
					; Must use /M0 to disable
nar_swt		db	0FFh		; >= zero if /N (narcotic cursor)

ifdef	V820
fNotSupported	db	FALSE		; Tell user /E and /U are no longer supported
else	; NOT V820
emm_swt		db	false		; TRUE if /E switch used
EMM_PageSegment	dw	0		; Page frame address of mouse code
EMM_device_name	db	"EMMXXXX0"	; ASCIIZ EMM device name

ife	IBM
HiMem_swt	db	false		; TRUE if /U switch used
endif	; NOT IBM
endif	; NOT V820

ori_swt		db	FALSE		; TRUE if /O (orietation) switch used
but_swt		db	FALSE		; TRUE if /K switch used

fSwitchFound	db	FALSE		; Set to TRUE if any switches are on
					; the command line

fMouseInstalled	db	FALSE		; Set to TRUE if a mouse driver is
					; already loaded into memory when
					; this driver is run

;-----------------------------------------------------------------------
; The following table contains the offsets of the routines (actual code
; fragments) that handle a command line switch letter.  Used by the 
; procedure ParseSwitch.
;-----------------------------------------------------------------------

SwitchTable	label word

	dw	offset MOUSE:PS_BadSwitch		; /A
	dw	offset MOUSE:set_bus_port		; /B - set bus port
	dw	offset MOUSE:set_ser_port		; /C - set com port
	dw	offset MOUSE:set_dbl_sped		; /D - double speed thresh

ifdef	V820
	dw	offset MOUSE:PS_NotSupported		; /E - No longer supported
else	; NOT V820
	dw	offset MOUSE:set_EMM			; /E - keep mouse out of EMM
endif	; NOT V820

	dw	offset MOUSE:PS_BadSwitch		; /F
	dw	offset MOUSE:PS_BadSwitch		; /G
	dw	offset MOUSE:set_sen_horz		; /H - horz sensitivity
	dw	offset MOUSE:set_InPort			; /I - set InPort port
	dw	offset MOUSE:PS_BadSwitch		; /J
	dw	offset MOUSE:set_drag_key		; /K - Drag Key
	dw 	offset MOUSE:set_lang_num		; /L - language
	dw	offset MOUSE:set_mask_over		; /M - Cursor mask override
	dw 	offset MOUSE:set_narc			; /N - Narcotic cursor
	dw	offset MOUSE:set_orient			; /O - BallPoint orientation
	dw	offset MOUSE:set_curve			; /P - Ballistic curve #
	dw 	offset MOUSE:PS_BadSwitch		; /Q
	dw	offset MOUSE:set_int_rate		; /R - interrupt rate
	dw	offset MOUSE:set_sensitiv		; /S - both sensitivities
	dw	offset MOUSE:PS_BadSwitch		; /T

ifdef	V820
	dw	offset MOUSE:PS_NotSupported		; /U - No longer supported
else	; NOT V820
	dw	offset MOUSE:set_HiMem			; /U - Put mouse code in HiMem
endif	; NOT V820

	dw	offset MOUSE:set_sen_vert		; /V - vertical sensitivity
	dw	offset MOUSE:PS_BadSwitch		; /W

ifdef	V820
	dw	offset MOUSE:PS_NotSupported		; /X - No longer supported
else	; NOT V820
	dw	offset MOUSE:set_msx_flag		; /X - MSX mouse
endif	; NOT V820

	dw	offset MOUSE:set_no_sprite_video7	; /Y - kill sprite and video7
	dw	offset MOUSE:set_PS2_port		; /Z - set PS/2 port

.ERRNZ	($ - SwitchTable) - (26 * 2)

endif	; NOT IBM

fATStyle	db	false		; TRUE if PC/AT style machine

PatchStart3	equ	$

	dw	offset MOUSE:Offset_Int10Routine
	dw	offset MOUSE:OffsetAfterInt10Chain
	dw	offset MOUSE:OffsetAfterInt2FChain
	dw	offset MOUSE:OffsetInt10Ret
PSA	dw	offset MOUSE:OffsetVectSaveRet
	dw	offset MOUSE:OffsetNormalMove1
	dw	offset MOUSE:OffsetNormalMove2
	dw	offset MOUSE:OffsetEgaMove1
	dw	offset MOUSE:OffsetEgaMove2
	dw	offset MOUSE:OffsetNormalPut1
	dw	offset MOUSE:OffsetNormalPut2
	dw	offset MOUSE:OffsetEgaPut1
	dw	offset MOUSE:OffsetEgaPut2
	dw	offset MOUSE:OffsetVHRPut
	dw	offset MOUSE:OffsetVgaPut

if	HP
PSA2	dw	offset MOUSE:OffsetHPVectRet
endif	; HP

ifdef	Arabic
	dw	offset MOUSE:ScheduleRoutine1
	dw	offset MOUSE:ScheduleRoutine2
	dw	offset MOUSE:ScheduleRoutine3
	dw	offset MOUSE:ScheduleRoutine4
	dw	offset MOUSE:ScheduleRoutine5
	dw	offset MOUSE:ScheduleRoutine6
endif	; Arabic

if	VMMouse
	dw	offset MOUSE:OffsetWin2F
endif	; VMMouse

PatchLength3	equ	($ - PatchStart3)

ifndef	V820
if	comdrv

PatchStart5	equ	$

	dw	offset MOUSE:CallSetupMemory1
	dw	offset MOUSE:CallSetupMemory2
	dw	offset MOUSE:CallSetupMemory3
	dw	offset MOUSE:CallSetupMemory7
	dw	offset MOUSE:CallSetupMemory8
	dw	offset MOUSE:CallSetupMemory9
	dw	offset MOUSE:CallSetupMemory10
	dw	offset MOUSE:CallSetupMemory11
	dw	offset MOUSE:CallRestoreMemory1
	dw	offset MOUSE:CallRestoreMemory2
	dw	offset MOUSE:CallRestoreMemory3
	dw	offset MOUSE:CallRestoreMemory7
	dw	offset MOUSE:CallRestoreMemory8
	dw	offset MOUSE:CallRestoreMemory9
	dw	offset MOUSE:CallRestoreMemory10
	dw	offset MOUSE:CallRestoreMemory11

if	AMSTRAD
	dw	offset MOUSE:CallSetupMemory5
	dw	offset MOUSE:CallRestoreMemory5
else	; NOT AMSTRAD
	dw	offset MOUSE:CallSetupMemory4
	dw	offset MOUSE:CallRestoreMemory4
endif	; NOT AMSTRAD

ifdef	LCD
	dw	offset MOUSE:CallSetupMemory12
	dw	offset MOUSE:CallRestoreMemory12
endif	; LCD

PatchLength5	equ	($ - PatchStart5)

endif	; comdrv
endif	; NOT V820

PatchStart6	equ	$

	dw	offset MOUSE:Offset_BusIODelay1
	dw	offset MOUSE:Offset_BusIODelay2
	dw	offset MOUSE:Offset_BusIODelay3
	dw	offset MOUSE:Offset_BusIODelay4
	dw	offset MOUSE:Offset_BusIODelay5
	dw	offset MOUSE:Offset_BusIODelay6
	dw	offset MOUSE:Offset_BusIODelay7
	dw	offset MOUSE:Offset_BusIODelay8

PatchLength6	equ	($ - PatchStart6)

PatchStart7	equ	$

	dw	offset MOUSE:Offset_SerialIODelay1
	dw	offset MOUSE:Offset_SerialIODelay2

PatchLength7	equ	($ - PatchStart7)

;
; Following used for Ericsson routines patching
;

PatchStart4	equ	$

	dw	offset MOUSE:PatchCallflip_di
	dw	offset MOUSE:PatchCallreflip_di
	dw	offset MOUSE:PatchCallflip_si
	dw	offset MOUSE:PatchCallreflip_si

PatchLength4	equ	($ - PatchStart4)

EricssonOffset	dw	0, OpEricssonLength1, OpEricssonLength2, OpEricssonLength3

;
; C O D E
;

if	sysdrv
	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing
else	; NOT sysdrv
	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:MOUSE
endif	; NOT sysdrv

ms$init		proc	near

if	sysdrv
	mov	ax,cs			; Make DS = CS
	mov	ds,ax
	assume	ds:MOUSE
endif	; sysdrv

	cld

;
; Don't allow user to abort during init time and leave the interrupt
;	vectors "stranded"
;

	mov	ax,2523h		; Point Ctrl Break routine to us
	mov	dx,offset MOUSE:HandleCtrlBreak ; DS:DX -> Our Ctrl Break handler
	int	21h

if	IBM
	mov	dx,OffStartMsg
	call	DisplayMessage		; Print the startup message
endif	; IBM

	mov	ax,3533h		; Check if the mouse is already
					; installed.
	int	21h
	assume	es:nothing
	mov	ax,es
	or	ax,bx			; Is int 33 vector zero?
	jz	ToNoMouseInstalled	; Yes - skip
	mov	si,es			; Save segment value

;
; Check that whatever is on the int 33 vector is a mouse driver by doing
; a double swap of user interrupt subroutines and seeing if the same value
; was returned.
;

	xor	cx,cx			; Set call mask to no interrupts (0)
	mov	dx,MDCPattern		; Set offset to a known pattern
	mov	es,dx			; Set segment to a known pattern
	assume	es:nothing
	mov	ax,20			; Swap interrupt routines
	int	33h
	assume	es:nothing
	mov	di,es
	cmp	di,MDCPattern		; Did segment change?
	jne	@F			; Yes - skip
	cmp	dx,di			; Did offset change

@@:
	pushf				; Save result of compares
;	mov	ax,20			; Swap interrupt routines back
					; (AX still 20 from previous call)
	int	33h
	assume	es:nothing
	popf				; Did mouse respond to first call?

ToNoMouseInstalled:
	jz	NoMouseInstalled	; No - skip
	mov	di,es
	cmp	di,MDCPattern		; Did segment change?
	jne	NoMouseInstalled	; Yes - skip
	cmp	dx,di			; Did Offset change?
	jne	NoMouseInstalled	; Yes - skip
	mov	[InstalledDriverOff],bx ; Save address of installed mouse
	mov	[InstalledDriverSeg],si	; (Which has original es)

;-----------------------------------------------------------------------
; Mouse already installed
;-----------------------------------------------------------------------

if	IBM
	mov	dx,OffErrInstalled	; Mouse already installed msg

if	comdrv
	mov	[ExitCode],WarningAlreadyInstalled ; Mouse already installed
endif	; comdrv

	jmp	Abort
else	; NOT IBM
	inc	[fMouseInstalled]	; Flag mouse is installed

if	comdrv

if	Intl
	mov	ax,35			; Get current language setting
	mov	bx,-1
	int	33h
	cmp	bx,-1			; Language setting returned?
	je	@F			; jif no
	mov	byte ptr [Language],bl	; Save current language setting

@@:
endif	; Intl

	mov	si,offset MOUSE:com_parms	; DS:SI points to command line string
	mov	cl,[parm_count]		; CL = # of characters in command line
					; string
	xor	ax,ax			; Make AH = 0 in case we skip
	or	cl,cl			; Do we have any characters?
	jz	@F			; No - skip
	call	scan_switch		; Returns ZF=1 if no switches
	mov	dx,OffErrParm		; Assume illegal parameter
	jc	ToAbort1		; Bad switch syntax
	or	al,al
	mov	dl,OffErrChgPort	; Can't specify port if already loaded
	jnz	ToAbort2		; Jif error

@@:
	mov	dx,OffMsgEnabled	; Load 'mouse enabled' message
	cmp	[fSwitchFound],FALSE	; Any command line switches?
	je	EnableMouse		; No, just do enabled message
	call	SetSwitch		; Yes, make switches take effect
	cmp	[off_swt],false		; Is Unload/disable mouse switch set
	jne	ToUnload		; Jif Unload/disable installed mouse
	mov	dx,OffSwtMsg		; Load 'switches passed to driver'

EnableMouse:
	mov	ax,32			; Enable mouse driver
	int	33h
	mov	[ExitCode],WarningEnabled ; Flag mouse enabled
	or	ax,ax			; Was there an error?
	jnz	@F			; No - skip
	mov	[ExitCode],WarningDisabled ; Flag mouse not enabled
	mov	dx,OffMsgDisabled	; Disabling mouse error message

@@:
else	; NOT comdrv
	mov	dx,OffErrInstalled	; Error if more than 1 mouse.sys in
endif	; NOT comdrv			; config.sys file

	jmp	abort

if	comdrv

ToUnload:
	jmp	UnLoadMouse

endif	; comdrv

endif	; NOT IBM

;-----------------------------------------------------------------------
; Mouse Driver not already installed
;-----------------------------------------------------------------------

NoMouseInstalled:
ifndef	V820
if	comdrv
	call	InDosBox		; Trying to install from DOS Box?
	or	ax,ax
	jnz	@F			;  No - continue install
	mov	dx,OffErrRemoved	; Can't install from within DOS box
	mov	[ExitCode],ErrorNotFound
	jmp	abort
endif	; comdrv
endif	; NOT V820

ifndef	V820
	mov	ax,ABS0			; Get system tick count (40H:6CH)
	mov	es,ax			;  for power management
	assume	es:ABS0
	mov	bx,offset ABS0:TIMER_LOW
	mov	ax,es:[bx]
	mov	word ptr [SystemTime],ax
	mov	ax,es:[bx+2]
	mov	word ptr [SystemTime+2],ax
endif	; NOT V820

ife	IBM

if	sysdrv

ifdef	V820
	call	GetMouseINI		; Parse MOUSE.INI
endif	; V820

	lds	si,[ptrsav]		; DS:SI points to structure
	assume	ds:nothing
	lds	si,dword ptr ds:[si].pBPB ; DS:SI points to config.sys
					; command line string
	assume	ds:nothing
	call	scan_switch		; process command line
	mov	dx,cs			; set ES and DS to Code Segment
	mov	es,dx
	assume	es:MOUSE
	mov	ds,dx
	assume	ds:MOUSE
	mov	dx,OffErrParm
	jc	ToAbort1		; Bad switch syntax
	jnz	ToAbort1		; Spec'd "OFF" - not legal for .SYS
else	; NOT sysdrv

	call	GetMouseINI		; Parse MOUSE.INI

if	HP
	xor	ax,ax			; Make sure port switch seen flag = 0
endif	; HP

	mov	si,offset MOUSE:com_parms	; DS:SI points to command line string
	mov	cl,[parm_count]		; CL = # of characters in command line
					; string
	or	cl,cl			; Do we have any characters?
	jz	FndMseHdw		; No - skip
	call	scan_switch		; process command line
	mov	dx,OffErrParm
	jc	ToAbort1		; Bad switch syntax
	mov	dl,OffErrRemoved
	jnz	ToAbort3		; Spec'd "OFF", but mouse not installed
endif	; NOT sysdrv

ifdef	V820
if	comdrv
	call	InDosBox		; Trying to install from DOS Box?
	or	ax,ax
	jnz	@F			;  No - continue install
	mov	dx,OffErrInDosBox	; Can't install from within DOS box
	mov	[ExitCode],ErrorNotFound
	jmp	abort

ToAbort1:
	mov	[ExitCode],ErrorBadParameter
	jmp	abort

ToAbort2:
	mov	[ExitCode],ErrorChangePort
	jmp	abort

@@:
endif	; comdrv
endif	; V820

ifdef	Arabic
	mov	[fNoSpriteVideo7],true	; No Sprite support for Arabic

ifdef	LCD
	mov	[fLCDType],SMALL	; No LCD solution for Arabic
	mov	[fLCDColor],NORMAL
	mov	[fLCDGrow],false
endif	; LCD

ifndef	V820
	mov	[emm_swt],false		; Mouse must be loaded into low memory
	mov	[HiMem_swt],false
endif	; NOT V820
endif	; Arabic

if	HP
	push	ax			; Save AL = Port switch seen flag
endif	; HP

	call	SetSwitch		; Make switches take effect

if	HP
	pop	ax			; Restore AL = Port switch seen flag
endif	; HP

endif	; NOT IBM

	jmp	short FndMseHdw		; Go find mouse hardware

if	sysdrv

ToAbort1:
	jmp	abort
else	; NOT sysdrv

ifndef	V820
ToAbort1:
	mov	[ExitCode],ErrorBadParameter
	jmp	abort

ToAbort2:
	mov	[ExitCode],ErrorChangePort
	jmp	abort
endif	; NOT V820

ToAbort3:
	mov	[ExitCode],ErrorCantUnload
	jmp	abort
endif	; NOT sysdrv

ifdef	V820
	include	search.inc
else	; NOT V820
	include oldsrch.inc
endif	; NOT V820

;*****************************************************************************
;   We have located mouse and set up I/O parameters
;	SI = start of interrupt handler
;	CX = length of interrupt handler
;	DS = Code segment
;

if	sysdrv
	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing
else	; NOT sysdrv
	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:MOUSE
endif	; NOT sysdrv

MoveIntCode:
	mov	dx,cs			; Set ES = Code Segment
	mov	es,dx
	assume	es:MOUSE
	mov	dx,OffErrIntern		; 'Internal Error 1' message
	cmp	cx,MaxIntSize		; Is there enough room for the ISR?
	jbe	@F			; Yes, go move interrupt code

if	comdrv
	mov	[ExitCode],ErrorInternalError
endif	; comdrv

	jmp	abort			; No, abort

@@:
	mov	di,offset MOUSE:IntSpaceEnd	; Get end address of generic int loc
	sub	di,cx			; Compute address for int handler
	push	cx
	push	di
	push	si
	mov	ax,si			; Calc distance of move
	sub	ax,di
	mov	si,offset MOUSE:PatchStart6
.errnz	PatchLength6 AND 1		; Make sure it's even
	mov	cx,PatchLength6 / 2
	mov	di,offset mouse:MouseStateVars.SVMouseType
	cmp	byte ptr MOUSE:[di],MouseTypeBus
	je	@F
	cmp	byte ptr MOUSE:[di],MouseTypeSer
	jne	NoIODelays
	mov	si,offset MOUSE:PatchStart7
.errnz	PatchLength7 AND 1		; Make sure it's even
.errnz	((PatchLength7 / 2) GT 0FFH)
	mov	cl,PatchLength7 / 2

@@:
	mov	di,MOUSE:[si]
	add	MOUSE:[di],ax		; Add in delta relocation amount
	inc	si			; Move to next entry
	inc	si			; "
	loop	@B			; Do the whole table

NoIODelays:
	pop	si
	pop	di
	pop	cx
	mov	[IntRoutine],di		; Save in var, not on stack
	shr	cx,1			; Convert to word count
	jnc	@F			; jif even byte count
	movsb				; move odd byte

@@:
rep	movsw				; Move the code

ife	HP
	mov	[ThrowAwayCode],offset MOUSE:EgaCodeStart
endif	; NOT HP

ifndef	V820
ife	IBM
	xor	al,al
	cmp	[HiMem_swt],al		; Is HiMem move desired?
	je	NoHiMem			; No - skip
	mov	[emm_swt],al		; Can't be true if HiMem_swt true

NoHiMem:
endif	; NOT IBM
endif	; NOT V820

	mov	ax,cs
	mov	MOUSE:[RegData].IIS_Seg_Ptr,ax ; For Win 386 3.0
	mov	MOUSE:[Win386_Startup_Info].SIS_Instance_Data_Seg_Ptr,ax
	mov	word ptr [int10handler + 2],ax
	mov	word ptr [HWintHandler + 2],ax
	mov	word ptr [int2Fhandler + 2],ax
	mov	word ptr [int33handler + 2],ax

if	AMSTRAD
	mov	word ptr [int09handler + 2],ax
endif	; AMSTRAD

ifdef	LCD
	mov	word ptr [int08handler + 2],ax
endif	; LCD

	mov	word ptr [BasicAddr + 2],ax ; Set BASIC handler segment
	mov	word ptr [int2Fhandler],offset MOUSE:Int_2F
	mov	word ptr [int33handler],offset MOUSE:Int_33_entry
	mov	word ptr [int10handler],offset MOUSE:Int_10

ifdef	LCD
	mov	word ptr [int08handler],offset MOUSE:Int_08_entry
endif	; LCD

	mov	word ptr [BasicAddr],offset MOUSE:HandleBasic ; Set BASIC address
	mov	ax,[IntRoutine]		; Reset int vector for mouse
	mov	word ptr [HWintHandler],ax

if	AMSTRAD
	add	ax,3
	mov	word ptr [int09handler],ax
endif	; AMSTRAD

	mov	al,[vector]		; Get interrupt vector for mouse
	mov	ah,35h
	int	21h
	assume	es:nothing
	mov	word ptr [int_HW_vector],bx ; Save interrupt vector
	mov	word ptr [int_HW_vector + 2],es

if	sysdrv
	mov	dx,offset MOUSE:HWintStub
	mov	al,[vector]		;    interrupt handler
	mov	word ptr [Current_HW_int],dx   ; Save offset of new INT vector
	mov	ah,25h
	int	21h
endif	; sysdrv

;
; Now see if we need to wait for retrace on CGA or Olivetti/ATT
;
; Determine if CGA card is present
;

	mov	ax,screen		; Set DS to graphics screen segment
	mov	ds,ax
	assume	ds:screen

;
; TEST FOR COLOR CARD
; The following test MUST use word values.  Otherwise, it screws up on
; some monochrome systems.
;

	mov	di,03ffeh
	mov	bx,07ffeh
	mov	cx,screen:[di]		; Save original screen value
	mov	dx,screen:[bx]		; Save original screen value
	mov	screen:[bx],word ptr 1234H ; See if offsets 7FFEH and 3FFEH
	mov	ax,5678H
	mov	screen:[di],ax		; are the same - if so then we
	cmp	screen:[bx],ax		; have a color card
	mov	screen:[di],cx		; Restore original screen value
	mov	screen:[bx],dx		; Restore original screen value
	je	@F			; Yes - skip

;
;	We always need this because the ATT
;	fails the CGA test (retrace problem).
;
;	The following test is to determine if we are on a AT&T 6300
;	(or OLIVETTI M24/M19, or any clones derivated). In fact we are
;	checking the Copyright notice ("LO" is the beginning of
;	"OLIVETTI", remember that bytes are switch on 8086/8088).
;

	mov	ax,segROM		; Point into BIOS
	mov	ds,ax			; Two instructions needed
	assume	ds:segROM
	mov	ax,"LO"			; Look for "OL" as start of "OLIVETTI"
	cmp	word ptr segROM:[0C04AH],ax ; Is this a M19 series machine?
	je	@F			; Yes - skip
	cmp	word ptr segROM:[0C050H],ax ; Is this a M24 series machine?
	je	@F			; Yes - skip
	cmp	word ptr segROM:[0E017H],ax ; Is this a M28 series machine?
	je	@F			; Yes - skip
	cmp	word ptr segROM:[0C04CH],ax ; Is this an Olivetti 6300+ machine?
	jne	CheckGenius		; No - skip

@@:
	assume	ds:nothing
	mov	[fRetrace],ah		; fRetrace = TRUE

CheckGenius:
	assume	ds:nothing
	mov	ax,cs			; DS = Code segment
	mov	ds,ax			; Two instructions needed
	assume	ds:MOUSE
	call	ChkGenius		; Check for Genius VHR card
	cmp	[CardType],CTVHR	; Do we have a Genius?
	jne	@F			; No - skip

;
; At this point we relocate the VHRPut routine to overwrite the beginning
;	of the EGA/VGA code.  This routine is only used when a Genius
;	card is present.
;

	mov	di,ds
	mov	es,di
	assume	es:mouse
	mov	di,offset MOUSE:EgaCodeStart
	mov	word ptr [OffsetVHRPut],di ; Patch original reference to VHRPut
	mov	si,offset MOUSE:VHRPut
	mov	cx,OpVHRPutLength / 2
	movsb
rep	movsw
	mov	[ThrowAwayCode],offset MOUSE:EgaCodeStart + OpVHRPutLength
	jmp	InitMouse		; Yes - initialize the mouse

@@:
	assume	es:nothing
	call	CheckEricsson
	assume	es:nothing
	call	CheckHercules		; Check for Hercules card
	call	ChkSkyhawk		; Check for Vga before Ega
	mov	ax,1200h
	mov	bx,10h
	xor	cx,cx
	int	10h			; Get EGA information
	or	cx,cx
	jnz	@F			; Jif EGA present
	mov	ax,1200h
	mov	bx,10h
	mov	cx,0ffffh
	int	10h			; Get EGA information
	inc	cx
	jnz	@F
	jmp	Check3270		; Jif EGA not present

@@:
	mov	[CardType],CTEga	; EGA present
	mov	bx,offset mouse:ThrowAwayCode
	cmp	word ptr mouse:[bx],offset MOUSE:EgaCodeStart
	jne	@F
	mov	word ptr mouse:[bx],offset MOUSE:egaint10CodeStart

@@:
	mov	ax,0cc00h		; Command code to test for UltraVision
	int	10h			; See if the BIOS responds
	cmp	cx,0abcdh		; Is it Personics UltraVision?
	jne	@F			; No - skip
	mov	[fUltraVision],cl	; fUltraVision = TRUE

@@:
	mov	ah,InquireDriverNum	; Check for EGA.SYS
	xor	bx,bx
	int	10h
	or	bl,bh			; Is EGA.SYS present?
	mov	[fEgaSYS],bl		; Set fEgaSYS flag
	jnz	toInitMouse		; Yes - skip
	mov	bx,offset mouse:ThrowAwayCode
	cmp	word ptr mouse:[bx],offset MOUSE:egaint10CodeStart
	jne	@F
	mov	word ptr mouse:[bx],offset MOUSE:DestroyAllVideo

@@:
					; Otherwise keep that code!
	mov	MOUSE:[egaint10Data].IIS_Off_Ptr,offset MOUSE:egaint10DataStart
	mov	MOUSE:[egaint10Data].IIS_Seg_Ptr,cs	; Used for Win386 3.0
	xor	ax,ax
	cmp	[fVideo7],al		; VIDEO7 present? (AL=false)
	je	@F			;  No, check for Sprite
	add	[SizeStBlocks],OpSizeStBlock8
	mov	[OffsetBuffer],offset MOUSE:v7_screen_buffer ; Point to video 7 buffer
	mov	[OffsetSaveArea],offset MOUSE:v7_old_screen ; Pointer to area to save 
						    ; data under the cursor
	jmp	short DisposeCodeSet	;  Yes, we need VIDEO7 Code

@@:
	cmp	[fSprite],al
	je	DisposeCodeSet		; Jif no Sprite present
	add	[SizeStBlocks],OpSizeStBlock7  ; Add in size of Sprite vars

DisposeCodeSet:
	cmp	[fMonoPresent],1	; Is MONO board present and active?
	jbe	@F			;  No - skip
	mov	[fVGACode],al		; Clear flags which support VGA modes
	mov	[fVideo7],al		;   flags will be reset if switched
	mov	[fSprite],al		;   to VGA mode

@@:
	mov	ds,ax
	assume	ds:abs0
	mov	ah,[crt_mode]		; And initialize EGA.SYS
	mov	al,byte ptr [addr_6845]	; Get low byte CRTC io address
	mov	bx,cs			; DS = Code segment
	mov	ds,bx			; Two instructions needed
	assume	ds:MOUSE
	call	ChangeRegs		; reinitialize all shadow maps
					;   and EGA state info

toInitMouse:
	jmp	short InitMouse

Check3270:
	mov	ax,3000h		; Special video call to look for 3270
	xor	cx,cx
	mov	dx,cx
	int	10h
	or	dx,cx
	jz	InitMouse		; Not the 3270
	mov	[CardType],CT3270	; We're on a 3270

InitMouse:
;
; Copy the acceleration curve names in the appropriate language from the
;	strings in the initialization section to the array DefaultNamesTable.
;

	mov	ax,cs			; ES = Code Segment
	mov	es,ax
	assume	es:MOUSE

if	Intl
	mov	ax,NUM_CURVES * MAX_NAME_LEN ; Get size of curve name set
	mul	[Language]		; Calc offset to desired curve set
	mov	si,offset MOUSE:CurveNames
	add	si,ax			; point SI to curve set names
else	; NOT Intl
	mov	si,offset MOUSE:CurveNames
endif	; NOT Intl

	mov	di,offset MOUSE:DefaultNamesTable
	mov	bx,NUM_CURVES

CopyDefaultNames:
	mov	cx,MAX_NAME_LEN		; Get size (words) of curve name set
	cmp	byte ptr [di],bh	; Did MOUSE.INI put a name in?
	jne	SkipDefaultName		;  Yes - skip
	rep	movsb			; move curve name set

NextDefaultName:
	dec	bl
	jnz	CopyDefaultNames
	jmp	short DefaultNamesCopied

SkipDefaultName:
	add	di,cx
	add	si,cx
	jmp	NextDefaultName

DefaultNamesCopied:
; Restore the CountTable and AccelTable values to the default values.
	call	RestoreBallisticDefaults

	mov	ax,3510h		; Get int 10h handler
	int	21h
	assume	es:nothing
	cmp	[fEGASys],FALSE		; Is EGA.SYS present?
	jne	@F			; Yes - skip
	cmp	[CardType],CTEga	; If not EGA card,
	jne	@F
	mov	word ptr [Int10Vector],bx
	mov	word ptr [Int10Vector + 2],es
	mov	word ptr [Int_10_Vector],offset mouse:Int10Routine
	mov	word ptr [Int_10_Vector + 2],cs
	jmp	short MaybeSetInt10

@@:
	mov	word ptr [Int_10_Vector],bx ; Save int 10h handler
	mov	word ptr [Int_10_Vector + 2],es

MaybeSetInt10:

if	sysdrv
	mov	ax,2510h
	mov	dx,offset MOUSE:int10stub
	mov	word ptr [Current_int_10],dx   ; Save offset of new INT vector
	int	21h			; Reset int 10h handler
endif	; sysdrv

;
; Grab 2F vector only if all of data will reside in low memory
;

	mov	ax,352Fh		; Get int 2Fh handler
	int	21h
	assume	es:nothing
	mov	word ptr [Int_2F_Vector],bx ; Save int 2Fh handler
	mov	word ptr [Int_2F_Vector + 2],es

if	sysdrv
	mov	ax,252Fh
	mov	dx,offset MOUSE:int2Fstub
	mov	word ptr [Current_int_2F],dx   ; Save offset of new INT vector
	int	21h			; Reset int 2Fh handler
endif	; sysdrv

	mov	ax,3533h		; Get int 33h handler
	int	21h
	assume	es:nothing
	mov	word ptr [Int_33_Vector],bx ; Save int 33h handler
	mov	word ptr [Int_33_Vector + 2],es
	
if	sysdrv
	mov	dx,offset MOUSE:int33stub
	mov	word ptr [Current_int_33],dx   ; Save offset of new INT vector
	mov	ax,2533h
	int	21h			; Reset int 33h handler
endif	; sysdrv

if	AMSTRAD
	mov	ax,3509h		; Get int 09h handler
	int	21h
	assume	es:nothing
	mov	word ptr [int_09_vector],bx ; Save int 09h handler
	mov	word ptr [int_09_vector + 2],es

if	sysdrv
	mov	dx,offset MOUSE:KeyboardStub
	mov	word ptr [Current_int_09],dx   ; Save offset of new INT vector
	mov	ax,2509h
	int	21h			; Reset int 09h handler
endif	; sysdrv

endif	; AMSTRAD

ifdef	LCD
	mov	ax,3508h		; Get int 08h handler
	int	21h
	assume	es:nothing
	mov	word ptr [int_08_vector],bx ; Save int 08h handler
	mov	word ptr [int_08_vector + 2],es

if	sysdrv
	mov	dx,offset MOUSE:TimerStub
	mov	word ptr [Current_int_08],dx   ; Save offset of new INT vector
	mov	ax,2508h
	int	21h			; Reset int 08h handler
endif	; sysdrv

endif	; LCD

	cmp	[fSprite],FALSE		; Are we on C&T Sprite board?
	je	@F			; No - skip

;
; This code is not necessary if all applications go
;	thru Software Reset function
;

	call	_GrCurReset		; Reset all Cursor Registers

;
;---Load Default Cursor Pattern
;

	push	curht
	push	RealCursorWidth
	mov	ax,[OffScreenAddr]
	push	ax			; Video Memory Address / 4
	mov	ax,offset MOUSE:cursor_save
	push	ax
	call	_GrCurLoadPat
	assume	es:nothing
	add	sp,8			; Flush Parameters out of Stack

@@:
	mov	dx,OffEndMsg		; Load 'mouse installed' msg

ifdef	V820
	cmp	[fNotSupported],FALSE	; Was command line param not supported anymore?
	je	@F
	mov	dx,OffMsgNotSupported	; Load 'Param not supported, mouse installed' msg

@@:
endif	; V820

ife	IBM
	cmp	[fmsx],false
	je	@F			; Jif MSX not present
	mov	dl,OffEndMsxMsg		; Load 'MSX mouse installed' msg

@@:
endif	; NOT IBM

	mov	ax,cs
	mov	[ActiveSegment],ax	; Save code segment of mouse
	mov	word ptr [ContinueVector][2],ax

ifndef	V820
;
; Set up EMM if requested
;

	cmp	[emm_swt],false		; Is EMM move desired?
	je	NoEMM			; No - skip
	push	dx

;
; Check to see if EMM is installed, if found EQ is true
;

	mov	ax,3567h		; DOS get interrupt vector 67
	int	21h
	mov	di,000AH		; ES:DI points to where device name
					;   should be
	mov	si,offset MOUSE:EMM_device_name  ; DS:SI points to ASCIIZ string
					;   containing EMM device name
	mov	cx,8			; Length of device name
repe	cmpsb				; Compare the strings
	jne	EMM_not_present		; Jif EMM not present
	Enough_EMM_Pages		; Are there enough free EMM pages?
	jb	EMM_not_enough		;   No - skip
	Alloc_Mouse_EMM			; Allocate EMM for mouse code
	jnz	EMM_error		; Jif error allocating EMM
	Load_Mouse_EMM			; Map mouse EMM to active memory
	jnz	Free_EMM		; Jif error mapping EMM
	Get_EMM_PageFrame		; Get the page frame segment
	jz	EMM_Allocated		; Jif no error

Free_EMM:
	Free_Mouse_EMM

EMM_not_present:
EMM_not_enough:
EMM_error:
	mov	[emm_swt],false		; No EMM present

EMM_Allocated:
	pop	dx

NoEMM:
endif	; NOT V820

if	comdrv

	push	dx

ifndef	V820
ife	IBM
	call	HiMemVectors		; Set up interrupt vectors for HiMem
endif	; NOT IBM

	call	EMMVectors		; Set up interrupt vectors for EMM
endif	; NOT V820

	call	CompressDataCode
	assume	es:mouse

if	HP
	call	InstallHP		; Attempt to install HP mouse
endif	; NOT HP

ifdef	Arabic

ScheduleRoutine5	equ	$+1

	call	init_aramouse		; set arabic mouse stuff...
	or	ax,ax			; is everything right ???
	jz	arainit_ok		; Yes, so aramouse is properly installed
	pop	dx

ScheduleRoutine6	equ	$+1

	call	reset_aramouse		; No, there is something wrong
	jmp	short abort		; and we have to get out...
arainit_ok:				;
endif	; Arabic

	pop	dx
	call	DisplayMessage		; Print the installed message

	mov	es,[pEnvSeg]		; ES = Installed driver environment
					; block segment
	assume	es:nothing
	mov	ah,49h			; Free allocated memory function
	int	21h			; Let DOS free installed driver
					; environment block

;
; Before we leave, let's close all file handles in case we inherited some
;	which were open.  This fix is in direct response to the problem
;	caused by installing the mouse driver redirected through the
;	NUL device (mouse>nul), which leaves a file handle open.
;	Problem reported by Randy Bertram from IBM and solution
;	supplied by Ellen Gibel, PC Operating Systems, IBM Boca
;

	mov	bx,20			; Close 20 file handles (0 - 19)

@@:
	dec	bx			; Count another file handle closed
	mov	ah,3eh			; Command code to close file handle
	int	21h			; Tell DOS to close file handle
	or	bx,bx			; Any file handles left to do?
	jnz	@B			; Yes - loop
	call	FixStubs
	assume	es:MOUSE

ife	HP
	xor	ax,ax
	int	33h
	or	ax,ax			; Was there an error in reset?
	jnz	@F			; No - skip
	mov	[fExist],ax		; Flag mouse doesn't exists
	mov	dx,OffErrNotFnd
	mov	[ExitCode],ErrorNotFound
	jmp	short Abort		; Yes - skip

@@:
	mov	[fExist],-1		; Flag mouse exists
endif	; NOT HP

	mov	dx,[ThrowAwayCode]	; Get address of end of code
	int	27h			; Exit and Stay Resident

abort:
	assume	es:nothing

if	IBM
	mov	cx,[IBMMessage]		; Get IBM error msg
	jcxz	abort1			; Jif no error msg
	mov	dx,cx			; Set DX to error msg

abort1:
endif	; IBM

	call	DisplayMessage		; Print the error message
	mov	ah,4ch			; Exit with error code
	mov	al,[ExitCode]		; Return type of error
	int	21h			; Back to DOS
else	; NOT comdrv

	push	dx

ifndef	V820
ife	IBM
	call	HiMemVectors		; Set up interrupt vectors for HiMem
endif	; NOT IBM

	call	EMMVectors		; Set up interrupt vectors for EMM
endif	; NOT V820

	call	CompressDataCode
	assume	es:mouse

if	HP
	call	InstallHP		; Attempt to install HP mouse
else	; NOT HP
	xor	ax,ax
	int	33h
	or	ax,ax			; Was there an error in reset?
	jnz	@F			; No - skip
	mov	[fExist],ax		; Flag mouse doesn't exists
	mov	dx,OffErrNotFnd		; Load 'no mouse found' msg
	jmp	short Abort		; Yes - skip

@@:
	mov	[fExist],-1		; Flag mouse exists
endif	; NOT HP

	push	cs
	pop	es
	assume	es:mouse
	pop	dx

 	call	DisplayMessage		; Print the message (end)

;
; Set up segment and offset of end of driver
;
	mov	ax,[ThrowAwayCode]
	lds	bx,[ptrsav]
	assume	ds:nothing
	mov	word ptr ds:[bx].pEndResidentProgramCode,ax
	mov	word ptr ds:[bx].pEndResidentProgramCode + 2,cs
	mov	ds:[bx].Status,B$DONE	; Done with no error
	ret				; Return via common device driver exit

abort:
	assume	ds:MOUSE
	assume	es:nothing
	call	DisplayMessage		; Print the message (error)
	mov	ah,30h			; Command code to check DOS version
	int	21h			; Ask DOS for version number
	xchg	ah,al			; Swap major and minor version number
	mov	cx,ax			; Save it for later

;
; Set up segment and offset of end of driver
;

	lds	bx,[ptrsav]
	assume	ds:nothing
	mov	WORD PTR ds:[bx].pEndResidentProgramCode + 2,cs
	xor	ax,ax
	mov	WORD PTR ds:[bx].pEndResidentProgramCode,ax
					; End of driver = CS:0 shows no
					; load required
	cmp	cx,31FH			; Is it DOS 3.31 or better?
	jae	Setup_error3		; Yes - skip
	mov	[attrib],ax		; Pretend we're a block device
					; This invalids the name and fakes
					; out DOS into unloading us (crashes
					; if tried with character device)
	mov	ds:[bx].NumberOfUnits,al ; Set up # units to 0
	cmp	cx,300H			; Is it DOS 3.00?
	je	ForceResident		; Yes - skip
	cmp	cx,30AH			; Is it DOS 3.10?
	jne	Setup_error3		; No - skip

;
; Residency not wanted - but we have to anyway, because DOS 3.00 and 3.10
;	crash after exiting with size=0 for a block device drivers.
;	DOS 3.31 or better handles error exit (size=0) correctly for
;	character device drivers.
;

ForceResident:
	mov	WORD PTR ds:[bx].pEndResidentProgramCode,offset MOUSE:ThrowAwayAll

Setup_error3:
	mov	ds:[bx].Status,B$DONE OR B$ERROR OR B$GeneralFailure
					; Cry to DOS
	ret				; Return via common device driver exit
endif	; NOT comdrv

ms$init		endp

;
; S U B R O U T I N E S
;

;-----------------------------------------------------------------------------
;
; VHRPut -- Put the cursor into the MDS Genius VHR screen buffer.
;
;	    AND and XOR the cursor shape into the screen buffer.
;
;  Entry:  CX = cursor height
;	   BP = cursor width in words
;	   DS:DI = address of the upper left bit in the screen buffer
;	   DS:SI = address of 1st byte of the AND mask
;	   DS:BX = address of 1st byte of the XOR mask
;
;  Exit:   None
;
; Alters:  AX, BX, CX, DX, SI, DI, ES
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

VHRPut	proc	near

	mov	es,[SegmentBuffers]
	assume	es:nothing

VHRPut1:
	mov	dx,bp			; DX = cursor width in words

@@:
	lodsw				; Get AND mask
	and	ax,es:[di]		; AND it with the screen buffer
	xor	ax,ds:[bx]		; XOR it with XOR mask
	stosw				; Put the result into the screen buffer
	inc	bx			; Point to next XOR mask word
	inc	bx			; (lodsw & stosw take care of si & di)
	dec	dx			; Decrement cursor width word counter
	jnz	@B			; Branch if more words in current scan
					; line do one more byte to handle
					; masks shift
	lodsb				; Get AND mask
	and	al,es:[di]		; AND it with the screen buffer
	xor	al,ds:[bx]		; XOR it with XOR mask
	stosb				; Put the result into the screen buffer
	inc	bx			; Point to next XOR mask byte
					; (lodsb & stosb take care of si & di)
	inc	di			; Point to next screen buffer location
	inc	di
	loop	VHRPut1			; Branch if more scan lines to do
	ret

VHRPutLength	equ	($ - VHRPut)

.errnz		(VHRPutLength - OpVHRPutLength)

VHRPut	endp

;-----------------------------------------------------------------------------
;
; flip_di, flip_si, & reflip_si
;
; These routines are used to handle the Ericsson Computer's high resolution
; graphics display mode.  If any other display mode is in use, these routines
; simply do a return.  The SetMasks sub-routine changes the RET's at the
; beginning of these routines to NOP's if the Ericsson high-resolution mode
; is detected, otherwise it changes the RET's to RET's in case they were
; previously changed to a NOP's.  The Ericsson display mode is similar to the
; AT&T 640x400 display mode.  The screen scan lines are broken into groups of
; 4 (as opposed to the CGA odd/even groups).  On an AT&T 640x400 display the
; offsets for group of four scan lines are 0, 2000h, 4000h, 6000h.  On an
; Ericsson display the offsets are 0, 4000h, 2000h, 6000h.  This routine looks
; at the display offset in di and adds 2000h to it, if it is in the range
; 2000h-3fffh, or subtracts 2000h from it, if it is in the range 4000h-5fffh.
; If the offset isn't in either of these ranges, nothing is touched.  Note
; that calling either of these routine twice without modifying the high byte
; of the appropriate register (di or si) will always restore the high byte of
; the register to its initial value.
;
;-----------------------------------------------------------------------------
;
; flip_di
;
; Entry: DI = screen offset
;	 BX = Data segment for RELOC
;
; Exit:  DI = Ericsson screen offset
;
; Alters: None
;
;-----------------------------------------------------------------------------
;
; reflip_di
;
; Entry: DI = screen offset + 1
;	 BX = Data segment for RELOC
;
; Exit:  DI = Ericsson screen offset
;
; Alters: None
;
;-----------------------------------------------------------------------------
;
; flip_si
;
; Entry: SI = screen offset
;	 [curwd] = offset correction -1
;	 BP = Data segment for RELOC
;
; Exit:  SI = Ericsson screen offset
;
; Alters: None
;
;-----------------------------------------------------------------------------
;
; reflip_si
;
; Entry: SI = screen offset + 1
;	 BP = Data segment for RELOC
;
; Exit:  SI = Ericsson screen offset
;
; Alters: None
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:nothing, es:nothing, ss:nothing

flip_di		proc	near

	push	ds			; Save DS
	mov	ds,bx
	assume	ds:mouse
	cmp	[fEricssonHiRes],false	; Hi res Ericsson mode?
	je	flip_di_done		; No - skip
	push	ax
	mov	ax,di			; AX = screen offset

flip_di_0:
	cmp	ah,20h			; Check bottom of modify range
	jl	no_flip			; Branch if below bottom of range
	cmp	ah,40h			; Check for end scanline 2 or start 1
	jl	@F			; Branch if scanline 2
	cmp	ah,60h			; Check for end of scan line 1
	jge	no_flip			; Branch if above top of range
	sub	di,2000h		; This does the trick described above
	jmp	short no_flip

@@:
	add	di,2000h		; This does the trick described above
	pop	ax

flip_di_done:
	pop	ds
	assume	ds:nothing
	ret

EricssonLength1	equ	($ - flip_di)

.errnz		(EricssonLength1 - OpEricssonLength1)

flip_di		endp

	assume	cs:mouse, ds:nothing, es:nothing, ss:nothing

reflip_di	proc	near

	push	ds			; Save DS
	mov	ds,bx
	assume	ds:mouse
	cmp	[fEricssonHiRes],false	; Hi res Ericsson mode?
	je	reflip_di_done		; No - skip
	push	ax
	mov	ax,di			; AX = screen offset
	dec	ax
	jmp	short flip_di_0

no_flip:
	pop	ax

reflip_di_done:
	pop	ds
	assume	ds:nothing
	ret

EricssonLength2	equ	($ - flip_di)

.errnz		(EricssonLength2 - OpEricssonLength2)

reflip_di	endp

	assume	cs:mouse, ds:nothing, es:nothing, ss:nothing

flip_si		proc	near

	push	ds			; Save DS
	mov	ds,bp
	assume	ds:mouse
	cmp	[fEricssonHiRes],false	; Hi res Ericsson mode?
	je	flip_si_done		; No - skip
	push	ax
	mov	ax,si			; AX = screen offset
	add	ax,[curwd]		; Adjust for buffer width
	inc	ax

flip_si_0:
	cmp	ah,20h			; Check bottom of modify range
	jl	no_flip			; Branch if below bottom of range
	cmp	ah,40h			; Check for end scanline 2 or start 1
	jl	@F			; Branch if scanline 2
	cmp	ah,60h			; Check top of modify range
	jge	no_flip			; Branch if above top of range
	sub	si,2000h		; This does the trick described above
	jmp	short no_flip

@@:
	add	si,2000h		; This does the trick described above
	pop	ax

flip_si_done:
reflip_si_done:				; Mind if we use your ret?  Thanks.
	pop	ds
	assume	ds:nothing
	ret

EricssonLength3	equ	($ - flip_di)

.errnz		(EricssonLength3 - OpEricssonLength3)

flip_si		endp

	assume	cs:mouse, ds:nothing, es:nothing, ss:nothing

reflip_si	proc	near

	push	ds			; Save DS
	mov	ds,bp
	assume	ds:mouse
	cmp	[fEricssonHiRes],false	; Hi res Ericsson mode?
	je	reflip_si_done		; No - skip
	push	ax
	mov	ax,si			; AX = screen offset
	dec	ax
	jmp	short flip_si_0

EricssonLength4	equ	($ - flip_di)

.errnz		(EricssonLength4 - OpEricssonLength4)

reflip_si	endp


ifndef	V820
ife	IBM

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

HiMemVectors	proc	near

	mov	bx,offset mouse:HiMem_swt
	cli
	cmp	byte ptr mouse:[bx],0	; Should we move the code?
	jne	SetHiMem		;  Yes - skip

HiMemFail:
	mov	byte ptr mouse:[bx],0	; No HiMem
	jmp	short HiMemDone

;
; Check if have HiMem driver
;

SetHiMem:
	mov	ax,4300h	; Must have HiMem driver to use HiMem
	int	2fh
	cmp	al,80h
	jne	HiMemFail

;
; Get address of drivers control function
;

	mov	ax,4310h	
	int	2fh
	assume	es:nothing
	mov	word ptr [XMScontrol],bx
	mov	word ptr [XMScontrol+2],es

;
; Get XMS driver version number
;
;	xor	ah,ah
;	call	[XMScontrol]
;	mov	[XMSversion],ax
;	mov	[XMSrevision],bx

;
; Get amount of available hma
;
;	mov	ax,4a01h
;	int	2fh
;	mov	[HMAavail],bx		; store in variable in case need later

;
; Check if amount available enough to reloc mouse
;
;	mov	ax,RELOCamount
;	cmp	bx,ax
;	ja	@F
;	print	msg4
;	jmp	exit

;
; Check if DOS version: If using DOS 5 can allocate just what is needed,
; 			with previous versions of DOS all HiMem will be used.
;
	mov	ah,30h		; Get DOS version
	int	21h
	cmp	al,10		; Is this really OS/2?
	jae	HiMemFail	; Yes - skip
	cmp	al,5		; This program requires DOS 5 or better
	jge	HaveDOS5

;
; Don't have DOS support for himem so must try to allocate all of it
;
	mov	dx,[ThrowAwayCode]	 ; dx = amount of memory needed
	sub	dx,[IntRoutine]
	mov	ah,01h
	call	[XMScontrol]
	cmp	ax,1h
	jne	HiMemFail
	mov	di,0ffffh     ; set the registers so the rest of HiMem
	mov	es,di	      ;    init code can be shared
	assume	es:nothing
	mov	di,10h
	jmp	short HiMemAllocated


HaveDOS5:
;
; Allocate the memory needed = ThrowAwayCode-[IntRoutine]
;

	mov	bx,[ThrowAwayCode]	; Last code location + 1
	sub	bx,[IntRoutine]		; Get beginning of relocation code
	inc	bx			; bx = amount of memory needed
	mov	ax,4a02h
	int	2fh			; es:di = ffff:ffff if failure
	assume	es:nothing
	cmp	di,0ffffh
	je	HiMemFail

;
; Store the pointer to the allocated high memory area
;
HiMemAllocated:
	push	di
	push	es
	mov	ah,05h			; Local Enable A20
	mov	[fInHiMem],ah		; set flag to true so stubs 
					; can make sure to turn on A20
	call	[XMScontrol]

;
; At this point can start to relocate the mouse code to high mem
;

	pop	es
	assume	es:nothing
	pop	di
	call	MoveMouseCode
	mov	[ThrowAwayCode],offset MOUSE:MouseInterruptHandler

HiMemDone:
	sti
	ret

HiMemVectors	endp

endif	; NOT IBM


	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

EMMVectors	proc	near

;
; Reset interrupt vectors
;

	cmp	[emm_swt],false		; Using EMM?
	je	EMMVectorsDone		;  No - skip
	mov	[fEMM],1		; EMM has been installed
	mov	es,[EMM_PageSegment]	; Get page frame segment for mouse EMM
	mov	[SegmentBuffers],es

;
; Move mouse code to EMM
;
	xor	di,di			; Set ES:DI to destination for code
	call	MoveMouseCode
	mov	[ThrowAwayCode],offset MOUSE:MouseInterruptHandler

EMMVectorsDone:
	ret

EMMVectors	endp

endif	; NOT V820

;***********************************************************************
; MoveMouseCode - Move the usable mouse code.
;
;	Assumes that the mouse can be move from low to high memory offset
;	and will not overwrite itself if it moves from high to low memory
;	offset.
;
; Entry: ES:DI = destination of mouse code
;	 [ThrowAwayCode] = end of usable mouse code
;
; Exit:	 AX contains distance of the move
;
; Uses:	AX, BX, CX, DX, DI, SI
;***********************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

MoveMouseCode	proc	near

	mov	dx,di			; Save destination offset
	sub	dx,[IntRoutine]		; Calc amount to shift
	mov	ax,dx

;
; Special cases
;

	add	[MoveAction],ax
	add	[PutAction],ax
	add	[CheckSumStart],ax
	add	word ptr [int33handler],ax
	add	word ptr [int2Fhandler],ax
	add	word ptr [int10handler],ax
	add	word ptr [HWinthandler],ax
	add	word ptr [BasicAddr],ax

if	AMSTRAD
	add	word ptr [int09handler],ax
endif	; AMSTRAD

ifdef	LCD
	add	word ptr [int08handler],ax
endif	; LCD

if	HP
	add	word ptr [HPinthandler],ax
endif	; HP

	mov	ax,es
	mov	word ptr [int33handler + 2],ax
	mov	word ptr [int2Fhandler + 2],ax
	mov	word ptr [int10handler + 2],ax
	mov	word ptr [HWinthandler + 2],ax
	mov	word ptr [BasicAddr + 2],ax

if	AMSTRAD
	mov	word ptr [int09handler + 2],ax
endif	; AMSTRAD

ifdef	LCD
	mov	word ptr [int08handler + 2],ax
endif	; LCD

if	HP
	mov	word ptr [HPinthandler + 2],ax
endif	; HP

	mov	word ptr [ContinueVector + 2],ax
	cmp	word ptr [Int10Vector],0	; Is Int10Vector used?
	je	@F				;  No - skip
	add	word ptr [Int_10_Vector],dx
	mov	word ptr [Int_10_Vector + 2],ax

@@:
	mov	ax,dx
	mov	si,offset MOUSE:PatchStart ; Start of patch table
.errnz	OpPatchLength AND 1		; Make sure it's even
	mov	cx,OpPatchLength / 2	; Get length in words

@@:
	add	word ptr MOUSE:[si],ax	; Add in delta relocation amount
	inc	si			; Move to next entry
	inc	si			; "
	loop	@B			; Do the whole table

	mov	si,offset MOUSE:PatchStart2 ; Start of patch table
.errnz	OpPatchLength2 AND 1		; Make sure it's even
.errnz	((OpPatchLength2 / 2) GT 0ffh)
	mov	cl,OpPatchLength2 / 2	; Get length in words

@@:
	add	word ptr MOUSE:[si],ax	; Add in delta relocation amount
	inc	si			; Move to next entry
	inc	si			; "
	loop	@B			; Do the whole table

	mov	si,offset MOUSE:PatchStart3 ; Start of patch table
.errnz	PatchLength3 AND 1		; Make sure it's even
.errnz	((PatchLength3 / 2) GT 0ffh)
	mov	cl,PatchLength3 / 2	; Get length in words

@@:
	mov	bx,MOUSE:[si]		; SI -> Code location to patch
	add	word ptr MOUSE:[bx],ax	; Add in delta relocation amount
	inc	si			; Move to next entry
	inc	si			; "
	loop	@B			; Do the whole table

ifdef	Arabic
	mov	si,offset MOUSE:AraPatchStart ; Start of patch table
	mov	cl,OpAraPatchLength / 2	; Get length in words

@@:
	add	word ptr MOUSE:[si],ax	; Add in delta relocation amount
	inc	si			; Move to next entry
	inc	si			; "
	loop	@B			; Do the whole table
endif	; Arabic

ifndef	V820
if	comdrv
	push	ax			; Save distance of move
	push	di
	mov	si,offset MOUSE:PatchStart5 ; Start of patch table
.errnz	PatchLength5 AND 1		; Make sure it's even
.errnz	((PatchLength5 / 2) GT 0ffh)
	mov	cl,PatchLength5 / 2	; Get length in words
	mov	ax,9090h		; Couple of NOPs
	mov	bx,offset mouse:int33stub - 5ch

@@:
	mov	di,MOUSE:[si]		; SI -> Code location to patch
	mov	dl,[fInHiMem]		; Going into HiMem?
	or	dl,[fEMM]		; Or EMS?
	jnz	HandleRelocCase		; Yes - skip
	stosw				; Overlay call with NOPs
	stosb				; "
	jmp	short NextEntry

HandleRelocCase:
	inc	di			; Now point to address
	add	mouse:[di],bx		; Compensate for relocation

NextEntry:
	inc	si			; Move to next entry
	inc	si			; "
	loop	@B			; Do the whole table
	pop	di
	pop	ax			; Restore distance of move
endif	; comdrv
endif	; NOT V820

	mov	si,[IntRoutine]		; Get beginning of relocation code
	mov	cx,[ThrowAwayCode]	; Last code location + 1
	sub	cx,si			; Get length of move
	shr	cx,1
	jnc	@F
	movsb

@@:
rep	movsw

	ret

MoveMouseCode	endp

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

CompressDataCode	proc	near

	mov	ax,ds
	mov	es,ax			; ES = Data Segment
	assume	es:MOUSE
	xor	al,al			; AL = FALSE
	mov	di,offset MOUSE:MouseInterruptHandler
	cmp	[fVideo7],al		; Using Video7?
	jne	@F			;  Yes - need all the data, so move int handler
	mov	di,offset MOUSE:SpriteDataStart
	add	di,SpriteDataSize
	cmp	[fSprite],al		; Using Sprite?
	jne	@F			;  Yes - move code to end of sprite data
	mov	di,offset MOUSE:EgaDataStart
	cmp	[CardType],CTEga	; On an EGA/VGA card?
	jne	@F			; No - skip
	mov	di,offset MOUSE:egaint10DataStart
	cmp	[fEgaSYS],al		; Using EGA.SYS?
	jne	@F			; Yes - move code to end of EGAINT10 data
	add	di,egaint10DataSize

@@:

ifndef	V820
	cmp	[fEMM],al		; Using EMM?
	jne	@F			;  Yes - code already moved to EMM
	cmp	[fInHiMem],al		; Using HiMem?
	jne	@F			;  Yes - code already moved to HiMem
endif	; NOT V820

	push	dx
	call	MoveMouseCode		; Move the code over the unused data
	pop	dx
	add	[ThrowAwayCode],ax
	add	[IntRoutine],ax
	ret

ifndef	V820
@@:

if	comdrv
	mov	si,offset MOUSE:PatchStart5 ; Start of patch table
.errnz	PatchLength5 AND 1		; Make sure it's even
	mov	cx,PatchLength5 / 2	; Get length in words
	mov	ax,offset mouse:SetupMemory
	sub	ax,di

@@:
	mov	bx,MOUSE:[si]		; SI -> Code location to patch
	inc	bx			; Now point to address
	sub	mouse:[bx],ax		; Compensate for relocation
	inc	si			; Move to next entry
	inc	si			; "
	loop	@B			; Do the whole table

	mov	si,offset mouse:SetupMemory ; Get beginning of relocation code
.errnz	((OpSRLength / 2) GT 0ffh)
	mov	cl,OpSRLength / 2	; Get length of move

rep	movsw
endif	; comdrv

	mov	[ThrowAwayCode],di
	ret
endif	; NOT V820

CompressDataCode	endp


;
; HandleCtrlBreak - Trap Ctrl Break (^C) so that the interrupt
;			vectors aren't "stranded" if the user aborts
;			during init time.
;

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

HandleCtrlBreak		proc	far

	iret

HandleCtrlBreak		endp

ifndef	V820
	include	oldsrch2.inc
endif	; NOT V820

;****************************************************************************
; ChkSkyhawk - check if the IBM skyhawk display card is present
;
; 	     - Will also check for Chips & Technologies Sprite board, and
;              the Video Seven Fastwrite or VRAM board, if necessary
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ChkSkyhawk	proc	near

	mov	ax,1a00h		; Do special int 10h call
	xor	bx,bx
	int	10h
	cmp	al,1ah
	jne	VGABoardRET		; Jif not VGA
	mov	di,offset mouse:fMonoPresent
	cmp	bh,1
	je	@F			; Jif Mono board present and not active
	cmp	bl,1
	jne	IsVGAPresent		; Jif Mono board not present
	inc	byte ptr mouse:[di]	; Mono board is active

@@:
	inc	byte ptr mouse:[di]	; Mono Board is present

IsVGAPresent:
	cmp	bl,7
	je	@F			; Jif VGA
	cmp	bl,8
	je	@F			; Jif VGA
	cmp	bh,7
	je	@F			; Jif VGA
	cmp	bh,8
	jne	VGABoardRET		; Jif not VGA

@@:
	mov	[fVGACode],al		; fVGACode = TRUE
	mov	[fVGACodeSave],al	; Save copy for dual display mode
					;   (Must contain exact copy)
	cmp	[fNoSpriteVideo7],false	; if fNoSpriteVideo7 switch set then
	jne	VGABoardRET		;   pretend sprite or video7 not present
	call	CheckSprite
	cmp	[fSprite],false
	jne	VGABoardRET		; Jif Sprite not present
	call	CheckVideo7		; Now VideoSeven FASTWRITE or VRAM

VGABoardRET:
	ret

ChkSkyhawk	endp


	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

CheckSprite	proc	near

	call	CheckID			; Check PC/AT environment
	jz	VGA_Present		; CHIPS 82C45X is present

	mov	ah,0c0h			; Get configuration parameters
	int	15h
	assume	es:nothing
	or	ah,ah			; Check if int 15 present
	jnz	Not82C452		; Branch if int 15 not there
	test	byte ptr es:[bx + 5],2	; Is Microchannel present?
	jz	Not82C452		; jif not present

;
; Setup for CHIPS VGA in Microchannel Environment
;

	mov	[SetupAddr],MCVGA_SETUP	; VGA setup port for Microchannel
	mov	[SetupData],0ffdfh	; AL = dfH to put VGA in setup mode
					; AH = ffH to put VGA in normal mode
	mov	[SetupModeExit],0ffh	; Set VGA setup mode

;
;---Read CHIPS & TECHNOLOGIES VGA ID
;

	call	CheckID			; Check microchannel environment
	jnz	Not82C452		; CHIPS 82C45X is not present

;
; Chips VGA Present
;---Open Extended Space
;

VGA_Present:
	call	_GrOpenExtRegs

;
;---Verify VGA is 82C452
;

	mov	dx,EGA_BASE + EXTR_ADDR
	xor	al,al			; Register Index 0
	out	dx,al
	inc	dx
	IODelay
	in	al,dx			; AL = Extended Reg 0
	and	al,0f0h			; Extract Upper Nibble
	cmp	al,10h
	jnz	Not82C452
	mov	[fSprite],al		; fSprite = TRUE
	mov	[fSpriteSave],al	; Save copy for dual display mode
					;   (Must contain exact copy)
	mov	[ThrowAwayCode],offset MOUSE:KeepSprite
	cmp	[fEgaSYS],false		; Is EGA.SYS present?
	je	@F			; No - skip
	mov	MOUSE:[egaint10Data].IIS_Off_Ptr,offset MOUSE:SpriteDataStart
	mov	MOUSE:[egaint10Data].IIS_Seg_Ptr,cs	; Used for Win386 3.0
	mov	MOUSE:[egaint10Data].IIS_Size,SpriteDataSize
	ret

@@:
	mov	MOUSE:[SuperVGAData].IIS_Off_Ptr,offset MOUSE:SpriteDataStart
	mov	MOUSE:[SuperVGAData].IIS_Seg_Ptr,cs	; Used for Win386 3.0
	mov	MOUSE:[SuperVGAData].IIS_Size,SpriteDataSize

Not82C452:
	ret

CheckSprite	endp

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

CheckID		proc	near

;
;---Read CHIPS & TECHNOLOGIES VGA ID
;

	mov	dx,[SetupAddr]		; VGA setup port
	mov	al,byte ptr [SetupData]	; VGA setup data
	cli				; Disable interrupts
	out	dx,al
	mov	dx,CHIPS_ID_REG		; CHIPS ID Port
	IODelay
	in	al,dx
	mov	ah,al			; Save ID in ah
	mov	dx,[SetupAddr]		; VGA Setup Port
	mov	al,[SetupModeExit]	; Getout of Setup Mode
	IODelay
	out	dx,al
	sti				; Enable interrupts
	cmp	ah,CHIPS_VGA_ID		; Look for CHIPS Signature
	ret

CheckID		endp


;****************************************************************************
; CheckVideo7 - check if the VIDEO 7 display card is present
;
; Use :  AX, BX trashed
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

CheckVideo7	proc	near

	mov	ax,6f00h		; VIDEO 7 Specific Function
	int	10h			; Will Return 'V' in BH
	cmp	bx,"V7"			; And '7' in BL if V7 Board
	jne	NoVideo7Card
	mov	[fVideo7],bl		; fVideo7 = TRUE
	mov	[fVideo7Save],bl	; Save copy for dual display mode
					;   (Must contain exact copy)
	mov	[ThrowAwayCode],offset MOUSE:StartofDisposableCode
	cmp	[fEgaSYS],false		; Is EGA.SYS present?
	je	@F			; No - skip
	mov	MOUSE:[egaint10Data].IIS_Off_Ptr,offset MOUSE:Video7DataStart
	mov	MOUSE:[egaint10Data].IIS_Seg_Ptr,cs	; Used for Win386 3.0
	mov	MOUSE:[egaint10Data].IIS_Size,Video7DataSize
	ret

@@:
	mov	MOUSE:[SuperVGAData].IIS_Off_Ptr,offset MOUSE:Video7DataStart
	mov	MOUSE:[SuperVGAData].IIS_Seg_Ptr,cs	; Used for Win386 3.0
;	mov	MOUSE:[SuperData].IIS_Size,Video7DataSize ; Already default

NoVideo7Card:
	ret

CheckVideo7	endp


;****************************************************************************
; ChkGenius - check if the MDS Genius display card is present
;	      if found, set to MDS 66 lines & VHR graphics mode & BIOS mode 8
;
; Use :  AX, BX trashed
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ChkGenius	proc	near

	mov	ax,0f000h		; Check for Genius display code
	xor	bx,bx
	int	10h
	cmp	bx,'OK'			; Does Genius VHR exist?
	jne	@F			; No, let's go home....
	mov	[CardType],CTVHR	; Indicate Genius card present

@@:
	ret

ChkGenius	endp

;****************************************************************************
; CheckEricsson - Check if the Ericsson machine is present
;		This is done to decide if we should keep the hi-res
;		Ericsson mode routines
;
; Notes:
;
;Qinter comments:
;  Test for the Ericsson 640x400 Hi-Res
;  Supported only if ATT & Vectra is Supported
;  Use the Vectra fonts.
;
;  The following is used because the Ericsson interlaces memory funny.  The 
;  usual quad interlacing is 1,5,9,... in first block, 2,6,10,... in second 
;  block, 3,7,11,... in third block, and 4,8,12,... in fourth block.  The 
;  Ericsson switchs blocks 2 and 3 to give:  1,5,9,...  4,8,12,...
;  3,7,11,...  4,8,12,...
;
; Use :  AX, BX, CX, DX, SI, DI, ES, BP (from INT 10h) trashed
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

CheckEricsson	proc	near

	mov	ax,segROM
	mov	es,ax			; Famous Ericsson test
	assume	es:segROM
	cmp	byte ptr segROM:[0FFF5h],'P'
	jne	EricssonFail
	mov	ah,0FFh
	int	10h			; Ericsson ext BIOS test
	cmp	ah,3			; Returns the card id = 0 or 3
	je	EricssonFail		; if not high-res monocard
	cmp	ah,7			; New CGA card can also return 7
	je	EricssonFail		; if not high-res monocard

;
; At this point we relocate the Ericsson routines to overwrite the beginning
;	of the EGA/VGA code.  These routines are only used when an Ericsson
;	machine is present.
;

	mov	di,ds
	mov	es,di
	assume	es:mouse
	mov	di,offset MOUSE:EgaCodeStart
	mov	si,offset MOUSE:flip_di
	mov	cx,OpEricssonLength4 / 2
rep	movsw

;
; Now patch the original references to Ericsson routines
;

.errnz	PatchLength4 AND 1		; Make sure it's even
.errnz	((PatchLength4 / 2) GT 0ffh)
	mov	cl,PatchLength4 / 2
	mov	si,offset MOUSE:PatchStart4
	mov	bp,offset MOUSE:EgaCodeStart - 2 ; Sub 2 relative to
					; actual instruction
	mov	bx,offset MOUSE:EricssonOffset
	mov	dl,0e8h			; OpCode for call instruction

@@:
	lodsw
	mov	di,ax
	mov	al,dl
	stosb				; Patch opcode into code
	mov	ax,bp
	add	ax,mouse:[bx]
	sub	ax,di
	stosw				; Patch address into code
	inc	bx
	inc	bx
	loop	@B
	mov	[ThrowAwayCode],offset MOUSE:EgaCodeStart + OpEricssonLength4

EricssonFail:
	ret

CheckEricsson	endp

;
;	This program detects the existance of Hercules card.
;
; Returns:
;
;		Sets CardType to CTHercules if Hercules found
;
; Alters:
;
;	AL, BL, CX, DX
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

CheckHercules	proc	near

	mov	dx,03bah		; Bit 7 at port 3BA changes pretty often
	mov	cx,0ffffh		; on a Hercules so check it to see if
	in	al,dx			; it flips.
	mov	bl,al

@@:
	in	al,dx			; Current value of Port 3BA
	xor	al,bl			; XOR to see if it changes
	or	al,al			; Did it?
	js	@F			; Yes, we must have a Hercules
	loop	@B			; No, try again
	ret

@@:
	mov	[CardType],CTHercules	; Hercules found
	ret

CheckHercules	endp

comment	\ Not currently used
;****************************************************************************
; ChkGAD - First check for the CPU processor, if !8088 (or !8086) then
;	   check if the IBM GAD display card is present, else exit
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

ChkGAD	proc	near

	xor	ax,ax			; Zero ax
	push	ax			; Put AX in the flags
	popf				; "
	pushf				; Get AX from the flags
	pop	ax			; Look at what really went into flags
	and	ah,0f0h			; Mask off high flag bits
	cmp	ah,0f0h			; Was high nibble all ones?
	je	@F			; Yes, it's an 8086 (or 8088)
					; so we get out
	mov	ax,357fh		; Get GAD interrupt vector
	int	21h
	assume	es:nothing
	mov	ax,es			; Check for the 0 vector in DOS 2
	or	ax,bx			; or below
	jz	@F			; 0, No GAD, exit
	cmp	byte ptr es:[bx],0cfh	; Check for the iret in DOS 3
	je	@F			; Yes, No GAD, exit
	mov	ax,105h			; Real check code for GAD
	stc				; Set the carry just in case
	int	7fh
	jc	@F			; No GAD found
	mov	[GAD_seg],cx
	mov	[GAD_off],dx
	mov	al,true
	mov	[fGADCard],al		; We're on a IBM GAD card
	mov	[fVGACode],al		; but, we will have to support VGA modes
	mov	[CardType],CTVga	; so, pretend on VGA card

@@:
	ret

ChkGAD	endp
\

;****************************************************************************
; DisplayMessage - console output of the selected message in the appropriate
;		   language
;
; Input:   dx	      = message offset in MessageTable
;          [Language] = language #
; Output:  none
; Usage:   ax, dx, si trashed
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

DisplayMessage	proc	near

if	Intl
	mov	ax,[Language]		; Get language number
	mov	si,ax
	shl	si,1			; Convert language # to word offset
	mov	si,[LanguageTable][si]	; SI <- message offset table
					; offset for selected language

else	; NOT Intl
	mov	si,[LanguageTable]	; SI <- message offset table
					; offset for selected language
endif	; NOT Intl

ife	IBM
	push	dx
	push	si			; Put out the signon logo msg before
;	mov	dx,OffStartMsg		; any other mouse messages
;	add	si,dx			; SI <- offset of selected message
					; offset in selected language
	mov	dx,MOUSE:[si]		; DX <- offset of selected message
					; in selected language
	mov	ah,9			; Output the selected message in
	int	21h			; the selected language
	pop	si
	pop	dx
endif	; NOT IBM

	add	si,dx			; SI <- offset of selected message
					; offset in selected language
	mov	dx,MOUSE:[si]		; DX <- offset of selected message
					; in selected language
	mov	ah,9			; Output the selected message in
	int	21h			; the selected language
	ret

DisplayMessage	endp

if	comdrv

UnLoadMouse:
	mov	cx,060h 		; Get cpanel vector & mask
	mov	ax,25			; Get user alternate interrupt vector
	int	33h			; Ask mouse driver for vector
	cmp	cx,01Eh + 060h		; Is cpanel active?
	je	@F			; Yes - skip
	mov	cx,0A0h 		; Get cpanel vector & mask
	mov	ax,25			; Get user alternate interrupt vector
	int	33h			; Ask mouse driver for vector
	cmp	cx,01Eh + 0A0h		; Is cpanel active?
	je	@F			; Yes - skip
	mov	cx,0C0h 		; Get cpanel vector & mask
	mov	ax,25			; Get user alternate interrupt vector
	int	33h			; Ask mouse driver for vector
	cmp	cx,01Eh + 0C0h		; Is cpanel active?
	jne	ChkMenu 		; No - skip

@@:
	mov	dx,OffMsgCntlNoDsbl	; Control panel active error message
	mov	[ExitCode],ErrorCntlNoDsbl
	jmp	Abort			; Bail out with message

ChkMenu:
	xor	cx,cx			; Check if menu is active
	mov	ax,20			; Swap user interrupt vector & mask
	int	33h			; Let mouse driver swap them for us
	assume	es:nothing
	mov	bx,cx			; Save user interrupt event mask
;	mov	ax,20			; Restore user interrupt vector & mask
					; (AX still 20 from previous call)
	int	33h			; Let mouse driver swap them for us
	assume	es:nothing
	mov	dx,OffMsgMenuNoDsbl	; Mouse is active error message
	or	bx,bx			; Menu active?
	jnz	ToAbort4		; Yes - skip
	mov	al,31			; Disable mouse driver
					; (AH still 0 from previous call)
	int	33h			; Send command to mouse driver
	assume	es:nothing
	mov	dx,OffMsgDisabled	; Disabling mouse error message
	cmp	ax,31			; Was there an error removing vectors?
	jne	ToAbort5		; Yes - skip
	mov	ax,[InstalledDriverOff]	; Get offset of installed driver
	cmp	ax,05CH			; int33stub relocated to offset 5ch in PSP
	jne	ToAbort5		; No - skip

ifndef	V820
	push	es
	mov	es,[InstalledDriverSeg] ; set es to segment of installed mouse
	assume  es:MOUSE		; make assembler generate correct offset
	cmp	es:[fInHiMem],0		; release himem if earlier than DOS5
	pop	es
	assume	es:nothing
	je	@F

	push	bx
	push	es

	mov	ah,30h		; Get DOS version
	int	21h
	cmp	al,5		; Can't release if DOS 5
	jge	ToAbort5

	mov	ax,4310h	; Get driver function control address
	int	2fh
	assume	es:nothing
	mov	word ptr [XMScontrol],bx
	mov	word ptr [XMScontrol+2],es

	mov	ah,02h		; release HiMem
	call	[XMScontrol]

	pop	es
	pop	bx

	cmp	ax,1h		; was HiMem released successfully?
	jne	ToAbort5

@@:
endif	; NOT V820

;
; Release MOUSE.COM driver memory (vectors, except INT33, already restored)
;	The value to restore INT33 to is in es:bx (from disable call above)
;

	mov	dx,bx			; DS:DX -> Original INT 33H routine
	mov	ax,es			; DS:DX -> Original INT 33H routine
	mov	ds,ax			; Two instructions needed
	assume	ds:nothing
	mov	ax,2533h		; Command code to set interrupt vector
	int	21h			; Restore INT 33H before mouse installed
	mov	dx,cs
	mov	ds,dx			; DS = Code segment
	assume	ds:MOUSE
	mov	es,[InstalledDriverSeg]	; ES = Segment of installed driver
	assume  es:MOUSE		; make assembler generate correct offset

ifndef	V820
	Free_Mouse_EMM			; Release mouse EMM memory
endif	; NOT V820

	mov	ah,49h			; Free allocated memory function
	int	21h			; Let DOS free installed driver
	mov	dx,OffMsgRemoved	; Successful removal message
	jmp	abort			; Print message and exit

ToAbort4:
	mov	[ExitCode],ErrorMenuNoDsbl
	jmp	abort			; Print message and exit

ToAbort5:
	mov	[ExitCode],WarningDisabled
	jmp	abort			; Print message and exit


;
; Relocate the stub code and patch it
;

include stubs.inc

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

FixStubs	proc	near

	mov	di,ds			 ; es and ds should point to code seg
	mov	es,di
	assume	es:MOUSE
	mov	si,offset MOUSE:int33stub
	mov	di,05Ch
	mov	dx,di			; Same as line below (commented out)
;	mov	dx,offset Mouse:Int33Stub - distance
	mov	cx,SizeOfStubs / 2

if	SizeOfStubs AND 1
	movsb				; Move odd byte
endif	; SizeOfStubs AND 1

rep	movsw				; Move the code

	mov	word ptr [Current_int_33],dx   ; Save offset of new INT vector
	mov	ax,2533h
	int	21h			; Reset int 33h handler

	mov	dx,offset Mouse:Int10Stub - distance
	mov	word ptr [Current_int_10],dx   ; Save offset of new INT vector
	mov	ax,2510h
	int	21h			; Reset int 10h handler

	mov	dx,offset Mouse:Int2FStub - distance
	mov	word ptr [Current_int_2F],dx   ; Save offset of new INT vector
	mov	ax,252Fh
	int	21h			; Reset instance handler

	mov	dx,offset MOUSE:HWintStub - distance
	mov	word ptr [Current_HW_int],dx   ; Save offset of new INT vector
	mov	al,[vector]
	mov	ah,25h
	int	21h			; Reset HW handler

if	AMSTRAD
	mov	dx,offset MOUSE:KeyboardStub - distance
	mov	word ptr [Current_int_09],dx   ; Save offset of new INT vector
	mov	ax,2509h
	int	21h			; Reset Keyboard handler
endif	; AMSTRAD

ifdef	LCD
	mov	dx,offset MOUSE:TimerStub - distance
	mov	word ptr [Current_int_08],dx   ; Save offset of new INT vector
	mov	ax,2508h
	int	21h			; Reset Timer handler
endif	; LCD

	ret

FixStubs	endp

endif	; comdrv


ifndef	V820
; Determine if we are currently running in a DOS box from windows

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

InDosBox	proc	near

	mov	ax,cs:[2Ch]		; Get environment segment
	mov	es,ax
	xor	di,di

next_env:
	mov	si,offset MOUSE:WINDIR_string	; Point to "windir="
	mov	cx,LEN_WINDIR		; Length of "windir="
	rep	cmpsb			; String found?
	jz	in_win			;  Yes - done
	cmp	byte ptr es:[di],0	; Done with environment?
	je	check_end_env		;  Perhaps, go find out

end_var:
	inc	di			; Find end of current environ. variable
	cmp	byte ptr es:[di],0
	jne	end_var

check_end_env:
	inc	di			; At end of environ list?
	cmp	byte ptr es:[di],0
	jne	next_env		;  No - try next entry
	stc				; flag not in windows
	ret

in_win:
	clc				; flag in windows
	ret

InDosBox	endp
endif	; NOT V820

code	ends

	end
