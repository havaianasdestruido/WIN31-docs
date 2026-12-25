       page    ,132
;-----------------------------Module-Header-----------------------------;
; Module Name:	MOUSE.ASM
;
; Windows mouse driver data and initialization routines.
;
; Created: Yester-year
; Author:  Walt Moore [waltm], Mr. Mouse, and a cast of tens.
;  Sun 04-Dec-1988 21:31:36  -by-  David N. Weise  [davidw]
; Made it bi-modal.
;  03-May-1989 RAL -by- Ralph Lipe
;   Calls Windows/386 VxD when mouse detected
;
; Copyright (c) 1987, 1988, 1989  Microsoft Corporation
;
; Exported Functions:
;
; Public Functions:
;
; Public Data:
;
; General Description:
;
;   This segment contains all static data used by the mouse routines.  The
;   hardware interrupt routine is included in the static data so that it
;   has addressability to the static data through the CS register.  Thus
;   the data segment of this module MUST be fixed in memory, while the
;   code segment can be moveable and/or discardable.
;
;-----------------------------------------------------------------------;

	title	Mouse - Main Mouse Module

	.xlist
	include cmacros.inc
	include windefs.inc
	include mouse.inc
	.list

IFDEF	WIN20
	externNP CalculateSineCosine
ELSE	;NOT WIN20
	externFP AllocDStoCSAlias
	externFP GetVersion
	externNP PreInitINI
	externNP PostInitINI
	externNP WriteMouseType
	externA  __WINFLAGS
ENDIF	;NOT WIN20

	externNP inport_search
	externNP serial_search
	externNP bus_search
	externNP I33_init

IFNDEF	MACH20
	externNP ps2_search
ENDIF	; NOT MACH20

sBegin	Data
	externNP InterruptHandler
	externNP device_int
	externB InitDevType		;Device type chosen from MOUSE.INI.
	externB InitPortNum		;Port number chosen from MOUSE.INI.
sEnd	Data

IFDEF	WIN20
sBegin	Data
	externB CurrentNamesTable
	externB CurrentArrays
	externB fClickLockEnabled
	externB PrimaryMask
	externB SecondaryMask
	externB ClickLockMask
sEnd	Data
sBegin	Code
	externB InternationalCurveNames
	externB DefaultArrays
sEnd	Code
ENDIF	;WIN20

OS2	equ	10			;Version number for OS/2


sBegin	Data

IFDEF	WIN20
globalW 	WinFlags,0		;Show no protect mode.
ELSE	;NOT WIN20
globalW 	WinFlags,__WINFLAGS	;Windows environment flags
ENDIF	;NOT WIN20

globalB 	vector,-1		;Vector # of mouse interrupt
globalB 	mask_8259,0FFh		;8259 interrupt enable mask, FF if none
globalB 	old_8259_mask,0FFh	;Value of mouse irq bit before enable
globalB 	mouse_flags,0		;Various flags
globalB 	mouse_type,0		;Type of mouse (inport/bus/serial/etc.)
globalB		comm_port,0		;COM port being used by mouse
globalB 	fBallpoint,0		;Ballpoint presence flag
globalB		fPhoenixBIOS,0		;Use BL aot BH for PS/2 GetDeviceID.

		even			;Want words on word boundary

globalW 	io_base,0		;Mouse port base address
globalW		mask_address,MASK_PORT	;I/O address of 8259 mask port
globalD 	event_proc,0		;Mouse event procedure when enabled
globalD 	bios_proc,0		;Contents of old interrupt vector

globalW 	enable_proc,0		;Address of routine to	enable mouse
globalW 	disable_proc,0		;Address of routine to disable mouse
globalW 	interrupt_rate,30	;Maximum interrupt rate of mouse

globalW 	IntCS,0 		;CS alias for code in Data.
globalW		hInst,0			;Instance handle of MOUSE.
globalW		ResetRoutine,0		;Address of routine to reset mouse
sEnd	Data
page

sBegin	Code
assumes cs,Code

;--------------------------Exported-Routine-----------------------------;
; int Inquire(lp_mouse_info);
;
; Information regarding the mouse is returned to the caller.
;
; Entry:
;	None
; Returns:
;	AX = # bytes returned in lp_mouse_info
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	None
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

cProc	Inquire,<FAR,PUBLIC,WIN,PASCAL>,<di>

	parmD	lp_mouse_info

cBegin
	les	di,lp_mouse_info	;Get far pointer of destination area
	assumes es,nothing

	mov	al,mouse_flags		;Get and save msExists, msRelative
	cbw
	xchg	al,ah			;AL = 0FFh if mouse exists, 00 if not
	.errnz	MF_MOUSE_EXISTS-80h

	mov	ah,0FFh 		;AH = 0FFh if relative coordinates
	stosw				;  (but is currently ignored!)
	.errnz	msExists
	.errnz	msRelative-msExists-1

	mov	ax,NUMBER_BUTTONS	;Return number of buttons
	stosw
	.errnz	msNumButtons-msRelative-1

	mov	ax,interrupt_rate	;Return maximum interrupt rate
	stosw
	.errnz	msRate-msNumButtons-2

	mov	ax,X_SPEED		;Return threshold before acceleration
	stosw
	.errnz	msXThresh-msRate-2

if Y_SPEED ne X_SPEED			;Generally they're the same
	mov	ax,Y_SPEED		;Return threshold before acceleration
endif
	stosw
	.errnz	msYThresh-msXThresh-2

	xor	ax,ax			;Return useless x,y resolution info
	stosw
	stosw
	.errnz	msXRes-msYThresh-2
	.errnz	msYRes-msXRes-2

	cCall	GetVersion		;Get version of Windows
	xchg	al,ah			;AL=minor version, AH=major version
	cmp	ax,0300h		;Is it 3.0 or before?
	jbe	i_leave			;Yes, don't set last field.

	xor	ax,ax			;Assume we don't have a COM port.
	cmp	[mouse_type],MT_SERIAL	;Do we have a serial mouse?
	jne	@F			;Nope, store 0 for COM port.
	mov	al,[comm_port]		;Get COM port being used.
@@:
	stosw				;Save COM port being used.
	.errnz	msMouseCommPort-msYRes-2
	.errnz	msMouseCommPort+2 - size MOUSEINFO

i_leave:
	sub	di,off_lp_mouse_info	;Calculate # bytes we returned
	xchg	ax,di			;Return size of info in AX

cEnd
page

;--------------------------Exported-Routine-----------------------------;
; void Enable(lp_event_proc);
;
; Enable hardware mouse interrupts, with the passed procedure address
; being the target of all mouse events.
;
; This routine may be called while already enabled.  In this case the
; passed event procedure should be saved, and all other initialization
; skipped.
;
; Entry:
;	None
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	Indirect through enable_proc
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

cProc	Enable,<FAR,PUBLIC,WIN,PASCAL>,<si,di>

	parmD	new_event_proc

cBegin
;	The new event procedure is always saved regardless of the
;	mouse already being enabled.  This allows the event proc
;	to be changed as needed.

	cli				;Protect against interrupt while
	mov	ax,off_new_event_proc	;  changing the vector
	mov	wptr event_proc[0],ax
	mov	ax,seg_new_event_proc
	mov	wptr event_proc[2],ax
	sti

;	If the mouse is already enabled, or it doesn't exist, then
;	we're all done with the enable call.


	mov	al,mouse_flags		;If enabled or mouse doesn't exist,
	xor	al,MF_MOUSE_EXISTS	;  then skip the enabling
	test	al,MF_ENABLED+MF_MOUSE_EXISTS
	jnz	enable_done

	call	enable_proc		;Mouse specific initialization
	or	mouse_flags,MF_ENABLED	;Show enabled now

enable_done:

cEnd
page

;--------------------------Exported-Routine-----------------------------;
; void Disable();
;
; Disable hardware mouse interrupts, restoring the previous mouse
; interrupt handler and 8259 interrupt enable mask.
;
; This routine may be called while already disabled.  In this case the
; disabling should be ignored.
;
; Entry:
;	None
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	Indirect through disable_proc
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

cProc	Disable,<FAR,PUBLIC,WIN,PASCAL>,<si,di>

cBegin
	test	mouse_flags,MF_ENABLED
	jz	disable_done		;Mouse is already disabled
	call	disable_proc		;Disable as needed
	and	mouse_flags,not MF_ENABLED

disable_done:

cEnd
page

IFNDEF	WIN20				;Windows 2.x didn't have a WEP.
;--------------------------Exported-Routine-----------------------------;
; WORD WEP();
;
; Generic WEP.
;
; Entry:
;	None
; Returns:
;	AX = 1
; Error Returns:
;	None
; Registers Preserved:
;	all
; Registers Destroyed:
;	none
; Calls:
;	nothing
; History:
;  Wed 18-Oct-1989 11:44:39  -by-  David N. Weise  [davidw]
; Wrote it!
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

cProc	WEP,<FAR,PUBLIC,WIN,PASCAL>

;	parmW	stuff
cBegin nogen

	mov	ax,1
	ret	2

cEnd nogen
page
ENDIF	;NOT WIN20

;--------------------------Exported-Routine-----------------------------;
; int MouseGetIntVect();
;
; The interrupt vector used by the mouse is returned to the caller.
; If no mouse is found, then -1 is returned.
;
; Entry:
;	None
; Returns:
;	AX = interrupt vector
;	AX = -1 if no mouse was found
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	None
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

cProc	MouseGetIntVect,<FAR,PUBLIC,WIN,PASCAL>

cBegin
;	NOTE! vector must be less than 7Fh for the sign extension to work

	mov	al,vector		;Will be -1 if mouse wasn't found
	cbw				;AX = -1 if no mouse was found
cEnd
page

;---------------------------Public-Routine-----------------------------;
; hook_us_in
;
; This is a utility routine for the specific mouse handlers.  The
; following initialization will be performed in preperation of
; hooking in the interrupt handler:
;
;	save old 8259 mask
;	disable our IRQ at the 8259
;	save old interrupt vector contents
;	set  new interrupt vector
;
; Entry:
;	None offset in Data segment of interrupt handler
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	DI,SI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	Int 21h
; History:
;	Mon 24-Aug-1987 22:41:22 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

		public	hook_us_in
hook_us_in	proc	near

	mov	ah,[mask_8259]		;Get our 8259 enable mask
	xor	ah,0FFh 		;A 1 bit for our IRQ (not AH)
	jz	hook_us_in_no_irq	;No IRQ is involved
	mov	dx,[mask_address]	;Get address of mask port.
	cli
	in	al,dx			;Get current 8259 mask
	mov	bl,al
	or	al,ah
	and	bl,ah			;Isolate old mouse IRQ bit
	out	dx,al			;Disable mouse int
	sti

	mov	[old_8259_mask],bl	;Will be 0 if previously enabled

hook_us_in_no_irq:
	mov	ah,35h			;Save old interrupt vector
	mov	al,vector
	int	21h
	mov	wptr bios_proc[0],bx
	mov	wptr bios_proc[2],es

	push	ds
	push	IntCS
	pop	ds
	mov	ah,25h			;Set our interrupt vector
	mov	al,vector
	mov	dx,DataOFFSET InterruptHandler
	int	21h
	pop	ds
	sti

	ret

hook_us_in	endp
page

;---------------------------Public-Routine-----------------------------;
; enable_our_int
;
; The 8259 is enabled for our interrupt, as specified by mask_8259.
;
; This routine will only be called by those functions which actually
; require an IRQ.
;
; Entry:
;	None
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	BX,CX,SI,DI,ES,DS,BP
; Registers Destroyed:
;	AX,DX,FLAGS
; Calls:
;	None
; History:
;	Mon 24-Aug-1987 22:41:22 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

		public	enable_our_int
enable_our_int	proc	near

	mov	ah,[mask_8259]		;Get our enable mask
	mov	dx,[mask_address]	;Get address of mask port.
	cli
	in	al,dx			;Get current 8259 mask
	and	al,ah			;Set our IRQ bit to 0 (enabled)
	out	dx,al
	sti
	ret

enable_our_int	endp
page

;---------------------------Public-Routine-----------------------------;
; unhook_us
;
; This is a utility routine for the specific mouse handlers.  The
; interrupt vector will be restored to its previous value and the
; old IRQ enable bit will be restored.
;
; Entry:
;	None
; Returns:
;	'Z' set   if IRQ should be left enabled  at the device
;	'Z' clear if IRQ should be left disabled at the device
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	Int 21h
; History:
;	Mon 24-Aug-1987 22:41:22 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

		public	unhook_us
unhook_us	proc	near

	mov	ah,[mask_8259]		;Disable our interrupt at the
	xor	ah,0FFh 		;  8259 before changing the (not AH)
	jz	unhook_no_irq		;  vector since old versions
	mov	dx,[mask_address]	;  of DOS may not cli/sti
	cli				;  while setting int vectors
	in	al,dx
	or	al,ah
	out	dx,al
	sti

unhook_no_irq:
	cmp	wptr bios_proc[2],0	; PS2 mouse may have failed enable
	jz	unhook_no_bios_proc	;  so bios proc might not be set.
	push	ds
	mov	ah,25h			;Restore old interrupt vector
	mov	al,vector
	lds	dx,bios_proc
	assumes ds,nothing

	int	21h

	pop	ds
	assumes ds,Data

unhook_no_bios_proc:

;	If IRQ mask will be set to whatever value it was when we were
;	enabled.  If there is no Int 33h mouse driver in the system,
;	then flag the caller that interrupts should be disabled at the
;	device.  If there is an Int33h mouse driver and interrupts
;	were disabled upon entry, also flag the caller to disable
;	interrupts at the device.  Only allow device interrupts to
;	continue being generated if there is an Int33h mouse and
;	the IRQ was previously enabled.
;
;	This is in part a fix for running on IRQ2 in Compaqs and
;	other machines which try to allow this.  I don't recommend
;	IRQ2 for ATs and compatibles, but some people try and it
;	almost seems to work if mouse.com is there to handle the
;	interrupt.

	test	old_8259_mask,0FFh	;If interrupts were previous disabled
	jnz	unhook_exit		; then leave them disabled ('Z' clear)
	mov	ah,[mask_8259]
	mov	dx,[mask_address]	;Get address of mask port.
	cli
	in	al,dx
	and	al,ah
	out	dx,al
	sti
	mov	al,[mouse_flags]
	not	al
	and	al,MF_INT33H		;'Z' clear if to disable at the device

unhook_exit:
	ret

unhook_us	endp
page

;---------------------------Public-Routine-----------------------------;
; Initialize
;
; All boot time initialization will be performed.  This basically
; involves searching for a mouse in the system.  The ordering in
; which we will search is as follows:
;
;	INT 33h installed mouse driver under OS/2
;	No - Microsoft InPort Mouse
;	No - Microsoft Bus Mouse
;	No - PS/2 Mouse via ROM BIOS support
;	Serial Mouse
;
; After a mouse handler has been found, the Data segment will be
; resized to the minimum needed to support the mouse in use.
;
; Entry:
;	CX = size of heap
;	DI = module handle
;	DS = automatic data segment
;	ES:SI = address of command line (not used)
; Returns:
;	AX <> 0 to show success
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	I33_search
;	inport_search
;	bus_search
;	PS2_search
;	serial_search
; History:
;	July 4,1990	NathanW
;	Checks only for serial mouse or Ballpoint.  Does not use existing
;	driver if loaded.
;	
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

cProc	Initialize,<FAR,PUBLIC,WIN,PASCAL>,<si,di>

	localW	InitHandle

cBegin

IFDEF	INITBREAK
	int	3
ENDIF	; INITBREAK

	mov	[hInst],di		;Save instance handle.
;-----------------------------------------------------------------------;
;	Regardless of using the Int33h mouse driver, we need to
;	know if it is present for disabling IRQs when the mouse
;	is disabled.
;-----------------------------------------------------------------------;

IFDEF	WIN20				;Special code for Windows 2.x.
;
; The following forces a mouse function 0 int 33h to fix a bug in
;	Win 386 version 2.0 (which would freeze the mouse cursor
;	if real int 33h mouse driver was also loaded, since Win 386
;	wasn't properly issuing a function 0 int 33h at init time)
;

	mov	ax,1600h		; Command code to check for Windows
	int	2fh			; Get Windows version
	test	al,7fh			; Is it Win 386, version 2?
	jz	@F			; No - skip
	mov	ax,36			; Get int 33h driver version #
	xor	bx,bx			; In case no response
	int	33h
	or	bx,bx			; Any response?
	jne	try_mouse_reset		; No - skip
	cmp	ch,4			; Is this a PS/2 mouse?
	jne	@F			; No - skip
	cmp	bx,702h			; Version 7.02 or better?
	jb	try_mouse_reset		; No - skip
	mov	ax,47			; Function to reset mouse hardware
	int	33h
@@:
ELSE	;NOT WIN20			;Windows 2.x can't handle INI files.
	cld				;Moving forwards throughout.
	call	PreInitINI		;Process MOUSE.INI file.
	mov	[InitHandle],ax		;Save handle returned.
ENDIF	;NOT WIN20

	xor	bx,bx			;Current DOS mouse drivers implement
	mov	ax,INT33H_GETINFO	;  a Get Mouse Info call
	int	MOUSE_SYS_VEC
	cmp	bh,6			;Major version in bh, started @ 6.??
	jae	sys_mouse_present

try_mouse_reset:
	xor	ax,ax			;Check for DOS mouse driver
	.errnz	INT33H_RESET
	int	MOUSE_SYS_VEC
	or	ax,ax			;Zero if no mouse installed
	jz	search_for_mouse

sys_mouse_present:
	or	mouse_flags,MF_INT33H	;Show mouse driver is present
	mov	ah,30h			;Get DOS version number
        int     21h
	cmp	al,OS2			;OS/2?
	jb	search_for_mouse	;If not, skip int 33h search

check_I33:
	call	I33_init		;Use the installed mouse driver
	jmp	short got_mouse		;  if it exists.

IFDEF	WIN20				;Windows 2.x has simpler mouse search.
search_for_mouse:
check_inport:
	call	inport_search		;Try to find InPort mouse
	jnc	check_bus		;InPort mouse wasn't found
	jcxz	check_ps2		;Was found, didn't respond
	mov	[mouse_type],MT_INPORT	;InPort mouse.
	jmp	short got_mouse 	;Was found, responded

check_bus:
	mov	[mouse_type],MT_BUS	;Assume bus mouse
	call	bus_search		;Next up, the old bus mouse
	jc	got_mouse

check_ps2:
	mov	[mouse_type],MT_PS2	;Assume PS/2 mouse
	call	ps2_search		;PS/2 mouse port?
	jc	got_mouse

check_serial:
	mov	[mouse_type],MT_SERIAL	;Assume serial mouse
	call	serial_search
	jc	got_mouse

	mov	mouse_type, MT_NO_MOUSE ;Reset mouse type to none
	mov	si,DataOFFSET device_int;Resize to this limit
	jmp	short resize_ds

ELSE	;NOT WIN20
; We are not going to use the INT 33h support, so we have to determine the
;	mouse hardware ourselves. If MouseType was given in MOUSE.INI, we
;	will look for that type of mouse first. If not found or none was given,
;	we will do a normal search.

.ERRNZ	DT_BUS	  NE 1			;We assume it is 1.
.ERRNZ	DT_SERIAL NE 2			;We assume it is 2.
.ERRNZ	DT_INPORT NE 3			;We assume it is 3.
.ERRNZ	DT_PS2	  NE 4			;We assume it is 4.

search_for_mouse:
	xor	ax,ax			;Start with 0.
	or	al,[InitDevType]	;Get device type specified.
	jz	check_inport		;None specified, do normal search.
	dec	ax			;If BUS was specified, look for a
	jz	check_bus		; bus mouse.
	dec	ax			;If SERIAL was specified, look for a
	jz	check_serial		; serial mouse.
	dec	ax			;If INPORT was specified, look for it
	jnz	check_ps2		; else look for a PS/2 style mouse.

check_inport:
	call	inport_search		;Try to find InPort mouse.
	mov	dl,[InitDevType]	;Get MouseType specified.
	jnc	inport_not_found	;InPort mouse wasn't found.
	jcxz	inport_found_but_error	;InPort was found, but some error.
	mov	[mouse_type],MT_INPORT	;InPort mouse.
	jmp	short got_mouse 	;Was found, responded.

inport_found_but_error:
	or	dl,dl			;Was MouseType given?
IFDEF	MACH20
	jz	check_serial		;No, so keep looking.
ELSE	; NOT MACH20
	jz	check_ps2		;No, so keep looking.
ENDIF	; NOT MACH20

inport_not_found:
	or	dl,dl			;Was MouseType given?
	jnz	no_mouse_found		;Yes, so stop looking now!

check_bus:
	mov	[mouse_type],MT_BUS	;Assume bus mouse
	call	bus_search		;Next up, the old bus mouse
	jc	got_mouse		;Found it!
	cmp	[InitDevType],0 	;Was MouseType given?
	jnz	no_mouse_found		;Yes, stop looking now!

IFNDEF	MACH20
check_ps2:
	mov	[mouse_type],MT_PS2	;Assume PS/2 mouse
	call	ps2_search		;PS/2 mouse port?
	jc	got_mouse
	cmp	[InitDevType],0 	;Was MouseType given?
	jnz	no_mouse_found		;Yes, stop looking now!
ENDIF	; NOT MACH20

check_serial:
	mov	[mouse_type],MT_SERIAL	;Assume serial mouse
	call	serial_search
	jc	got_mouse

no_mouse_found:
	xor	ax,ax			;A zero is useful.
	cmp	[InitDevType],al	;Did we do a full search?
	je	@F			;Yes, show that we have no mouse.
	mov	[InitDevType],al	;Set up to do a full search and
	mov	[InitPortNum],al	; look again.
	jmp	search_for_mouse	; ...

@@:
	mov	mouse_type, MT_NO_MOUSE ;Reset mouse type to none
	mov	si,DataOFFSET device_int;Resize to this limit
	jmp	resize_ds

ENDIF	;NOT WIN20

got_mouse:
IFNDEF	WIN20
	test	[mouse_flags],MF_ON_SLAVEPIC	;If mouse is interrupting on
	jz	@F				; the slave, set things up so
	mov	[mask_address],MASK_SLAVE_PORT	; the slave is used for masking.
@@:

	mov	ax,[InitHandle]		;Pass in handle of memory block.
	save	<cx,si>
	cCall	WriteMouseType
ENDIF	;NOT WIN20

IFDEF	WIN20				;Additional init for Windows 2.x.

	push	ax			;Save registers we may use.
	push	bx
	push	cx
	push	dx
	push	si

; Copy the english default curve names in.

.ERRNZ	LG_ENGLISH			;We assume English is first.

	cld
	mov	si,CodeOFFSET InternationalCurveNames
	mov	di,DataOFFSET CurrentNamesTable
	mov	cx,SIZE_CURVE_NAMES
	push	ds
	pop	es
	assumes es,Data
	rep	movs bptr es:[di],cs:[si]

; Copy the default curves in.

	mov	si,CodeOFFSET DefaultArrays
	mov	di,DataOFFSET CurrentArrays
	mov	cx,SIZE_ACCEL_CURVES
	rep	movs bptr es:[di],cs:[si]

; If we have an INT 33h driver and a ballpoint, get the rotation angle and
;  button masks from it.

	test	[mouse_flags],MF_INT33H ;Do we have an INT 33h driver?
	jz	ballpt_init_leave	;Nope, skip this.
	cmp	[fBallpoint],0		;Do we have a Ballpoint?
	jz	ballpt_init_leave	;Nope, skip this.

	xor	cx,cx			;Status query only.
	mov	ax,48			;Ballpoint info.
	int	33h			;Get ballpoint info.
	inc	ax			;Make sure that the INT 33h driver
	jz	ballpt_init_leave	; thinks it is a Ballpoint!

	mov	[fClickLockEnabled],dl	;Save ClickLock flag.

	xchg	ax,cx			;AX=button masks (in form 00132400).
	mov	dx,ax			;DX=copy of masks.
	mov	cl,4
	shr	ax,cl			;AX=00000013 24000013.
	or	ax,dx			;AX=00132413 24132413.
	and	ax,0F0Fh		;AX=00002413 00002413.
	mov	[PrimaryMask],ah
	mov	[SecondaryMask],al
	or	al,ah			;AL has buttons used.
	xor	al,BALLPT_BUTTON_MASK	;AL has buttons to use for ClickLock.
	mov	[ClickLockMask],al	;Save ClickLock mask.

	xor	cx,cx			;Set up for call to CalculateSineCosine.
	xchg	ax,bx
	call	CalculateSineCosine

ballpt_init_leave:
	pop	si			;Restore registers.
	pop	dx
	pop	cx
	pop	bx
	pop	ax
ELSE	;NOT WIN20			;Windows 2.x driver didn't do this.
;
;	If running under Windows/386 then tell the Win386 mouse driver what
;	type of mouse we found.
;
	push	bx
	push	cx
	push	si

	test	[WinFlags],WF_ENHANCED	;Under enhanced mode Windows?
	jz	copy_mouse_routines	;Nope, skip the following.

	xor	di, di
	mov	es, di
	mov	ax, 1684h		;Get device API entry point
	mov	bx, VMD_DEVICE_ID	;for the Virtual Mouse Device
	int	2Fh
	mov	ax, es
	or	ax, di			;Q: Does VMD have API entry point?
	jz	copy_mouse_routines	;   N: Done

	push	cs			;Return to here after call to Win386
	mov	bx, offset vmd_call_done;virtual mouse driver
	push	bx
	push	es			;Call this SEG:OFF by doing a far
	push	di			;return

	cCall	GetVersion		;Get version of Windows
	xchg	al,ah			;AL=minor version, AH=major version
	cmp	ax,0300h		;Is it 3.0 or before?
	mov	ax, 100h		;Set mouse type & int VECTOR API call
	mov	bl, mouse_type		; ...
	mov	bh, vector		; ...
	jbe	short @F		;If 3.0 or before, don't pass COM port
	cmp	bl, MT_SERIAL		; being used for a serial mouse.
	jne	short @F
	or	bl, 80h
	mov	cl, [comm_port] 	;Get COM port being used.
@@:
	retf				;"Return" to VMD's API entry point

vmd_call_done:
copy_mouse_routines:
	pop	si
	pop	cx
	pop	bx
ENDIF	;NOT WIN20

	or	mouse_flags,MF_MOUSE_EXISTS
	mov	di,DataOFFSET device_int


;	The mouse routines returned the following:
;
;	SI = offset within the Code segment of the handler
;	CX = size of the handler
;
;	After the interrupt handler has been copied into the Data
;	segment, SI-1 will be used as the new size of the Data segment.

	push	ds			;Destination is in Data
	pop	es
	assumes es,Data
	push	cs			;Source is in Code
	pop	ds
	assumes ds,Code
	rep	movsb
	push	es
	pop	ds
	assumes ds,Data

allocate_alias:
IFDEF	WIN20				;AllocDStoCSAlias not needed for 2.x.
	mov	[IntCS],ds
ELSE	;NOT WIN20
	push	si
	push	di
	push	ds

	cCall	AllocDStoCSAlias,<ds>
	mov	[IntCS],ax

	pop	ds
	pop	di
	pop	si
ENDIF	;NOT WIN20

resize_ds:
	dec	si

IFNDEF	WIN20				;No INI processing for Windows 2.x.
	push	si			;Save size.
	mov	ax,[InitHandle] 	;Finish up INI processing.
	call	PostInitINI		;...
	pop	si			;Restore size.
ENDIF	;NOT WIN20

;	!!! resize the DS here, based on SI-1 as the limit of what
;	we need.  If we didn't find a mouse, then resize to the start
;	of device_int-1.

	mov	ax,1			;Successful initialization

cEnd

sEnd	Code
end	Initialize
