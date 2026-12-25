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
; Cameron Ferroni w-camf 11/20/1989
;-------------------------------------------------------------------------

;-----------------------------------------------------------------------------
;
; Mouse Driver Module:	CURSOR.INC
;
;   cursor.inc:	cursor manipulation and video hardware operations.
;
;   Internal Functions:
;		move_cursors
;		move_cursor
;		RestoreVideoScreen
;		putCursorInBuffer
;		NormalPut, VHRPut, EgaPut, VgaPut
;		rotateMasks
;		copyBufferToSave, copySaveToBuffer
;		mapxy
;		copyBufferToScreen, copyBufferToScreen1
;		flip_di, flip_si, reflip_si, reflip_di (ericsson)
;		erase_old_cursor
;		copyScreenToBuffer
;		compute_buffer_xy
;		compute_screen_pointer
;		GetTextAddr
; 		enable_write_maps_0_and_1, enable_write_maps_2_and_3
;		enable_all_write_maps, enable_read_maps_0_and_1
;		enable_read_maps_2_and_3
;		SaveRestoreState
;			
;-----------------------------------------------------------------------------

;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include mousevar.inc
	include mouse.inc
	include local.inc
	include isr.inc
	include setmasks.inc
	include	egaint10.inc
	include sprite2.inc
	include video7.inc
	include isr2.inc
	include mousestr.inc

ifdef	Arabic
	include	entry.inc
endif	; Arabic

code	segment	byte public 'CODE'

;
; P U B L I C S
;

	public	ccts1, NormalMove, NormalPut, EgaCodeStart
	public	SaveRestoreState, move_cursor, move_cursors, normal_y
	public	normal_x, normx, normy, normalize, check_region
	public	RestoreVideoScreen, VgaPut, EgaMove, EgaPut
	public	PatchCallflip_di, PatchCallflip_si, PatchCallreflip_di
	public	PatchCallreflip_si

;
; C O D E
;

;-----------------------------------------------------------------------------
;
; move_cursors -- 1) Move the cursor mask definitions to 'cursor_and_mask'
;		     and 'cursor_xor_mask' locations.
;		  2) Save cursor width of bytes as info for move3
;		  3) Determine the height of the off screen buffer.
;
; Entry:  DS:SI = address of cursor masks definitions
;
; Exit:   'cursor_and_mask' and 'cursor_and_mask' contain cursor masks.
;	  'MaxBufHeight' set to maximum height of the off screen buffer.
;
; Alters:   All except BP
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:nothing, es:mouse, ss:nothing

move_cursors	proc near

	push	bp

;
; Move in the cursors
;
	mov	di,offset MOUSE:video7_and_mask ; Destination of cursor AND mask
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	@F			;  Yes - Don't check cursor
	call	CheckCursor		; Set fInverseCursor for 'move_cur'
	mov	di,offset MOUSE:cursor_and_mask ; Destination of cursor AND mask

@@:
	mov	bx,0ffffh		; End of line marker
	call	move_cur		; Move cursor AND mask

	xor	bx,bx			; End of line marker
	mov	[rotation],bl		; No rotation
	mov	di,offset MOUSE:cursor_xor_mask ; Destination of cursor XOR mask
	cmp	[fVideo7],bl		; VIDEO7 present?
	je	@F			;  No - skip
	mov	di,offset MOUSE:video7_xor_mask ; Destination of cursor XOR mask

@@:
	call	move_cur		; Move cursor XOR mask
	cmp	[fVideo7],bl		; VIDEO7 present?  (BL=FALSE)
	je	NoV7Modify		;  No - Jump
	call	LoadV7GraphicsCursor	; V7 Specific Hardware Routine
	jmp	short BufferHeight

NoV7Modify:
	mov	[cExtraMovs],bp		; Save info for later

;
; Determine how big we can make the height of the off screen buffer
;

BufferHeight:

ifdef	LCD
	mov	bx,[curht]		; Get maximum cursor height
	shl	bx,1
	dec	bx
else	; NOT LCD
	mov	bx,(2 * maxcurht) - 1	; Get maximum cursor height
endif	; NOT LCD

	mov	ax,maxbufsize
	cwd				; DX:AX = maxbufsize
	mov	cx,[curwd]		; Get current cursor width
	inc	cx			; Add in line terminator size
	inc	cx
	div	cx			; Calc current allowable cursor height
	cmp	ax,bx			; Determine smaller of two values
	jb	@F
	xchg	ax,bx

@@:
	mov	[MaxBufHeight],ax	; Save smaller of two values
	pop	bp
	ret

move_cursors	endp

;-----------------------------------------------------------------------------
;
; move_cur -- copy cursor mask definition
;
; Entry:  DS:SI = address of cursor masks definitions
;	  ES:DI = address of destination for cursor mask
;	  BX = end of line marker
;
; Exit:   BP = cursor width in words
;
; Alters:   All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:nothing, es:mouse, ss:nothing

move_cur	proc	near

	mov	bp,[curwd]		; Get byte count
	shr	bp,1			; Convert to words
	mov	cx,[curht]		; Get scan line count
	cmp	[fInverseCursor],FALSE
	jne	NormalMove		; Jif inverse cursor
	jmp	[MoveAction]		; Move the cursor
					;  (either NormalMove or EgaMove)

NormalMove:
mc0:
	mov	dx,bp			; Get word count

@@:
	lodsw				; Get word of cursor mask
	xchg	ah,al			; Swap the bytes
	stosw				; Save in destination
	dec	dx
	jnz	@B			; Loop more words on this scan line
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - Move bytes
	mov	ax,bx			;  Yes - Move Words
	stosw				; Store end of line marker (word)
	jmp	short V7Loop

@@:
	mov	al,bl
	stosb				; Store end of line marker (byte)

V7Loop:
	loop	mc0			; Do next scan line
	ret

move_cur	endp

;-----------------------------------------------------------------------------
;
; CheckCursor -- Check whether cursor is inverse or not.
;
; Entry:  DS:SI = address of cursor masks definitions
;
; Exit:  [fInverseCursor] set to indicate whether cursor is inverse or not.
;
; Alters:  AX, BX, CX
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:nothing, es:mouse, ss:nothing

CheckCursor	proc	near

	push	si			; Save SI
	mov	al,byte ptr [curwd]	; Calc size of cursor
	dec	ax
	mul	byte ptr [curht]
	mov	bx,ax			; Save offset to inverse cursor
	mov	cx,ax			; Save size of cursor

@@:
	lodsb				; Get byte of cursor
	and	al,ds:[si + bx][-1]	; Compare cursor with inverse cursor
	jnz	@F			; Jif not equal
	loop	@B			; Check next byte

@@:
	mov	[fInverseCursor],al	; Set fInverseCursor
	pop	si			; Recover SI
	ret

CheckCursor	endp

;-----------------------------------------------------------------------------
;
; move_cursorProc -- put cursor on screen at x_cursor, y_cursor
; move_cursor -- actual ENTRY point
;
; Entry:  None
;
; Exit:   None
;
; Alters:   All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

move_cursorProc	proc	near

;
; Put the hardware text cursor on the screen
;

HandleHardwareCursor:
	call	GetTextAddr		; Set ES:DI to offset of char pointed
					;  to by (BX,AX) on text screen
	assume	es:nothing
	shr	di,1			; Get character number
	mov	cx,di
	mov	dx,[cursor_hardware]
	mov	al,14			; Cursor position register (high byte)
	CLI
	out	dx,al
	inc	dx
	mov	al,ch			; Set high byte of cursor position
	out	dx,al
	dec	dx
	mov	al,15			; Cursor position register (low byte)
	out	dx,al
	inc	dx
	mov	al,cl			; Set low byte of cursor position
	out	dx,al
	STI
	mov	ax,ds			; ES = Data Segment
	mov	es,ax
	assume	es:mouse
	jmp	update_cursor		; Save cursor position

;
; E N T R Y   P O I N T
;

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

move_cursor:
if	VMMouse
	cmp	[fVMCursorOn],FALSE	; draw cursor?
	jne	SHORT FocusVMDrawCursor	; yes
	ret

FocusVMDrawCursor:
endif	; VMMouse

	cli				; Guarantee accurate transfer
	cmp	[fSprite],FALSE		; Are we on C&T Sprite board?
	je	@F
	jmp	Sprite_move_cursor	; Yes - skip

@@:
	mov	ax,[y_cursor]
	mov	bx,[x_cursor]
	sti				; Interrupts ok again
					; No need for critical section here
					; since variables are not directly
					; modified by interrupt handler
					; (Only indirectly modified through
					; move_cursor, which itself is
					; locked out from being re-entrant)
	mov	[move_y_cursor],ax
	mov	[move_x_cursor],bx
	cmp	byte ptr [celly_size],1	; Graphics mode (celly_size = 1)?
	jne	@F			;  No - skip

Todraw_graphics:
	jmp	draw_graphics		;  Yes - Draw graphic cursor

@@:
	cmp	[fVideo7],false		; Video 7 present?
	je	@F			;  No - skip
	mov	cx,1			; Efficiency
	mov	[fGraphFlag],cl		; fGraphFlag = TRUE
	cmp	[fText],ch		; fTextFlag = FALSE
	je	Todraw_graphics		; Jif software text cursor

@@:
;----------------------------------------------------------
;
; Update text cursor
;

	cmp	[fText],false		; Hardware cursor?
	jne	HandleHardwareCursor	;  Yes - Draw hardware cursor

;
; If graphics card, wait for horiz retrace before accessing screen
;

	call	RestoreVideoScreen
	assume	es:nothing

ifdef	LCD
	mov	si,offset mouse:old_screen
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	si,offset mouse:[v7_old_screen]

@@:
	push	bp			; Save BP
	sub	sp,4			; Allocate space on stack
	mov	bp,sp
	mov	ax,[text_xor_mask]	; Setup XOR and AND Mask
	mov	word ptr [bp],ax
	mov	ax,[text_and_mask]
	mov	word ptr [bp+2],ax
	cmp	[fLCDSolution],SMALL
	jne	@F			; Jif MEDIUM or LARGE cursor
	call	DrawTextCursor		; Draw SMALL cursor
	jmp	TextCursorDone

@@:
	cmp	[fLCDSolution],LARGE
	jne	@F			; Jif MEDIUM cursor
	jmp	DoLargeTextCursor

@@:
	call	DrawTextCursor		; Draw center of MEDIUM cursor
	mov	word ptr [bp],0 ;DfltTextXorMask
	mov	word ptr [bp+2],DfltTextAndMask
	mov	ax,word ptr [chary]
	sub	[move_y_cursor],ax
	mov	ax,word ptr [charx]
	sub	[move_x_cursor],ax
	call	DrawTextCursor		; Upper left

	mov	ax,[text_xor_mask]	; Reset XOR and AND Masks
	mov	word ptr [bp],ax
	mov	ax,[text_and_mask]
	mov	word ptr [bp+2],ax
	mov	ax,word ptr [charx]
	add	[move_x_cursor],ax
	call	DrawTextCursor		; Upper center

	mov	word ptr [bp],0 ;DfltTextXorMask
	mov	word ptr [bp+2],DfltTextAndMask
	mov	ax,word ptr [charx]
	add	[move_x_cursor],ax
	call	DrawTextCursor		; Upper right

	mov	ax,[text_xor_mask]	; Reset XOR and AND Masks
	mov	word ptr [bp],ax
	mov	ax,[text_and_mask]
	mov	word ptr [bp+2],ax
	mov	ax,word ptr [chary]
	add	[move_y_cursor],ax
	call	DrawTextCursor		; Middle right

	mov	ax,word ptr [charx]
	shl	ax,1
	sub	[move_x_cursor],ax
	call	DrawTextCursor		; Middle left

	mov	word ptr [bp],0 ;DfltTextXorMask
	mov	word ptr [bp+2],DfltTextAndMask
	mov	ax,word ptr [chary]
	add	[move_y_cursor],ax
	call	DrawTextCursor		; Lower left

	mov	ax,[text_xor_mask]	; Reset XOR and AND Masks
	mov	word ptr [bp],ax
	mov	ax,[text_and_mask]
	mov	word ptr [bp+2],ax
	mov	ax,word ptr [charx]
	add	[move_x_cursor],ax
	call	DrawTextCursor		; Lower center

	mov	word ptr [bp],0; DfltTextXorMask
	mov	word ptr [bp+2],DfltTextAndMask
	jmp	short LargeTextCursorDone

DoLargeTextCursor:
	inc	si			; Skip center of LARGE cursor
	inc	si
	mov	ax,word ptr [chary]
	sub	[move_y_cursor],ax
	mov	ax,word ptr [charx]
	sub	[move_x_cursor],ax
	call	DrawTextCursor		; Upper left
	mov	ax,word ptr [charx]
	add	[move_x_cursor],ax
	call	DrawTextCursor		; Upper center
	mov	ax,word ptr [charx]
	add	[move_x_cursor],ax
	call	DrawTextCursor		; Upper right
	mov	ax,word ptr [chary]
	add	[move_y_cursor],ax
	call	DrawTextCursor		; Middle right
	mov	ax,word ptr [charx]
	shl	ax,1
	sub	[move_x_cursor],ax
	call	DrawTextCursor		; Middle left
	mov	ax,word ptr [chary]
	add	[move_y_cursor],ax
	call	DrawTextCursor		; Lower left
	mov	ax,word ptr [charx]
	add	[move_x_cursor],ax
	call	DrawTextCursor		; Lower center

LargeTextCursorDone:
	mov	ax,word ptr [charx]
	add	[move_x_cursor],ax
	call	DrawTextCursor		; Lower right
	mov	ax,word ptr [charx]	; Restore [move_?_cursor] to center
	sub	[move_x_cursor],ax
	mov	ax,word ptr [chary]
	sub	[move_y_cursor],ax

TextCursorDone:
	add	sp,4			; clean up stack
	pop	bp
	call	update_cursor		; Save cursor position
	mov	ax,[move_y_cursor]	; Get amount cursor position
	mov	bx,[move_x_cursor]
	CalcTextCursorMax		; Calculate cursor x and y max
	call	check_region		; Inside the off region?
	jnc	@F			;  No - done
	call	RestoreVideoScreen	; Erase cursor from screen
	dec	[fCursor]		; Flag cursor is off

@@:
	ret


DrawTextCursor	proc	near

	mov	byte ptr [si+18],0	; Flag display word not saved
	mov	ax,[move_y_cursor]	; Get amount cursor position
	mov	bx,[move_x_cursor]
	CalcTextCursorMax		; Calculate cursor x and y max
	call	check_region		; Inside the off region?
	jc	move_cursor_done	;   Yes - done
	cmp	[CardType],CTHercules	; On Herc card?
	jne	CheckMaxVertical	; No - skip
	or	ah,ah			; Test for less than 0
	js	move_cursor_done	;  Done if less than 0
	cmp	[fDisableINT10],false	; Are functions 40,41 active?
	je	CheckMaxHorizontal	; No - skip
	cmp	[UserCharY],0		; Has user specified font size?
	je	CheckMaxHorizontal	; No - skip

CheckMaxVertical:
	cmp	ax,[MaxPhysicalVertical] ; Cursor off viewable screen?
	jae	move_cursor_done	;   Yes - done

CheckMaxHorizontal:
	cmp	bx,[max_horizontal]	; Cursor off viewable screen?
	jae	move_cursor_done	;   Yes - done
	call	GetTextAddr		; Set ES:DI to offset of char pointed
					;  to by (BX,AX) on text screen
	assume	es:nothing
	cmp	[fRetrace],FALSE	; Need to wait for retrace?
	je	RetraceWaitDone1	;  No - skip
	mov	dx,[cursor_hardware]	; ..to prevent screen glitches
	add	dl,6

@@:
	in	al,dx			; Wait for retrace
	test	al,1
	jnz	@B
	cli

@@:
	in	al,dx
	test	al,1
	jz	@B

RetraceWaitDone1:
	mov	ax,es:[di]		; Grab old screen word
	sti
	mov	word ptr [si],ax	; Save old screen word
	mov	[fOldValid],dl		; Remember we have it (fOldValid = TRUE)

	push	bp
	mov	bp,sp
	and	ax,[bp+6]		; Get AND Mask
	xor	ax,[bp+4]		; Get XOR Mask
	pop	bp

	mov	byte ptr [si+18],1	; Flag display word saved
	call	PutTextWord		; Go put it on screen
	assume	es:nothing

move_cursor_done:
	inc	si			; Move to next storage location
	inc	si
	ret

DrawTextCursor	endp

else	; NOT LCD
	mov	ax,[move_y_cursor]	; Get amount cursor position
	mov	bx,[move_x_cursor]
	CalcTextCursorMax		; Calculate cursor x and y max
	call	check_region		; Inside the off region?
	jc	move_cursor_done	;   Yes - done
	cmp	[CardType],CTHercules	; On Herc card?
	jne	CheckMaxVertical	; No - skip
	or	ah,ah			; Test for less than 0
	js	move_cursor_done	;  Done if less than 0
	cmp	[fDisableINT10],false	; Are functions 40,41 active?
	je	CheckMaxHorizontal	; No - skip
	cmp	[UserCharY],0		; Has user specified font size?
	je	CheckMaxHorizontal	; No - skip

CheckMaxVertical:
	cmp	ax,[MaxPhysicalVertical] ; Cursor off viewable screen?
	jae	move_cursor_done	;   Yes - done

CheckMaxHorizontal:
	cmp	bx,[max_horizontal]	; Cursor off viewable screen?
	jae	move_cursor_done	;   Yes - done
	call	GetTextAddr		; Set ES:DI to offset of char pointed
					;  to by (BX,AX) on text screen
	assume	es:nothing
	cmp	[fRetrace],FALSE	; Need to wait for retrace?
	je	RetraceWaitDone1	;  No - skip
	mov	dx,[cursor_hardware]	; ..to prevent screen glitches
	add	dl,6

@@:
	in	al,dx			; Wait for retrace
	test	al,1
	jnz	@B
	cli

@@:
	in	al,dx
	test	al,1
	jz	@B

RetraceWaitDone1:
	mov	ax,es:[di]		; Grab old screen word
	sti
	mov	word ptr [old_screen],ax ; Save old screen word
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	word ptr [v7_old_screen],ax ; Save old screen word

@@:
	mov	[fOldValid],dl		; Remember we have it (fOldValid = TRUE)
	and	ax,word ptr [text_and_mask] ; Modify - create new screen word
	xor	ax,word ptr [text_xor_mask]
	call	PutTextWord		; Go put it on screen
	assume	es:nothing
	jmp	update_cursor		; Save cursor position

move_cursor_done:
	ret

endif	; NOT LCD

;-------------------------------------------------------
;
; Draw a graphics cursor at x_cursor, y_cursor
;
; On entry:
;	ax = [y_cursor]
;	bx = [x_cursor]
;

draw_graphics:
	assume	es:nothing
					; No need for critical section here
					; since variables are not directly
					; modified by interrupt handler
					; (Only indirectly modified through
					; move_cursor, which itself is
					; locked out from being re-entrant)
	sub	bx,[x_cur_center]	; Calc offset from cursor center X
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	@F			;  Yes - skip
	cmp	[fShiftXMode],false	; EGA or VGA 320x200 (mode 0dh or 13h)?
	je	@F			;  No - skip
	sar	bx,1

@@:
	mov	[x_cell],bx		; Save offset from cursor center X
	sub	ax,[y_cur_center]	; Calc offset from cursor center Y
	mov	[y_cell],ax		; Save offset from cursor center Y
	cmp	[fVideo7],false		; VIDEO7 present?
	je	NotV7UGC		;  No - Continue
	call	DrawV7Cursor		;  Yes - Do V7 Specific Code
	jc	RestoreVideoScreen	; Branch if cursor does intersect
					; the conditional off region
	cmp	[fGraphFlag],false	; Doing software cursor?
	je	@F			;  Yes - skip
	call	draw_cursor		; Draw hardware cursor
	jmp	short update_cursor	; Save cursor position

@@:
	call	erase_old_cursor	; Erase old cursor
	call	cbtc1			; Copy the screen to cursor_buffer
	call	pcib1			; Put the cursor in cursor_buffer
	call	cbts1			; Copy cursor_buffer to the screen
	jmp	short update_cursor	; Save cursor position

NotV7UGC:
;	and	bl,11111000b		; BX = minimum x
	CalcGraphicsCursorMax		; Calculate cursor x and y max

ifdef	LCD
	call	check_region		; Inside the off region?
	jc	CondOffRegion		;  Yes - done
else	; NOT LCD
	call	check_region		; Inside the off region?
	jc	RestoreVideoScreen	;  Yes - done
endif	; NOT LCD

	xor	al,al			; We're doing a SaveState
	call	SaveRestoreState	; Save hw latchs and regs
	call	erase_old_cursor	; Erase old cursor from screen/buffer
	assume	es:nothing
	call	copyBufferToSave	; Save area under new cursor
	assume	es:nothing
	cmp	[videoMode],Mode13H	; VGA mode 13?
	je	@F			; Branch if byte/pixel
	call	rotateMasks		; Rotate cursor masks into place
	assume	es:nothing

@@:
	call	putCursorInBuffer	; Generate new cursor in buffer
	assume	es:nothing
	call	copyBufferToScreen	; Copy buffer with cursor onto screen
	assume	es:nothing
	mov	al,1			; We're doing a RestoreState
	call	SaveRestoreState	; Restore hw latchs and regs

update_cursor:
					; No need for critical section here
					; since variables are not directly
					; modified by interrupt handler
					; (Only indirectly modified through
					; move_cursor, which itself is
					; locked out from being re-entrant)

	mov	ax,[move_x_cursor]	; Save cursor position
	mov	[old_x_cursor],ax
	mov	ax,[move_y_cursor]
	mov	[old_y_cursor],ax

RestoreVideoScreenDone:			; Mind if we borrow your ret?  Thanks.
	ret

ifdef	LCD
CondOffRegion:
	dec	[fCursor]

if2	; Pass 2 of the assembler
.ERRNZ		($ - RestoreVideoScreen) ; Drop into RestoreVideoScreen
endif	; Pass 2 of the assembler

endif	; LCD

move_cursorProc	endp

;-----------------------------------------------------------------------------
;
; RestoreVideoScreen -- Restore the old contents of the screen to
;			[old_x_cell,old_y_cell].
;
;			When the cursor moves the old screen must be restored
;			to the state it was in before the cursor moved to it.
;
; Entry:  None
;
; Exit:   None
;
; Alters:   All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

RestoreVideoScreen	proc	near

	xor	al,al			; AL = FALSE
	mov	bx,offset MOUSE:fOldValid	; code:bx -> fOldValid
	cmp	[fVideo7],al		; Video7 present?
	je	RegularRestoreVideo	;  No - Go your own way
	jmp	V7RestoreScreen		; V7RestoreScreen has its own RET
					; so the jump will effectively end
					; this procedure

RegularRestoreVideo:
	cmp	mouse:[bx],al		; Does old screen contain a valid image?
	je	RestoreVideoScreenDone	;  No - done
	mov	mouse:[bx],al		; Remember we have already restored

ifdef	LCD
	cmp	byte ptr [celly_size],1	; Text mode?
	jne	@F
	jmp	ccts0			;  No - Restore old screen contents to 
					;       screen at old_x_cell, old_y_cell
@@:
	cmp	[fText],al		; Hardware text cursor?
	jne	RestoreVideoScreenDone	;  Yes - done

	mov	si,offset mouse:old_screen
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	si,offset mouse:[v7_old_screen]

@@:
	inc	si			; Skip middle of large cursor
	inc	si
	cmp	[fLCDSolution],LARGE
	je	RestoreLargeTextCursor	; Jif LARGE cursor
	dec	si			; Do middle for all other cursors
	dec	si
	call	RestoreTextCursor	; Restore center cursor
	cmp	[fLCDSolution],SMALL
	je	@F			; Jif SMALL cursor, all done

RestoreLargeTextCursor:
	mov	ax,word ptr [chary]	; Restore large text cursor
	sub	[old_y_cursor],ax
	mov	ax,word ptr [charx]
	sub	[old_x_cursor],ax
	call	RestoreTextCursor	; Upper left
	mov	ax,word ptr [charx]
	add	[old_x_cursor],ax
	call	RestoreTextCursor	; Upper middle
	mov	ax,word ptr [charx]
	add	[old_x_cursor],ax
	call	RestoreTextCursor	; Upper right
	mov	ax,word ptr [chary]
	add	[old_y_cursor],ax
	call	RestoreTextCursor	; Center right
	mov	ax,word ptr [charx]
	shl	ax,1
	sub	[old_x_cursor],ax
	call	RestoreTextCursor	; Center left
	mov	ax,word ptr [chary]
	add	[old_y_cursor],ax
	call	RestoreTextCursor	; Lower left
	mov	ax,word ptr [charx]
	add	[old_x_cursor],ax
	call	RestoreTextCursor	; Lower center
	mov	ax,word ptr [charx]
	add	[old_x_cursor],ax
	call	RestoreTextCursor	; Lower right
	mov	ax,word ptr [charx]	; Reset [old_?_cursor] to center
	sub	[old_x_cursor],ax
	mov	ax,word ptr [chary]
	sub	[old_y_cursor],ax

@@:
	ret

RestoreTextCursor:
else	; NOT LCD
	cmp	byte ptr [celly_size],1	; Text mode?
	je	ccts0			;  No - Restore old screen contents to 
					;       screen at old_x_cell, old_y_cell
	cmp	[fText],al		; Hardware text cursor?
	jne	RestoreVideoScreenDone	;  Yes - done
endif	; NOT LCD

;---------------------------------------------------------------------
;
; Restore cursor on a text screen
;

	mov	ax,[old_y_cursor]	; Get cursor location
	mov	bx,[old_x_cursor]

ifdef	LCD
	CalcTextCursorMax		; Calculate cursor x and y max
	cmp	byte ptr [si+18],0	; Was display word saved
	jne	@F			;  Yes - restore it
	inc	si			; Move to next storage location
	inc	si
	jmp	short restored

@@:
	call	GetTextAddr		; Set ES:DI to offset of char pointed
					;  to by (BX,AX) on text screen
	assume	es:nothing

	mov	ax,word ptr [si]	; Get address of screen image
	inc	si			; Move to next storage location
	inc	si
else	; NOT LCD
	call	GetTextAddr		; Set ES:DI to offset of char pointed
					;  to by (BX,AX) on text screen
	assume	es:nothing
	mov	ax,word ptr [old_screen] ; Get address of screen image
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	ax,word ptr [v7_old_screen] ; get address of screen image

@@:
endif	; NOT LCD

if2	; Pass 2 of the assembler
.ERRNZ		($ - PutTextWord)	; Drop into PutTextWord
endif	; Pass 2 of the assembler

;-----------------------------------------------------------------------------
;
; PutTextWord -- Put the contents of AX on screen at ES:DI.
;
; Entry:  AX = value to write to screen
;	  ES:DI = location on screen to write word
;
; Exit:   ES = Code Segment
;
; Alters:   AX, BX, CX, DX, ES, DI
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

PutTextWord	proc	near

;
; If CGA or ATT/Olivetti, wait for horiz retrace before accessing screen
;

	xor	bl,bl			; BL = FALSE
	cmp	[StoreAttr],bl		; StoreAttr <> 0
	je	put_byte_only		;  Yes - Restore attr byte only
	cmp	[fRetrace],bl		; Need to wait for retrace?
	je	RetraceWaitDone2	;  No - done
	xchg	ax,cx			; Wait for horizontal retrace..
	mov	dx,[cursor_hardware]	; ..to prevent screen glitches
	add	dl,6

@@:
	in	al,dx			; Wait for retrace
	test	al,1
	jnz	@B
	cli

@@:
	in	al,dx
	test	al,1
	jz	@B
	xchg	ax,cx

RetraceWaitDone2:
	stosw				; Put word on screen
	jmp	short restored		; Done

;
; Restore only the attr byte, no low byte (character byte)
;

put_byte_only:
	mov	al,ah			; Attribute only
	inc	di			; Move DI to attribute byte
	cmp	[fRetrace],bl		; Need to wait for retrace?
	je	RetraceWaitDone3	; No - skip
	xchg	ax,cx			; Wait for horizontal retrace..
	mov	dx,[cursor_hardware]	; ..to prevent screen glitches
	add	dl,6

@@:
	in	al,dx			; Wait for retrace
	test	al,1
	jnz	@B
	cli

@@:
	in	al,dx
	test	al,1
	jz	@B
	xchg	ax,cx

RetraceWaitDone3:
	stosb				; Write attribute byte to screen

restored:
	sti
	mov	ax,ds			; ES = Data Segment
	mov	es,ax
	assume	es:mouse
	ret

PutTextWord	endp

;---------------------------------------------------------------------
;
; Restore old screen contents to screen at old_x_cell, old_y_cell
;

ccts0:
	xor	al,al			; We're doing a SaveState
	call	SaveRestoreState	; Save hw latchs and regs
	call	copySaveToScreen	; Restore old screen contents
	assume	es:nothing
	mov	al,1			; We're doing a RestoreState
	jmp	SaveRestoreState	; Restore hw latchs and regs

RestoreVideoScreen	endp

;-----------------------------------------------------------------------------
;
; putCursorInBuffer -- Current cursor is ANDed and XORed into the current 
;                      local buffer.
; pcib1 -- Alias
;
; Entry:  None
;
; Exit:   None
;
; Alters:   All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

putCursorInBuffer	proc	near

	cmp	[fEgaOddEven],false	 ; Check for mode f | 10
	je	pcib1			 ;  No - skip
	mov	di,offset mouse:OffsetSaveArea
	mov	si,offset mouse:OffsetBuffer
	mov	word ptr mouse:[di],offset MOUSE:old_screen  ; Set up for even bytes
	mov	word ptr mouse:[si],offset MOUSE:screen_buffer ; Set up for even bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	word ptr mouse:[di],offset MOUSE:v7_old_screen  ; Set up for even bytes
	mov	word ptr mouse:[si],offset MOUSE:v7_screen_buffer ; Set up for even bytes

@@:
	call	pcib1			; Do planes 0 & 1
	assume	es:nothing
	mov	di,offset mouse:OffsetSaveArea
	mov	si,offset mouse:OffsetBuffer
	mov	word ptr mouse:[di],offset MOUSE:old_screen_2  ; Set up for odd bytes
	mov	word ptr mouse:[si],offset MOUSE:screen_buffer_2 ; Set up for odd bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	word ptr mouse:[di],offset MOUSE:v7_old_screen_2  ; Set up for odd bytes
	mov	word ptr mouse:[si],offset MOUSE:v7_screen_buffer_2 ; Set up for odd bytes

@@:

if2	; Pass 2 of the assembler
.ERRNZ		($ - pcib1)		; Drop into pcib1
endif	; Pass 2 of the assembler

putCursorInBuffer	endp

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

pcib1	proc	near			; Standard VIDEO7 Entry Point

	mov	ax,[x_cell]		; Get screen coordinate of upper left
	mov	si,[y_cell]		; bit and compute its address in the
	call	mapxy			; screen buffer
					; mapxy sets cx = curht &
					; SI = offset of upper left bit
	mov	di,si			; DI points at local buffer
	mov	si,offset MOUSE:cursor_and_mask ; SI points at cursor and mask
	mov	bx,offset MOUSE:cursor_xor_mask ; BX points at cursor xor mask
	mov	bp,[curwd]		; BP = cursor width in bytes
	shr	bp,1			; BP = cursor width in words
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - do PutAction
	mov	si,offset MOUSE:video7_and_mask ; SI points at cursor and mask
	mov	bx,offset MOUSE:video7_xor_mask ; BX points at cursor xor mask
	jmp	VgaPut			;  Yes- do VGAPut

@@:
	jmp	[PutAction]		; Put the cursor into the buffer
					;  (either NormalPut, VHRPut, VgaPut
					;    or EgaPut)

pcib1	endp

;-----------------------------------------------------------------------------
;
; NormalPut -- Put the cursor into the screen buffer (used for all display 
;              modes except 4-plane EGA modes).
;
;	       AND and XOR the cursor shape into the screen buffer.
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

NormalPut	proc	near

	mov	ax,ds			; Set ES = DS so string operations
	mov	es,ax			; can be used
	assume	es:mouse

NormalPut1:
	mov	dx,bp			; DX = cursor width in words

@@:
	lodsw				; Get AND mask
					; Actually, should be es:[di],
					; but we can cheat because of assumes
	and	ax,ds:[di]		; AND it with the screen buffer
	xor	ax,ds:[bx]		; XOR it with XOR mask
	stosw				; Put the result into the screen buffer
	inc	bx			; Point to next XOR mask word
	inc	bx			; (lodsw & stosw take care of si & di)
	dec	dx			; Decrement cursor width word counter
	jnz	@B			; Branch if more words in current scan
					; line do one more byte to handle
					; masks shift
	lodsb				; Get AND mask
					; Actually, should be es:[di],
					; but we can cheat because of assumes
	and	al,ds:[di]		; AND it with the screen buffer
	xor	al,ds:[bx]		; XOR it with XOR mask
	stosb				; Put the result into the screen buffer
	inc	bx			; Point to next XOR mask byte
					; (lodsb & stosb take care of si & di)
	inc	di			; Point to next screen buffer location
	inc	di
	loop	NormalPut1		; Branch if more scan lines to do
	ret

NormalPut	endp

	page
;-----------------------------------------------------------------------------
;
; rotateMasks -- The cursor masks are rotated to be aligned for the new (x,y).
;		 The rotate is performed as a single-bit shift of the entire 
;		 mask.
;
; Entry:  None
;
; Exit:   None
;
; Alters: All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

rotateMasks	proc	near

	mov	bp,[cursize]		; BP <- cursor size
	mov	bl,00000111b		; BL <- mask for 3 lsb's
	mov	al,byte ptr [x_cell]	; AL <- X coordinate
	and	al,bl			; AL <- 3 lsb's of X coordinate
	mov	di,offset mouse:rotation
	and	bl,mouse:[di]		; BL <- previous cursor rotate count
	mov	mouse:[di],al		; Save al a new cursor rotate count
	sub	al,bl			; AL <- rotate delta
	jz	rcmEnd			; Branch if already aligned
	jl	RotCurLeft		; Branch if new < old (i.e rotate left)
	mov	bh,al			; Save rotate count in bh
	mov	si,offset MOUSE:cursor_and_mask ; Rotate the AND mask right
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - skip
	mov	si,offset MOUSE:video7_and_mask ; Rotate the AND mask right

@@:
	call	rotRight
	mov	al,bh			; Restore rotate count to al
	mov	si,offset MOUSE:cursor_xor_mask ; Rotate the XOR mask right
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - skip
	mov	si,offset MOUSE:video7_xor_mask ; Rotate the XOR mask right

@@:

if2	; Pass 2 of the assembler
.ERRNZ		($ - rotRight)		; Drop into rotRight
endif	; Pass 2 of the assembler

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

rotRight	proc	near

;
; Rotate the given mask right (al) bits.
; If the rotate is more than two bits, use the fast code.
;

	cmp	al,3			; Use the big rotate code?
	jnc	rotRightBIG		; Branch to use big rotate
	mov	bl,al			; Save rotate count in bl

rr1:
	mov	di,si			; DI points to mask
	mov	cx,bp			; CX <- # of bytes in a cursor mask

@@:
	rcr	byte ptr ds:[di],1	; Shift a byte / bit 0 goes to carry
					; Carry goes to bit 7
	inc	di			; Point to next byte
	loop	@B			; Do it again

;
; Now finish the rotate by setting the first bit in the first byte to the
; bit shifted out of the last byte.  Use Waltm's magic to do this with a
; couple of nifty rotates.
;

	mov	al,ds:[si]		; AL <- first byte (already shifted)
	rcl	al,1			; Dump unwanted bit from bit 7
	ror	al,1			; Move wanted bit into bit 7
	mov	ds:[si],al		; Save new byte
	dec	bl			; Decrement rotate count
	jnz	rr1			; Branch if it's got to be done again

rcmEnd:
	ret

;
; The big rotate rotates 'n' bits at a time.  Time will be saved using this
; code for rotates of over two bits.
;

rotRightBIG:
	push	si			; Save first byte pointer for later
	mov	cx,ds
	mov	es,cx			; ES <- DS (for stosb below)
	assume	es:mouse
	mov	cl,al			; Set rotate count
	mov	di,si			; Set pointers
	mov	dx,bp			; DX <- # of bytes in each cursor mask
	xor	bl,bl			; Zero initial previous bits

@@:
	xor	ah,ah			; Zero LSB for the shift
	lodsb				; Get a mask byte & update in pointer
	ror	ax,cl			; Rotate by shift count
	or	al,bl			; Or bytes from previous shift
	mov	bl,ah			; Save bits for next shift
	stosb				; Store new byte & update out pointer
	dec	dx			; Decrement remaining mask byte count
	jnz	@B			; Loop until entire mask rotated

;
; Now finish the rotate by setting the first byte's high order bits to the
; bits shifted out of the last byte.
;

	pop	si			; SI <- first byte pointer
	or	byte ptr ds:[si],bl	; Or bytes from last shift
	ret

rotRight	endp

RotCurLeft:
	neg	al			; Make rotate count positive
	mov	bh,al			; Save rotate count in bh
	mov	si,offset MOUSE:cursor_and_mask ; Rotate the AND mask right
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - skip
	mov	si,offset MOUSE:video7_and_mask ; Rotate the AND mask right

@@:
	call	rotLeft
	mov	al,bh			; Restore rotate count to al
	mov	si,offset MOUSE:cursor_xor_mask ; Rotate the XOR mask right
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - skip
	mov	si,offset MOUSE:video7_xor_mask ; Rotate the XOR mask right

@@:

if2	; Pass 2 of the assembler
.ERRNZ		($ - rotLeft)		; Drop into rotLeft
endif	; Pass 2 of the assembler

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

rotLeft		proc	near

	mov	bl,al			; Save rotate count in bl
	add	si,bp			; SI points to last byte (almost!)
	dec	si			; Adjust for overshoot
	cmp	al,3			; Use the big rotate code?
	jnc	rotLeftBIG		; Yes, it will be faster

rl1:
	mov	di,si			; DI <- Last byte pointer
	mov	cx,bp			; CX <- # of bytes in a cursor mask

@@:
	rcl	byte ptr ds:[di],1	; Shift a byte / bit 0 goes to carry
					; Carry goes to bit 7
	dec	di			; Go to previous byte
	loop	@B

;
; Now finish the rotate by setting the last bit in the last byte to the
; bit shifted out of the first byte.  Use Waltm's magic to do this with a
; couple of nifty rotates.
;

	mov	al,ds:[si]		; AL <- last byte
	rcr	al,1			; Remove unwanted bit, add in good bit
	rol	al,1			; Get good bit into bit 0
	mov	ds:[si],al		; Save the good byte with the good bit
	dec	bl			; Decrement rotate count
	jnz	rl1			; Branch if it's got to be done again
	ret

;
; The big rotate rotates 'n' bits at a time.  Time will be saved using this
; code for rotates of over two bits.
;

rotLeftBIG:
	std				; Copy backwards
	push	si			; Save last point pointer for later
	mov	cx,ds
	mov	es,cx			; ES <- DS (for stosb below)
	assume	es:mouse
	mov	cl,al			; Set rotate count
	mov	di,si			; DI <- last byte pointer
	mov	dx,bp			; DX <- # of bytes in a cursor mask
	xor	bl,bl			; Zero initial previous bits

@@:
	xor	ah,ah			; Zero LSB for the shift
	lodsb				; Get a mask byte & update in pointer
	shl	ax,cl			; Shift as needed
	or	al,bl			; Get previous unused bits
	mov	bl,ah			; Save new unused bits
	stosb				; Save byte and update pointer
	dec	dx			; Decrement remaining mask byte count
	jnz	@B			; Loop until entire mask rotated

;
; Now finish the rotate by setting the last byte's low order bits to the
; bits shifted out of the first byte.
;

	pop	si			; SI <- last byte pointer
	or	byte ptr ds:[si],bl	; Or in bytes from last shift
	cld				; Direction back to normal
	ret

rotLeft		endp

rotateMasks	endp

	page
;-----------------------------------------------------------------------------
;
; copyBufferToSave -- The area under the cursor is saved in the cursor_buffer.
;
; Entry:  CS:DI = buffer location
; 	  AX    = upper left x
; 	  SI	= upper left y
;
; Exit:   None
;
; Alters:  AX, SI, ES
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

copyBufferToSave	proc	near

	cmp	[fEgaOddEven],false	; Check for mode f or 10
	je	cbtc1			; Branch if not mode f or 10
	mov	di,offset mouse:OffsetSaveArea
	mov	si,offset mouse:OffsetBuffer
	mov	word ptr mouse:[di],offset MOUSE:old_screen  ; Set up for even bytes
	mov	word ptr mouse:[si],offset MOUSE:screen_buffer ; Set up for even bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	word ptr mouse:[di],offset MOUSE:v7_old_screen  ; Set up for even bytes
	mov	word ptr mouse:[si],offset MOUSE:v7_screen_buffer ; Set up for even bytes

@@:
	call	cbtc1			; Do planes 0 & 1
	assume	es:nothing
	mov	di,offset mouse:OffsetSaveArea
	mov	si,offset mouse:OffsetBuffer
	mov	word ptr mouse:[di],offset MOUSE:old_screen_2  ; Set up for odd bytes
	mov	word ptr mouse:[si],offset MOUSE:screen_buffer_2 ; Set up for odd bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	word ptr mouse:[di],offset MOUSE:v7_old_screen_2  ; Set up for odd bytes
	mov	word ptr mouse:[si],offset MOUSE:v7_screen_buffer_2 ; Set up for odd bytes

@@:

if2	; Pass 2 of the assembler
.ERRNZ		($ - cbtc1)		; Drop into cbtc1
endif	; Pass 2 of the assembler

copyBufferToSave	endp

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

cbtc1	proc	near			; Standard VIDEO7 Entry Point

	mov	di,[OffsetSaveArea]
	mov	ax,[x_cell]
	mov	si,[y_cell]
	mov	[old_x_cell],ax
	mov	[old_y_cell],si
					; No need for critical section here
					; since variables are not directly
					; modified by interrupt handler
					; (Only indirectly modified through
					; move_cursor, which itself is
					; locked out from being re-entrant)
	mov	[fOldValid],true

;
; Copy from the screen to buffer to the 3x16 shape at DI...
; (AX,SI) is the screen co-ordinate of the upper left bit
;

	call	mapxy

	mov	bp,ds
	mov	es,[SegmentBuffers]
	assume	es:nothing
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	@F			;  Yes - Don't worry about 13
	cmp	[videoMode],Mode13H	; VGA mode 13?
	jne	cbtc0b			; Branch if not byte/pixel

@@:
	mov	ds,[SegmentBuffers]
	assume	ds:nothing

@@:
	call	VgaMove3		; Move one raster line of cursor
	add	si,ax			; Point to next raster line
	loop	@B			; Move entire cursor
	jmp	short @F		; Done

cbtc0b:
	assume	ds:MOUSE
	mov	ds,[SegmentBuffers]
	assume	ds:nothing

cbtc0b1:
	call	move3			; Move one raster line of cursor
	add	si,ax			; Point to next raster line
	loop	cbtc0b1			; Move entire cursor

@@:
	mov	ds,bp			; Restore Data Segment
	assume	ds:mouse
	ret

cbtc1	endp

	page
;-----------------------------------------------------------------------------
;
; mapxy -- The given screen (x,y) coordinate is mapped into a pointer into 
;	   the screen buffer.
;
; Entry: AX = screen x coordinate
;	 SI = screen y coordinate
;
; Exit:	 CX = default cursor height (curht)
;	 SI = pointer into the screen buffer
;
; Alters: AX, CX, SI
;
;-----------------------------------------------------------------------------

;
; Compute the byte difference between the screen location of the left side
; of the screen buffer and the screen location of the left side of the cursor
;

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

mapxy	proc	near

	sub	ax,[x_buffer]		; AX = bit difference
	cmp	[videoMode],Mode13H	; Mode 13?
	je	@F			; Branch if byte/pixel
	sar	ax,1			; Divide by 8 to get the byte
	sar	ax,1			; Difference
	sar	ax,1			; AX = byte difference

;
; Compute byte difference between the screen location of the top scan line of
; the screen buffer & the screen location of the top scan line of the cursor
; and add it to the byte difference
;

@@:
	sub	si,[y_buffer]		; SI = scan line difference
	mov	cx,si			; CX = scan line difference
	mov	si,ax			; SI = byte difference
	jcxz	mapxy2			; Branch if scan line difference is 0
	mov	ax,[curwd]		; AX = cursor width in bytes
	inc	ax			; AX = buffer width in bytes
	inc	ax
	cmp	[videoMode],Mode13H	; Mode 13?
	jne	@F			; Branch if not byte/pixel
	shl	ax,1			; Convert pixels to bytes
	shl	ax,1
	shl	ax,1

@@:
	add	si,ax			; Add a scan line worth of bytes to SI
	loop	@B			; Loop until scan line worth of bytes
					; times scan line difference added

mapxy2:
	add	si,[OffsetBuffer]	; Add screen buffer offset
	mov	cx,[curht]		; CX = cursor height
	mov	ax,maxbufwd - maxcurwd	; AX = difference between buffer width
					; and cursor width
	cmp	[videoMode],Mode13H	; Mode 13?
	jne	@F			; Branch if not byte/pixel
	shl	ax,1			; Convert pixels to bytes
	shl	ax,1
	shl	ax,1

@@:
	ret

mapxy	endp

;-----------------------------------------------------------------------------
;
; copySaveToScreen -- The cursor_buffer is copied back to the screen.
;
; Entry:  None
;
; Exit:   None
;
; Alters:  All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

copySaveToScreen	proc	near

	cmp	[fEgaOddEven],false	; Check for mode f or 10
	je	ccts1			; Branch if not mode f or 10
	call	enable_write_maps_0_and_1 ; Enable even byte masks
	mov	di,offset mouse:OffsetSaveArea
	mov	word ptr mouse:[di],offset MOUSE:old_screen ; Set up for even bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	word ptr mouse:[di],offset MOUSE:v7_old_screen ; Set up for even bytes

@@:
	call	ccts1			; Do planes 0 & 1
	assume	es:nothing
	call	enable_write_maps_2_and_3 ; Enable odd byte masks
	mov	di,offset mouse:OffsetSaveArea
	mov	word ptr mouse:[di],offset MOUSE:old_screen_2 ; Set up for odd bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	word ptr mouse:[di],offset MOUSE:v7_old_screen_2 ; Set up for odd bytes

@@:
	call	ccts1			; Do planes 2 & 3
	assume	es:nothing
	jmp	enable_all_write_maps

copySaveToScreen	endp

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

ccts1	proc	near			; Standard VIDEO7 Entry Point

	mov	di,[OffsetSaveArea]	; Get pointer to save area
	mov	ax,[old_x_cell]		; Get save width
	mov	si,[old_y_cell]		; Get save height
	cmp	[fVideo7],false		; VIDEO7 present?
	je	NotV7ccts1		;  No - skip
	mov	cx,si			; Save for later
	mov	bx,ax			; Save for later
	call	compute_screen_pointer	; SI = pointer to (AX, SI) on screen
	push	cx			; Push y
	push	bx			; Push x
	jmp	short @F		; Continue 

NotV7ccts1:
	push	si			; Save height and width
	push	ax

;
; Copy from the 3x16 shape at DI to the screen...
;	(AX,SI) is the screen co-ordinate of the upper left bit
;

	call	compute_screen_pointer	; SI = pointer to (AX, SI) on screen

@@:
	xchg	si,di			; DI = screen pointer, SI = save area
	xor	cx,cx			; Set CX for cursor copy
	mov	bp,[curht]		; Get cursor height
	jmp	short copyBufferToScreen1 ; Copy cursor to screen

ccts1	endp

	page
;-----------------------------------------------------------------------------
;
; copyBufferToScreen -- The contents of the screen buffer is copied to the 
;			screen.  The contents are clipped to the screen as 
;			needed.
;
; Entry:  None
;
; Exit:   DS preserved
;
; Alters: All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

copyBufferToScreen	proc	near

	cmp	[fEgaOddEven],false	; Check for mode f or 10
	je	cbts1			; Branch if not mode f or 10
	call	enable_write_maps_0_and_1           ; Enable even byte masks
	mov	[OffsetBuffer],offset MOUSE:screen_buffer ; Set up for even bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	[OffsetBuffer],offset MOUSE:v7_screen_buffer ; Set up for even bytes

@@:
	call	cbts1				    ; Do planes 0 & 1
	assume	es:nothing
	call	enable_write_maps_2_and_3	      ; Enable odd byte masks
	mov	[OffsetBuffer],offset MOUSE:screen_buffer_2 ; Set up for odd bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	[OffsetBuffer],offset MOUSE:v7_screen_buffer_2 ; Set up for even bytes

@@:
	call	cbts1				      ; Do planes 2 & 3
	assume	es:nothing
	jmp	enable_all_write_maps	      ; Restore write maps

copyBufferToScreen	endp

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

cbts1	proc	near			; (Standard VIDEO7 Entry Point)

	mov	si,[OffsetBuffer]	; SI <- screen buffer offset
	mov	di,[screen_pointer]	; DI <- display offset to
					; which buffer is to be copied
	mov	cx,2			; CX <- bufwd - curwd
	mov	bp,[bufht]		; BP <- buffer height
	push	[y_buffer]		; Push screen co-ordinates of upper-
	push	[x_buffer]		; left corner of the screen buffer
					; for use below (poped below)

if2	; Pass 2 of the assembler
.ERRNZ		($ - copyBufferToScreen1) ; Drop into copyBufferToScreen1
endif	; Pass 2 of the assembler

cbts1	endp

;-----------------------------------------------------------------------------
;
; copyBufferToScreen1 --  The contents of the screen buffer or cursor buffer 
;			  is copied to the screen.  The contents are clipped 
;			  to the screen as needed.
;
; Entry: CX = 0 for cursor copy
;	 CX = bufwd - curwd for cursor copy
;	 BP = bufht or curht
;	 SI = screen buffer or cursor buffer offset
;	 DI = display memory start address of destination
;
;	 stack has screen co-ordinates (x,y) of upper-left corner of the
;	 screen buffer or cursor buffer on top
;
; Exit:  DS preserved
;
; Alters: All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

copyBufferToScreen1:

	add	cx,[curwd]		; CX <- curwd or bufwd
	cmp	[fVideo7],false		; Video7 present?
	jne	V7Shift			;  Yes - Video7 must always shift
	cmp	[videoMode],Mode13H	; VGA mode 13?
	jne	@F			;  No - not byte/pixel

V7Shift:
	shl	cx,1			; Convert cursor width to byte/pixel
	shl	cx,1
	shl	cx,1

@@:
	mov	ax,[OddEven]		; AX <- display offset between scan
	sub	ax,cx			; lines for start of each buffer or
					; cursor line
	mov	dx,cx			; DX = buffer/cursor width
	mov	[vcbuf1],cx		; Save bytes/line
	mov	[vcbuf2],bp		; Save buffer/cursor height

;
; Check the left hand side of the image to see if clipping must be done.
; If it must be done, then clip by adjusting the starting addresses, the
; buffer/cursor width, and scan line offset.
;

	xor	bp,bp			; BP <- 0 (zero clipped horizontal
					; bytes)
	pop	cx			; Get x-coordinate
	cmp	[fVideo7],false		; Video7 present?
	jne	@F			;  Yes - No shift required this time
	cmp	[videoMode],Mode13H	; VGA mode 13?
	je	@F			;  Yes - byte/pixel
	sar	cx,1			; Convert bit number to byte offset by
	sar	cx,1			;  dividing by 8
	sar	cx,1

@@:
	or	cx,cx			; If cx < 0 left side is off screen
	jge	cbts2			; Branch if left side is on screen

;
; X value clips left side of screen by -CX number of bytes.  Clip on the left
; by biasing the start of the screen position & screen/cursor buffer to the
; right by adding -CX bytes to each of them. Its also necessary to adjust the
; scan line offset and buffer/cursor width (this is done at cbts3).
;

	neg	cx			; CX <- number of bytes to clip from
					; left side
	add	di,cx			; Increase offset position on screen
	add	si,cx			; Increase offset position in
					; buffer/cursor
	jmp	short cbts3		; Go adjust buffer width and scan
					; line offset

;
; The left side of the buffer/cursor will fit onto the screen without being
; clipped. Now see if the right hand side will fit without being clipped.
; If it won't then clip by adjusting the buffer/cursor width and scan line
; offset.
;

cbts2:
	add	cx,[vcbuf1]		; Add width of buffer/cursor to x value
	sub	cx,[bytes_per_line]	; Subtract width of one line
	jle	cbts4			; If negative or zero, no clipping

;
; Adjust the scan line offset and buffer/cursor width by the number of bytes
; that need to be clipped (CX).
;

cbts3:
	mov	bp,cx			; BP = number of bytes to clip
	add	ax,cx			; Increase next scan line increment
	sub	dx,cx			; Decrease the width of the buffer
	jg	cbts4			; Don't branch if buffer/cursor not
					; on screen
	pop	cx			; Nothing to display - dump y
	ret				; Quick exit

;
; Check the top of the image to see if clipping must be done.
; If it must be done, then clip by adjusting the starting address and the
; scan line count.  Since the display is interlaced, the scan line increments
; must also be updated.
;

cbts4:
	pop	cx			; Get y co-ordinate
	or	cx,cx			; Is it on the screen?
	jge	cbts8			; If greater than zero no top clipping

;
; Cursor clips top of screen
;

	neg	cx			; Get number of scan lines of clipping
	mov	bx,cx			; BX <- # of scan lines to be clipped
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	@F			;  Yes - Ignore these Checks
	cmp	[fEgaMode],false	; Check for an EGA display mode
	jne	@F			;  Yes - in an EGA display mode
	cmp	[videoMode],EricssonMode ; Check if on an Ericsson display
	jne	cbts6b			;   No - not EGA nor Ericsson
	jmp	short cbts6d		;   Yes - on an Ericsson display

@@:
	add	si,[vcbuf1]		; SI <- SI + CX * (width of buffer)
	add	di,ax			; Jump to next scan line
	add	di,dx			; Skip forward width of buffer
	loop	@B			; Continue for each clipping line
	mov	cx,bx			; CX <- Amount clipped
	jmp	short cbts9

cbts6b:
	add	si,[vcbuf1]		; SI <- SI + CX * (width of buffer)
	add	di,ax			; Jump to next scan line
	add	di,dx			; Skip forward width of buffer
	cmp	di,[screen_size]	; Going back to even scan line ?
	jb	@F			;  No - just did even scan line
	sub	di,[screen_size]	; Adjust for odd to even scan line

@@:
	loop	cbts6b			; Continue for each clipping line
	mov	cx,bx			; CX <- amount clipped
	jmp	short cbts9

cbts6d:
	add	si,[vcbuf1]		; SI <- SI + CX * (width of buffer)
	loop	cbts6d			; Continue for each clipping line
	mov	cx,bx			; CX <- Amount clipped
	jmp	short cbts9

;
; Check the bottom of the image to see if clipping must be done.
; If it must be done, then clip by adjusting the scan line count.
;

cbts8:
	add	cx,[vcbuf2]		; Add buffer/cursor height to scan line
	sub	cx,[max_vertical]	; Subtract max scan line number
	jle	@F			; Branch if no bottom clipping

cbts9:
	sub	[vcbuf2],cx		; Adjust buffer/cursor height for # of
					; lines to be clipped
	jle	cbts14			; Branch if nothing on screen

;
; Now copy the clipped region of the buffer/cursor to the screen
;
;	Currently:
;		AX	= next scan line increment
;		DX	= width of move in bytes
;		vcbuf2	= # of scan lines to copy
;		DI	= screen destination starting offset
;		SI	= screen buffer source starting offset
;

@@:
	mov	dh,byte ptr [vcbuf2]	; DH <- # of scan lines to display
	mov	bx,ds			; Save Data Segment
	mov	es,[screen_seg]		; ES <- Display memory segment
	assume	es:nothing
	xor	ch,ch			; Clear msb of buffer/cursor width
	cmp	[videoMode],GeniusVHRMode ; MDS Genius VHR display mode?
	je	cbts11a 		; Yes - skip
	cmp	[fVideo7],ch		; VIDEO7 present? (ch=false)
	jne	cbts11b			; Yes- Skip cbts11a
	cmp	[fEgaMode],ch		; Check for an EGA display mode
	je	cbts11b			;  No - not in EGA display mode

cbts11a:
	mov	ds,[SegmentBuffers]	; DS <- Screen buffer segement
	assume	ds:nothing

cbts11a1:
	mov	cl,dl			; CL <- width for one scan line
rep	movsb				; Copy a scan line
	add	si,bp			; Point to next buffer/cursor data
	add	di,ax			; Point to next display scan line
	jnc	@F			; Check for top or buttom part of screen
	push	ax
	mov	ax,EGA_TEXT_SEG2	; Memory in MDS Genius card
	mov	es,ax
	assume	es:nothing
	pop	ax

@@:
	dec	dh			; Decrement scan line counter
	jnz	cbts11a1		; Branch if more scan lines to display
	jmp	short cbts13

cbts11b:
	assume	ds:MOUSE
	mov	ds,[SegmentBuffers]	; DS <- Screen buffer segement
	assume	ds:nothing

cbts11b1:
	mov	cl,dl			; CL <- width for one scan line
					; Reverse scan lines 1 & 2 for Ericsson

PatchCallflip_di	equ	$	; Kludge alert!!  Patch in call
					; instruction for Ericsson

	nop				; Space holder for call instruction
	nop				; Space holder for call instruction
	nop				; Space holder for call instruction
rep	movsb				; Copy a scan line
	add	si,bp			; Point to next buffer/cursor data
					; Reverse scan lines 1 & 2 for Ericsson

PatchCallreflip_di	equ	$	; Kludge alert!!  Patch in call
					; instruction for Ericsson

	nop				; Space holder for call instruction
	nop				; Space holder for call instruction
	nop				; Space holder for call instruction
	add	di,ax			; Point to next display scan line
	push	ds			; Save DS
	mov	ds,bx			; Restore DS to mouse
	assume	ds:mouse
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	@F			;  Yes - Don't worry about screen size
	cmp	di,[screen_size]	; Going back to even scan line?
	jb	@F			;  No - just did even scan line
	sub	di,[screen_size]	; Adjust for odd to even scan line

@@:
	pop	ds			; Restore DS to [SegmentBuffers]
	assume	ds:nothing
	dec	dh			; Decrement scan line counter
	jnz	cbts11b1		; Branch if more scan lines to display

cbts13:
	mov	ds,bx			; Restore DS to mouse
	assume	ds:mouse

cbts14:
	ret				; That's all folks!!!!!!!!!!!!!

	page
;-----------------------------------------------------------------------------
;
; erase_old_cursor
;
; The old cursor is erased from the screen, and the screen buffer is updated
; as needed.  This may be performed in a couple of different ways:
;
;	If a cursor isn't drawn on the screen, the screen buffer is filled
;	from the screen in preparation for the forthcoming draw.
;
;	If a cursor is drawn on the screen and the new and old cursors will
;	fit within the same screen buffer, the screen buffer is filled from
;	the screen and the old cursor is removed from the screen buffer by
;	writing over it with the save buffer.
;
;	If a cursor is drawn on the screen and the new and old cursors will
;	NOT fit within the same screen buffer, the old cursor is removed
;	from the screen by writing over it with the save buffer, and then the
;	screen buffer is filled from the screen in preparation for the
;	forthcoming draw.
;
; Entry: None
;
; Exit:  None
;
; Alters: All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

erase_old_cursor	proc	near

	call	compute_buffer_xy	; See if old and new cursors will fit
					; in the buffer
	xor	ax,ax
	mov	bx,offset MOUSE:fOldValid	; code:bx -> fOldValid
	cmp	mouse:[bx],al 		; Is old image invalid?
	jz	@F			;  YES - just read new area into
					;        screen buffer
	mov	mouse:[bx],al 		; Mark old saved cursor as invalid
	or	bp,bp			; If bp = 0, both cursors will fit
	jz	eoc2			;  into the same buffer

;
; Both cursors will NOT fit within the screen buffer.  Restore the area under
; the cursor, and refill the screen buffer based on the new cursor (x,y).
;
	cmp	[fVideo7],al		; VIDEO7 present? (AL=FALSE)
	je	NotV7eoc1		;  No - Do normal Erasing
	call	ccts1			; Restore what was under the cursor
	assume	es:nothing
	jmp	short @F

NotV7eoc1:
	call	copySaveToScreen	; Restore what was under the cursor
	assume	es:nothing
	call	compute_buffer_xy	; See if old and new cursors will fit
					; in the buffer

@@:
	cmp	[videoMode],GeniusVHRMode ; MDS VHR Genius display mode?
	jne	@F			  ;  No - skip
	mov	ax,[x_buffer]		; Get X coordinate
	mov	si,[y_buffer]		; Get Y coordinate
	call	compute_screen_pointer	; SI = pointer to (AX, SI) on screen
	mov	[screen_pointer],si	; Save screen pointer

@@:
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - Use old Procedure
	jmp	cstb1			; Copy from screen to screen buffer

@@:
	jmp	copyScreenToBuffer 	; Copy from screen to screen buffer

;
; Both cursors can be contained within the screen buffer.  Reread the
; information from the screen based on the new cursor (x,y) into the screen
; buffer and remove the old cursor from the screen buffer.
;

eoc2:
	cmp	[videoMode],GeniusVHRMode ; MDS VHR Genius display mode?
	jne	@F	 		  ;  No - skip
	mov	ax,[x_buffer]		; Get X coordinate
	mov	si,[y_buffer]		; Get Y coordinate
	call	compute_screen_pointer	; SI = pointer to (AX, SI) on screen
	mov	[screen_pointer],si	; Save screen pointer

@@:
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - Use old Procedure
	call	cstb1			; Read screen into screen buffer
	jmp	short cctb1		; Drop into next routine

@@:
	call	copyScreenToBuffer	; Read screen into screen buffer
	assume	es:nothing

if2	; Pass 2 of the assembler
.ERRNZ		($ - copySaveToBuffer)	; Drop into copySaveToBuffer
endif	; Pass 2 of the assembler

					; Remove cursor from screen buffer

erase_old_cursor	endp

;-----------------------------------------------------------------------------
;
; copySaveToBuffer -- The screen saved in cursor_buffer is restored to the 
;		      screen.
;
; Entry: CS:DI	buffer location
; 	 AX	upper left x
; 	 SI	upper left y
;
; Exit:  None
;
; Alters: AX, SI
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

copySaveToBuffer	proc	near

	cmp	[fEgaOddEven],false	 ; Check for mode f or 10
	je	cctb1			 ; Branch if not mode f or 10
	mov	di,offset mouse:OffsetSaveArea
	mov	si,offset mouse:OffsetBuffer
	mov	word ptr mouse:[di],offset MOUSE:old_screen  ; Set up for even bytes
	mov	word ptr mouse:[si],offset MOUSE:screen_buffer ; Set up for even bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	word ptr mouse:[di],offset MOUSE:v7_old_screen  ; Set up for even bytes
	mov	word ptr mouse:[si],offset MOUSE:v7_screen_buffer ; Set up for even bytes

@@:
	call	cctb1				    ; Do planes 0 & 1
	assume	es:nothing
	mov	di,offset mouse:OffsetSaveArea
	mov	si,offset mouse:OffsetBuffer
	mov	word ptr mouse:[di],offset MOUSE:old_screen_2  ; Set up for odd bytes
	mov	word ptr mouse:[si],offset MOUSE:screen_buffer_2 ; Set up for odd bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	word ptr mouse:[di],offset MOUSE:v7_old_screen_2  ; Set up for odd bytes
	mov	word ptr mouse:[si],offset MOUSE:v7_screen_buffer_2 ; Set up for odd bytes

@@:

if2	; Pass 2 of the assembler
.ERRNZ		($ - cctb1)		; Drop into cctb1
endif	; Pass 2 of the assembler

copySaveToBuffer	endp

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

cctb1	proc	near			; (Standard VIDEO7 Entry Point)

	mov	di,[OffsetSaveArea]	; DI = pointer to save area
	mov	ax,[old_x_cell]		; Get save width
	mov	si,[old_y_cell]		; Get save height

;
; Copy from the cursor buffer at DI to the screen buffer.
; (AX,SI) is the screen co-ordinate of the upper left bit
;

	call	mapxy			; SI = pointer into screen buffer
	xchg	si,di			; DI = screen buffer ptr, SI = save area
	mov	bp,ds
	mov	es,[SegmentBuffers]	; Set up ES, DS
	assume	es:nothing
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	@F			;  Yes - Call VGAMove3
	cmp	[videoMode],Mode13H	; VGA mode 13?
	jne	cctb2b			;  No - not byte/pixel

@@:
	mov	ds,[SegmentBuffers]
	assume	ds:nothing

@@:
	call	VgaMove3		; Move a scan line of cursor
	add	di,ax			; Next screen buffer location
	loop	@B			; Move each scan line
	jmp	short @F

cctb2b:
	assume	ds:MOUSE
	mov	ds,[SegmentBuffers]
	assume	ds:nothing

cctb2b1:
	call	move3			; Move a scan line of cursor
	add	di,ax			; Next screen buffer location
	loop	cctb2b1			; Move each scan line

@@:
	mov	ds,bp			; Restore Data Segment
	assume	ds:mouse
	ret

cctb1	endp

	page
;-----------------------------------------------------------------------------
;
; copyScreenToBuffer -- The contents of the given region of the screen where 
;			the cursor is/will go are copied into the screen buffer.
;
; Entry: [screen_pointer] = offset of source in display memory
;	 [bufht]	  = # of scan lines to transfer
;
; Exit:  None
;
; Alters: All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

TocstbE:			; !!!???!!! why here
	jmp	cstbE

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

copyScreenToBuffer	proc	near

	cmp	[videoMode],EricssonMode ; Check for Ericsson mode
	je	TocstbE 		 ; Branch if Ericsson mode
	cmp	[fEgaOddEven],false	 ; Check for mode f or 10
	je	cstb1			 ; Branch if not mode f or 10
	call	enable_read_maps_0_and_1 ; Enable even byte masks
	mov	[OffsetBuffer],offset MOUSE:screen_buffer ; Set up for even bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	[OffsetBuffer],offset MOUSE:v7_screen_buffer ; Set up for even bytes

@@:
	call	cstb1				    ; Do planes 0 & 1
	assume	es:nothing
	call	enable_read_maps_2_and_3	      ; Enable odd byte masks
	mov	[OffsetBuffer],offset MOUSE:screen_buffer_2 ; Set up for odd bytes
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	[OffsetBuffer],offset MOUSE:v7_screen_buffer_2 ; Set up for even bytes

@@:

if2	; Pass 2 of the assembler
.ERRNZ		($ - cstb1)		; Drop into cstb1
endif	; Pass 2 of the assembler

copyScreenToBuffer	endp

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

cstb1	proc	near			; (Standard VIDEO7 Entry Point)

	mov	di,[OffsetBuffer]	; DI = Screen buffer address
	mov	cx,[bufht]		; CX = # of scan lines in screen buffer
	mov	bx,[screen_size]	; BX = # of bytes in screen
	mov	dx,bx			; DX = # of bytes in screen
	mov	ax,[curwd]		; AX = Cursor width in bytes
	inc	ax			; AX = Screen buffer width in bytes
	inc	ax
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	V7cstb1shift		;  Yes - Shift for sure
	cmp	[videoMode],Mode13H	; VGA 320x200 mode?
	jne	@F			;  No - not byte/pixel

V7cstb1shift:
	shl	ax,1			; * 8 for # of screen bytes
	shl	ax,1
	shl	ax,1

@@:
	sub	dx,ax			; DX <- Start of last possible full
					; save width on screen
	neg	ax			; AX <- The byte offset from the addr
	add	ax,[OddEven]		; of the last byte of display memory
					; to save on 1 scan line to the 1st
					; byte to save on the next scan line
	mov	es,[SegmentBuffers]	; Set ES:SI pointing to the
	assume	es:nothing
;	cmp	[videoMode],GeniusVHRMode ; MDS VHR?
;	jne	@F			; No - skip
;	mov	ds,[Screen_seg]
;	assume	ds:nothing
;
;@@:
	mov	bp,ds			; Save Data Segment
	cmp	[videoMode],GeniusVHRMode ; MDS VHR?
	je	cstbV1			  ;  Yes - skip
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - keep going
	mov	dl,cl			; # of scan lines in screen buffer

copy_screen_to_buffer_10:
	mov	cx,[curwd]		; Get cursor width
	mov	bx,cx
	lds	si,dword ptr [screen_pointer] ; 1st byte of display memory
					      ;  to be copied to the buffer
	assume	ds:nothing

copy_screen_10:
	mov	cx,bx			; Get cursor width
	add	cx,maxbufwd - maxcurwd	; CX = Buffer width in bytes
	shl	cx,1			; * 8 for # of screen bytes
	shl	cx,1
	shl	cx,1

rep	movsb				; Move a scan line to buffer

	add	si,ax			; Add offset to 1st byte in next scan line
	dec	dl			; Decrement scan line count
	jne	copy_screen_10		; Jif more scan lines
	jmp	short cstb3		; Skip Non Video7 Stuff

@@:
	assume	ds:MOUSE
	cmp	[videoMode],Mode13H	; VGA 320x200 mode?
	jne	cstb2b			;  No - not byte/pixel
	lds	si,dword ptr [screen_pointer] ; 1st byte of display memory
					      ;  to be copied to the buffer
	assume	ds:nothing

@@:
	call	VgaMove5		; Move a scan line to buffer
	add	si,ax			; Add offset to 1st byte in next scan
					;  line to save
	loop	@B			; Loop - do each scan line
	jmp	short cstb3

cstb2b:
	assume	ds:MOUSE
	lds	si,dword ptr [screen_pointer] ; 1st byte of display memory
					      ;  to be copied to the buffer
	assume	ds:nothing

cstb2b1:
	call	move5			; Copy a scan line to the buffer
	add	si,ax			; Add offset to 1st byte in next scan
					; line to save
	cmp	si,dx			; If even scan line next,
	jb	@F			; Adjust increment for odd/even
	sub	si,bx			; Scan line scheme

@@:
	loop	cstb2b1			; Do another scan line
	jmp	short cstb3

cstbV1:
	assume	ds:MOUSE
	lds	si,dword ptr [screen_pointer] ; 1st byte of display memory
					      ;  to be copied to the buffer
	assume	ds:nothing

cstbV11:
	call	move5			; Copy a scan line to the buffer
	add	si,ax			; Add offset to 1st byte in next scan
					; line to save
	jc	@F			; Check for top or buttom part of the
	cmp	si,0ffdbh		;  memory in MDS Genius card
	jbe	cstbV3

@@:
	push	ax
	mov	ax,EGA_TEXT_SEG2	; Memory in MDS Genius card
	mov	ds,ax			; DS = EGA Memory in MDS Genius card
	assume	ds:nothing
	pop	ax

cstbV3:
	loop	cstbV11			; Do another scan line

cstb3:
	mov	ds,bp			; Restore Data Segment
	assume	ds:mouse
	ret				; Done

cstbE:
	mov	ax,2000h - 2
	sub	ax,[curwd]
	mov	cx,[bufht]		; CX = Buffer height
	mov	di,[OffsetBuffer]	; DI = Screen buffer address
	mov	dx,[y_buffer]		; DX <- Starting scan line number
	or	dx,dx
	jns	cstbE1			; Branch if not negative start
	add	cx,dx			; Don't save non-existant scan lines
	jng	cstbE3

@@:
	add	di,[curwd]		; Skip non-existant scan lines
	inc	di
	inc	di
	inc	dx			; Loop until DX = 0
	jnz	@B

cstbE1:
	xor	bx,bx			; Zero -x adjustment
	mov	dx,[x_buffer]
	sar	dx,1
	jns	@F			; Branch if no adjustment needed
	sar	dx,1
	sar	dx,1
	sub	bx,dx			; BX = correction for -x coordinates

@@:
	mov	bp,ds			; Save DS
	mov	es,[SegmentBuffers]	; Set ES:SI pointing to the
	assume	es:nothing
	lds	si,dword ptr [screen_pointer] ; 1st byte of display memory
	assume	ds:nothing

cstbE1b:

PatchCallflip_si	equ	$	; Kludge alert!!  Patch in call
					; instruction for Ericsson

	nop				; Space holder for call instruction
	nop				; Space holder for call instruction
	nop				; Space holder for call instruction
	call	move5			; Copy a scan line to the buffer

PatchCallreflip_si	equ	$	; Kludge alert!!  Patch in call
					; instruction for Ericsson

	nop				; Space holder for call instruction
	nop				; Space holder for call instruction
	nop				; Space holder for call instruction
	add	si,ax			; Add offset to 1st byte in next scan
					; line to save
	mov	dx,bx			; If correction + address negative
	add	dx,si			; Then wrap
	jns	@F
	add	si,8000H + 80		; Wrap!!!

@@:
	loop	cstbE1b			; Do another scan line

cstbE3:
	mov	ds,bp			; DS = Data Segment
	assume	ds:mouse
	ret	

cstb1	endp

;-----------------------------------------------------------------------------
;
; move5, move3 -- Move a scan line
;
; Entry: SI = source
;	 DI = destination
;
; Exit:  None
;
; Alters: DI, SI
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:nothing, es:nothing, ss:nothing

move5	proc	near

	movsb
	movsb

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:nothing, es:nothing, ss:nothing

move3	proc	near

	push	ds
	mov	ds,bp
	assume	ds:mouse
	cmp	[cExtraMovs],1		; Do the extra moves?
	pop	ds
	assume	ds:nothing
	jbe	@F			; No - skip
	movsb
	movsb

@@:
	movsb
	movsb
	movsb
	ret

move3	endp

move5	endp

;-----------------------------------------------------------------------------
;
; compute_buffer_xy -- Compute the old and new cursors within the local buffer.
;
; Entry: None
;
; Exit:  None
;
; Alters: AX, BX, CX, BP, DI, SI
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

compute_buffer_xy	proc	near

	mov	di,offset mouse:y_cell
	xor	bp,bp			; BP flag says it moved a little
	cmp	[fOldValid],false	; Is old cursor position valid?
	je	fm3			;  No - skip
	mov	ax,[x_cell]		; Get new cursor X position
	mov	bx,[old_x_cell] 	; Get old cursor X position
	cmp	ax,bx			; Put Min(AX, BX) in BX
	jge	@F
	xchg	ax,bx			; BX = Minimum

@@:
	cmp	[videoMode],Mode13H	; VGA 320x200 mode?
	jne	@F			;  No - not byte/pixel mode
	sub	ax,bx			; Compute difference in position
	cmp	ax,16			; !!!??!!! magic number?
	jmp	short fm1b

@@:
	and	bl,11111000b		; Ignore low bits
	sub	ax,bx			; Compute difference in position
	cmp	ax,24			; !!!???!!! magic number?

fm1b:
	jge	fm3			; No - Jumped to far
	mov	[x_buffer],bx		; Save minimum X
	mov	ax,mouse:[di]		; Get new cursor Y position
	mov	bx,[old_y_cell] 	; Get old cursor Y position
	sub	ax,bx			; Put Min(AX, BX) in BX
	jge	@F
	neg	ax
	mov	bx,mouse:[di]		; Put MIN in BX

@@:
	mov	si,[MaxBufHeight]
	sub	si,maxcurht
	cmp	ax,si
	jle	fm4

fm3:
	mov	ax,[x_cell]		; Get cursor position X
	and	al,0f8h			; Ignore low bits
	mov	[x_buffer],ax		; Save position X
	mov	ax,mouse:[di]		; Get cursor position Y
	mov	[y_buffer],ax		; Save position Y
	xor	ax,ax
	not	bp			; It moved a lot
	jmp	short @F

fm4:
	mov	[y_buffer],bx		; Save minimum Y

@@:
ifdef	LCD
	add	ax,[curht]		; Calc. buffer height
else	; NOT LCD
	add	ax,maxcurht		; Calc. buffer height
endif	; NOT LCD

	mov	[bufht],ax
	mov	ax,[x_buffer]		; Get pointer screen
	mov	si,[y_buffer]
	call	compute_screen_pointer	; SI = pointer to (AX, SI) on screen
	mov	[screen_pointer],si	; Save screen pointer

CSDDone:				; Mind if we use your ret?  Thanks.
	ret

compute_buffer_xy	endp

;-----------------------------------------------------------------------------
;
; compute_screen_pointer - Compute screen address of point (AX,SI)
;
; Entry: AX = X coordinate (column)
;	 SI = Y coordinate (row)
;
; Exit:  SI = screen pointer
;
; Alters: AX, BX, CX
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

compute_screen_pointer	proc	near

	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - Continue
	xchg	ax,si			;  Yes - Swap row and column numbers
	imul	[bytes_per_line]	; Convert row to byte count
	jmp	short V7cspDone		; Go add in column offset

@@:
	mov	bx,si			; Save y coordinate in BX
	xchg	ax,si			; AX = y coordinate / SI = x coordinate
	cmp	[videoMode],Mode13H	; VGA 320x200 mode?
	je	@F			; Branch if byte/pixel
	sar	si,1			; Compute x offset (convert bits
					; to bytes)
	sar	si,1
	sar	si,1
	cmp	[videoMode],EricssonMode ; Ericsson display mode?
	jne	@F			; Branch if not Ericsson
	or	ax,ax			; Check for negative scan line
	js	CSDDone			; Branch if negative
					; (Return x offset for first line)

@@:
	and	bl,[bank_mask]		; !!!???!!! what?
	xor	bh,bh
	ror	bx,1
	ror	bx,1
	ror	bx,1
	mov	cl,[bank_shift]
	sar	ax,cl
	imul	[bytes_per_line]	; convert row to byte count
	cmp	[videoMode],GeniusVHRMode ; MDS Genius display mode?
	jne	@F			  ;  No - skip
	mov	[Screen_seg],EGA_GRAF_SEG ; Assume the screen segment
	or	dx,dx			; Check for carry on the multiply
	jz	@F			; DX=0=top,	DX=1=buttom

;
;  Set the correct screen segment
;

	mov	byte ptr [Screen_seg][1],(EGA_TEXT_SEG2 SHR 8)

@@:
	add	ax,bx

V7cspDone:
	add	si,ax			; Add column offset to pointer
	ret

compute_screen_pointer	endp

	page
;-----------------------------------------------------------------------------
;
; GetTextAddr
;
; If the active page # is 0 the starting offset stored in the bios data
; segment is used to determine the starting display offset.  If the active
; page # isn't 0, it is assumed that the value of screen_seg has been
; adjusted for the active page #, so the starting display offset is set to 0.
; The preceeding was done for compatibility with previous versions of the
; mouse driver.  The value added to the starting offset is calculated as:
;
;	(((y_cursor / chary) * bytes_per_line) + (x_cursor / charx)) * 2
;
; Note: the "* 2" above is due to the fact that for text modes bytes_per_line
;       is really character per line & there are always 2 bytes per character.
;
;
; Entry:
;	AX = [y_cursor]
;	BX = [x_cursor]
;
; Exit:
;	ES:DI = offset of character pointed to by (BX,AX) on text screen
;
; Alters:
;	ax, dx
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetTextAddr	proc	near

	div	[chary]			; AX = (y_cursor / chary)
	mul	byte ptr [bytes_per_line] ; * bytes_per_line
	mov	di,ax			; DI <- ax
	mov	ax,bx			; AX <- x_cursor
	div	[charx]			; AX <- (x_cursor / charx)
	add	di,ax			; DI = character offset
	shl	di,1			; DI = byte offset

ifdef	Arabic					;NOTE: A-DOS is doing ALL the vpage manip.
	cmp	[bconactive],FALSE		; A-DOS already active
	jz	get_t9				;  no, so jump over display manip.
        cmp     [ArabicOn],FALSE
        jz      get_t9
	push	bp				; preserve BP
	les	bp,MOUSE:VidData_ptr		; ES:BP Points to A-DOS video data
	add	di,es:[bp].PhysicalPageOfs	; add physical page offset to DI
	cmp	[fText],0			; S/W cursor ?
	jz	get_t5				; Yes, so don't add HGC special offset.
	add	di,es:[bp].HGC_HW_MouseOfs	; add cursor offset (for Hercules) to DI
get_t5:
	pop	bp				; restore BP
	add	di,[crt_page_off]		;  yes, so manipulate the text address
	mov	es,[page_0_seg] 		; es <- base display memory segment
	ret					; overwrite the "ret" (regs are ready !)
get_t9:
endif	; Arabic

	xor	ax,ax
	mov	es,ax			; ES <- bios data segment
	assume	es:abs0
	cmp	[active_page],ax	; Active page = 0?
	jne	@F			; Branch if active page <> 0
	add	di,[crt_start]		; Add bios display memory
					; offset to char's offset

@@:
	mov	es,[screen_seg]		; ES <- Display memory segment
	assume	es:nothing
	ret

GetTextAddr	endp

	page

;-----------------------------------------------------------------------
; normal_x  --  Clip the X coordinate to the edges of the virtual
;		screen.
;
; Entry: AX = Unclipped X coordinate
;
; Exit:	 AX = X coordinate clipped between virtual_x_min, virtual_x_max
;
; Alters:	DI, SI
;-----------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

normal_x	proc	near

	mov	si,[virtual_x_min]	; Get minimum X coordinate
	mov	di,[virtual_x_max]	; Get maximum X coordinate
	jmp	short normalize		; Clip AX

normal_x	endp

;-----------------------------------------------------------------------
; normal_y  --  Clip the Y coordinate to the edges of the virtual
;		screen.
;
; Entry: AX = Unclipped Y coordinate
;
; Exit:	 AX = Y coordinate clipped between virtual_y_min, virtual_y_max
;
; Alters:	DI, SI
;-----------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

normal_y	proc	near

	mov	si,[virtual_y_min]	; Get minimum Y coordinate
	mov	di,[virtual_y_max]	; Get maximum Y coordinate
	jmp	short normalize		; Clip AX

normal_y	endp

;-----------------------------------------------------------------------
; normx		Clip the X coordinate to the 'sticky' boundarys of the
;		virtual screen.
;
; This weirdness is to give some hysterisis when the guy bangs up
; against a wall someone set up.  If the guy hits the wall hard
; he has to move the mouse a bit extra to get it to move away
;
; Entry: AX = Unclipped X coordinate
;
; Exit:	 AX = X coordinate clipped between (virtual_x_min - EDGE_STICKYNESS)
;	      and (virtual_x_max + EDGE_STICKYNESS)
;
; Alters:	DI, SI
;-----------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

normx	proc	near

	mov	si,[virtual_x_min]	; Get minimum X coordinate
	mov	di,[virtual_x_max]	; Get maximum X coordinate
	sub	si,EDGE_STICKYNESS	; Adjust min and max by stickyness
	add	di,EDGE_STICKYNESS
	jmp	short normalize		; Clip AX

normx	endp

;-----------------------------------------------------------------------
; normy		Clip the Y coordinate to the 'sticky' boundarys of the
;		virtual screen.
;
; This weirdness is to give some hysterisis when the guy bangs up
; against a wall someone set up.  If the guy hits the wall hard
; he has to move the mouse a bit extra to get it to move away
;
; Entry: AX = Unclipped Y coordinate
;
; Exit:	 AX = Y coordinate clipped between (virtual_y_min - EDGE_STICKYNESS)
;	      and (virtual_y_max + EDGE_STICKYNESS)
;
; Alters:	DI, SI
;-----------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

normy	proc	near

	mov	si,[virtual_y_min]	; Get minimum Y coordinate
	mov	di,[virtual_y_max]	; Get maximum Y coordinate
	sub	si,EDGE_STICKYNESS	; Adjust min and max by stickyness
	add	di,EDGE_STICKYNESS
					; Clip AX

if2	; Pass 2 of the assembler
.ERRNZ		($ - normalize)		; Drop into normalize
endif	; Pass 2 of the assembler

normy	endp

;-----------------------------------------------------------------------
; Normalize -- Clip the coordinate passed in AX to the boundary values
;	       in DI, SI
;
; Entry: AX = Unclipped coordinate value
;	 DI = Maximum boundary value
;	 SI = Minimum boundary value
;
; Exit:	 AX = Clipped coordinate
;
; Alters:  SI
;-----------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

normalize	proc	near

	cmp	ax,si			; Is AX less than Minimum?
	jl	@F			;  Yes - set AX to minimum
	mov	si,di
	cmp	ax,si			; Is AX greater than Maximum?
	jle	ret24			;  No - AX is OK
					;  Yes - set AX to maximum
@@:
	mov	ax,si			; Reset AX to appropriate boundary

ret24:
	ret

normalize	endp

;-----------------------------------------------------------------------
; check_region -- Check to see if cursor is inside the conditional OFF region
;
; Entry: AX = X minimum for cursor
;	 BX = Y minumum for cursor
;	 CX = X maximum for cursor
;	 DX = Y minumum for cursor
;
; Exit:	 AX = Clipped coordinate
;
; Alters:	 
;-----------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

check_region	proc	near

	cmp	[fConditionalOff],FALSE	; Is conditional off region defined?
	je	@F			;  No - done
	cmp	cx,[reg_miny]		; Outside top boundary?
	jl	@F			;  Yes - done
	cmp	ax,[reg_maxy]		; Outside bottom boundary?
	jg	@F			;  Yes - done
	cmp	dx,[reg_minx]		; Outside left boundary?
	jl	@F			;  Yes - done
	cmp	bx,[reg_maxx]		; Outside right boundary?
	jg	@F			;  Yes - done

ifndef	LCD
	dec	[fCursor]
endif	; NOT LCD

	stc				; Mouse should be turned off
	ret

@@:
	clc				; Mouse should be left on

SSReturn:				; Mind if we use your ret?  Thanks.
	ret

check_region	endp


	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SaveRestoreState	proc	near

	cmp	[CardType],CTEga	; Are we on an EGA/VGA?
	jne	SSReturn		; No - skip

;
; Super kludge !!
;
; Mark this spot as the beginning of EGA/VGA specific code
;	This way, other video cards don't pay the space penalty
;	for EGA/VGA
;

EgaCodeStart	equ	$		; Start of code actually used
					; by EGA/VGA

	or	al,al			; Is it SaveState?
	jz	@F			; Yes - skip
	jmp	RestoreState

@@:

if2	; Pass 2 of the assembler
.errnz		($ - SaveState)		; Drop into SaveState
endif	; Pass 2 of the assembler

SaveRestoreState	endp

;-----------------------------------------------------------------------------
;
; SaveState -- Saves the hardware registers and the latches of the ega and 
;	       vga boards.
;
; Entry: AL = FALSE
;
; Exit:	 None
;
; Alters: AX, BX, CX, DX, DI
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SaveState	proc	near

;
; Save all the EGA/VGA registers
;

	cmp	[fEgaMode],al
	je	SSReturn		; Bug out if not EGA/VGA specific mode
	cmp	[fVideo7],al		; Bug out if on a VIDEO7 Board
	jne	SSReturn
	mov	di,offset MOUSE:SaveStateIndex ; code:DI -> SaveStateIndex
	inc	byte ptr mouse:[di]	; Count 1 more call
	cmp	byte ptr mouse:[di],EgaSaveRecursionLimit
					; Have we reached recursion limit?
	ja	SSReturn		; Yes - skip

;
; Save the EGA/VGA registers
;

	push	es			; Save environment
	mov	ax,ds
	mov	es,ax			; Use es to point at our segment
	assume	es:mouse
.errnz	(SIZE EgaSaveStruc) - 10	; Need to know for quick multiply
	xor	ah,ah			; No high byte
	mov	al,mouse:[di]		; Get current index value
	dec	ax			; 0 based
	shl	ax,1			; * 2
	mov	di,ax
	shl	ax,1			; * 4
	shl	ax,1			; * 8
	add	di,ax			; * 10
	add	di,offset MOUSE:EgaSaveState
	mov	ah,ReadRegNum		; Read one register
	mov	bx,2			; Map Mask register
	mov	dx,08h			;  of Sequencer
	inc	[fInMouseCode]		; Indicate we're leaving
	int	10h
	mov	mouse:[di].EgaSaveMapMask,bl ; Save Map Mask register value
	inc	ah			; (AH = WriteRegNum)
;	mov	ah,WriteRegNum		; Write to a register
	mov	bx,0f02h		; Map Mask register
;	mov	dx,08h			; Sequencer (Still 08h from above)
	int	10h			; Enable all maps (0-3)
	inc	ah			; (AH = ReadRegisterRange)
;	mov	ah,ReadRegisterRange	; Read a range of registers
.errnz	EgaGrphxSave			; Make sure it's at start of structure
	mov	bx,di			; = offset EgaSaveState[SaveStateIndex]
	mov	cx,9			; Read registers 0-8
	mov	dx,10h			;  from Graphics controller
	int	10h			; Save old values
	inc	ah			; (AH = WriteRegisterRange)
;	mov	ah,WriteRegisterRange	; Write a range of registers
	mov	bx,offset MOUSE:EgaGrphxSet + 7
	mov	cx,0702h		; Write to regs 7 and 8
;	mov	dx,10h			; (Not destroyed)
	int	10h			; Set the registers up

;
; Save the EGA/VGA latches into vram, past visible memory
;

SaveLatches:
	cmp	[fText],false		; Text mode?
	jne	@F			;  Yes - skip
	mov	bx,[latch_loc]
	mov	cx,ds			; Save data segment
	mov	dx,egamem
	mov	ds,dx
	assume	ds:egamem
	mov	ax,(MR_SET shl 8) or GRAF_MODE_REG ; Set mode register 
					; to writethrough (mode 1)
	mov	dx,EGA_BASE or GRAF_CONT ; Set the port
	OutWord
	mov	egamem:[bx],al		; Actually write to vram and store
					; latches at offset latch_loc
	mov	ds,cx			; DS = Code segment
	assume	ds:mouse

;
; Now set up registers and fix damage done by EGA latch code above
;	as a side effect
;

@@:
	mov	bx,offset MOUSE:EgaGrphxSet
	mov	cx,6			; Write registers 0 - 5
	mov	ah,WriteRegisterRange	; Write a register range
	mov	dx,10h			;  of Graphics Controller
	int	10h			; Set the registers up
	dec	[fInMouseCode]		; Indicate we're executing

;
; Go home
;

SaveStateDone:
	pop	es			; Restore environment
	assume	es:nothing

RSReturn:				; Mind if we use your ret?  Thanks.
	ret

SaveState	endp

;-----------------------------------------------------------------------------
;
; RestoreState -- Restores the hardware registers and the latches of the 
;		  ega and vga boards as they were when SaveState was last
;		  called.
;
;		  The following registers are restored:
;
;			Sequencer Register  - Map Mask		(index 2)
;			Graphics Controller - Set/Reset		(index 0)
;					      Enable Set/Reset	(index 1)
;					      Color Compare	(index 2)
;					      Data Rotate	(index 3)
;					      Read Map Select	(index 4)
;					      Mode Register	(index 5)
;					      Color Don't Care	(index 7)
;					      Bit Mask		(index 8)
;					      
; Entry:  None
;
; Exit:   DS, ES = Code Segment
;
; Alters:  All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

RestoreState	proc	near

	xor	ax,ax			; AL = FALSE, AH = DR_SET
	cmp	[fEgaMode],al
	je	RSReturn		; Exit if not EGA mode
	cmp	[fVideo7],al		; Bug out if on a VIDEO7 Board
	jne	RSReturn
	mov	di,offset MOUSE:SaveStateIndex ; code:DI -> SaveStateIndex
	dec	byte ptr mouse:[di]	; Count 1 less call
	cmp	byte ptr mouse:[di],EgaSaveRecursionLimit
					; Have we reached recursion limit?
	jae	RSReturn		;  Yes - skip

;
; Restore the EGA/VGA latches by taking the byte at latch_loc in all planes
; and writing it directly to the latches in passthrough mode.
;

	mov	cx,ds			; Save Data Segment
	cmp	[fText],al		; Text mode?
	jne	@F			; Yes - skip
	mov	bx,[latch_loc]
	mov	dx,egamem		; DS = EGA memory
	mov	ds,dx
	assume	ds:egamem
	mov	dx,EGA_BASE + GRAF_ADDR	; Setup for writethrough mode
;	mov	ax,(DR_SET shl 8) or GRAF_DATA_ROT
.errnz	DR_SET
	mov	al,GRAF_DATA_ROT	; AH = DR_SET from above
	OutWord
	mov	ax,(0ffh shl 8) or GRAF_BIT_MASK ; Don't mask any bits
	IODelay
	OutWord
					; DH is already EGA_BASE
	mov	dl,SEQ_ADDR		; Enable all planes, set seq addr reg
	mov 	ax,(MM_ALL shl 8) or SEQ_MAP_MASK ; to point to map mask reg
	IODelay
	OutWord
	mov	al,egamem:[bx]		; Actually do the read from vram 
					; to restore the latch data

	mov	ds,cx			; Restore DS from CX
	assume	ds:mouse

;
; Restore the EGA/VGA registers
;

@@:
	push	es			; Save environment

	mov	es,cx			; ES = DS
	assume	es:mouse

.errnz	(SIZE EgaSaveStruc) - 10	; Need to know for quick multiply
	xor	ah,ah			; No high byte
	mov	al,mouse:[di]		; Get current index value
	shl	ax,1			; * 2
	mov	di,ax
	shl	ax,1			; * 4
	shl	ax,1			; * 8
	add	di,ax			; * 10
	add	di,offset MOUSE:EgaSaveState	; DI = pointer into EgaSaveState struct
	mov	bh,mouse:[di].EgaSaveMapMask ; Get value to write
	mov	bl,2			; Port #2
	mov	ah,WriteRegNum		; Write one register
	mov	dx,8h			; Write to the Sequencer
	inc	[fInMouseCode]		; Indicate we're leaving
	int	10h			; Write BH to Map Mask port in Sequencer
	mov	ah,WriteRegisterRange	; Write a range of registers
.errnz	EgaGrphxSave			; Make sure it's at start of structure
	mov	bx,di			; = offset EgaSaveState[SaveStateIndex]
	mov	cx,6			; Write registers 0-5
	mov	dx,10h			; Write to Graphx Controller
	int	10h			; Write data at ES:BX to Graphx
					; Controller
;	mov	ah,WriteRegisterRange	; Write a range of registers
					; (Not destroyed)
	mov	bx,di
	add	bx,7			; Skip register 6 (Misc. port)
	mov	cx,0702h		; Write registers 7 and 8
	mov	dx,10h			; Write to Graphx Controller
	int	10h			; Write data at ES:BX to Graphx
					; Controller
	dec	[fInMouseCode]		; Indicate we're executing

;
; Go home
;

RestoreStateDone:
	pop	es			; Restore environment
	assume	es:nothing
	ret

RestoreState	endp

;-----------------------------------------------------------------------------
;
; EgaMove -- move cursor masks.
;
; Entry:  DS:SI = address of cursor masks definitions
;	  ES:DI = address of destination for cursor mask
;	  BX = XOR mask
;	  CX = cursor height
;
; Exit:   None
;
; Alters:   All
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:nothing, es:nothing, ss:nothing

EgaMove		proc	near

mc3:
	mov	dx,bp			; Get word count

@@:
	lodsw				; Get word of cursor mask
	xchg	ah,al			; Swap bytes
	xor	ax,bx			
	stosw				; Store word of cursor mask
	dec	dx
	jnz	@B			; Jif more words on this scan line
	xor	al,al
	stosb				; Store end of line marker
	loop	mc3			; Loop if more scan lines
	ret

EgaMove		endp

;-----------------------------------------------------------------------------
;
; VgaMove5, VgaMove3 -- Move a scan line
;
; Entry: SI = source
;	 DI = destination
;
; Exit:  None
;
; Alters: DI, SI
;
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:nothing, es:nothing, ss:nothing

VgaMove5	proc	near

	push	cx			; Save CX
	push	ds
	mov	ds,bp
	assume	ds:mouse
	mov	cx,[curwd]
	add	cx,maxbufwd - maxcurwd	; CX = buffer width in bytes
	jmp	short VgaMove

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:nothing, es:nothing, ss:nothing

VgaMove3	proc	near

	push	cx			; Save CX
	push	ds
	mov	ds,bp
	assume	ds:mouse
	mov	cx,[curwd]		; CX = cursor width in bytes

VgaMove:
	pop	ds
	assume	ds:nothing
	shl	cx,1			; * 8 for # of screen bytes
	shl	cx,1
	shl	cx,1
rep	movsb				; Move scan line
	pop	cx			; Restore CX
	ret

VgaMove3	endp

VgaMove5	endp

;-----------------------------------------------------------------------------
;
; EgaPut -- Put the cursor into the EGA 4-plane screen buffer.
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

EgaPut	proc	near

	mov	es,[SegmentBuffers]
	assume	es:nothing
	mov	dx,3ceh			; Graphx controller port
	mov	al,5h			; Write mode 1
	mov	ah,[EgaModeReg]
	and	ah,11111110b
	out	dx,ax			; Write to Mode Reg of Graphx Controller
	cmp	[fInverseCursor],FALSE
	jne	EgaPut4			; Jif inverse cursor
	mov	al,8
	out	dx,al			; Select Bit Mask reg of Graphx
					; Controller
	inc	dx

EgaPut1:
	push	bp			; Save BP

@@:
	lodsb				; Get byte from AND mask
	out	dx,al			; Write byte to Bit Mask reg
	mov	ah,es:[di]		; Latch the data
	mov	al,ds:[bx]		; Get byte from XOR mask
	stosb				; Put the result into the screen buffer
	lodsb				; Get byte for AND mask
	out	dx,al			; Write byte to Bit Mask reg
	mov	ah,es:[di]		; Latch the data
	mov	al,ds:[bx + 1]		; Get next byte from XOR mask
	stosb				; Put the result into the screen buffer
	inc	bx			; Move to next word in XOR mask
	inc	bx
	dec	bp			; Decrement cursor width
	jnz	@B			; Jif done the raster line
	pop	bp			; Reset cursor width
	lodsb				; Get end of line marker from AND mask
	out	dx,al			; Write byte to Bit Mask reg
	mov	ah,es:[di]		; Latch the data
	mov	al,ds:[bx]		; Get end of line marker from XOR mask
	stosb				; Put the result into the screen buffer
	inc	bx			; Move past end of line marker
	inc	di
	inc	di
	loop	EgaPut1			; Do each raster line of the cursor
	mov	al,0ffh			
	out	dx,al

EgaPut3:
	dec	dx			; DX = graphx controller
	mov	al,05h
	mov	ah,[EgaModeReg]		; Restore the register
	out	dx,ax
	ret

EgaPut4:
	mov	al,03h			; Select data rotate register
	out	dx,al
	inc	dx

EgaPut5:
	push	bp			; Save cursor width

@@:
	mov	al,08h			; AND data with latched data
	out	dx,al
	mov	al,es:[di]		; Latch the data
	lodsb				; Get byte from AND mask
	mov	es:[di],al		; Put the result into the screen buffer
	mov	al,18h			; XOR data with latched data
	out	dx,al
	mov	al,es:[di]		; Latch the data
	mov	al,ds:[bx]		; Get byte from XOR mask
	stosb				; Put the result into the screen buffer
	mov	al,08h			; AND data with latched data
	out	dx,al
	mov	al,es:[di]		; Latch the data
	lodsb				; Get byte from AND mask
	mov	es:[di],al		; Put the result into the screen buffer
	mov	al,18h			; XOR data with latched data
	out	dx,al
	mov	al,es:[di]		; Latch the data
	mov	al,ds:[bx].1		; Get byte from XOR mask
	stosb				; Put the result into the screen buffer
	inc	bx			; Move to next word in XOR mask
	inc	bx
	dec	bp			; Decrement cursor width
	jnz	@B			; Jif done the raster line
	pop	bp			; Reset cursor width
	mov	al,08h			; AND data with latched data
	out	dx,al
	mov	al,es:[di]		; Latch the data
	lodsb				; Get end of line marker from AND mask
	mov	es:[di],al		; Put the result into the screen buffer
	mov	al,18h			; XOR data with latched data
	out	dx,al
	mov	al,es:[di]		; Latch the data
	mov	al,ds:[bx]		; Get end of line marker from XOR mask
	stosb				; Put the result into the screen buffer
	inc	bx			; Move past end of line marker
	inc	di
	inc	di
	loop	EgaPut5			; Do each raster line of the cursor
	jmp	short EgaPut3		; Done

EgaPut	endp

;-----------------------------------------------------------------------------
;
; VgaPut -- Put the cursor into the screen buffer (used for display mode 13
;	    only)
;
;	    AND and XOR the cursor shape into the screen buffer
;
; Note: Also used exclusively for the Video7 Hardware Cursor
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

VgaPut	proc	near

	mov	es,[SegmentBuffers]	; ES <- Screen buffer segment
	assume	es:nothing

VgaPut1:
	mov	dx,[curwd]		; DX = cursor width in bytes

@@:
	push	bx			; Save XOR mask pointer
	mov	bh,ds:[bx]		; BX <- XOR mask pointer
	mov	bl,ds:[si]		; BL <- AND mask pointer
	mov	ah,8			; Doing 8 bytes at a time
	call	VgaPut3
	pop	bx			; Restore XOR mask pointer
	inc	bx			; Point to next XOR mask word
	inc	si			; Point to next AND mask word
	dec	dx			; Decrement remaining width counter
	jnz	@B			; Branch if more in current scan line
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - INCs are VIDEO7 specific
	inc	bx			; 4 byte width in mask table
	inc	si

@@:
	add	di,(maxbufwd - maxcurwd) * 8 ; Skip to next screen buffer
					; location
	loop	VgaPut1			; Loop until all scan lines done
	ret

VgaPut	endp

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

VgaPut3		proc	near

	mov	al,es:[di]		; AL <- Buffer byte
	shl	bl,1			; Carry <- AND mask bit
	jc	@F			; Branch if AND mask bit is 0
	xor	al,al			; AND with 0's is 0

@@:
	shl	bh,1			; Carry <- XOR mask bit
	jnc	@F
	xor	al,0fh			; XOR with 0fh for good color

@@:
	stosb				; Buffer byte <- AL & increment pointer
	dec	ah			; All 8 bits/bytes done?
	jne	VgaPut3			; Branch until all bits/bytes done
	ret

VgaPut3		endp

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

enable_all_write_maps	proc	near

	mov	ah,WriteRegNum		; Write one register
	mov	dx,08h			; Sequencer
	mov	bx,0f02h		; f -> map mask register (offset 2)
	inc	[fInMouseCode]		; Indicate we're leaving
	int	10h			; Do it!
	dec	[fInMouseCode]		; Indicate we're executing

enable_all_write_maps_done:
	ret

enable_all_write_maps	endp

;-----------------------------------------------------------------------------
;
; enable_write_maps_0_and_1, enable_write_maps_2_and_3, enable_all_write_maps
; enable_read_maps_0_and_1, enable_read_maps_2_and_3
;
; Setup the EGA/VGA map mask registers as appropriate
;
; Entry: None
;
; Exit:  None
;
; Alters: AX, BX, DX
; 
;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

enable_write_maps_0_and_1	proc	near

	mov	ah,WriteRegNum		; Write one register
	mov	dx,08h			; Sequencer
	mov	bx,0302h		; 3 -> map mask register (offset 2)
	jmp	short enable_maps_common

enable_write_maps_0_and_1	endp

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

enable_write_maps_2_and_3	proc	near

	mov	ah,WriteRegNum		; Write one register
	mov	dx,08h			; Sequencer
	mov	bx,0c02h		; c -> map mask register (offset 2)
	jmp	short enable_maps_common

enable_write_maps_2_and_3	endp

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

enable_read_maps_0_and_1	proc	near

	mov	ah,WriteRegNum		; Write one register
	mov	dx,10h			; Graphx controller
	mov	bx,0004h		; 0 -> read map select reg (offset 4)
	jmp	short enable_maps_common

enable_read_maps_0_and_1	endp

;-----------------------------------------------------------------------------

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

enable_read_maps_2_and_3	proc	near

	mov	ah,WriteRegNum		; Write one register
	mov	dx,10h			; Graphx controller
	mov	bx,0204h		; 2 -> read map select reg (offset 4)

enable_maps_common:
	inc	[fInMouseCode]		; Indicate we're leaving
	int	10h			; Do it!
	dec	[fInMouseCode]		; Indicate we're executing
	ret

enable_read_maps_2_and_3	endp

code	ends

	end
