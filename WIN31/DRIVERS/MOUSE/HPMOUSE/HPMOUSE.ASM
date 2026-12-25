page	59,132
	title	HPMOUSE -- HP-HIL positioners 
;===========================================================================
;
; EnableHPHIL    
; DisableHPHIL
; InitHPHIL
; InquireHPHIL
; PointerEvent
;								  
; Description	This module consitutes the part of the physical layer
;		which access the HP-HIL positioners.  This module uses
;		the VECTRA firmware whenever possible.
;
; History	Created 1/3/85 by Richard Hawes
;		6/21/86 - Added touch button delay for touch double clicking
;		6/21/86 - Changed the mapping of the tablet clipping rectangle
;			  to the center of the tablet
;		6/21/86 - Made the tablet size preserving
;		6/21/86 - Used the INIT segment
;		6/25/86 - Added a query to display.enable to get screen size
;		6/25/86 - Made button number reporting dynamic
;		7/30/86 - Used GetProcAddress to access display.enable	       
;		8/15/86 - QV.03.01 Release
;		9/3/86  - Increased private stack to 256+ bytes
;		9/25/86 - Modified the Absolute to use ScreenSize in 
;			  millimeters.
;		10/20/87 - Added GetVectorHPHIL for WIN386
;		08/23/89 - Added code to work in both real & protected mode
;			 - ^^ VVR 08/23/89
; Copyright	1986, 1987 Hewlett-Packard	
;									   
;
;==========================================================================

	?WIN = 0
	incDevice = 1
	include	mouse.inc
	include lowlevel.inc	
	include gdidefs.inc
	include	int31.inc
	include debug.inc

NUM_BUTTONS = 2
TOUCH_RECT_Y = 4000
TOUCH_RECT_X = 4000
	
	externFP CreateSystemTimer
	externFP KillSystemTimer
	externFP GetProfileInt
	externFP GetProcAddress
	externFP GetModuleHandle
	externFP GlobalDosAlloc
	externFP GlobalDosFree

;=== DATA SEGMENT =====================================================
;
;
sBegin	DATA	

	externD EventProc 		; USER event handler

; Remander: Used for relative devices
	staticB Entered, FALSE		; Set when the section is entered
	staticB LastDevice, 0		; Last relative device to report
	staticW RemainderX, 0		; Remainder from scaleing
	staticW RemainderXS, 0		; Sign of remainder
	staticW RemainderY, 0	 
	staticW RemainderYS, 0

; Old pointers to Logical GIDs: set by EnableHPHIL
	staticD PGIDtoCCP, 0		; pointer to PGID_CCP
	staticW	PGIDtoCCPds, 0
	staticD	LTouch, 0		; pointer to LTOUCH
	staticW	LTouchDS, 0		
	staticD LTablet,0		; pointer to LTABLET
	staticW LTabletDS, 0			      

; Screen Size: Set by InquireHPHIL and used by Absolute
	staticW ScreenSizeX, JACKPOT_X	; in millimeters				
	staticW ScreenSizeY, JACKPOT_Y
	staticW ScreenRatioXY, (JACKPOT_X*256)/JACKPOT_Y
	staticW ScreenRatioYX, (JACKPOT_Y*256)/JACKPOT_X
	staticW DeviceRes, 0
			  
	staticW DoubleClickSpeed, 500	; in milliseconds. Set by init.
	staticW hDoubleClickTimer, NULL	; Set when the timer it ticking

; Touch rectangle: Set by TouchButton	
	staticW TouchX, 0		; Save last touch event
	staticW TouchY, 0
	staticW TouchRectTop, 0
	staticW TouchRectBottom, 0ffffh			
	staticW TouchRectLeft, 0
	staticW TouchRectRight, 0ffffh
	
; Values used to link to Display.Enable
	staticB DisplayName, <'DISPLAY', 0>
	ENABLE_ORD	=	5

; Link mapping tables: set by EnableHPHIL
	staticB LinkDevices, ?, 14	; The devices on the link
	staticB LinkMapping, ?,	14 	; The physical to logical mapping
	staticB OldLinkMapping, ?, 14	; The old P to L mapping

; Private stack: Set
	staticB , ?, 160 		; Stack for HP_HIL and windows	;9/3/86
	labelB	<HStack, PUBLIC>					;9/3/86
	labelB	stack
	staticD OldStack, 0					 

; Jump tables for the various types of events that are handled by PointerEvent
;
JUMP_REC	struc
EType		db 	?
Location	dw	?
JUMP_REC	ends
  
JumpTable	label	byte
JUMP_REC	<T_ABS08, Absolute>		; Note that HPSYSTEM erroneously
JUMP_REC	<T_ABS16, Absolute>		; reports all Absolute events
JUMP_REC	<T_REL08, Relative8>		; as T_ABS_08
JUMP_REC	<T_REL16, Relative16>					;9/20/86
JUMP_REC	<T_KC_BUTTON, Button>  
JUMP_TABLE_LEN	equ	($ - JumpTable)/3
  
TouchJumpTable	label	byte
JUMP_REC	<T_ABS08, TouchMove>
JUMP_REC	<T_ABS16, TouchMove>
JUMP_REC	<T_KC_BUTTON, TouchButton>
TOUCH_TABLE_LEN	equ	($ - TouchJumpTable)/3

;^^VVR 08/23/89
;RealMode_Word_Struc	Real_Mode_Word_Regs	<0,0,0,0,0,0,0,0,0,0,0,0,0,0>
ExternA			WINFLAGS
staticW		LinkDevices_PM, 0	
staticW		LinkDevices_RM, 0
staticW 	LinkMapping_PM, 0
staticW 	LinkMapping_RM, 0

RealMode_Word_Struc	Real_Mode_Call_Struc	<>

sEnd	DATA




;=== CODE SEGMENT ========================================================
;
;
sBegin 	CODE
	assumes CS, CODE
	assumes DS, DATA
	
	externW DataSeg			; The current location of _DATA
	
;--------------------------------------------------------------------
;			    
; PointerEvent	
;
; Purpose 	Handels all ISR events for PGID_CCP, LTOUCH and LTABLET. 
;		If appropriate EventProc is called.
;
; Algorithm	if not F_ISR:		
;		    if PGID_CCP:  
;		      jmp to PGID_CCP 
;		    else if L_TABLET:
;		      jmp to L_TABLET
;		    else:
;	              jmp to L_TOUCH
;
;             	if not reentering
;		    Enter
;		    Switch to private stack
;		    sti
;		    if not Touch:
;			Using JumpTable call the appropriate routine
;			based on DataType.
;		    else:
;			Using TouchJumpTable call the appropriate routine
;			based on DataType.
;		    if action
;			call EventProc
;		    cli
;		    Switch to old stack
;		    Exit
; 
; On Entry	ah - F_ISR
;		dl - Physical address/6
;		bp - vector
;		es:0 - Phsical device header
;		
;		For button events:
;		    bx - button information
;		    dh - T_KC_BUTTON
;
;		For motion events:
;		    bx - x motion
;		    cx - y motion
;                   dh - Data type
;			 T_REL08
;                        T_REL16
;		         T_ABS08
;                        T_ABS16
;
; On Exit	all registers preserved	   
;
; Notes		This handles all motion events passed by the HP system.
;		Touch is special cased because of its unusual botton convention
;		and the need to compensate for improper alignment of the screen.
;
;		Register Usage:
;			ax, dx	- temps
;			bx, cx	- x and y values
;			si, di 	- x and y scaling values
;
;------------------------------------------------------------------------
	public	PointerEvent	
PointerEvent proc	far


; if not F_ISR jump to GID_CCP or LTouch
	cmp	ah, F_ISR
	je	load_ds
	cmp	bp, V_LTOUCH
	je	call_ltouch 
	cmp	bp, V_LTABLET
	je	call_ltablet
	jmp	PGIDtoCCP  
call_ltouch:
	jmp	LTouch	    
call_ltablet:
	jmp	LTablet
	
; Save the world			
load_ds:
	PUSHALL	             		; save the world
        push    ds
        push    es
	mov	ds, cs:DataSeg
	
; if not entered: enter critical section
	cmp	Entered, FALSE	
	je	enter
	jmp	no_entry 
enter:	mov	Entered, TRUE		; entering critical section

; Switch to the private stack.
	mov	word ptr (OldStack), sp	; switch stack, this is done for 
	mov	word ptr (OldStack+2), ss ; the HP system	
	mov	ss, cs:DataSeg
	mov	sp, dataOFFSET stack
	sti				; allow interrupts
	
; decide what type of event this is and call the appropriate routine 
	cmp	bp, V_LTOUCH
	je	touch_event
	lea	si, JumpTable		; PGID_CCP events use the JumpTable
	mov	di, JUMP_TABLE_LEN      
	jmp	jump_loop
touch_event:		 
	lea	si, TouchJumpTable	; LTOUCH events use the TouchJumpTable
	mov	di, TOUCH_TABLE_LEN

; Search for a matching entry
jump_loop:	
	cmp	dh, byte ptr [si]
	jne	next_entry
	
	call	word ptr [si+1]		; Call the associated routine

;	
; If action, call the Windows event handler with the following event record:
;
;    ax - Action
;	     B0  - Motion
;	     B1  - Left button down
;	     B2  - Left button up
;	     B3  - Right button down
;	     B4  - Right button up
;            B5  - Middle button down
;	     B6  - Middle button up
;            B15 - 0 (Relative motion)
;    bx - Delta X, 
;    cx - Delta Y, 
;    dx - Number of buttons
;    si - 0 (ExtraInfo in Windows 3.1)
;    di - 0 (ExtraInfo in Windows 3.1)
	or	ax, ax
	jz	no_event
	mov	dx, NUM_BUTTONS

        xor     si,si			; To work with 3.1 we 0 out additional
        xor     di,di			; data since this mouse driver doesn't
                                        ; need it.
	call	EventProc
	jmp 	no_event

next_entry:	
	add	si, 3 
	dec	di
	jnz	jump_loop
	
; leave critical section
no_event:
	cli
	mov	ss, word ptr (OldStack+2)
	mov	sp, word ptr (OldStack)	; restore old stack
	mov	Entered, FALSE
	
no_entry:
        pop     es
        pop     ds
	POPALL	
        iret	   		
PointerEvent endp					   
	
	
;
; Routines to handle different types of events
; 


;--- Touch Button Event ----------------------------------------
;
;  To facilatate the doulble clicking with touch, a touch rectangle
;  is defined around the touch position after the first touch. 
;  Touch events within this rectangle cause no cursor movements.
;  The rectangle is taken down after a period equal to the double
;  click speed has elapsed.	
;
;  Algorithm
;  
;  case ( Event Type ) {
;
;  TOUCH_DN:
;	if( timer in progress )
;		Kill Timer
;	else
;		Start Timer
;		form touch rectangle
;	KeyClick()
;	return( left button down )
;	
;  TOUCH_UP:
; 	return( left button up )
;
;  }
;  

TouchButton:					; touch press or release ?
	cmp	bl, 7h
	je	touch_dn
	cmp	bl, 87h
	jne	touch_dn
	jmp	touch_up			; jmp > 256 bytes
	xor	ax, ax
	ret

touch_dn:					; touch press:
	cmp	hDoubleClickTimer, NULL		;	Is the timer set?
	je  	first_press
						; 	Yes: kill the timer
	cCall	KillSystemTimer, <hDoubleClickTimer>	
	mov	hDoubleClickTimer, NULL
	jmp	key_click

first_press:					; 	No: Set the timer
	mov	si, codeOFFSET DoubleClickFunc
	RegPtr	lpFunc, cs, si
	cCall	CreateSystemTimer, <DoubleClickSpeed, lpFunc>
	mov	hDoubleClickTimer, ax

; Form touch rectangle
	mov	ax, TouchX
	sub	ax, TOUCH_RECT_X
	ja	not_left_edge
	mov	ax, 0
not_left_edge:
	mov	TouchRectLeft, ax

	mov	ax, TouchX
	sub	ax, 0ffffh - TOUCH_RECT_X
	jb	not_right_edge
	mov	ax, 0
not_right_edge:
	mov	TouchRectRight, ax

	mov	ax, TouchY
	sub	ax, TOUCH_RECT_Y
	ja	not_top_edge
	mov	ax, 0
not_top_edge:
	mov	TouchRectTop, ax

	mov	ax, TouchY
	sub	ax, 0ffffh - TOUCH_RECT_Y
	jb	not_bottom_edge
	mov	ax, 0
not_bottom_edge:
	mov	TouchRectBottom, ax

; key click 	
key_click:
	HPSysCall V_SYSTEM, F_SND_CLICK, 0, 0
	mov	ax, MS_LBUTN_PRS
	ret

touch_up:					; touch release:
	mov	ax, MS_LBUTN_REL
	ret
	
	
;--- Button Event ----------------------------------------------
;	
;  translate to Windows form
;  if press, key click
;
Button:		     
	mov	dl, es:[D_IO_MASK]	
	and	dx, 000000111b		; The last three bit contain 
					; the number of buttons
	mov	cl, bl			;cl = button, ch = up/down
	and	cl, 7
	mov	ch, bl			
	rol	ch, 1
	and	ch, 1
	cmp	cl, 7			
	jne     click      		; button 7: ignore
	xor	ax, ax
	ret
click:
	cmp	ch, 0			; if button down: click
	jne	form_ax
	HPSysCall V_SYSTEM, F_SND_CLICK, 0, 0
form_ax:
	mov	ax, 2
	add	cl, cl
	add	cl, ch
	shl	ax, cl
	xor	bx, bx
	xor	cx, cx	 
	ret

;--- Touch Movement --------------------------------------------------
;
; If the timer is on and the event is within the touch rectangle 
; do not move.
;
TouchMove:
	call	Absolute
	mov	TouchX, bx
	mov	TouchY, cx

	cmp	hDoubleClickTimer, NULL
	jne	test_rect
	ret

test_rect: 
	cmp	bx, TouchRectLeft
	jb	out_of_bounds
	cmp	bx, TouchRectRight
	ja	out_of_bounds
	cmp	cx, TouchRectTop
	jb	out_of_bounds
	cmp	cx, TouchRectBottom
	ja	out_of_bounds
	xor	ax, ax
	ret

out_of_bounds:
	Save	<ax, bx, cx>
	cCall	KillSystemTimer, <hDoubleClickTimer>	
	mov	hDoubleClickTimer, NULL
	ret


			 
;--- Absolute Event --------------------------------------------
; 		      
; adjust the size to perserve display aspect ratio.
; Preserve size if possible.
; reported position = (0ffffh*delta)/size 
;	   						
Absolute:
	push	cx
	test	es:[D_DESC_MASK], 020h
	jnz	absolute_16
		
; Resolution is in counts per meter.				; Begin 9/25/86
;   si and di will contain ScreenSize (mm) * Resolution (counts/m) / 1000(mm/m).
;
absolute_8:
	mov	cx, 1000	
	jmp	res_adjust

; Resolution is in counts per centimeter.
;   si and si will contain ScreenSize(mm) * Resolution(counts/cm) / 10(cm/m)
;
absolute_16:	
	mov	cx, 10

res_adjust:						       ; End 9/25/86
	mov	ax, es:[D_RESOLUTION]
	mov	si, ScreenSizeX
	mul	si
	div	cx	
	mov	si, ax
	mov	ax, es:[D_RESOLUTION]
	mov	di, ScreenSizeY
	mul	di
	div	cx
	mov	di, ax
	pop	cx

; si and di contain the screen size in tablet counts.
; Is the tablet big enough to preserve size
	cmp	si, es:[D_SIZE_X]
	ja	small_tablet
	cmp	di, es:[D_SIZE_Y]
	ja	small_tablet

; Large tablet: We have a tablet large enough to perserve size
; 		si and di contain the clipping size
	jmp	clip_x
				

; small tablet: Although we have a small tablet we still want to preserve
;		aspect ratio
small_tablet:	
	mov	si, es:[D_SIZE_X]
	mov	di, es:[D_SIZE_Y]
	mov	ax, ScreenRatioYX
	mul	si
	mov	al,ah			; ax = SizeX*DisplayY/DisplayX
	mov	ah,dl
	cmp	ax, di			; wide or narrow platter
	ja	wide
	mov	di, ax			; narrow	
	jmp	clip_x	
wide:	
	mov	ax, ScreenRatioXY
	mul	di
	mov	al, ah
	mov	ah, dl
	mov	si, ax	

; Clip: si and di contain the size of the clipping rectangle in tablet counts.
;	Adjust the clipping rectangle to the middle of the platter.
clip_x:
	mov	ax, es:[D_SIZE_X]
	sub	ax, si
	shr	ax, 1
	cmp	bx, ax
	ja	clip_x1
	xor	bx, bx
	jmp	clip_y
clip_x1:
	sub	bx, ax
	cmp	bx, si
	jb	clip_y
	mov	bx, si	 
clip_y:		  
	mov	ax, es:[D_SIZE_Y]
	sub	ax, di
	shr	ax, 1 
	sub	cx, ax			
	jae	clip_y1
	xor	cx, cx	  
	jmp	scale_abs
clip_y1:
	cmp	cx, di
	jb	scale_abs
	mov	cx, di
		      
; scale: scale bx and cx to 0FFFFh*offset/clipsize		; Begin 9/25/86
scale_abs:					
	mov	dx, bx			; Scale X
	xor	ax, ax			;  offset * (10000h - 1)
	sub	ax, bx			
	jnc	absx_nob
	dec	dx
absx_nob:
	div	si			;  / clipsize
	mov	bx, ax
	
	mov	dx, cx			; Scale Y
	xor	ax, ax			;  offset * (10000h - 1)
	sub	ax, cx
	jnc	absy_nob
	dec	dx
absy_nob:
	div    	di			;  / clipsize
	mov	cx, ax	  					; End 9/25/86
	
	mov	ax, MS_ABS_MOVE
	ret

;--- Relative Events --------------------------------
; 
; A remainder is kept for the next movement from the same device.
; 		
; reported movement = (MS_SENSITIVITY*delta + Remainder)/Resolution
; 
Relative8:				
	mov	di, es:[D_RESOLUTION]	; resolution in counts/m
	jmp	adjust_sensitivity
Relative16:		     
	push	dx
	mov	ax, 100               
	mul	es:[D_RESOLUTION]	; convert to counts/m
	mov	di, ax						     
	pop	dx
adjust_sensitivity:
	cmp	di, MS_RES_MIN		; don't scale devices with low
	ja	different_device	; resolution
	mov	di, MS_RES_MIN
	
different_device:
	cmp	dl, LastDevice
	je	scale_event
	xor	ax, ax			; Different device clear remainder
	mov	RemainderX, ax	
	mov	RemainderXS, ax	
	mov	RemainderY, ax	
	mov	RemainderYS, ax	
	mov	LastDevice, dl	
	
scale_event:
	mov	ax, MS_SENS_X	
	imul	bx
	add	ax, RemainderX
	adc	dx, RemainderXS
	idiv	di	 
	mov	bx, ax
	mov	RemainderX, dx	
	mov	ax, dx
	cwd				; quotient has the same sign as the 
	mov	RemainderXS, dx		; remainder.
	mov	ax, MS_SENS_Y		; 
	imul	cx
	add	ax, RemainderY	
	adc	dx, RemainderYS
	idiv	di	 
	mov	cx, ax	
	mov	RemainderY, dx 
	mov	ax, dx
	cwd	
	mov	RemainderYS, dx
	
test_movement:				; don't report none movements
	or	bx, bx
	jnz	do_call_event 
	or	cx, cx
	jnz	do_call_event
	xor	ax, ax
	ret
	
do_call_event:		
	mov	ax, MS_REL_MOVE
	ret
					    

;-------------------------------------------------------------------------
;
; EnableHPHIL
;   						
; Purpose	This function is called by the Enable routine of the MOUSE
;		module. 
;
; Algorithm	Save mapping
;		for each device
;                   switch( type )
;                   REL: map to PCCP	; default mapping	
;                   ABS: map to LTABLET
;                   TCH: map to LTOUCH
;		Replace PCCP with  PointerEvent	
;		Replace LTOUCH with PointerEvent
;               Replace LTABLET with PointerEvent
;
; On Exit	
;
; Notes		This module tries to handle reconfiguration of the HP-HIL
;		link. It does this by taking over the default logical event
;		handlers. In this way, when the link is reconfigured to the
;		default handlers, PointerEvent will be there. Currently,
;		there is no method to change the default mapping of the 
;		Vectra. 
;
;-------------------------------------------------------------------------
cProc	EnableHPHIL, <NEAR, PUBLIC>, <>
	localW	hModule
	localD  lpEnable
cBegin  


;--- Save mapping --------------------------
;	
; ^^ VVR 08/23/89

; allocate for link devices in DOS Free memory, in real and protect modes
; then copy the data got from V_SINPUT call in LinkDevices 
;
	mov	cx, WinFlags
	and	cx, WF_PMODE 
	cmp	cx, WF_PMODE 		;check only prot-mode

	je	en_prot_mode		; jmp > 256 bytes
	jmp 	en_real_mode
; get all of the devices on the loop using PM selector
en_prot_mode:

	mov	ax, 14
	mov	dx, 0
	RegPtr	axdx, dx, ax
	cCall 	GlobalDosAlloc, <axdx>		

	mov	LinkDevices_PM, ax	; has the selector
	mov	LinkDevices_RM, dx	; has the segment

	mov	ax, 14
	mov	dx, 0
	RegPtr	axdx, dx, ax
	cCall 	GlobalDosAlloc, <axdx>		

	mov	LinkMapping_PM, ax	; has the selector
	mov	LinkMapping_RM, dx	; has the segment

	EnterCrit			; Make sure reconfiguration does not occur
	mov	si, 0			; offset
	mov	di, LinkDevices_RM	; segment address in di
	HPSysCall V_SINPUT, F_INQUIRE_ALL, 0, di
	LeaveCrit
; now copy the data from LinkDevices_PM segment to LinkDevices of DataSeg
	mov	cx, 14			; number of bytes allocated
	mov	di, dataOFFSET LinkDevices
	mov	ax, LinkDevices_PM
	push	es
	push	ds			; save this !
	mov	ds, ax			; now ds has it
	mov	es, cs:DataSeg		; es now has destination selector
	rep	movsb			; 
	pop	ds
	pop	es
; now that copying is done free the allocated block
	mov	ax, LinkDevices_PM
	cCall	GlobalDosFree, <ax>

; do the same as above for LinkMapping  also

	EnterCrit			; Make sure reconfiguration does not occur
	mov	si, 0			; offset
	mov	di, LinkMapping_RM	; segment address in di
	HPSysCall V_SINPUT, F_IO_CONTROL, SF_GET_LINKS, di
	LeaveCrit

; now copy the data from LinkDevices_PM segment to LinkDevices of DataSeg
	mov	cx, 14			; number of bytes allocated
	mov	di, dataOFFSET LinkMapping
	mov	ax, LinkMapping_PM
	push	es
	push	ds			; save this !
	mov	ds, ax			; now ds has it
	mov	es, cs:DataSeg		; es now has destination selector
	rep	movsb			; 
	pop	ds
	pop	es
	jmp	en_done_mapping

en_real_mode:
	EnterCrit			; Make sure reconfiguration does not occur
	mov	es, cs:DataSeg
	mov	si, dataOFFSET LinkDevices
	HPSysCall V_SINPUT, F_INQUIRE_ALL, 0, 0
	LeaveCrit

; Get the current mapping in OldLinkMapping and LinkMapping	  
	mov	si, dataOFFSET LinkMapping
        HPSysCall V_SINPUT, F_IO_CONTROL, SF_GET_LINKS, 0

en_done_mapping:

;	mov	si, dataOFFSET OldLinkMapping
;        HPSysCall V_SINPUT, F_IO_CONTROL, SF_GET_LINKS         
;	LeaveCrit

;--- Map devices ---------------------------------------------------
; 	
; Map each positioner on the link to the default Logical device handler
;
	mov	si, 12
device_loop:
							  
; Test for Relative devices 
	cmp	LinkDevices[si+1], MS_MIN_ID
	jb	test_abs
	cmp	LinkDevices[si+1], MS_MAX_ID		
	ja	test_abs		
	mov	LinkMapping[si+1], V_PGID_CCP/6	; Relative devices to 
	jmp	next_device

; Test for Absolute devices
test_abs:
	cmp	LinkDevices[si+1], TAB_MIN_ID
	jb	test_tch
	cmp	LinkDevices[si+1], TAB_MAX_ID
	ja	test_tch   						   
	mov	LinkMapping[si+1], V_LTABLET/6	; Absolute devices to 

; Test for touch devices 
test_tch:
	cmp	LinkDevices[si+1], TCH_MIN_ID
	jb	next_device
	cmp	LinkDevices[si+1], TCH_MAX_ID
	ja	next_device
	mov	LinkMapping[si+1], V_LTOUCH/6	; Touch devices to TOUCH 									   
	
; next_device				
next_device:
	sub	si, 2
	jge	device_loop

	mov	cx, WinFlags
	and	cx, WF_PMODE 
	cmp	cx, WF_PMODE 		;check only prot-mode
	je	en_map_prot_mode	; jmp > 256 bytes

; Map the physical GIDs
	mov	si, dataOFFSET LinkMapping	      
        HPSysCall V_SINPUT, F_IO_CONTROL, SF_SET_LINKS, 0
	jmp	en_map_done

en_map_prot_mode:

; copy the LimkMapping data just prepared into the real mode segment.

	mov	cx,14			;14 bytes of data
	mov	si,dataOFFSET LinkMapping
	xor	di,di
	mov	ax,LinkMapping_PM	;selector for real mode seg
	push	es			;save
	mov	es,ax			;real mode seg selector
	rep	movsb			;copy the LinkMapping data
	pop	es			;restore

; now set up the Link mappings

	mov	di, LinkMapping_RM
	mov	si, 0
	HPSysCall V_SINPUT, F_IO_CONTROL, SF_SET_LINKS, di

	mov	ax, LinkMapping_PM
	cCall	GlobalDosFree, <ax>
en_map_done:

;--- Replace PGID_CCP with PointerEvent ------------------------------- 
;
	
	EnterCrit
	push	bp
	mov	ax, cs
	mov	es, ax
	mov	di, codeOFFSET PointerEvent
	mov	bx, V_PGID_CCP
	HPSysCall6f V_SYSTEM, F_INS_XCHGFIX, 0
	mov	word ptr (PGIDtoCCP), di
	mov	word ptr (PGIDtoCCP+2), bp
	mov	PGIDtoCCPds, dx
	pop	bp
	LeaveCrit			

;--- Replace LTOUCH with PointerEvent ----------------------
;
	EnterCrit
	push	bp
	mov	ax, cs
	mov	es, ax
	mov	di, codeOFFSET PointerEvent
	mov	bx, V_LTOUCH
	HPSysCall6f V_SYSTEM, F_INS_XCHGFIX, 0
	mov	word ptr (LTouch), di
	mov	word ptr (LTouch+2), bp
	mov	LTouchDS, dx
	pop	bp
	LeaveCrit			
	
;--- Replace LTABLET with PointerEvent ----------------------
;
	EnterCrit
	push	bp
	mov	ax, cs
	mov	es, ax
	mov	di, codeOFFSET PointerEvent
	mov	bx, V_LTABLET
	HPSysCall6f V_SYSTEM, F_INS_XCHGFIX, 0
	mov	word ptr (LTablet), di
	mov	word ptr (LTablet+2), bp
	mov	LTabletDS, dx

	pop	bp

	LeaveCrit			
	

cEnd	EnableHPHIL
		       
;-------------------------------------------------------------------------
;
; DisableHPHIL
;   
; Purpose	This function is called by the Disable routine of the MOUSE
;		module. It restores the state to the state before EnableHPHIL
;		was called as best it can.	
;
; Algorithm	if link has changed
;		    set default mapping
;		else
;		    restore old mapping
;		Restore old LTouch
;		Restore old PGID_CCP
;
;
;-------------------------------------------------------------------------
cProc	DisableHPHIL, <NEAR,PUBLIC>, <cx>
	localV	CurrentDevices,14
cBegin	DisableHPHIL

	EnterCrit
	mov	cx, WinFlags
	and 	cx, WF_PMODE
	cmp	cx, WF_PMODE
	je	dis_prot_mode
	jmp	dis_real_mode

dis_prot_mode:
; Restore PGID_CCP		
	mov	di, word ptr PGIDtoCCP
	mov	ax, word ptr PGIDtoCCP+2		; ax has the segment address
	mov	dx, PGIDtoCCPds
	mov	bx, V_PGID_CCP	
	HPSysCall V_SYSTEM, F_INS_XCHGFIX, 0, ax
			   
; Restore LTOUCH
	mov	di, word ptr LTouch
	mov	ax, word ptr LTouch+2
	mov	dx, LTouchDS
	mov	bx, V_LTOUCH
	HPSysCall V_SYSTEM, F_INS_XCHGFIX, 0, ax
	
; Restore LTABLET
	mov	di, word ptr LTablet
	mov	ax, word ptr LTablet+2
	mov	dx, LTabletDS
	mov	bx, V_LTABLET
	HPSysCall V_SYSTEM, F_INS_XCHGFIX, 0, ax

; Has the link changed ?
;	mov	bx, ss
;	mov	es, bx
;	lea	si, CurrentDevices
;	HPSysCall V_SINPUT, F_INQUIRE_ALL, 0
;	lea	di, LinkDevices
;	xchg	si, di
;	mov	cx, 7
;	cld
;	repe	cmpsw
;	je	restore_old
	
; Yes: restore the default mapping
	HPSysCall V_SINPUT, F_IO_CONTROL, SF_DEF_LINKS, 0
	jmp	disable_end
	
; No: Set the current mapping to OldLinkMapping 
prot_restore_old:
;	mov	si, dataOFFSET OldLinkMapping
;	mov	es, cs:DataSeg
;        HPSysCall V_SINPUT, F_IO_CONTROL, SF_SET_LINKS         

dis_real_mode:
	les	di, PGIDtoCCP
	mov	dx, PGIDtoCCPds
	mov	bx, V_PGID_CCP	
	HPSysCall V_SYSTEM, F_INS_XCHGFIX, 0, 0
			   
; Restore LTOUCH
	les	di, LTouch
	mov	dx, LTouchDS
	mov	bx, V_LTOUCH
	HPSysCall V_SYSTEM, F_INS_XCHGFIX, 0, 0
	
; Restore LTABLET
	les	di, LTablet
	mov	dx, LTabletDS
	mov	bx, V_LTABLET
	HPSysCall V_SYSTEM, F_INS_XCHGFIX, 0, 0

; Has the link changed ?
;	mov	bx, ss
;	mov	es, bx
;	lea	si, CurrentDevices
;	HPSysCall V_SINPUT, F_INQUIRE_ALL, 0
;	lea	di, LinkDevices
;	xchg	si, di
;	mov	cx, 7
;	cld
;	repe	cmpsw
;	je	restore_old
	
; Yes: restore the default mapping
	HPSysCall V_SINPUT, F_IO_CONTROL, SF_DEF_LINKS, 0
	jmp	disable_end
	
; No: Set the current mapping to OldLinkMapping 
real_restore_old:
;	mov	si, dataOFFSET OldLinkMapping
;	mov	es, cs:DataSeg
;        HPSysCall V_SINPUT, F_IO_CONTROL, SF_SET_LINKS         

disable_end:
	LeaveCrit
	
cEnd	DisableHPHIL 


;-------------------------------------------------------------------------
;
; InquireHPHIL
;
; Purpose	Determines the number of buttons present on the mouse.
;
; Results	ax contains the number of buttons
;
; Notes		Screen size info which is used by Absolute is inquired here.  
; 
;-------------------------------------------------------------------------
cProc	InquireHPHIL, <PUBLIC,NEAR>
	localV	DisplayInfo, %(size GDIINFO)		
	localD	lpEnableDisplay
cBegin	InquireHPHIL

; Get module handle
	mov	bx, dataOFFSET DisplayName
	RegPtr	lpDisplayName, ds, bx
	cCall	GetModuleHandle, <lpDisplayName>

; Get Proc Address
	mov	cx, 0
	mov	bx, ENABLE_ORD			; Enable Ordinal Number
	RegPtr	lpProcName, cx, bx
	cCall	GetProcAddress, <ax, lpProcName>
	mov	SEG_lpEnableDisplay, dx
	mov	OFF_lpEnableDisplay, ax

; Inquire to the display driver screen information
	lea     bx, DisplayInfo			; Get GDIINFO
	RegPtr	lpDisplayInfo, ss, bx
	mov	cx, 0001			; Style
	mov	ax, NULL			; 		
	cCall	lpEnableDisplay, <lpDisplayInfo, cx, ax, ax, ax, ax, ax, ax>
	mov	si, DisplayInfo.dpHorzSize	
	mov	di, DisplayInfo.dpVertSize

; Convert the screen information into a usable format
	mov	ax, si
	xor	dh, dh				; SizeX*256
	mov	dl, ah
	mov	ah, al
	xor	al, al
	div	di    				; (SizeX*256)/SizeY
	mov	ScreenRatioXY, ax					

	mov	ax, di
	xor	dh, dh				; SizeY*256
	mov	dl, ah
	mov	ah, al
	xor	al, al
	div	si				; (SizeY*256)/SizeX
	mov	ScreenRatioYX, ax	

	mov	ScreenSizeX, si			; Screen size is stored;9/25/86 	
	mov	ScreenSizeY, di			;  in millimeters      ;9/25/86
	
	mov	ax, 2
cEnd	InquireHPHIL


;------------------------------------------------------------------------
;
; GetVectorHPHIL( ) 
;
; Purpose	This routine returns the interrupt number that the
;		mouse uses. 
;
; Results	AX holds the interrupt vector number.
;
; Notes		I assume that this routine will only be run by WIN386
;		on a Carrera.  
;
;------------------------------------------------------------------------
cProc	GetVectorHPHIL, <PUBLIC,NEAR>, <SI,DI>
cBegin
   ;
   ; Byte 43h of CMOS contains the interrupt vector for Carrera.
   ; To keep it clean, I will use the HPSYSTEM call F_GET_CMOS to
   ; retrieve the byte. HPSysCall preserves AX, so I will have to
   ; roll my own
   ;
   	mov	bl, 43h			; HP-HIL IRQ location
   	push	bp
   	push	ds
	mov	bp, V_SYSTEM
	mov	ah, F_CMOS_GET
	syscall				; INT6Fh
	pop	ds
	pop	bp
   ;
   ; Test to see if the data is within range (0 - F)
   ;
	cmp	al, 0Fh
	jg	gv_error
   ;
   ; Map the IRQ value to a vector value
   ;
   	xor	ah, ah
	add	al, 8			; Assume IRQ0-7
	cmp	al, 10h			; Is the assumption correct?
	jl	gv_exit
	add	al, 70h - 8h - 8h	; IRQ8-F maps to INT70-77
	jmp	gv_exit
gv_error:
	mov	ax, -1
gv_exit:		
cEnd


;--------------------------------------------------------------------
;
; DoubleClickFunc()
;
; Description	Kills the double click timer to indicate a time out.
;		DoubleClick set to False to indicate a double click
;		is no longer possible.
;
;--------------------------------------------------------------------
cProc	DoubleClickFunc, <PUBLIC,FAR>, <SI,DI,DS>
cBegin	DoubleClickFunc
	mov	ds, cs:DataSeg
	cCall	KillSystemTimer, <hDoubleClickTimer>
	mov	hDoubleClickTimer, NULL
cEnd	DoubleClickFunc	

sEnd	CODE		









;=== INIT SEGMENT ========================================================
;
; Discardable.
;
createSeg _INIT, INIT, BYTE, PUBLIC, CODE
sBegin 	INIT
	assumes CS, INIT	
	assumes DS, DATA
	
	staticB WindowsName, <'windows',0>
	staticB DoubleClickName, <'DoubleClickSpeed',0>			
	staticB InitDevices, ?, 14	; The devices on the link
;------------------------------------------------------------------------
;
; InitHPHIL
;						       
; Purpose	Finds if an HPHIL pointer is attached to the link
;
; On Entry	AX - Current presence of a pointer
;
; On Exit	AX - TRUE, if serial mouse is present, unchanged otherwise
;
;------------------------------------------------------------------------
cProc	InitHPHIL, <PUBLIC, NEAR>, <si,di,cx,ds> 
cBegin	InitHPHIL

	
	push	ax     
; get the double click speed from win.ini
	mov	ax, offset WindowsName
	mov	bx, offset DoubleClickName	
	RegPtr	lpWindowsName, cs, ax
	RegPtr	lpDoubleClickName, cs, bx
	cCall	GetProfileInt, <lpWindowsName, lpDoubleClickName, DoubleClickSpeed>
	mov	DoubleClickSpeed, ax

; ^^ VVR 08/23/89

; allocate for link devices in DOS Free memory, in real and protect modes
; then copy the data got from V_SINPUT call in LinkDevices 
;

	mov	cx, WinFlags
	and	cx, WF_PMODE 		; prot-mode only
	cmp	cx, WF_PMODE 
	je	in_prot_mode		; jmp > 256 bytes
	jmp 	in_real_mode

; get all of the devices on the loop using RM segment

in_prot_mode:
	mov	ax, 14
	xor	dx, dx
	RegPtr	axdx, dx,ax
	cCall 	GlobalDosAlloc, <axdx>
	mov	LinkDevices_RM, dx	; has the selector
	mov	LinkDevices_PM, ax	; has the segment

	EnterCrit			; Make sure reconfiguration does not occur
	mov	di, LinkDevices_RM	; INT 6f needs a real mode segment in ES
	mov	si, 0			; offset
	HPSysCall V_SINPUT, F_INQUIRE_ALL, 0, di
	LeaveCrit

; if there are any devices which are posistioners, then msExists = TRUE

	mov	si, 12
PM_begloop:		
	mov	cx, LinkDevices_PM
	mov	es, cx
	cmp	byte ptr es:[si+1], 060h		
	jb	PM_next_on_link			
	cmp	byte ptr es:[si+1], 09fh
	ja	PM_next_on_link
	pop	ax 
	or	ax, TRUE
	jmp	endloop_pm
	
PM_next_on_link:
	sub	si, 2
	jge	PM_begloop
	pop	ax

endloop_pm:
	push	ax
	mov	cx, LinkDevices_PM
	cCall   GlobalDosFree, <cx>
	pop	ax
	jmp	endloop

in_real_mode:
; get all of the devices on the loop using RM segment
	EnterCrit			; Make sure reconfiguration does not occur
	mov	bx, ds
	mov	es, bx
	mov	di, es
	mov	si, dataOFFSET LinkDevices
	HPSysCall V_SINPUT, F_INQUIRE_ALL, 0, 0
	LeaveCrit
in_done_mapping:

; if there are any devices which are posistioners, then msExists = TRUE
	mov	si, 12
begloop:		
	cmp	LinkDevices[si+1], 060h
	jb	next_on_link
	cmp	LinkDevices[si+1], 09fh
	ja	next_on_link
	pop	ax 
	or	ax, TRUE
	jmp	endloop
	
next_on_link:
	sub	si, 2
	jge	begloop
 	pop	ax     

endloop:
done:			

cEnd	InitHPHIL
		
sEnd	INIT	
			

	end
