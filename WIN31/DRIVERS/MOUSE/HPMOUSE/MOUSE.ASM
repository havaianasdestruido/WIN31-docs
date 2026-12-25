	page	59, 132
	title	MOUSE -- VECTRA mouse routines	
;===========================================================================
;
; Enable( lpEventProc )						
; Disable() 
; Inquire( lpMSINFO )				
; Initialization()
;
; Description 	This module contains the "logical" layer of the mouse
;		driver. All of the Windows entry points are contained
;		here.  
;
;		The mouse module has been extended to support
;		multiple input devices. There are two broad
;		classes of input devices: HP-HIL and Third Party.
;		If the this code is used with HP-HIL devices, HPHIL
;		should be defined. If this code is used with Third Party 
;		devices, OTHER should be defined.
;			
; Logical Layer       +------------------------+
;                     | MOUSE                  |
;                     |    Enable()            |
;                     |    Disable()           |
;                     |    Inquire()           |
;		      |    GetVector()         |
;                     |    Init()              |
;                     +------------------------+         
;
; Physical Layer           
;
;     +------------------------+    +------------------------+
;     | HPMOUSE                |    | PCMOUSE or MSMOUSE     |
;     |    EnableHPHIL()       |    |    EnableOtherMS()     |
;     |    DisableHPHIL()      |    |    DisableOtherMS()    |
;     |    InitHPHIL()         |    |    InitOtherMS()       |
;     |    InquireHPHIL()      |    |    InquireOtherMS()    |
;     |    GetVectorHPHIL()    |    |    GetVectorOtherMS()  |
;     |    PointerEvent()      |    |    ISR()               |
;     +------------------------+    +------------------------+
;
; Other Files	mouse, mouse.def, mouse.lnk, mouse.inc and the 
;               files associated with hpmouse.asm, pcmouse.asm 
;               and msmouse.asm.
;
; History	Created 1/2/86	by Richard Hawes
;		6/21/86 - Created an INIT segment
;		6/21/86 - Added a test for HPSystem presence
;		6/25/86 - Added inquiries to HPHIL and OtherMS
;		10/20/87 - Added GetMouseIntNum for WIN386
;
; Copyright	1986 Hewlett-Packard
;
;
;===========================================================================
	include	mouse.inc

	ifdef	OTHER				
	ExternNP EnableOtherMS			
	ExternNP DisableOtherMS			
	ExternNP InitOtherMS
	ExternNP InquireOtherMS
	ExternNP GetVectorOtherMS
	endif
	
	ifdef	HPHIL
	ExternNP InitHPHIL
	ExternNP EnableHPHIL
	ExternNP DisableHPHIL
	ExternNP InquireHPHIL  
	ExternNP GetVectorHPHIL
	endif
	
	ExternFP LocalInit

;=== DATA SEGMENT ==========================================================
;
;	
sBegin 	DATA   

;-------------------------------------------------------------------
;		
; Mouse information block:
;
;   msExist	  - Set by Initialization.
;   msRelative	  - Ignored. Bit 15 of ax in the event record is used.
;   msNumButtons  - Set Inquire.
;   msRate	  - Ignored. 60 hz for HP-HIL.
;   msXThreshold  - (Mickey/sec) Rate at which pixel/mickey is doubled.
;   msYThreshold  -
;   msXRes	  - Ignored.
;   msYRes	  - Ignored.
;		  
;
	public	InqData, inquireData 
	labelB	inquireData
	InqData MOUSEINFO	<FALSE, TRUE, MS_NUM_BUTTONS, MS_RATE, X_THRESH, Y_THRESH, X_RES, Y_RES>	
	
	globalW	Enabled, FALSE		; Set by Enable and Disable
	globalD	EventProc, ?		; Far ptr to MSW's mouse handler.
					;  Set by Enable.
	globalW HPSystemPresent, FALSE	; Set by Initialization 
				
sEnd    DATA        			; END of data segment



;=== CODE SEGMENT ========================================================
;
;
sBegin  CODE        			; BEGINNING of code segment
	assumes CS,CODE
	assumes DS,DATA				

; This label points to current Data segment value	
	org	$+1
DataSeg	label	word
	org	$-1
	public	DataSeg	


;--------------------------------------------------------------------------
;
; Enable( lpEventProc ) 
;
; Purpose 	This routine sets up the MSW's mouse event handler and
;		enbable all of the mouse modules.
;
; Parameters	lpEventProc is the MS-Windows mouse handler.
;
; Results	ax = -1 for successfull
;
; Notes		There are two possible classes of pointers on the VECTRA: 
;		third party mice and HP-HIL. The MicroSoft and PC Mouse are
;		included in the "other" mouse catagory, while all HP-HIL
;		pointing devices including the touchscreen are in the HP-HIL
;		catagory.
;
;--------------------------------------------------------------------------
cProc  	Enable,<PUBLIC,FAR>,<si,di>
	ParmD   lpEventProc
cBegin  
    	
; Save away passed address of event procedure
	les     bx, lpEventProc
	mov     word ptr (EventProc), bx
        mov     word ptr (EventProc+2), es

; If just reenabling a different event proc: All done
	cmp     Enabled, FALSE 
        jne     done_enable
	
; Are not currently enabled: enable HPHIL and Other Mouse.  
;	
	IFDEF	HPHIL			
	cmp	HPSystemPresent, FALSE		; Only if HPSystem is present.
	je	no_hp_enable
	call	EnableHPHIL
no_hp_enable:
	ENDIF
	
	IFDEF	OTHER	
	call	EnableOtherMS
	ENDIF
	mov	Enabled, TRUE 
	
done_enable:
	mov	ax, -1

cEnd    Enable
		      
;---------------------------------------------------------------------------
;
; Disable() 
; 
; Purpose	Restore to state before Enable was called.
;
; Parameters 	None.
;
; Results	None.
;				   
;---------------------------------------------------------------------------
cProc  	Disable,<PUBLIC,FAR>,<si,di>
cBegin 	

; If enabled, disable Other Mice and HP-HIL 	
	cmp	Enabled, FALSE
	je	done_disable

	IFDEF	OTHER
	call	DisableOtherMS
	ENDIF	

	IFDEF	HPHIL 
	cmp	HPSystemPresent, FALSE		; no need if HP-HIL is not
	je	no_hp_disable			;   there.
	call	DisableHPHIL   
no_hp_disable:
	ENDIF	
		      
; Enabled = FALSE
done_disable:	 
	mov	Enabled, FALSE

cEnd    Disable

		
;------------------------------------------------------------------------
;
; Inquire( lpMSINFO ) 
;
; Purpose	This routine fills in the MSINFO data structure with 
;		information about this mouse module
;
; Parameter 	lpMSINFO is a long pointer to the MSINFO data structure.
;
; Results	AX holds the number of bytes actually writen.
;
; Notes		This routine gives the opportunity to do some work before
;		the oem layer is enabled but after it has been initialized.
;
;------------------------------------------------------------------------
cProc  	Inquire,<PUBLIC,FAR>,<si,di>
	Parmd   lpMSINFO
cBegin  Inquire

; Inquire to the physical layer about the number of buttons which are
; present. Report the maximum number.
;
	IFDEF	OTHER
	call	InquireOtherMS	
	mov	InqData.msNumButtons, ax
	ENDIF	      

	IFDEF	HPHIL
	cmp	HPSystemPresent, FALSE
	je	no_hp_inquire
	call	InquireHPHIL 
	cmp	ax, InqData.msNumButtons
	jbe	no_hp_inquire
	mov	InqData.msNumButtons, ax
no_hp_inquire:
	ENDIF
	
; Copy the data over
	les     di, lpMSINFO            ; Get far pointer of destination area
       	mov     si, dataOFFSET InqData
	mov     cx, SIZE MOUSEINFO      ; Get number of bytes to move
        mov     ax, cx
       	cld				; Go in the correct direction	;9/23/86
       	rep    	movsb                   ; Move the bytes
cEnd    Inquire


;------------------------------------------------------------------------
;
; GetVector( ) 
;
; Purpose	This routine returns the interrupt number that the
;		mouse uses. 
;
; Results	AX holds the interrupt vector number.
;
; Notes		This routine is only called by WIN386. Since only one
;		interrupt can be returned, HPHIL interrupt is given
;		priority.
;
;------------------------------------------------------------------------
cProc	GetVector, <PUBLIC,FAR>, <>
cBegin
	int	1
	IFDEF	OTHER
;
; 10/20/87 -- Not implemented
;	call	GetOtherVector	
	ENDIF	      

	IFDEF	HPHIL
	cmp	HPSystemPresent, FALSE
	je	no_hp_vector
	call	GetVectorHPHIL
no_hp_vector:
	ENDIF
cEnd

sEnd    CODE            		; END of code segment

;=== INIT SEGMENT ========================================================
;
; The INIT segment is discardable, as it can be executed only once no
; special care has been taken inside when calling internal subroutines.
; 
createSeg _INIT, INIT, BYTE, PUBLIC, CODE
sBegin 	INIT
	assumes CS,INIT
	assumes DS,DATA

;-------------------------------------------------------------------------
;
; Initialization
;
; Purpose	This routine is called when the MOUSE module is loaded.
;		It checks to see if any pointers are present.
;  
; On Entry	CX - heap size 
;		DI - hInstance
;		  
; On Exit	The info structure is updated.
;
;-------------------------------------------------------------------------
cProc	Initialization,<PUBLIC,FAR>,<si,di>
cBegin	Initialization

; Initialize the local stack and data segment
	xor	ax, ax
	jcxz	no_heap
	cCall	LocalInit, <ax, ax, cx>
no_heap:	    

; Determine if the HPSystem is present
	mov	ax, 06f00h			; F16_INQUIRE
	xor	bx, bx
	int	16h				; KB_BIOS_INT
	cmp	bx, 'HP'
	jne	no_hp
	mov	HPSystemPresent, TRUE
no_hp:
	
; Initializationialize each pointer device
	mov	ax, FALSE
	IFDEF	OTHER
	call	InitOtherMS
	ENDIF	      
	IFDEF	HPHIL
	cmp	HPSystemPresent, FALSE
	je	no_hp_init
	call	InitHPHIL 
no_hp_init:
	ENDIF

; AX contains the presence boolean
	mov	InqData.msExists, al

;
;	If running under Windows/386 then tell the Win386 mouse driver what
;	type of mouse we found.
;
	push	bx
	push	di
	push	es

	%OUT Test flags for Win386 here!
	xor	di, di
	mov	es, di
	mov	ax, 1684h		;Get device API entry point
	mov	bx, VMD_DEVICE_ID	;for the Virtual Mouse Device
	int	2Fh
	mov	ax, es
	or	ax, di			;Q: Does VMD have API entry point?
	jz	vmd_call_done		;   N: Done

	push	cs			;Return to here after call to Win386
	mov	bx, offset vmd_call_done;virtual mouse driver
	push	bx
	push	es			;Call this SEG:OFF by doing a far
	push	di			;return

	call	GetVector		;returns interrupt vector in ax
	mov	bh, al		
	mov	ax, 100h		;Set mouse type & int VECTOR API call
	mov	bl, MOUSE_TYPE_HP	;Always a Serial Mouse

BogusFarRetProc PROC FAR
	ret				;"Return" to VMD's API entry point
BogusFarRetProc ENDP

vmd_call_done:

	pop	es
	pop	di
	pop	bx


	
; Always return TRUE
	mov	ax, TRUE

cEnd	Initialization
		
sEnd	INIT

end	Initialization				; First function called
