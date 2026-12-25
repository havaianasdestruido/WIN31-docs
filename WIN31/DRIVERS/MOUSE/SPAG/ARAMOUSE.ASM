
;------------------------------------------------------------------------------
;
; M I C R O S O F T / A L I S  =>  A R A B I C   M O U S E   D R I V E R
;
; Written by Jean Lamontagne (Alis Technologies), January 1988
;
; arabic MS-DOS 3.3+    version
; Bus/Serial/Chip       version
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


;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include mousevar.inc
	include init.inc
	include	function.inc
	include	egaint10.inc


;---------------------------------------------------------------------------
;
;  A R A B I C  M O U S E  "C O D E"  S T A R T S  H E R E
;
;---------------------------------------------------------------------------
ifdef	Arabic			; ALL code is conditionnal
				; to arabic mouse driver switch....

code	segment	byte public 'CODE'

	public	update_vars, adj_registers, init_aramouse, reset_aramouse
	public	DoLittle, inputf04, inputf07, inputf16, inputf31, inputf32
	public	outputf00, outputf03, outputf04, outputf10, outputf11
	public	outputf31, outputf32, outputf33, update_video, specific_int33

	public	ScheduleRoutine1, ScheduleRoutine2, ScheduleRoutine3
	public	ScheduleRoutine4


	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

	retfar	macro
		db	0cbh
		endm

	adjust_limits	macro	p0, p1, p2, p3
		neg	p0			;
		add	p0, [p2]		;
		dec	p0			;
		neg	p1			;
		add	p1, [p2]		;
		dec	p1			;
		xchg	p0,p1			;
		endm

	@REGISTER_EVENT macro	ID, MASK
		local	A
		test	cs:[EventMask][ ID and 00ffH ], MASK
		jz	A
		push	ax
		mov	al, MASK
		mov	ah, ID
		call	dword ptr cs:[EventHandler][ (ID and 00ffH) shl 2 ]
		pop	ax
		A:
		endm





;---------------------------------------------------------------------------
;
;  function	:  void interrupt arabic_int10 (void)
;
;  description :  This is the arabic INT10 driver. This driver intercepts the
;		 INT10 before giving back control to the microsoft INT10 ISR.
;		 One function call is done. Since all video changes (i hope !!!)
;		 are passing through the INT10 and considering then the arabic
;		 mouse driver must be informed all the time of the active video
;		 page (and mode) a call is performed after the "old_int10" driver
;		 has been called...
;
;  input	:  all registers, as defined into INT10 specifications
;
;  output	:  all registers, as defined into INT10 specifications
;
;  registers modified :  none. See INT10 specifications.
;
;---------------------------------------------------------------------------
;
;	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing
;
;arabic_int10	proc	near
;
;	; ----  check some function call to optimize video access
;	pushf				; preserve flags
;	sti				; enable interrupts
;	cmp	[ArabicOn],FALSE
;	jz	Arabic_int10_0
;	cmp	ah, 0			; "set screen mode" ?
;	jz	do_int10		; ... yes, process int10
;	cmp	ah, 5			; "set active display" ?
;	jz	do_int10		; ... yes, process int10
;	cmp	ah, 14			; above "write TELETYPE char" ?
;	ja	do_int10		; ... yes, process int10
;Arabic_int10_0:
;	popf				; restore flags
;	jmp	[old_int10]		; ....no, jump to old int10
;
;do_int10:
;	cli				; in case other forgot
;	call	[old_int10]		; call it ...
;	sti				; re-enable interrupts
;	call	update_video		; call the INT10 parser
;	iret
;
;arabic_int10	endp
;
;

;---------------------------------------------------------------------------
;
;  function	:  void interrupt arabic_int33 (void)
;
;  description :  This is the arabic INT33 driver. This driver intercepts the
;		 INT33 before giving back control to the microsoft INT33 ISR.
;		 Two function calls are done. The first is just before the call
;		 to the old_ISR and the second after the call. This ISR provides
;		 manipulation and updates for the arabic variables and struct.
;		 of data. The register BP is used inside the arabic INT33 ISR to
;		 do the manipulations since it's never used by the mouse INT33
;		 (as input/output parameter).
;
;  input	:  all registers, as defined into INT33 specifications
;
;  output	:   "	  "		"      "     "	      "
;
;  registers modified :  none. See INT33 specifications.
;
;---------------------------------------------------------------------------
;
;	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing
;
;arabic_int33	proc	near
;
;	sti				; re-enable interrupts
;
;	; ----- check for ARAMOUSE specific function calls
;	cmp	ah, ARAMOUSE_API	; specific arabic mouse function call ?
;	jnz	ARA10			; No, jump over
;	call	specific_int33		; Yes, process function call (sub-function in AL)
;	jmp	short	ARA90		; and get-out...
;
;
;	; ----- validate function call number.
;ARA10:	cmp	[ArabicON],FALSE
;	jz	ARA10_0
;	cmp	ax, Max_Func		; function call <  Max_Func ?
;	jb	ARA20			; ... yes, so parse registers
;ARA10_0:
;	jmp	[old_int33]		; ... no, jump to OLD INTR #33
;
;
;	; ----- save && prepare used registers.
;ARA20:	cld				; clear direction flag
;	push	ds			; save current DS
;	push	bp			; save BP
;
;	mov	bp, cs			; set DS to the CS value
;	mov	ds, bp
;	mov	bp, ax			; init BP to the function call #numb.
;	shl	bp, 1			; word table, so =>  bp := bp *2
;
;	; ----- call the INPUT function parser
;	call	[bp+input33]		; call the "arabic input" parser
;	jc	ARA70			; jump over call to OLD one if carry is set !
;
;	; ----- call the child INT33 ISR...
;	pushf				; adjust stack for the IRET
;	cli				; in case other forgot
;	call	[old_int33]		; call it ...
;
;	; ----- call the OUTPUT function parser
;ARA70:	call	[bp+output33]		; call the "arabic output" parser
;
;	; ----- restore used registers.
;	pop	bp			; restore BP before exit...
;	pop	ds			; restore the DS
;
;ARA90:	iret
;
;arabic_int33	endp
;
;

;---------------------------------------------------------------------------
;
;  function	:  void specific_int33 (void)
;
;  description :  This function is called by the "arabic_int33" ISR to process
;		 the function calls which are specific to the arabic mouse.
;		 All arabic function calls are using AH = 0a0h as value to
;		 identify the arabic mouse API. AL contains the sub-function
;		 number. The other registers contains the required information
;		 for the specified function call.
;
;			- if (AL == 0)  Get Arabic MOUSE version number.
;
;			 input  regs:  none.
;			 output regs:  BH = major version
;				       BL = minor version
;
;			- if (AL == 1)  Get/Set the Quick "C" mode of operation.
;
;			 input  regs:  BX, CL
;			 output regs:  CL
;
;---------------------------------------------------------------------------
;  input	:  all registers, as specified into arabic mouse API.
;
;  output	:  all registers, as specified into arabic mouse API.
;
;  registers modified :  depends on the function call number.
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

specific_int33	proc	near

	cmp	al, 0			; function call #00 ?
	jz	sCall0
	cmp	al, 1			; function call #01 ?
	jz	sCall1
	cmp	al,ActiveBiDiApi
	jnz	sCall0_1
	jmp	short SetArabicOn

sCall0_1:
	cmp	al,DeactiveBiDiApi
	jnz	sCall0_2
	jmp	short SetArabicOff

sCall0_2:
	jmp	short specific_exit	; None of them !!


	; ----- Do function call #00 -------------------------------------
sCall0:
	mov	bx_reg[bp],ARAMOUSE_VER	; get arabic-mouse version !
	jmp	short specific_exit	; get-out !
	; ----------------------------------------------------------------


	; ----- Do function call #01 -------------------------------------
sCall1: 
	cmp	[ArabicOn],FALSE
	jz	specific_exit

	cmp	bx, 0			; get QUICK "C" status ?
	jz	get_quickC		; Yes, so do it !
	cmp	bx, 1			; set QUICK "C" status ?
	jz	set_quickC		; Yes, so do it !
	jmp	short specific_exit	; No, get-out !

get_quickC:
	xor	cx,cx
	mov	cl,[Quick_C]		; return value into CL
	mov	cx_reg[bp],cx
	jmp	short specific_exit	; and get-out !

set_quickC:
	mov	[Quick_C],cl		; store new value into "Quick_C" status
	jmp	short specific_exit	; and get-out !
	; ----------------------------------------------------------------


specific_exit:
	ret

specific_int33	endp





;---------------------------------------------------------------------------
;
;  Function	: SetArabicOn
;
;
;  Input	: AX=0A005h
;
;  Description: This fuction sets Arabic handling on and registers the
; mouse with Arabic, it repeats the initialization.
;
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetArabicOn	proc

	cmp	[ArabicOn],FALSE
	jnz	SetArabicOn1
	call	InitAraMouse

SetArabicOn1:
	ret

SetArabicOn	endp
;

;---------------------------------------------------------------------------
;
;  Function	:	SetArabicOff
;  Input	:	AX=0A006h
;  Description  : All Arabic Handling routines deactivated
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetArabicOff	proc

	mov	[ArabicOn],FALSE
	ret

SetArabicOff	endp

;---------------------------------------------------------------------------
;
;  function	:  void update_language (void)
;
;  description :  This function is called to update the screen languages vars.
;		 The upfate is done in function of the current screen direction.
;		 The variables defining a screen area (in the X coordonnate) are
;		 adjusted for the current screen direction... This routine
;		 assumes that the DS has been set to the current CS value.
;
;  input	:  none
;
;  output	:  none
;
;  registers modified :  none
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

update_language	proc	near

	cmp	[bconactive],FALSE	; A-DOS already active ?
	jz	upd_lang0		; No, so get-out
	cmp	[ArabicOn],FALSE
	jz	upd_lang0
	push	ax			; save AX
	mov	ah, ID_DIRECTION_UPDATE ; select event number !
	mov	al, 0			; force event mask to 0 !
	push	cs			; simulate a "far call"
	call	update_direction	; update the vars. which depend on screen language
	pop	ax			; restore AX

upd_lang0:
	ret

update_language	endp



;---------------------------------------------------------------------------
;
;  function	:  void update_video (void)
;
;  description :  This function is called by the INT10 driver to update the
;		 local A-DOS state and some of the video variables used by
;		 the arabic mouse. This permits to track the video page
;		 (&& video mode) switching.
;
;  input	:  none
;
;  output	:  none
;
;  registers modified :  none
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

update_video	proc	near

	push	es			; save used registers
	push	ax
	push	di

	cmp	[ArabicOn],FALSE
	jz	out_video
	les	di,MOUSE:ADOS_state		; Get pointer to A-DOS state
	mov	al,es:[di]			; save it into AL
	test	al,(FUNNYMODE or DISABLED)	; Is A-DOS active ???
	jz	ados_active			; Yes, so init the local A-DOS state
	mov	[bconactive],off		; No, so set A-DOS local state to OFF
	jmp	short	out_video		; and get-out of the proc.

ados_active:
	mov	[bconactive],on			; Yes, so set A-DOS local state to ON
	mov	di,word ptr [VidData_ptr]	; Get pointer to A-DOS video data
	mov	ax,es:[di].PhysicalPageSeg	; get the current A-DOS physical page segment
	sub	ax,es:[di].VideoBase		; remove the video-base offset !
	shl	ax, 1				; remove the paragraph boundary
	shl	ax, 1
	shl	ax, 1
	shl	ax, 1
	mov	[crt_page_off],ax	; set the "arabic mouse" crt offset

out_video:
	pop	di			; restore used registers
	pop	ax
	pop	es
	ret

update_video	endp



;---------------------------------------------------------------------------
;
;  function    : void update_vars (void)
;
;  description : this function is called in each mouse H/W ISR to update the
;		 value of the logical mouse position as calculated by A-DOS and/or
;		 to request a recalculation of the logical mouse position for
;		 some new values of the physical position.
;
;  input       : - needX : indicate if we can update _spriteX_L
;		 - refreshflag : indicate if we need a recalculation of logicalX
;		 - logicalX : A-DOS's calculated value for spriteX_L
;		 - spriteX, spriteY : new values of the mouse physical position
;
;  output      : - spriteX_L is updated if possible.
;		 - physicalX, physicalY , needX are set in mouse_struct area
;		   to request a recalculation of logicalX if necessary.
;
;  registers modified :  AX, BP
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

update_vars	proc	near

	push	di			; save DI, just in case...
	cmp	[ArabicOn],FALSE
	jz	update_v2
	lea	di, mickey_data		; Get pointer to mouse data
	cmp	[di].needX, FALSE	; Is A-DOS logicalX valid ?
	jnz	update_v2		; NO : A-DOS is still processing logicalX
	mov	ax, [di].logicalX	; YES: get it from A-DOS
	mov	[spriteX_L], ax		; store it for later use !
	or	byte ptr [int_cond], 00000001b ; force mouse movement event !

	cmp	[refreshflag], FALSE	; Do we need to update logicalX ?
	jnz	update_v0		; YES : prepare stuff do do it
	test	byte ptr [int_cond], 00011110b ; button event (pressed, released) ?
	jnz	update_v0		; YES : prepare update of logicalX
	mov	ax, bx			; get horizontal motion
	or	ax, cx			; or in vertical motion (cursor has moved ?)
	jz	update_v2		; NO : so get-out


	;-----------------------------------------------------------------------
update_v0:
	mov	ax, [x_cursor]		; YES: update values in mouse_struct
	mov	[di].physicalX, ax	;	for physicalX
	mov	ax, [y_cursor]		;	and physicalY
	mov	[di].physicalY, ax	;

	; save old logical Y position for Quick "C" operation
	mov	bp, [spriteY_L]	 ; get the current logical Y position
	mov	[old_spriteY_L], bp	; save in the old logical Y position
	mov	[spriteY_L], ax	 ; store it for later use...

	cli				; Disable interrupts
	mov	[di].needX, 1		;	request an update on logicalX
	sti				; Enable interrupts
	mov	[refreshflag], FALSE	;	clear our own refresh flag

update_v2:
	pop	di			; restore DI
	ret

update_vars	endp



;---------------------------------------------------------------------------
;
;  function	:  void adj_registers (void)
;
;  description :  This function is called by the H/W ISR just before the
;		 USER routine is called. It adjust the registers (to be
;		 consistent with an arabic environnement) before passing
;		 them to the USER procedure.
;
;  input	:  all registers
;
;  output	:  all regsiters
;
;  registers modified :  SI, DI, CX, DX  (if required !)
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

adj_registers	proc	near

	cmp	[bconactive], FALSE	; A-DOS already active ?
	jz	adj_exit		; No, so get-out
	cmp	[ArabicOn],FALSE
	jz	adj_exit
	mov	cx, [spriteX_L]		; replace physical X by logical X
	cmp	[fShiftXMode],0		; EGA or VGA mode 320x200 ?
	jz	adj_reg0		; No, so jump over
	and	cx, 0fffeh		; even values only for X position

adj_reg0:
	cmp	[screenlanguage], latin_lang ; screen language is latin ?
	jz	adj_reg1		; Yes, so don't touch DeltaX motion
	neg	si			; negate DX_MOTION (SI)

adj_reg1:
	cmp	[Quick_C], FALSE	; Quick "C" mode of operation ?
	jz	adj_exit		; No, so keep the same Y position.
					; Yes, do specific stuff for Quick "C"
	cmp	[mickey_data].needX, FALSE ; waiting for a new logical X
	jz	adj_exit		; No, so keep the same Y position.
	mov	dx, [old_spriteY_L]	; Yes, so replace physical Y by old logical Y
	xor	di, di			; clear the DeltaY motion

adj_exit:
	ret

adj_registers	endp



;---------------------------------------------------------------------------
;
;  function	: int  arabize(int  X, int  Y)
;
;  description : This function transforms a X-Y logical position in a physical
;		position by calling the corresponding A-DOS function.
;
;
;  input	: The X-Y logical position as requested by the application
;
;  output	: The X physical position (arabized) corresponding to the
;		logical position given. The result is returned into AX.
;
;  registers modified :  AX
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

arabize	proc	near

	cmp	[ArabicOn],FALSE
	jz	arabize_exit
	push	bp		; "C" standard entry....
	mov	bp,sp
	push	bx		; save used registers
	push	cx
	push	dx
	push	si
	push	di

	; init. the registers used by the routine
	mov	ax, [bp+narg1]	  ; get "X" into AX
	mov	bx, [bp+narg2]		; get "Y" into BX
	mov	cl, [charx]		; get the corresponding "X divisor"
	mov	ch, [chary]		; get the corresponding "Y divisor"
	mov	di, [bytes_per_line]	; get the number of columns into DI
	xor	dx, dx			; clear DX (remainder register)

	; validate the "X" parameter
	mov	si, [max_horizontal]	; get the max number of pixels in SI
	sub	si, word ptr [charx]	; remove the size of character cell
	cmp	ax, si			; current "X" bigger then maxX ?
	jb	arabiz0			; No, so jump over adjustement
	mov	ax, si			; Yes, do the correction...

arabiz0:
	; validate the "Y" parameter
	mov	si, [max_vertical]	; get the max number of pixels in SI
	sub	si, word ptr [chary]	; remove the size of character cell
	cmp	bx, si			; current "Y" bigger then maxY ?
	jb	arabiz1			; No, so jump over adjustement
	mov	bx, si			; Yes, do the correction...


	;-----------------------------------------------------------------------
arabiz1:
	; transform into screen coordonates AND process screen_offset
	; screen_offset := ((Y/ chary) * bytes_per_line) + (X/ charx)
	div	cl		; DX = ((BX / CH) * DI) + (AX / CL)
	xor	ah, ah		; clear the remainder
	xchg	ax, bx
	div	ch
	xor	ah, ah		; clear the remainder
	mul	di
	add	ax, bx
	mov	dx, ax		; put resulting screen_offset into DX (in words)

	; process the "arabized_screen_offset" .....
	; arabized_screen_offset += CursorInc
	call	FixupMouse	; result is returned into AX (signed number)
	add	dx, ax		; add result to DX to get arabized_screen_offset

	; transform back into mouse coordonates
	; X = (arabized_screen_offset MOD bytes_per_line) * charx
	mov	ax, dx		; AX = (DX % DI) * CL
	xor	dx, dx		; clear the remainder
	div	di
	mov	al, dl		; put remainder in AL
	xor	ah, ah		; clear upper byte
	mul	cl

	pop	di		; restore used registers
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	bp		; "C" standard exit....
arabize_exit:
	ret

arabize	endp



;---------------------------------------------------------------------------
;
;  function	: int  FixupMouse (void)
;
;  description : This function arabizes the field associated to the physical
;		screen position in DX (simulate cursor position) and an
;		incremental value is returned in AX (to be added to DX). The
;		resulting DX contains the arabized cursor position in the
;		associated field.
;
;
;  input	: assumes that DX contains the current cursor position.
;
;  output	: AX contains the cursor incremental value. (signed number)
;
;  registers modified :  AX, BX, SI, BP
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

FixupMouse	proc	near

	cmp	[ArabicOn],FALSE
	jz	FixupMouseExit
	push	cx			; save used registers
	push	dx
	push	di
	push	es

	mov	ax, 67C1h
	mov	bx, 0
	int	15h			; Get clock semaphore

	les	di, MOUSE:VidData_ptr		; get far ptr on A-DOS video data
	mov	bp, es:[di].NewCursorPos	; Save current cursor position
	mov	si, es:[di].NewCursorRow	; ... and corresponding row
	mov	cl, es:[di].CursorInc		; ... and cursor increment.


	; ----- Pretend mouse is the cursor.
	mov	ax, dx				; get cursor pos. in AX
	div	byte ptr cs:[bytes_per_line]	; get corresponding ROW numb in AX
	xor	ah, ah				; clear upper byte
	mov	es:[di].NewCursorPos, dx	; DX = MousePos (from beginning of the page in WORDS)
	mov	es:[di].NewCursorRow, ax	; AX = Mouse ROW Pos.
;	mov	bx, (FixupCursor_ptr- dwordtable)/4 ; function number (FixupCursor)
	mov	bx, 0Ah				; function number (FixupCursor)
	call	cs:[FuncC3X_ptr]		; Call it to calculate new cursor increment

	xor	ah, ah			; clear upper byte of AX
	mov	al, es:[di].CursorInc	; Return cursor increment in AX
	cbw				; Sign-extend into 16 bits.

	mov	es:[di].CursorInc, cl		; Restore original cursor increment
	mov	es:[di].NewCursorRow, si	; ... and corresponding row
	mov	es:[di].NewCursorPos, bp	; ... and cursor position.

	push	ax			; save result on stack
	mov	ax, 67C1h
	mov	bx, -1
	int	15h			; Release clock semaphore
	pop	ax			; restore resulting increment (in AX)

	pop	es			; restore used registers
	pop	di
	pop	dx
	pop	cx
FixupMouseExit:
	ret

FixupMouse	endp



;---------------------------------------------------------------------------
;
;  function	: void DeArabizeMousePosX (void)
;
;  description : DeArabize the physical X,Y mouse position and convert
;		into the corresponding logical X position. The routine
;		assumes that DS is set to the CS value on entry.
;
;
;  input	: the required parameters are taken into the "mickey_data" struct.
;
;  output	: the result is stored into the "mickey_data" structure.
;
;  registers modified :  AX, BX, CX, DX, DI, SI, ES, BP
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

DeArabizeMousePosX	proc	near

	cmp	[ArabicOn],FALSE
	jnz	DeArabizeMousePos1
	jmp	DeArabizeExit

DeArabizeMousePos1:
	mov	ax, [mickey_data].PhysicalY	; Get physical Y position in AX
	mov	si, [mickey_data].PhysicalX	; Get physical X position in SI
	mov	cx, [bytes_per_line]		; set character count in CX (full line field !)

		; transform into screen coordonates
	div	[chary]			; AX := AX / [chary]
	xor	ah, ah			; clear the remainder
	xchg	ax, si			; put SI in AX to do the division
	div	[charx]			; SI := SI / [charx]
	xor	ah, ah			; clear the remainder
	xchg	ax, si			; put back SI and AX to their position
	mov	bp, ax			; Get a copy of Physical "Y" into BP (screen coord.)

		; SI must point to beginning of line (offset
	mul	cx			; do AX := AX * (NB of column/line)
	xchg	ax, si			; SI must point to beginning of line
	shl	si, 1			; Convert into byte unit (* 2)
					; AX contains now physical "X" position (screen coord.)


	;-----------------------------------------------------------------------
	push	ds			; Save mouse DS
	push	si			; Save "start line" address
	push	ax			; Save "X" position in line (base 0)

		; check if the ROW masks are enabled
	les	di, MOUSE:VidData_ptr	 ; ES:DI points to ADOS video data
	cmp	es:[di].LineMaskEnabled, 0 ; Line mask are enabled ?
	jnz	DEA_30			; ... yes, we should use ROW mask table
	xor	ax, ax			; clear AX.
	xor	bp, bp			; clear BP.
	jmp	short DEA_40		; ... and pass over Row Mask table.

		; get the ROWMASK associated with the corresponding line (Physical "Y")
DEA_30:
	xor	ah, ah			; clear upper byte ....
	les	di, MOUSE:RowMasks_ptr	; load ROWMASK table into ES:DI
	mov	al, es:[di+bp]		; get corresponding ROWMASK into AL (offset is Y)
	mov	bp, ax			; store result into BP

		; set neutral handling value in DH (for the specific line)
	and	bp, 00001100b		; mask unused bits (keep column heading)
	shr	bp, 1			; shift it RIGHT !!
	shr	bp, 1			;

DEA_40:
	les	di, MOUSE:NeutralsZero_ptr ; load NeutralsZero table into ES:DI
	mov	dh, es:[di+bp]		; Save column heading value (in DH)

		; set language value in DL (for the specific line)
	and	al, 00000011b		; mask unused bits (keep language)
	mov	bp, ax			; store result into BP
	les	di, MOUSE:Language_ptr	; load language table into ES:DI
	mov	dl, es:[di+bp]		; Save line language (in DL)

		; Set ds = A-DOS Compare PAGE segment
	mov	ds, word ptr [ComparePageSeg_ptr]
	assume	ds:nothing


		; call ADOS to get the corresponding LOGICAL position ( in DI ).
	pop	di			; get "physicalX" position in DI (was  AX)
;	mov	bx, (PhysToLogic_ptr- dwordtable)/4 ; function number in BX
	mov	bx,0Eh			; function number in BX
	or	bl, 10000000b		; tell ADOS to NOT touch to DS.
	call	cs:[FuncC3X_ptr]	; Call it to do positioning

	pop	ax			; get back line start address	(was  SI)
	pop	ds			; restore mouse DS
	;-----------------------------------------------------------------------


	shr	ax, 1			; convert it back to word offset
	add	ax, di			; add IT to logical position in line

		; transform back into mouse coordonates
	xor	dx, dx			; clear remainder
	div	[bytes_per_line]	; calculate modulo => DIV by line length
	mov	al, dl			; put remainder into AL
	xor	ah, ah			; clear AH
	mul	[charx]			; adjust it to mouse coordonates
	mov	[mickey_data].LogicalX, ax ; save in logicalX

DeArabizeExit:
	ret

DeArabizeMousePosX	endp



;---------------------------------------------------------------------------
;
;  function	:  void far update_direction (void)
;
;  description :  This function is called by A-DOS to update the mouse
;		 variables defining the "screen direction". This is
;		 absolutely necessary because the "arabic process" depends
;		 of the default screen language (language <--> direction).
;		 So, this function is called each time the default screen
;		 language is changing. Some of the variables which have
;		 to be adjusted belong to the standard mouse driver...
;		 The "direction (LATIN/ARABIC)" is read into a far pointer
;		 initialized to the A-DOS current screen direction.
;
;  input	:  on entry AX contains event informations
;		where:  AH == event ID number
;			AL == event mask (ENTRY or EXIT)
;
;  output	:  none
;
;  registers modified :  none
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

update_direction	proc	near

	cmp	[ArabicOn],FALSE
	jnz	update_direction1
	jmp	Update_directionExit

update_direction1:
	push	ax		; save used registers
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	es
	push	ds

	push	cs		; set DS to the CS value
	pop	ds
	assume	ds:MOUSE

	cmp	ah, ID_DIRECTION_UPDATE ; valid event number ?
	jnz	updexit			; No, so do nothing and get-out !!
	@REGISTER_EVENT  ID_DIRECTION_UPDATE, al ; chain the EVENT

	les	di,MOUSE:Language_ptr	; get a ptr. on the current screen language
	mov	al,es:[di]		; get the current screen language (screen direction)
	inc	al			; adjust it for the arabic mouse (0= LATIN, 1= ARABIC)
	cmp	[screenlanguage], al	; same as the current one ?
	jz	updexit			; Yes, so exit !!!


	;-----------------------------------------------------------------------
updinit:
	mov	di, [reg_minx]
	mov	si, [reg_maxx]
	mov	cx, [virtual_x_min]
	mov	dx, [virtual_x_max]

	adjust_limits <cx>, <dx>, <max_horizontal>, <charx>
	adjust_limits <di>, <si>, <max_horizontal>, <charx>

	cli				; disable INTR during manip.
	mov	[screenlanguage], al
	mov	[reg_minx], di
	mov	[reg_maxx], si
	mov	[virtual_x_min], cx
	mov	[virtual_x_max], dx
	inc	[refreshflag]		; force the refresh of logical X
	sti				; enable INTR after manip.
	mov	cx, [x_cursor]		; set physical X position in CX
	mov	dx, [y_cursor]		; set physical Y position in DX
	call	MOUSE:call4		; update the Physical mouse

updexit:
	pop	ds		; restore used registers
	pop	es
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax

Update_directionExit:
	retfar			; simulate the "far return"

update_direction	endp



;---------------------------------------------------------------------------
;
;  function    :  void far update_fields (void)
;
;  description : This function is called by A-DOS to inform the mouse
;		 that something has changed in the current fields. After
;		 the validation of the call, the routine force a refresh
;		 of the logical X position.
;
;  input	:  on entry AX contains event informations
;		where:  AH == event ID number
;			AL == event mask (ENTRY or EXIT)
;
;  output	:  none
;
;  registers modified :  none
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

update_fields	proc	near

	cmp	[ArabicOn],FALSE
	jz	update_fields_exit
	push	ds		; save used registers
	push	cs		; set DS to the CS value
	pop	ds
	assume	ds:MOUSE

	cmp	ah, ID_ROWMASK_UPDATE	; valid event number ?
	jnz	upd_field0		; No, so do nothing and get-out !!
	@REGISTER_EVENT  ID_ROWMASK_UPDATE, al	; chain the EVENT

	inc	[refreshflag]	; force the refresh of logical X

upd_field0:
	pop	ds		; restore used registers

update_fields_exit:
	retfar			; simulate the "far return"

update_fields	endp



;---------------------------------------------------------------------------
;
;  function	:  void far set_mouse_state (void)
;
;  description : This function is called by A-DOS to disable the mouse
;		 before it writes (A-DOS) onto the physical screen. The
;		 same function is called immediately after the "screen
;		 write access" is done to put back the mouse "ON". This
;		 can be considered as making part of the synchronisation
;		 mechanism with A-DOS. If A-DOS is not active at all,
;		 the routine simply exit...
;
;  input	:  the "state (ON/OFF)" is passed through AX !!!
;		where:  AH == event ID number
;			AL == event mask (ENTRY or EXIT)
;
;			if (event_mask == EVENT_EXIT)  set_mouse_ON;
;			else				set_mouse_OFF;
;
;  output	:  none
;
;  registers modified :  none
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

set_mouse_state	proc	near

	push	ds		; save DS...
	push	cs		; put DS to the CS value
	pop	ds
	assume	ds:MOUSE
	cmp	[ArabicOn],FALSE
	jz	setexit
	cmp	ah, ID_PAGE_UPDATE	; valid event number ?
	jnz	setexit			; No, so do nothing and get-out !!
	@REGISTER_EVENT  ID_PAGE_UPDATE, al ; chain the EVENT

	cmp	[bconactive], FALSE
	jz	setexit			; do nothing if A-DOS not active
	cmp	[fText],0		; S/W cursor ?
	jnz	setexit			; No, so do nothing !


	;-----------------------------------------------------------------------
	push	ax		; save used registers
	push	bx
	push	cx
	push	dx
	push	di
	push	si
	push	es

	cmp	al, EVENT_EXIT	; put the mouse ON ?
	jz	seton		; Yes, so do it..
	call	MOUSE:call2	; No, so disable the mouse
	jmp	short setend	; get out after operation

seton:
	call	MOUSE:call1	; Enable the mouse

setend:
	pop	es		; restore used registers
	pop	si
	pop	di
	pop	dx
	pop	cx
	pop	bx
	pop	ax

setexit:
	pop	ds		; restore DS...
	retfar			; simulate the "far return"

set_mouse_state	endp



;---------------------------------------------------------------------------
;
;  function    :  void far timer_tick (void)
;
;  description : This function is called by A-DOS at each clock-tick ISR.
;		 On ENTRY and EXIT of the ISR. The first call (on ENTRY)
;		 permits to process the new logical X position, if the
;		 mouse has previously indicates the need of this new position.
;		 This mechanism enter into the synchronisation used to
;		 process the logical X positions. It's considered preferable
;		 that the process of these positions is done through the
;		 clock-tick interrupt since the frequency of this interrupt
;		 is smaller that the frequency of the H/W mouse ISR. (which
;		 can grow until 200Hz, default is 30Hz, clock-tick is 18.1Hz).
;		 This design consideration is mostly due to the intensive
;		 use of some mathematical functions (MUL and DIV) during the
;		 dearabization routine. The second call (on EXIT) forces A-DOS
;		 to refresh the video only if a new position has been
;		 processed.
;
;
;  input	:  the "state (ON/OFF)" is passed through AX !!!
;		where:  AH == event ID number
;			AL == event mask (ENTRY or EXIT)
;
;			if (event_mask == EVENT_EXIT)  set_mouse_ON;
;			else				set_mouse_OFF;
;
;  output	:  none
;
;  registers modified :  none
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

timer_tick	proc	near

	push	ds		; save DS...
	push	cs		; put DS to the CS value
	pop	ds
	assume	ds:MOUSE

	cmp	[ArabicOn],FALSE
	jz	timer_exit2
	cmp	ah, ID_CLOCKTICK	; valid event number ?
	jnz	timer_exit2		; No, so do nothing and get-out !!
	@REGISTER_EVENT  ID_CLOCKTICK, al ; chain the EVENT

	cmp	[bconactive], FALSE
	jz	timer_exit2		; do nothing if A-DOS not active

;
; The followings two lines of code have been added to get
; an arabic mouse functionnal with QUICK "C".  NOTE: QUICK "C"
; is doing the mouse refresh locally (using the "user_proc").
;
	cmp	[Quick_C], FALSE	; Quick "C" mode of operation ?
	jnz	timer_00		; Yes, so don't check the "cursor_flag"
					; and force logical X update even though
					; mouse is already disabled.

	cmp	[fCursor],0		; Mouse is ON ?
	jnz	timer_exit2		; No, so do nothing and get-out !
;cmp	[fCursor],80h
;jae	timer_exit2


	;-----------------------------------------------------------------------
timer_00:
	push	ax			; save used registers
	push	bx
	push	cx
	push	dx
	push	di
	push	si
	push	bp
	push	es

	cmp	al, EVENT_EXIT		; EXIT or ENTRY event ?
	jz	timer_1			; EXIT event, so check to force video refresh
	jmp	short	timer_9	 ; ENTRY event...

timer_exit2:
	jmp	short	timer_exit


	;----------------------------------------------------------------
	;  E N T R Y  E V E N T  ( C L O C K  T I C K )
	;----------------------------------------------------------------
timer_9:
	cmp	[fText],0		; S/W cursor ?
	jnz	timer_0			; No, so don't touch to TICK !
	cmp	[fCursorLock],FALSE	; CursorLock is ON ?
	jz	timer_0			; No, so don't touch to TICK !
	les	di, MOUSE:Ticks_ptr	; Yes, get the far pointer on TICKS
	mov	al, es:[di]		; load it into AL
	cmp	al, 1			; Video Refresh on next TICK !
	jnz	timer_0			; No, so don't touch to TICK !
	mov	al, 2			; Yes, force the refresh in two (2) ticks
	stosb				; load it into TICKS,  [ES:DI] <-- AL

timer_0:
	cmp	[mickey_data].needX, FALSE ; Mouse need a new logical X ?
	jz	timer_end		; No, get out...
	call	DeArabizeMousePosX	; Yes, do it...  (on y va les amis....)
	mov	[video_refresh], 1	; force flag to 1, ==> force refresh
	cli				; disable interrupts since H/W mouse IRQ is alive
	mov	[mickey_data].needX, FALSE ; Reset it to 0, since process is done
	sti				; re-enable interrupts
	jmp	short	timer_end


	;----------------------------------------------------------------
	;  E X I T  E V E N T  ( C L O C K  T I C K )
	;----------------------------------------------------------------
timer_1:
	cmp	[video_refresh], FALSE	; do we need a video refresh ?
	jz	timer_end		; No, so jump over video refresh
	mov	[video_refresh], FALSE	; Yes, force flag to 0, and force refresh
	les	di,MOUSE:Ticks_ptr	; get the far pointer on TICKS
	mov	al, es:[di]		; load it into AL
	or	al, al			; TICKS equal to 0 ?
	jz	timer_2			; Yes, so force refresh
	cmp	al, TICKS_COUNT		; TICKS <= 2 ?
	jbe	timer_end		; Yes, so jump over refresh

timer_2:
	mov	al, TICKS_COUNT		; No, so set the refresh to next tick
	stosb				; load it into TICKS,  [ES:DI] <-- AL

timer_end:
	pop	es		; restore used registers
	pop	bp
	pop	si
	pop	di
	pop	dx
	pop	cx
	pop	bx
	pop	ax

timer_exit:
	pop	ds		; restore DS....
	retfar			; simulate the "far return"

timer_tick	endp



;---------------------------------------------------------------------------
;
;  function(s): Supplement to INT33 function calls
;
;  description: This peace of code provides all the routines written to
;		supplement the INT33 driver. These routines are parsing
;		the parameters (INPUT and OUTPUT). The values of the
;		parameters are adjusted to be coherent with the arabic
;		mouse driver.  Most of the time the manipulations implies
;		conversion from LOGICAL_X to PHYSICAL_X and vice versa.
;		The INPUT/OUTPUT parsing parameters routines are, sequen-
;		cially attached to the prefix (inp.../out...).
;
;
;  registers modified: All registers requiring to be saved
;			are "pushed" temporarly onto the stack
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

DoLittle	proc	near

	clc
	ret

DoLittle	endp



;---------------------------------------------------------------------------
;
;  INT #33 "OUTPUT" supplemental function call parsing
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

outputf00	proc	near

	call	update_video		; update the arabic video vars. (and A-DOS state)
	call	update_language		; update the current screen language
	ret

outputf00	endp



	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

outputf03	proc	near

	cmp	[bconactive],FALSE	; A-DOS already active ?
	jz	f03_exit		; No, so get-out
	cmp	[ArabicOn],FALSE
	jz	f03_exit
	mov	cx,[spriteX_L]		; Put the logical X position in CX
	cmp	[fShiftXMode],0		; EGA or VGA mode 320x200 ?
	jz	f03_exit		; No, so jump over
	and	cx,0fffeh		; Yes, even values only

f03_exit:
	ret

outputf03	endp



	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

outputf04	proc	near

	cmp	[bconactive],FALSE	; A-DOS already active ?
	jz	of04_exit		; No, so get-out
	inc	[refreshflag]		; Yes, set refresh_flag to force
					; dearabization of X, Y on next TICK...
of04_exit:

	ret

outputf04	endp



	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

outputf10	proc	near

	ret

outputf10	endp



	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

outputf11	proc	near

	cmp	[bconactive],FALSE	; A-DOS already active ?
	jz	f11_exit		; No, so get-out
	cmp	[ArabicOn],FALSE
	jz	f11_exit
	cmp	[screenlanguage],latin_lang ; screen language is latin ?
	jz	f11_exit		; Yes, so don't touch DeltaX motion
	neg	cx			; No, so negate the DeltaX motion

f11_exit:
	ret

outputf11	endp



	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

outputf31	proc	near

;	pushf
;	call	DWORD PTR [Old_Int33]	;try the old Interrupt first
;	cmp	ax,1fH			;if error then can not uninstal
;	jnz	output31_1
	cmp	[ArabicOn],FALSE
	jz	OutPut31_1
	call	UnRegisterMouse
	mov	es, word ptr cs:[int_33_vector+2]
	mov	bx, word ptr cs:[int_33_vector]

OutPut31_1:
	ret

outputf31	endp


	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

UnRegisterMouse	proc	near

	push	si
	push	di
	push	dx
	push	ax
	push	ds
	mov	di,offset EventHandler
	mov	cx,4
	mov	si,offset MOUSE:EventMask	; base of event mask

UnRegisterMouse1:
	push	cx
	mov	ch,cs:[si]			; MASK
	mov	cl,cs:[si+4]			; ID
	mov	dx,cs:[di]			; offset of old handler
	mov	ds,cs:[di+2]
	mov	bl,1				; replace it
	mov	ax,67c2H
	cli
	INT	15H
	pop	cx
	add	di,4				; next on
	inc	si
	loop	UnRegisterMouse1
	pop	ds
	pop	ax
	pop	dx
	pop	di
	pop	si
	ret

UnRegisterMouse endp


	;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

outputf32	proc	near

;	cmp	[EnableINT10], FALSE	; have to re-enable the arabic INT10 ?
;	jz	of32_exit		; No, so get-out

;	push	es			; save used registers
;	push	ax
;	push	bx
;	push	dx

;	mov	ax,3510h		; Save current int 10h handler
;	int	21h
;	mov	word ptr [old_int10],bx
;	mov	word ptr [old_int10+2],es
;	mov	dx,offset arabic_int10
;	mov	ax,2510h
;	int	21h			; set arabic int 10h handler

;	pop	dx			; restore used registers
;	pop	bx
;	pop	ax
;	pop	es

of32_exit:
	mov	[EnableINT10], FALSE	; Reset the flag anyway !!!
	ret

outputf32	endp



	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

outputf33	proc	near

	call	outputf00		; call standard arabic mouse reset
	cmp	[bconactive],FALSE	; A-DOS already active ?
	jz	f33_exit		; No, so get-out
	inc	[refreshflag]		; Yes, set refresh_flag to force
					; dearabization of X, Y on next TICK...
f33_exit:
	ret

outputf33	endp



;---------------------------------------------------------------------------
;
;  INT #33 "INPUT" supplemental function call parsing
;
;---------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

inputf04	proc	near

	cmp	[bconactive],FALSE	; A-DOS already active ?
	jz	if04_exit		; No, so get-out
	push	ax			; save AX
	push	dx			; pass new Y parameter
	push	cx			; pass new X parameter
	call	arabize			; call arabization routine
	add	sp, 4			; clean stack
	mov	cx, ax			; put result in CX
	pop	ax			; restore AX

if04_exit:
	clc				; process the OLD_INT33 !
	ret

inputf04	endp



	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

inputf07	proc	near

	cmp	[bconactive],FALSE	; A-DOS already active ?
	jz	f07_exit		; No, so get-out
	cmp	[ArabicOn],FALSE
	jz	f07_exit
	cmp	[screenlanguage],latin_lang ; screen language is latin ?
	jz	f07_exit		; Yes, so don't touch the cond. off.
	GetMin	cx,dx			; Put min in cx and max in dx
;	call	get_min			; adjust X boundary limits
	cmp	[fShiftXMode],0		; EGA or VGA mode 320x200 ?
	jz	f07_0			; No, so jump over
	and	dx,0fffeh		; even values only fo maximum X
	and	cx,0fffeh		; even values only fo minimum X
f07_0:
	adjust_limits <cx>, <dx>, <max_horizontal>, <charx>

f07_exit:
	clc				; process the OLD_INT33 !
	ret

inputf07	endp



	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

inputf16	proc	near

	cmp	[bconactive],FALSE	; A-DOS already active ?
	jz	f16_exit		; No, so get-out
	cmp	[ArabicOn],FALSE
	jz	f16_exit
	cmp	[screenlanguage],latin_lang ; screen language is latin ?
	jz	f16_exit		; Yes, so don't touch the cond. off.
	cmp	[fShiftXMode],0		; EGA or VGA mode 320x200 ?
	jz	f16_0			; No, so jump over
	and	cx,0fffeh		; even values only fo upper X
	and	si,0fffeh		; even values only fo lower X
f16_0:
	adjust_limits <cx>, <si>, <max_horizontal>, <charx>

f16_exit:
	clc				; process the OLD_INT33 !
	ret

inputf16	endp



	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

inputf31	proc	near

;	stc				; don't process the OLD_INT33 !
	clc
	ret

inputf31	endp


	;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

inputf32	proc	near

	mov	[EnableINT10],FALSE	; first, assume that INT10 is enabled
	cmp	word ptr [int_10_vector],0 ; INT10 already disabled ?
	jnz	if32_exit		; No, so get-out
	mov	[EnableINT10],TRUE	; force to re-enable the arabic INT10 !

if32_exit:
	clc				; process the OLD_INT33 !
	ret

inputf32	endp

	include trnsient.inc

code	ends

endif	; END of arabic mouse CODE

	end

