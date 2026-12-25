
;------------------------------------------------------------------------------
;
; M I C R O S O F T / A L I S  =>  T R A N S I E N T  S T U F F
;
; Written by Jean Lamontagne (Alis Technologies), January 1988
;
; arabic MS-DOS 3.3+	version
; Bus/Serial/Chip	version
;
;------------------------------------------------------------------------------


;------------------------------------------------------------------------------
; Revision History:
;
; 6.11.06arabic
;	- Created version number
;	- Written specifically for arabic MS-DOS mouse support
;	- Support all mouse types supported by Microsoft (Bus/Serial/Chip)
;	- Support all the modes (VGA, EGA, CGA) inside the IBM GAD.
;------------------------------------------------------------------------------


;---------------------------------------------------------------------------
;
;  A R A B I C  M O U S E  "T R A N S I E N T"  S T A R T S  H E R E
;
;---------------------------------------------------------------------------

	extrn	OffMsgAdos: abs



;---------------------------------------------------------------------------
;
;  function    :  int  init_aramouse (void)
;
;  description : This function is called by "ms$init" to prepare all the
;		 arabic mouse variables, pointers and interrupt vectors.
;		 Furthermore the routine verify if A-DOS is properly
;		 installed (or simply there). If something wrong happens
;		 during the initialisation the function returns a non-zero
;		 value to the calling procedure. If everything is right
;		 a "0" is returned.
;
;  input	:  none
;
;  output	:  returns the "error status" into AX
;
;  registers modified :  AX
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

init_aramouse	proc	near

	push	bx			; save used registers
	push	cx
	push	dx
	push	di
	push	si
	push	es
	push	ds

	call	SetArabicInts

InitAraMouse0:

	;------------------------------------------------------------------
	;  G E T  "A - D O S"  V A R I A B L E S  P O I N T E R S
	;------------------------------------------------------------------
	; verify if A-DOS is already installed and appropriate version...
	mov	bx, -1			; Set "presence" flag in BX
	mov	ax, 6700h		; Get A-DOS minor/major version
	int	15h			; get requested info from A-DOS
	cmp	bx, -1			; Any response?
	je      @F			; no, Arabic not active yet
	cmp	bx, ADOS_VER		; Good Arabic MS-DOS version ?
	jae	init_error0		; no, then load any why, but
					; keep handling away.
@@:
	xor	ax,ax
	mov	[ArabicOn],NOT TRUE	; Arabic is not active yet
	mov	[bconactive],false	; nor loaded
	jmp	init_exit		; precede normally with Latin mouse

init_error0:
	; Init. the DWORD table (containing far pointers)
	mov	cx, dwordtablelen	; put table length in CX
	lea	si, dwordtable		; put beginning of table in SI (DS:SI)
	mov	ax, 67C3h		; Request A-DOS to fill our DWORD table
	int	15h			; get requested action from A-DOS

	les	di, MOUSE:ComparePageSeg_ptr ; adjust double pointer indirection
	mov	di, es:[di]		; for the A-DOS ComparePageSeg
	mov	word ptr [ComparePageSeg_ptr], di
	les	di, MOUSE:RowMasks_ptr	; adjust double pointer indirection
	mov	di, es:[di]		; for the ROW MASKS
	mov	word ptr [RowMasks_ptr], di
	jmp	short	init_ara1

init_error1:
	sti				; re-enable the interrupts
	mov	ax, 1			; set error value ( result != 0 )
	jmp	init_exit		; and get-out



	;------------------------------------------------------------------
	;  S C H E D U L E  E V E N T S  &&  I N I T.  M O U S E  V A R S.
	;------------------------------------------------------------------
init_ara1:
;	cmp	[amouse_status], false	; Mouse already active ? (maybe something wrong !)
;	jnz	init_error1		; Yes, so something is wrong !!!
	mov	[amouse_status], true	; Set the status flag TRUE.

	; schedule EVENT for "update_direction" (event on EXIT)
;	schedule_event  <ID_DIRECTION_UPDATE>, <EVENT_EXIT>, <offset MOUSE:update_direction>, <init_error2>
	mov	cl,ID_DIRECTION_UPDATE	; select event ID number
	mov	ch,EVENT_EXIT		; event on exit/entry or both ?

ScheduleRoutine1	equ	$+1

	mov	dx,offset MOUSE:update_direction ; put offset of routine in DX
	mov	bl,1			; we replace it !!
	mov	ax,67C2h		; get/replace event handler
	cli				; CRITICAL: disable interrupts during event manip.
	int	15h			;	get/set requested info from A-DOS
	cmp	ch,-1			;	error during call ?
	jz	init_error2		;	Yes, so signal error !!
					;	Now, we chain the old event handler
	mov	word ptr [EventHandler][ID_DIRECTION_UPDATE shl 2], bx
	mov	word ptr [EventHandler][ID_DIRECTION_UPDATE shl 2][2], es
	mov	[EventMask][ID_DIRECTION_UPDATE],ch ; and store the event mask !
	sti				; CRITICAL: re-enable the interrupts

	; schedule EVENT for "update_fields" (event on EXIT)
;	schedule_event  <ID_ROWMASK_UPDATE>, <EVENT_EXIT>, <offset MOUSE:update_fields>, <init_error2>
	mov	cl,ID_ROWMASK_UPDATE	; select event ID number
	mov	ch,EVENT_EXIT		; event on exit/entry or both ?

ScheduleRoutine2	equ	$+1

	mov	dx,offset MOUSE:update_fields ; put offset of routine in DX
	mov	bl,1			; we replace it !!
	mov	ax,67C2h		; get/replace event handler
	cli				; CRITICAL: disable interrupts during event manip.
	int	15h			;	get/set requested info from A-DOS
	cmp	ch,-1			;	error during call ?
	jz	init_error2		;	Yes, so signal error !!
					;	Now, we chain the old event handler
	mov	word ptr [EventHandler][ID_ROWMASK_UPDATE shl 2], bx
	mov	word ptr [EventHandler][ID_ROWMASK_UPDATE shl 2][2], es
	mov	[EventMask][ID_ROWMASK_UPDATE],ch ; and store the event mask !
	sti				; CRITICAL: re-enable the interrupts

	; schedule EVENT for "set_mouse_state" (event on EXIT and ENTRY)
;	schedule_event  <ID_PAGE_UPDATE>, <EVENT_BOTH>, <offset MOUSE:set_mouse_state>, <init_error2>
	mov	cl,ID_PAGE_UPDATE	; select event ID number
	mov	ch,EVENT_BOTH		; event on exit/entry or both ?

ScheduleRoutine3	equ	$+1

	mov	dx,offset MOUSE:set_mouse_state ; put offset of routine in DX
	mov	bl,1			; we replace it !!
	mov	ax,67C2h		; get/replace event handler
	cli				; CRITICAL: disable interrupts during event manip.
	int	15h			;	get/set requested info from A-DOS
	cmp	ch,-1			;	error during call ?
	jz	init_error2		;	Yes, so signal error !!
					;	Now, we chain the old event handler
	mov	word ptr [EventHandler][ID_PAGE_UPDATE shl 2], bx
	mov	word ptr [EventHandler][ID_PAGE_UPDATE shl 2][2], es
	mov	[EventMask][ID_PAGE_UPDATE],ch ; and store the event mask !
	sti				; CRITICAL: re-enable the interrupts

	; schedule EVENT for "timer_tick" (event on EXIT and ENTRY)
;	schedule_event  <ID_CLOCKTICK>, <EVENT_BOTH>, <offset MOUSE:timer_tick>, <init_error2>
	mov	cl,ID_CLOCKTICK	; select event ID number
	mov	ch,EVENT_BOTH		; event on exit/entry or both ?

ScheduleRoutine4	equ	$+1

	mov	dx,offset MOUSE:timer_tick ; put offset of routine in DX
	mov	bl,1			; we replace it !!
	mov	ax,67C2h		; get/replace event handler
	cli				; CRITICAL: disable interrupts during event manip.
	int	15h			;	get/set requested info from A-DOS
	cmp	ch,-1			;	error during call ?
	jz	init_error2		;	Yes, so signal error !!
					;	Now, we chain the old event handler
	mov	word ptr [EventHandler][ID_CLOCKTICK shl 2], bx
	mov	word ptr [EventHandler][ID_CLOCKTICK shl 2][2], es
	mov	[EventMask][ID_CLOCKTICK],ch ; and store the event mask !
	sti				; CRITICAL: re-enable the interrupts

	; init. all variables specific to arabic mouse driver

	call	outputf00
	mov	[ArabicOn],TRUE		;signal Arabic existance
	jmp	short	init_ara2


init_error2:
	sti				; re-enable the interrupts
	mov	ax, 2			; set error value ( result != 0 )
	jmp	short init_exit		; and get-out



	;------------------------------------------------------------------
	;  S E T  T H E  I N T E R R U P T  V E C T O R S
	;------------------------------------------------------------------
	; set the arabic INT10 handler
init_ara2:
	xor	ax,ax			; no error during initialization

init_exit:
	pop	ds			; restore used registers
	pop	es
	pop	si
	pop	di
	pop	dx
	pop	cx
	pop	bx
	ret

init_aramouse	endp


	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetArabicInts	proc	near

;	mov	ax,3510h		; Save current int 10h handler
;	int	21h
;	mov	word ptr [old_int10],bx
;	mov	word ptr [old_int10+2],es
;	mov	dx,offset MOUSE:arabic_int10
;	mov	ax,2510h
;	int	21h			; set arabic int 10h handler

	; set the arabic INT33 handler
;	mov	ax,3533h		; save current int 33h handler
;	int	21h
;	mov	word ptr [old_int33],bx
;	mov	word ptr [old_int33+2],es
;	mov	dx,offset MOUSE:arabic_int33
;	mov	ax,2533h
;	int	21h			; set arabic int 33h handler
	ret

SetArabicInts	endp



	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

InitAraMouse	proc	near

	push	bx			; save used registers
	push	cx
	push	dx
	push	di
	push	si
	push	es
	push	ds

	push	cs			; set the data_segment
	pop	ds			; to the CS value
	assume	ds:MOUSE
	jmp	InitAraMouse0

InitAraMouse	endp



;---------------------------------------------------------------------------
;
;  function	:  void reset_aramouse (void)
;
;  description :  This function is called by "ms$init" if an error has been
;		 detected during the execution of "init_aramouse". So, this
;		 module is reseting the interrupt vectors (of INT10, INT33
;		 and the H/W ISR). Furthermore the routine is "freeing" the
;		 memory. (previously reserved in ms$init). Finally DX is
;		 set to the offset of the appropriate error message.
;
;  input	:  none
;
;  output	:  DX contains the offset of the error message
;
;  registers modified :  DX
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

reset_aramouse  proc	near

	push	ax			; save used registers
	push	ds

	mov	dx, word ptr cs:[int_10_vector]	 ; reset the INT10 handler
	mov	ds, word ptr cs:[int_10_vector+2]
	assume	ds:nothing
	cmp	cs:[CardType], CTEga			; EGA is installed ?
	jnz	reset_ara0				; No, so re-init from normal INT10
	mov	dx, word ptr cs:[int10vector]		; Yes, so re-init from EGA INT10
	mov	ds, word ptr cs:[int10vector+2]
	assume	ds:nothing
reset_ara0:
	mov	ax,2510h
	int	21h

	mov	dx, word ptr cs:[int_33_vector]	 ; reset the INT33 handler
	mov	ds, word ptr cs:[int_33_vector+2]
	assume	ds:nothing
	mov	ax,2533h
	int	21h

;	mov	dx, word ptr cs:[IntVectSave]	; reset the H/W ISR handler
;	mov	ds, word ptr cs:[IntVectSave+2]
	mov	dx, word ptr cs:[int_HW_vector]	; reset the H/W ISR handler
	mov	ds, word ptr cs:[int_HW_vector+2]
	assume	ds:nothing
	mov	al,cs:[vector]
	mov	ah,25h
	int	21h

if	sysdrv
	mov	cs:[ThrowAwayCode],offset ThrowAwayAll	; Free the memory driver
else	; NOT sysdrv
	mov	cs:[ThrowAwayCode],offset DestroyAllVideo ; Free the memory driver
endif	; NOT sysdrv

	mov	dx,OffMsgAdos		; send appropriate error message

	pop	ds			; restore used registers
	pop	ax
	ret

reset_aramouse	endp

