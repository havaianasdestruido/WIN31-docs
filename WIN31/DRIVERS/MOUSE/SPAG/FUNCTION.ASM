;-----------------------------------------------------------------------------
;
; Mouse Driver Module:	FUNCTION.INC
;
;   function.inc:	all the subfunctions of the mouse
;

;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include mouse.inc
	include mousestr.inc
	include newfunc.inc
	include local.inc
	include isr.inc
	include cursor.inc
	include setmasks.inc

if	HP
	include hpbios.inc
endif	; HP

	include	egaint10.inc
	include sprite2.inc
	include video7.inc
	include isr2.inc
	include mousevar.inc

if	comdrv
	include	init.inc
else	; NOT comdrv
	include	entry.inc
endif	; NOT comdrv

code	segment	byte public 'CODE'

;
; P U B L I C S (Mouse Functions)
;

	public	call0	; Initialize Mouse
 	public	call1	; Show Mouse Cursor
	public	call2	; Hide Cursor
	public	call3	; Get Mouse Location
	public	call4	; Set Mouse Location
	public	call5	; Get Button Press Info
	public	call6	; Get Button Release Info
	public	call7	; Set Upper Left Screen Limit
	public	call8	; Set Bottom Right Screen Limit
	public	call9	; Set Mouse Graphics Cursor
	public	call10	; Set Mouse Text Cursor
	public	call11	; Get Mickey Counts
	public	call12	; Set User Interrupt Mask
;	public	call13	; Enable Light Pen Mode
;	public	call14	; Disable Light Pen Mode
	public	call15	; Set Mickey To Pixel Ratio
	public	call16	; Set Conditional On-Off

	public	call18	; WHAT THE HECK IS THIS LABEL USED FOR?!

;	public	call20	; Set User Interrupt Vector
;	public	call21	; Query Save State Storage Requirements
;	public	call22	; Save State
;	public	call23	; Restore State
;	public	call24	; Set Alt User Interrupt Mask
;	public	call25	; Get Alt User Interrupt Vector
;	public	call26	; Set Sensitivity
;	public	call27	; Get Sensitvity
;	public	call28	; Set Mouse Interrupt Rate
;	public	call29	; Set CRT Page Number for Display
;	public	call30	; Get CRT Page Number for Display
;	public	call31	; Disable Mouse Driver
;	public	call32	; Enable Mouse Driver
	public	call33	; Software Reset
;	public	call34	; Set Foreign Language Number
;	public	call35	; Get Foreign Language Number
;	public	call36	; Get Version Mouse
	public	MouseEnable
	public	GetVersion
	public	redraw_cursor

	public	emulation_on, emulation_off, ReservedFunction
	public	SwapUserVect, RestorMseState, SetMseSpeed, GetCRTPage
	public	SetLanguage, GetMseStateLen, GetMseState
	public	SetMseRate, GetAltUserVect, GetMseSpeed, MouseDisable
	public	GetLanguage, reset_mouse, SetCRTPage	
	public	Offset_Int10Routine, Offset_IntSpaceEnd1

ifdef	LCD
	public	MakeBlackCursor, MakeXORCursor
	public	ResetMouseDefaults, reset_LCD
endif	; LCD

if	VMMouse
	public	SkipVMRestoreScreen
endif	; VMMouse

;*****************************************************************************
;
; FUNCTION 0:	Initialize Mouse (hardware and software) and Status
;
;   Input:  AX = 0
;
;   Output: AX = mouse status (0 if not installed, -1 if all is OK)
;	    BX = number of buttons (2 iff AX == -1, 0 otherwise)
;
;   Alters: Everything
;
;   The mouse driver is reset to the following default values:
;
;	Parameter			Value
;	---------			-----
;	Cursor Position			Center of screen
;	Internal cursor flag		-1 (cursor hidden)
;	Graphics cursor			Arrow
;	Text cursor			Reverse video block
;	Interrupt call mask		All 0 (no int subroutine specified,
;					    except for subroutines installed
;					    by function 24)
;	Light pen emulation mode	Enabled
;	Horiz mickey-per-pixel ratio	8 to 8
;	Vert mickey-per-pixel ration	16 to 8
;	Double-speed threshold		64 mickeys per second
;	Min horiz cursor position	0
;	Max horiz cursor position	Current display-mode x-value minus 1
;	Min vert cursor position	0
;	Max vert cursor position	Current display-mode y-value minus 1
;	CRT page number			0
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call0	proc	near

if	HP
	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeHP ;was mouse initialized
	jne	@F					 ; as an HP mouse ?
	call	HP_mse_search 		; Yes: use HPBios to see if there
	assume	es:nothing
	cmp	[HP_mse_dev_num],0	; Is mouse present?
	je	@F			;  No - skip
	mov	dl,true
	call	map_HP_mse_parent	; Map us as parent driver of
					; HP mouse PGID
	assume	es:nothing

@@:
	mov	al,[number_buttons]	; Get number of buttons on mouse
	xor	ah,ah
	mov	bx_reg[bp],ax		; Indicate # of buttons
else	; NOT HP
	mov	bx_reg[bp],number_buttons ; Indicate a two button mouse
endif	; NOT HP

	mov	[text_and_mask],DfltTextAndMask ; Text cursor = inverting box
	mov	[text_xor_mask],DfltTextXorMask

if2	; Pass 2 of the assembler
.ERRNZ		($ - reset_mouse)	; Drop into reset_mouse
endif	; Pass 2 of the assembler

call0	endp

;*****************************************************************************
;
; reset_mouse:	Initialize Mouse (hardware and software) and Status
;
;   Input:  None
;
;   Output: AX     =	mouse status (0 if not installed, -1 if all is OK)
;	    BX	   =	number of buttons (2 iff AX == -1, 0 otherwise)
;
;   Alters: Everything
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

reset_mouse	proc	near

	mov	al,[videoMode]		; Assume 40,41 active
	cmp	[fDisableINT10],false	; Are functions 40,41 active?
	jne	HandleSetMasks		; Yes - skip

	cmp	[CardType],CTVHR	; Are we on a Genius
	jne	@F			; No - skip
	call	SetGenius		; Set up Genius
	jmp	short ModeValid

@@:
	mov	ah,15			; Get current video mode
	inc	[fInMouseCode]		; Indicate we're leaving
	int	10h
	dec	[fInMouseCode]		; Indicate we're executing
	and	al,01111111b		; Clear "clear regen" bit
	cmp	[fVIdeo7],false		; VIDEO7 present?
	je	NoV7Mode		;  No - Keep going
	call	SetV7DisplayMode	;  Yes - Do V7 specific bios call
	jmp	short HandleSetMasksDone

NoV7Mode:
	cmp	[CardType],CT3270	; Are we on a 3270?
	jne	ModeValid		;  No - skip
	mov	dx,197h 		;  Yes, 3270 lies about current mode
	push	ax			; Save it
	in	al,dx			; So check
	test	al,00001000b		; Full screen mode?
	pop	ax			; (Restore bios-returned mode)
	jz	ModeValid		;  No, it was telling the truth
	mov	al,PC3270Mode		; Lies, lies, lies, it's really 30h

ModeValid:
	mov	[videoMode],al		; Update current video mode

HandleSetMasks:
ifdef	V820
	cmp	[fMseDisable],FALSE	; Is the mouse disabled?
	jne	HandleSetMasksDone	;  Yes - don't do SetMasks or the
					;   video parameters get out of sync
					;   and virtical lines fill will the
					;   display in Apps like Word 5.0
endif	; V820

	call	SetMasks		; [Set mode and hdw dependent vars]
	assume	es:nothing

HandleSetMasksDone:
	cli				; No interrupts for init sequence

;
; Normal mouse initialization
;

	xor	al,al			; AL = FALSE
	mov	[fText],al		; [Default is software text cursor]
	cmp	[fSprite],FALSE		; Are we on C&T Sprite board?
	je	@F			;  No - skip
	call	BuildSpriteCursor
	assume	es:mouse

@@:
	assume	es:nothing
	call	MouseHardwareReset	; Try resetting the mouse hardware
					; (Subroutine handles returning AX
					; value to user)

;*****************************************************************************
;
; Reset the mouse software
;
;*****************************************************************************

	assume	es:nothing

ResetMouseDefaults:

	cmp	[fVideo7],false		; Video 7 present?
	je	@F			;  No - skip
	mov	dx,3c8h			; Reset hardware cursor to WHITE.
	mov	al,0ffh			;   WIN 3.0 was setting cursor to
	out	dx,al			;   BLACK when WORD 5.0 was brought
	inc	dx			;   up.  This should be incorp. into
	out	dx,al			;   Func 23 and 22 in the future.
	out	dx,al
	out	dx,al

@@:
	mov	[XMickeyTo8PixelRatio],DEFAULT_X_MICKEY_TO_8_PIXEL_RATIO
	mov	[YMickeyTo8PixelRatio],DEFAULT_Y_MICKEY_TO_8_PIXEL_RATIO
	mov	ax,[max_horizontal]	; [Set by SetMasks]
	dec	ax
	mov	[virtual_x_max],ax
	mov	ax,[max_vertical]	; [Set by SetMasks]
	dec	ax
	mov	[virtual_y_max],ax
	xor	ax,ax
	mov	[fCursorLock],al 	; [Ok to enter cursor code]
	mov	[fUserLock],al		; [Ok to call user proc]
;	mov	[virtual_x_min],ax	; Note: Now handled by rep stosw
;	mov	[virtual_y_min],ax	; Note: Now handled by rep stosw
	mov	[RemainderXCounts],ax
	mov	[RemainderYCounts],ax

;
; The following line was commented out because it was causing problems in
; running menus under windows.	Not having in may cause other as yet
; undetermined problems -- SAS 12/20/85
;
; Other problem found.	Notepad doesn't clear its interrupt mask when it
; quits, so that running any program that uses the mouse after notepad, will
; cause that program to hang.  Best solution is to fix notepad, if possible.
; -- SAS 1/6/86
;
; We don't support Notepad with 6.0, so away goes this clearing of the
; user proc with a mouse init(function call 0) call -- MDW 5/86
;
; It appears that Word counts on reset to clear this vector! -- MDW 6/86
;

;	mov	[int_mask],al		; [No user proc yet]
					; Note: Now handled by rep stosw

	mov	[paintJr],al

	mov	cx,OpQuickInitLength / 2 ; [Initialize lots of vars quickly]
	mov	di,ds
	mov	es,di
	assume	es:mouse
	mov	di,offset MOUSE:QuickInitStart
rep	stosw

	mov	[button_state],al	; Reset to 0
	mov	[x_cur_center],ax	; [Hotspot x]
	mov	[y_cur_center],ax	; [Hotspot y]
	mov	[StoreAttr],al
	dec	ax
	mov	[fCursor],al		; Cursor is just barely off
	cmp	[fMseDisable],cl	; Is mouse disabled?
	jne	@F			; Yes - skip
	call	ReallyEnable		; Make sure mouse is enabled

@@:
	mov	byte ptr [curht],maxcurht
	mov	byte ptr [curwd],3	; This should be maxcurwd
	mov	[cursize],maxcurht * 3	; This should be maxcursize
	xor	al,al			; We're doing a SaveState
	call	SaveRestoreState	; Save hw latchs and regs
	cmp	[fSprite],FALSE		; Are we on C&T Sprite board?
	je	@F			;  No - skip
 	call	_GrCurReset		; Reset all sprite register
	call	LoadSpriteCursor
	assume	es:nothing
	call	move_cursor		; Display the cursor
	jmp	short reset_m1

@@:
	assume	es:mouse
	mov	si,offset MOUSE:cursor_save	; Set default cursor shape

ifdef	LCD
	call	reset_LCD
endif	; LCD

	call	move_cursors

reset_m1:
	mov	al,1			; We're doing a RestoreState
	call	SaveRestoreState	; Restore hw latchs and regs
	call	RestoreScreen		; Restore the screen
	assume	es:nothing
	mov	ax,[max_horizontal]	; Set the cursor position
	mov	bx,[max_vertical]
	shr	ax,1
	shr	bx,1
	jmp	short call4_1

reset_mouse	endp

;*****************************************************************************
;
; SetGenius - Set modes for a Genius video display
;
;   Input:  AL = Video mode
;
;   Output: AL = Genius video mode
;
;   Alters: AH, BL
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SetGenius	proc	near

	mov	dx,ds			; Save Data Seg in DX
	mov	bl,al			; Save video mode
	xor	ax,ax
	mov	ds,ax
	assume	ds:abs0
	mov	al,byte ptr [MDSVHR]	; Check 40:56 (arbitrary location)
					; 7 = 66 or 25 text
					; 6 = 25 graphics, 8 = 66 graphics
	mov	ds,dx			; Two instructions needed
	assume	ds:mouse

;
; Word 4.0 and 4.0A send us a value of 40h for any text mode on
;	the Genius.  We don't know why, but we'll try to handle
;	it for backward compatibility.  Only tested on AT class
;	machines, so may be unreliable for some configurations.
;

	cmp	al,40h			; Is it Genius text mode?
	je	GeniusTextMode		; Yes - skip
	cmp	al,8			; Is it Genius 66 graphics mode?
	je	Genius66GraphicsMode	; Yes - skip
	mov	al,bl			; Restore video mode
	ret

Genius66GraphicsMode:
	mov	al,GeniusVHRMode	; Indicate hi res mode
	ret

;
; We can't tell the difference between 25 and 66 line text modes on
;	the Genius for Word 4.0 and 4.0A, so let's choose 66 line
;	text mode, which also seems to to work with 25 line text mode.
;

GeniusTextMode:
	mov	al,Genius66Mode		; 66 line text mode
	ret

SetGenius	endp

;*****************************************************************************
;
; FUNCTION 7:	SET MIN AND MAX HORIZONTAL POSITION
;   Input:  AX = 7
;	    CX = minimum
;	    DX = maxiumum
;
;   Output: none
;
;   Alters: 
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call7	proc	near

	GetMin	cx,dx			; Put min in cx and max in dx
	cmp	[fShiftXMode],FALSE	; EGA or VGA 320x200 (mode 0dh or 13h)?
	je	@F			; No - skip
	and	cl,0feh			; Even values only
	and	dl,0feh			; Even values only

@@:
	mov	[virtual_x_min],cx	; Set min and max
	mov	[virtual_x_max],dx
	cmp	[fSprite],FALSE		; Are we on C&T Sprite board?
	je	@F			;  No - skip
	call	SetHorizontalSpriteLimits ; Set Sprite X Min Max

@@:
	jmp	short call8_1		; Set cursor position

call7	endp

;*****************************************************************************
;
; FUNCTION 8:	SET MIN AND MAX VERTICAL POSITION
;   Input:  AX = 8
;	    CX = minimum
;	    DX = maxiumum
;
;   Output: none
;
;   Alters: All
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call8	proc	near

	GetMin	cx,dx			; Put min in cx and max in dx
	mov	[virtual_y_min],cx	; Set min and max
	mov	[virtual_y_max],dx
	cmp	[fSprite],FALSE		; Are we on C&T Sprite board?
	je	@F			;  No - skip
	call	SetVerticalSpriteLimits	; Set Sprite Y Min Max

@@:
call8_1:
	cli				; Critical section
	mov	cx,[virtual_x]		; Get current mouse location
	mov	dx,[virtual_y]

if2	; Pass 2 of the assembler
.ERRNZ		($ - call4)		; Drop into call4 (set mouse location)
endif	; Pass 2 of the assembler

					; Put cursor in bounds

call8	endp

;*****************************************************************************
;
; FUNCTION 4:	SET MOUSE LOCATION
;   Input:  AX = 4
;   Input:  CX = new horizontal position
;	    DX = new vertical position
;
;   Output: none
;
;   Alters: All
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call4	proc	near

	mov	ax,dx
	call	normal_y		; Bound y by virt screen bounds
	mov	bx,ax
	mov	ax,cx
	call	normal_x		; Bound x by virt screen bounds
	cli				; Critical section

call4_1:
	mov	[virtual_x],ax		; Save cursor position
	mov	[virtual_y],bx
	cmp	[fVideo7],false		; VIDEO7 present? 
	je	NoV7Call4_1		;  No - Go on Regular
	cmp	[celly_size],1		; Graphics mode?
	jne	NotGraphics		;  No - skip
	cmp	[fShiftXMode],false	; EGA or VGA 320x200 (mode 0dh or 13h)?
	je	@F			; No - skip
	and	al,0feh			; Even values only
	jmp	short @F

NotGraphics:
	cmp	[fText],false		; Software text cursor?
	je	@F			;  Yes - Skip

NoV7Call4_1:
	cwd				; Truncate to cell boundary
	idiv	[cellx_size]
	imul	[cellx_size]
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	@F			;  Yes - Skip
	cmp	[fShiftXMode],false	; EGA or VGA 320x200 (mode 0dh or 13h)?
	je	@F			;  No - skip
	and	al,0feh			; Even values only

@@:	
	mov	[x_cursor],ax		; Set cursor x position
	mov	ax,bx
	cmp	[fVideo7],false		; VIDEO7 present?
	je	NoV7Call4_2		;  No - continue
	cmp	[celly_size],1		; Graphics mode?
	je	@F			;  Yes - Skip
	cmp	[fText],false		; Software text cursor?
	je	@F			;  Yes - Skip

NoV7Call4_2:
	cwd				; Truncate to cell boundary
	idiv	[celly_size]
	imul	[celly_size]

@@:
	mov	[y_cursor],ax		; Set y cursor position
	cmp	[fSprite],false		; Are we on C&T Sprite board?
	je	@F			;  No - skip
	call	Sprite_call4		; Move Sprite cursor

@@:
	xor	ax,ax
	mov	[XMickeyTo8PixelRemainder],ax
	mov	[YmickeyTo8PixelRemainder],ax
	sti				; Critical section done

;
; ENTRY POINT to display the cursor
; AL must be 0!
;

call4_2:
	cmp	[fCursor],al		; Is cursor on?
	jne	@F			;  No - just return
	inc	[fCursorLock]		; Prevent interrupt handler from
					; calling us.  We don't want screen
					; contention problems.
	call	move_cursor		; Display the cursor
	assume	es:nothing
	dec	[fCursorLock]		; Now ok for interrupt handler calls

@@:
	ret				; [Doesn't redraw!]

call4	endp

;*************************************************************************
;
; FUNCTION 23: Restore mouse driver state
;
;   Input:  AX	  = 23
;	    ES:DX = pointer to the buffer (see function 21 and 22)
;
;   Output: Nothing
;
;   Alters: All
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

RestorMseState	proc	near

	cli
	mov	bx,ds			; Save DS in BX
	mov	ax,es			; Save ES in AX
	mov	ds,ax			; DS = old ES
	assume	ds:nothing
	mov	es,bx			; ES = old DS
	assume	es:mouse
	mov	si,dx			; DS:SI = saved values (source)
	mov	di,offset MOUSE:StartOfStates ; ES:DI	= variable location (dest)
	mov	cx,LengthOfStates	; CX = number of bytes to move
	call	MoveBuf			; Move blocks 1-5
	cmp	[fSprite],cl		; Are we on C&T Sprite board?
	je	@F			;  No - skip (CL = FALSE)
	mov	di,offset MOUSE:StartStBlock7
	mov	cl,OptimizeSizeStBlock7
	call	MoveBuf			; Move block 7

@@:
	cmp	[fVideo7],cl		; Video7 present?
	je	@F			;  No - skip (CL = FALSE)
	mov	di,offset MOUSE:StartStBlock8
	mov	cx,OptimizeSizeStBlock8
	call	MoveBuf			; Move block 8

@@:
	sti
	mov	ds,bx 			; DS = Data Seg
	assume	ds:mouse

if	HP
	mov	dl,[fSaveParent]
	call	map_HP_mse_parent	; Map us as parent driver of
					; HP mouse PGID
endif	; HP

	xor	ax,ax
	mov	[fOldValid],al		; Don't display old under image
	cmp	[fSprite],al		; Are we on C&T Sprite board?
	je	@F			;  No - skip
 	call	_GrCurReset		; Reset all sprite registers
	call	LoadSpriteCursor
	assume	es:nothing
	xor	ax,ax			; AL = 0 for entry to call4_2

@@:
	jmp	call4_2			; Display cursor if it is on

RestorMseState	endp

; ****									****
; **** Function 1 (show cursor) is below function 9 so short jumps work ****
; ****									****

;*****************************************************************************
;
; FUNCTION 2:	HIDE CURSOR
;
;   Input:  AX = 2
;
;   Output: None
;
;   Alters: All
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call2	proc	near

	mov	bx,offset MOUSE:fCursor	; code:bx -> fCursor
	dec	byte ptr mouse:[bx]	; Try to hide cursor
	cmp	byte ptr mouse:[bx],-1	; Is cursor already off?
	jne	@F			; Yes - skip
	call	RestoreScreen		; Restore the screen

@@:

if2	; Pass 2 of the assembler
.ERRNZ		($ - ReservedFunction)	; Drop into ReservedFunction
endif	; Pass 2 of the assembler

call2	endp

;*****************************************************************************
;
; RESERVED FUNCTION :  This function is used as a place holder
;                      for the function jump table
;
;   Input:  AX     =   Number of whichever function is not implemented	
;
;   Output: None
;
;   Alters: Nothing
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

ReservedFunction	proc	near

	ret

ReservedFunction	endp

;*****************************************************************************
;
; FUNCTION 3:	GET MOUSE LOCATION AND BUTTON STATUS
;
;   Input:  AX = 3
;
;   Output: BX = button status (bit 0 = left status, bit 1 - right status
;				0 => button up, 1 => button down)
;	    CX = horizontal position
;	    DX = vertical postion
;
;   Alters: AX
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call3	proc	near

	cli				; Critical section
	mov	al,[button_state]	; [Returns granular coords]
	xor	ah,ah			; High byte is 0
	mov	bx_reg[bp],ax
	cmp	[fShiftXMode],ah	; EGA or VGA 320x200 (mode 0dh or 13h)?
	mov	ax,[x_cursor]
	je	@F			; No - skip
	and	al,0feh			; Even values only

@@:
	mov	cx_reg[bp],ax
	mov	ax,[y_cursor]
	sti				; Critical section done
	mov	dx_reg[bp],ax
	ret

call3	endp

;*****************************************************************************
;
; FUNCTION 5:	GET BUTTON PRESS INFORMATION
;
;   Input:  AX = 5
;   	    BX = button number (0 => left button, 1 => right button)
;
;   Output: AX = button status (bit 0 = left status, bit 1 - right status
;				0 => button up, 1 => button down)
;	    BX = number of button presses
;	    CX = horizontal position at last press
;	    DX = vertical position at last press
;
;   Alters: SI, BX
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call5	proc	near

	mov	si,offset MOUSE:p_button_press ; Assume primary (left) button
	or	bx,bx
	jz	call5_1			 ; Jif primary (left) button
	mov	si,offset MOUSE:s_button_press ; Must be secondary (right) button

if	HP
	cmp	bx,1			 ; 1 = Right (secondary) button
	je	call5_1			 ; Jif secondary (right) button
	mov	si,offset MOUSE:m_button_press ; Otherwise middle button
endif	; HP

call5_1:
	xor	ax,ax
	cmp	[fShiftXMode],al	; EGA or VGA 320x200 (mode 0dh or 13h)?
	cli				; Critical section
	xchg	ax,mouse:[si] 		; Get press count
	mov	bx_reg[bp],ax
	mov	ax,mouse:[si + 2]	; Get press location
	je	@F			; No - skip
	and	al,0feh			; Even values only

@@:
	mov	cx_reg[bp],ax		; Horizontal position of last press
	mov	ax,mouse:[si + 4]
	mov	dx_reg[bp],ax		; Vertical position of last press
	mov	al,[button_state]
	sti				; Critical section done
	mov	al_reg[bp],al		; Button status
	ret

call5	endp

;*****************************************************************************
;
; FUNCTION 6:	GET BUTTON RELEASE INFO
;
;   Input:  AX = 6
;	    BX = button number
;
;   Output: AX = button status (bit 0 = left status, bit 1 - right status
;				0 => button up, 1 => button down)
;	    BX = number of button releases
;	    CX = horizontal position at last release
;	    DX = vertical position at last release
;
;   Alters: SI, BX
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call6	proc	near

	mov	si,offset MOUSE:p_button_rel	; Assume primary (left) button
	or	bx,bx
	jz	call5_1			; Jif primary (left) button
	mov	si,offset MOUSE:s_button_rel	; Must be secondary (right) button

if	HP				; 3 button
	cmp	bx,1			; 1 = Right (secondary) button
	je	call5_1			; Jif secondary (right) button
	mov	si,offset MOUSE:m_button_rel	; Otherwise middle button
endif	; HP

	jmp	short call5_1		; Return information

call6	endp

;*****************************************************************************
;
; FUNCTION 9:	SET MOUSE GRAPHICS CURSOR (size depends on mode)
;
;   Input:  AX = 9
;	    BX = hot spot horizontal
;	    CX = hot spot vertical
;	 ES:DX = pointer to screen and cursor mask
;
;   Output: none
;
;   Alters: All
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call9	proc	near
	cmp	[fSprite],FALSE		; Are we on C&T Sprite board?
	je	@F			;  No - skip
	jmp	SpriteCall9		;  Yes - Handle Sprite case

@@:
	mov	bh,1			; 1 word wide
	mov	ch,maxcurht		; 16 scan lines tall

CommonCall9:
	dec	[fCursor]		; Try to hide cursor (protect this code)
	shl	bh,1			; Calc cursor size
	inc	bh
	mov	al,bh
	mul	ch
	mov	[cursize],ax		; Save cursor size
	mov	byte ptr [curwd],bh	; Save cursor width and height
	mov	byte ptr [curht],ch
	mov	ax,cx
	cbw
	mov	[y_cur_center],ax	; Save vertical hot spot
	mov	si,dx			; ES:SI = pointer to mask
	mov	ax,bx
	cbw
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - skip
	cmp	[celly_size],1		; Graphics mode?
	jne	SGC1			;  No - skip

@@:
	mov	bx,[cellx_size]
	cmp	bl,1			; Any reason to do trucation?
	je	SGC1			;  No - skip
	cwd				; Truncate to cell boundary
	idiv	bx
	imul	bx

SGC1:
	mov	[x_cur_center],ax	; Save horizontal hot spot
	xor	al,al			; We're doing a SaveState
	call	SaveRestoreState	; Save hw latchs and regs
	push	ds
	mov	bx,es			; DS:SI = pointer to mask
	mov	ds,bx
	assume	ds:nothing
	pop	es
	push	es
	assume	es:mouse

ifdef	LCD
	mov	bx,si
	mov	di,offset MOUSE:SmallCursor
	mov	cx,32
	rep	movsw
	mov	si,bx
	add	si,32
	mov	di,offset MOUSE:LargeCursor+32
	mov	cx,16
	rep	movsw
	mov	ax,es
	mov	ds,ax
	assume	ds:MOUSE
	mov	si,offset MOUSE:LCDGraphicsMask
	mov	di,offset MOUSE:LargeCursor
	mov	cx,16
	rep	movsw
	mov	si,offset MOUSE:SmallCursor
	cmp	[fLCDColor],NORMAL
	je	setcursor
	mov	cx,16
	mov	si,offset MOUSE:LargeCursor
	cmp	[fLCDColor],INVERSE
	jne	makexor
	call	MakeBlackCursor
	mov	si,offset MOUSE:SmallCursor
	mov	cx,16
	call	MakeBlackCursor
	jmp	short setcursor

makexor:
	call	MakeXORCursor
	mov	si,offset MOUSE:SmallCursor
	mov	cx,16
	call	MakeXORCursor

setcursor:
	cmp	[fLCDSolution],SMALL	; LCD solution active with large cursor?
	je	@F			;  NO - skip
	mov	si,offset MOUSE:LargeCursor

@@:
endif	; LCD
	
	call	move_cursors		; Move cursor masks
	pop	ds			; DS = Data Segment
	assume	ds:mouse
	mov	al,1			; We're doing a RestoreState
	call	SaveRestoreState	; Restore hw latchs and regs
	jmp	short redraw_cursor	; Draw cursor on screen

call18:
	mov	ax_reg[bp],-1		; Indicate call 18 is working

ifdef	LCD
	jmp	CommonCall9		; Join call9 code
else	; NOT LCD
	jmp	short CommonCall9	; Join call9 code
endif	; NOT LCD

call9	endp

;*****************************************************************************
;
; FUNCTION 1:	SHOW MOUSE CURSOR
;
;   Input:  AX = 1
;
;   Output: none
;
;   Alters: All
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call1	proc	near

	xor	al,al			; AL = FALSE
	mov	[fConditionalOff],al	; Reset off region
	cmp	[fCursor],al		; Is cursor already on?
	je	call1_Exit		; Yes, do nothing

redraw_cursor:
	cmp	[fCursor],-1		; Is it about to turn on?
	jne	@F			; No, its really off
	inc	[fCursorLock]		; Prevent interrupt handler from
					; calling us.  We don't want screen
					; contention problems.
	call	move_cursor		; Display the cursor
	assume	es:nothing
	dec	[fCursorLock]		; Now ok for interrupt handler calls

@@:
	inc	[fCursor]		; Try to show cursor

call1_Exit:
	ret

call1	endp

;*****************************************************************************
;
; FUNCTION 10:	SET TEXT CURSOR
;
;   Input:  AX = 10
;	    BX = cursor select	(0 = software, 1 = hardware)
;	    CX = screen mask value (soft) / scan line start (hard)
;	    DX = screen mask value (soft) / scan line start (hard)
;
;   Output: none
;
;   Alters: All
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call10	proc	near

	xor	al,al
	cmp	[fSprite],al		; Are we on C&T Sprite board?
	jne	call10_Exit		;  Yes - skip
	dec	[fCursor]		; Try to hide cursor
	mov	[fText],bl		; Save cursor mode

	cmp	[fVideo7],al		; VIDEO7 present?
	je	NoV7Call10		;  No - skip
	or	bx,bx			; Selecting software cursor?
	jnz	V7Erase			;  No - skip
	call	Video7SetTextCursor	;  Yes - setup video7 software cursor

ifdef	LCD
	jmp	SGC1
else	; NOT LCD
	jmp	short SGC1
endif	; NOT LCD

V7Erase:
	call	Erasev7hw		; Clear video7 hardware cursor
	jmp	short SetHDWTextCursor	; Setup video7 hardware cursor

NoV7Call10:
	cmp	bl,1			; If hardware cursor
	je	@F			;  then use the given values
	cmp	[mask_override],al	; If no override (/m)
	je	@F			;  then use what you're given
	mov	cx,DfltTextAndMask	; If software and override
	mov	dx,DfltTextXorMask	;  then force to default values

@@:
	mov	[text_and_mask],cx	; Save masks
	mov	[text_xor_mask],dx
	cmp	cl,0ffh
	jne	store_word
	or	dl,dl
	jz	store_attr

store_word:
	inc	ax			; Restore attribute and character

store_attr:
	or	[StoreAttr],al		; If previous cursor restored char &
					; attr, continue doing it that way
	or	bx,bx			; Is it soft text cursor?
	jz	redraw_cursor		; Yes - skip

;
; Set hardware text cursor...
;

SetHDWTextCursor:
	inc	[fCursor]		; Fix dec done above
	mov	ah,1111b
	and	cl,ah			; Mask low 4 bits of start line
	and	dl,ah			; Do the same for the stop line
	mov	ch,cl			; Set up registers for call to..
	mov	cl,dl			; ..the IBM bios
	mov	ah,1
	inc	[fInMouseCode]		; Indicate we're leaving
	int	10h			; Set cursor start, stop scan lines
	dec	[fInMouseCode]		; Indicate we're executing

call10_exit:
	ret

call10	endp

;*****************************************************************************
;
; FUNCTION 11:	GET MICKEY COUNTS (since last function 11)
;
;   Input:  AX = 11
;
;   Output: CX = count horizontal
;	    DX = count vertical
;
;   Alters: AX
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call11	proc	near

	xor	ax,ax
	cli				; Critical section
	xchg	ax,[x_count]		; Get horizontal count and zero it
	mov	cx_reg[bp],ax
	xor	ax,ax			; Get vertical count and zero it
	xchg	ax,[y_count]
	sti				; Critical section done
	mov	dx_reg[bp],ax

ifdef	DEBUG
	add	[dbgy],ax		; Add vertical count to debug count
endif	; DEBUG

	ret

call11	endp

;*****************************************************************************
;
; FUNCTION 13:	ENABLE LIGHT PEN MODE
;
;   Input:  AX = 13
;
;   Output: none
;
;   Alters: none
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

emulation_on	proc	near

	mov	[fLpen_on],true		; Light pen emulation on
	ret

emulation_on	endp

;*****************************************************************************
;
; FUNCTION 14:	DISABLE LIGHT PEN MODE
;
;   Input:  AX = 14
;
;   Output: none
;
;   Alters: none
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

emulation_off	proc	near

	mov	[fLpen_on],false	; Light pen emulation off
	ret

emulation_off	endp

;*****************************************************************************
;
; FUNCTION 15:	SET MICKEY TO PIXEL RATIO
;
;   Input:  AX = 15
;	    CX = mickey/8 pixel ratio horizontal
;	    DX = mickey/8 pixel ratio vertical
;
;   Output: none
;
;   Alters: CX, DX
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call15	proc	near
	
	or	cx,cx			; Is horizontal ratio 0?
	jnz	@F			;  No - skip
	inc	cx			; Make horizotal ratio 1

@@:
	or	dx,dx			; Is vertical ratio 0?
	jnz	@F			;  No - skip
	inc	dx			; Make vertical ration 1

@@:	
	mov	[XMickeyTo8PixelRatio],cx  ; Save ratios
	mov	[YMickeyTo8PixelRatio],dx

call16_End:				; Mind if we use your ret?  Thanks.
	ret

call15	endp

;*****************************************************************************
;
; FUNCTION 16:	SET CONDITIONAL ON/OFF
;
;   Input:  AX = 16
;	    CX = left x screen coordinate
;	    DX = upper y screen coordinate
;	    SI = right x screen coordinate
;	    DI = lower y screen coordinate
;
;   Output: none
;
;   Alters: All
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

;call16		proc	near
;
;	dec	[fCursor]		; Try to hide cursor
;	cmp	[fShiftXMode],false	; EGA or VGA 320x200 (mode 0dh or 13h)?
;	je	@F			; No - skip
;	and	cl,0feh			; Even values only
;	and	si,0fffeh		; Even values only
;
;@@:
;	mov	[reg_minx],cx		; Save conditional off coordinates
;	mov	[reg_miny],dx
;	mov	[reg_maxx],si
;	mov	[reg_maxy],di
;	jmp	redraw_cursor		; If mouse in region, turn it off!

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call16		proc	near

	cmp	[fShiftXMode],false	; EGA or VGA 320x200 (mode 0dh or 13h)?
	je	Call16Cont		; No - skip
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	@F			;  Yes - skip shifting
	sar	cx,1			; Divide left and right by 2
	sar	si,1

@@:
	and	cl,0feh			; Even x values only
	and	si,0fffeh

Call16Cont:
	mov	[reg_minx],cx		; Save conditional off coordinates
	mov	[reg_miny],dx
	mov	[reg_maxx],si
	mov	[reg_maxy],di
	mov	cx,1			; CH = FALSE, CL = TRUE
	mov	[fConditionalOff],cl	; Indicate conditional off defined
	cmp	[fCursor],ch		; Cursor on?
	jne	call16_End		;  No - skip
	cli				; CRITICAL SECTION
	mov	ax,[y_cursor]		; AX <- cursor min y
	mov	bx,[x_cursor]		; BX <- cursor min x
	sti				; END CRITICAL SECTION
	cmp	byte ptr [celly_size],cl ; Graphics or text mode?
	je	@F			; Branch if graphics mode
	cmp	[fVideo7],ch		; VIDEO7 present?
	jne	call16_End		;  Yes - We're finished here
	cmp	[fText],ch		; Hardware text cursor?
	jne	call16_End		;  Yes - skip
	CalcTextCursorMax		; Calculate cursor x and y max
	jmp	short call16_d

@@:
	cmp	[fVideo7],ch		; VIDEO7 present? (CH = FALSE)
	je	@F			;  No - Keep going
	cmp	[fGraphFlag],ch		; Branch if Hardware Graphics Cursor
	jne	call16_End

@@:
	sub	ax,[y_cur_center]	; Adjust cursor minimums for
	sub	bx,[x_cur_center]	; Hotspot offset
	cmp	[fShiftXMode],ch	; EGA or VGA 320x200 (mode 0dh or 13h)?
	je	@F			;  No - skip
	sar	bx,1			; Convert virtual to actual res

@@:
;	and	bl,11111000b		; Align min x on byte boundary
	CalcGraphicsCursorMax		; Calculate cursor x and y max
	
call16_d:
	call	check_region		; Inside off region?
	jnc	call16_e		; Branch if not inside off area

					; Turn off cursor

if2	; Pass 2 of the assembler
.ERRNZ		($ - RestoreScreen)	; Drop into RestoreScreen
endif	; Pass 2 of the assembler

;*****************************************************************************
;
; RestoreScreen - Restore the video screen
;
;   Input:  none
;
;   Output: none
;
;   Alters: All
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

RestoreScreen	proc	near

if	VMMouse
	cmp	[fVMCursorOn],FALSE	; display focus cursor on?
	je	SHORT Call16_End2	; no

SkipVMRestoreScreen:
endif	; VMMouse

	cmp	[fSprite],FALSE		; Are we on C&T Sprite board?
	je	@F			;  No - skip
	jmp	SpriteRestoreScreen	;  Yes - restore Sprite screen

@@:
	inc	[fCursorLock]		; Prevent interrupt handler from
					; calling us.  We don't want screen
					; contention problems.
	call	RestoreVideoScreen
	assume	es:nothing
	dec	[fCursorLock]		; Now ok for interrupt handler calls

Call16_End2:				; Mind if we use your ret?  Thanks.
	ret

RestoreScreen	endp

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call16_e:
	CLI				; CRITICAL SECTION
	mov	ax,[x_cursor]		; Calc amount mouse has moved
	mov	bx,[y_cursor]
	sub	ax,[old_x_cursor]
	sub	bx,[old_y_cursor]
	STI				; END CRITICAL SECTION
	or	ax,bx			; Has mouse moved?
	jz	call16_End2		;  No - skip
	dec	[fCursor]		; Try to hide cursor
	jmp	redraw_cursor		; Move the cursor

call16		endp

;*************************************************************************
;
; FUNCTION 20: SWAP USER INTERRUPT VECTOR
;
;   Input:  AX	  = 20
;	    ES:DX = subroutine vector (or 0 if not found)
;	    CX	  = interrupt mask
;
;   Output: ES:DX = old subroutine vector (or 0 if not found)
;	    CX	  = interrupt mask
;
;   Alters: AX
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SwapUserVect	proc	near

	mov	ax,word ptr [user_proc]	    ; Get old offset
	mov	dx_reg[bp],ax
	mov	ax,word ptr [user_proc + 2] ; Get old segment
	mov	es_reg[bp],ax
	mov	al,[int_mask]		; Get old mask
	xor	ah,ah
	mov	cx_reg[bp],ax

if2	; Pass 2 of the assembler
.ERRNZ		($ - call12)		; Drop into call12
endif	; Pass 2 of the assembler

					; Now install new user subr

SwapUserVect	endp

;*****************************************************************************
;
; FUNCTION 12:	SET USER INTERRUPT MASK
;
;   Input:  AX = 12
;	    CX = call mask
;	 ES:DX = subroutine address
;
;   Output: none
;
;   Alters: AX, BX, CL
;
; Mask Bits:
;	bit#	condition
;	----	---------
;	0	cursor moved
;	1	left button pressed
;	2	left button released
;	3	right button pressed
;	4	right button released
;	5-15	not used
;
;*****************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call12	proc	near

	mov	bx,offset mouse:user_proc + 2
	cli				; Leave these two lines
	mov	word ptr [user_proc],dx ; ... intact!
	mov	mouse:[bx],es		; Save procedure address
	and	cl,1Fh			; Clear shift state bits
	mov	[int_mask],cl		; Save mask
	sti

	cmp	mouse:[bx],0e000h	; Determine if paintJr present
	jne	@F				;  No - skip
	cmp	word ptr es:[6],"G" * 256 + 1
	jne	@F				;  No - skip
	inc	[paintJr]		; paintJr present
	in	al,MaskPort1		; Enable paintJr
	and	al,11110111b
	out	MaskPort1,al

@@:
	ret

call12	endp

;*************************************************************************
;
; FUNCTION 21: Query save state storage requirements
;
;   Input:  AX = 21
;
;   Output: BX = buffer size required
;
;   Alters: AX
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetMseStateLen	proc	near

	mov	ax,[SizeStBlocks]	; Get save state storage requirements
	mov	bx_reg[bp],ax
	ret

GetMseStateLen	endp

;*************************************************************************
;
; FUNCTION 22: Save state
;
;   Input:  AX	  = 22
;	    ES:DX = pointer to the buffer (see function 21 for length)
;
;   Output: none
;
;   Alters: CX, SI, DI
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetMseState	proc	near

	cli				; Critical section
	mov	di,dx			; ES:DI = pointer to save buffer
	mov	si,offset MOUSE:StartOfStates	; DS:SI = pointer to data block
	mov	cx,LengthOfStates	; CX = length of data block
	call	MoveBuf			; Move blocks 1-5
	cmp	[fSprite],cl		; Are we on C&T Sprite board?
	je	@F			;  No - skip (CL = FALSE)
	mov	si,offset MOUSE:StartStBlock7
	mov	cl,OptimizeSizeStBlock7
	call	MoveBuf			; Move block 7

@@:
	cmp	[fVideo7],cl		; Video7 present?
	je	@F			;  No - skip (CL = FALSE)
	mov	si,offset MOUSE:StartStBlock8
	mov	cx,OptimizeSizeStBlock8
	call	MoveBuf			; Move block 8

@@:
	sti				; Critical section done

if	HP
	mov	al,[fParent]		; Save current fParent
	mov	[fSaveParent],al
endif	; HP

	ret

GetMseState	endp

;*************************************************************************
;
; FUNCTION 25: GET ALTERNATE USER INTERRUPT VECTOR
;
;   Input:  AX = 25
;	    CX = interrupt mask (note that the shift bits in the
;		 mask uniquely define the type of alternate subroutine).
;		 If the shift bits are all zero, error is returned.
;
;   Output: AX = Negative if no vector for given mask
;	    CX = interrupt mask
;	 BX:DX = subroutine vector (or 0 if not found)
;
;   Alters: AX, BX, DI, SI
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetAltUserVect	proc	near

	mov	ax,cx
	call	FindAltUsrVect		; SI = addr of slot in table
	jnz	@F	 		; Matching slot not found
	lodsw
	mov	dx_reg[bp],ax		; DX = offset part of vector
	lodsw
	mov	bx_reg[bp],ax		; BX = segment part of vector
	lodsw
	mov	cx_reg[bp],ax		; CX = mask
	ret

@@:
	xor	ax,ax
	mov	bx_reg[bp],ax
	mov	dx_reg[bp],ax		; Error, clear vector and
	mov	cx_reg[bp],ax		; Mask and set AX = -1.
	dec	ax
	mov	ax_reg[bp],ax
	ret

GetAltUserVect	endp

;*************************************************************************
;
; FUNCTION 26: Set sensitivity
;
;   Input:  AX = 26
;	    BX = Horizontal mickeys per pixel scaling factor (0-100)
;	    CX = Vertical mickeys per pixel scaling factor (0-100)
;	    DX = Double speed threshold scaling factor (0-100)
;   Note:
;	  The value range for BX, CX and DX is from 0 to 100.
;
;   Output: none
;
;   Alters: All
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SetMseSpeed	proc	near

	mov	ax,100			; Maximum scaling value
	cmp	bx,ax			; Is horizontal scaling value OK?
	jb	@F			;  Yes - skip
	mov	bl,al			; Set to maximum

@@:
	cmp	cx,ax			; Is vertical scaling value OK?
	jb	@F			;  Yes - skip
	mov	cl,al			; Set to maximum

@@:
	cmp	dx,ax			; Is treshold value OK?
	jb	@F			;  Yes - skip
	mov	dl,al			; Set to maximum

@@:
	mov	si,cx			
	or	al,al			; Clear ZR flag (don't want default)
	mov	ax,dx
	mov	[ThrSclNum],al
	call	norm_sens		; Convert 0-100 to scale value
	mov	[ThreshScale],cx
	or	al,1			; Clear ZR flag (don't want default)
	mov	ax,bx
	mov	[x_scale_num],al
	call	norm_sens		; Convert 0-100 to scale value
	mov	[x_scale],cx
	or	al,1			; Clear ZR flag (don't want default)
	mov	ax,si
	mov	[y_scale_num],al
	call	norm_sens		; Convert 0-100 to scale value
	mov	[y_scale],cx
	xor	ax,ax
	mov	[RemainderXCounts],ax	; Clear remainders
	mov	[RemainderYCounts],ax
	ret

SetMseSpeed	endp


;*************************************************************************
;
; FUNCTION 28: Set mouse interrupt rate (chip mouse only)
;
;   Input:  AX = 28
;
;   Output: BX = Max interrupt rate as follows:
;		    0	=   0Hz
;		    1	=   30Hz
;		    2	=   50Hz
;		    3	=   100Hz
;		    4	=   200Hz
;		    5-6 =   undefined
;		    7	=   External timer
;
;   Alters: All
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SetMseRate	proc	near

if	IBM
	ret
else	; NOT IBM
	and	bl,7
	mov	[TimerRate],bl		; Save timer rate
	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeChip
	jne	SMRDone			; Jump if not mouse chip
	jmp	ChipReInit		; Reinitialize chip mouse

endif	; NOT IBM

SetMseRate	endp

;*************************************************************************
;
; FUNCTION 27: Get sensitivity
;
;   Input:  AX = 27
;
;   Output: BX = Horizontal mickeys per pixel scaling factor
;	    CX = Vertical mickeys per pixel scaling factor
;	    DX = Double speed threshold scaling factor
;
;   Alters: AX
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetMseSpeed	proc	near

	xor	ax,ax			; Clear upper byte
	mov	al,[x_scale_num]
	mov	bx_reg[bp],ax		; BX = horizontal mickeys scaling
	mov	al,[y_scale_num]
	mov	cx_reg[bp],ax		; CX = vertical mickeys scaling
	mov	al,[ThrSclNum]
	mov	dx_reg[bp],ax		; DX = double speed threshold scaling

SMRDone:				; Mind if we use your ret?  Thanks.
	ret

GetMseSpeed	endp

;*************************************************************************
;
; FUNCTION 29: Set CRT page number for cursor display
;
;   Input:  AX = 29
;	    BX = CRT page number
;
;   Output: nothing
;
;   Alters: AX
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SetCRTPage	proc	near

	mov	ax,bx			; AX <-- page #
	mov	[active_page],ax
	mul	[page_seg_size]		; AX <-- selected page segment offset
	add	ax,[page_0_seg]		; AX <-- selected page segment
	mov	[screen_seg],ax		; [screen_seg] <-- selected page seg
	ret

SetCRTPage	endp

;*************************************************************************
;
; FUNCTION 30: Get CRT page number for cursor display
;
;   Input:  AX = 30
;
;   Output: BX = CRT page number
;
;   Alters: AX
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetCRTPage	proc	near

	mov	ax,[active_page]
	mov	bx_reg[bp],ax		; BX <-- active page #
	ret

GetCRTPage	endp

;*************************************************************************
;
; FUNCTION 31: Disable mouse driver(remove any vectors installed, except 33h)
;
;   Input:  AX = 31
;
;   Output: AX = -1 if vectors cannot be removed else 31
;	 ES:BX = vector to restore to INT_33 vector
;
;	    Note that if another memory resident program has installed
;	    any vectors that the mouse uses after the mouse driver, this
;	    code cannot remove its vector(the other program has grabbed
;	    any vectors and is hopefully maintaining our vector for chaining).
;	    It is assumed that this routine will be called and then the
;	    INT_33 vector restored and the memory released -OR- it will
;	    eventually be followed by a mouse enable(function 32) call.
;
;   Note 2:  In theory this code should
;		1) save the state of the interrupts
;		2) disable interrupts
;		3) process function
;		4) restore state of interrupts
;
;	     However, the following was done:
;		1) disable interrupts
;		2) process function
;		3) enable interrupts
;
;	     The following are the reasons for doing it the way it's done:
;		1) easier to code
;		2) probably no difference between theory
;		3) make sure interrupts are enabled
;
;   Alters: All
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

MouseDisable	proc	near

	call	ReallyDisable		; Make sure mouse is disabled
	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeIBM
	jne	@F			; Jump if not IBM mouse
	mov	ax,0c200h		; Mouse services
					; AL = 0 enable/disable mouse function
	mov	bh,al			; BH = 0 disable
	inc	[fInMouseCode]		; Indicate we're leaving
	int	15h
	dec	[fInMouseCode]		; Indicate we're executing

@@:
	mov	ax,352fh
	mov	[fMseDisable],al	; fMseDisable = TRUE
	cmp	[DosBox],FALSE		; Don't worry about INT 2F if in DOS box
	jne	@F
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Get INT_2F vector
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]	; Do we own this vector
	jne	MseDis11		; We no longer own this vector!
	cmp	bx,[Current_int_2F]
	jne	MseDis11		; We no longer own this vector!

;
; Restore INT_2F vector
;

	mov	dx,word ptr [int_2F_vector]
	mov	ax,word ptr [int_2F_vector + 2] ; Restore MOUSE save vector
	mov	cx,ds			; ES = mouse, two instructions
	mov	es,cx
	assume	es:mouse
	mov	ds,ax
	assume	ds:nothing
	mov	ax,252fh
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Restore INT_2F vector
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es			; Restore DS
	mov	ds,ax
	assume	ds:mouse

@@:
	mov	word ptr [int_2f_vector],0 ; Zeroed vector indicate success

MseDis11:
	mov	ax,3510h
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Get INT_10 vector
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]	; Do we own this vector
	jne	MseDis1			; We no longer own this vector!
	cmp	bx,[Current_int_10]
	jne	MseDis1			; We no longer own this vector!

;
; Restore INT_10 vector
;

	mov	dx,word ptr [int_10_vector]
	mov	ax,word ptr [int_10_vector + 2] ; Restore MOUSE save vector
	cmp	[fEgaSYS],false		; Is EGA.SYS present?
	jne	@F			;  Yes - skip
	cmp	[CardType],CTEga	; If not EGA card,
	jne	@F
	mov	dx,word ptr [int10vector] 
					; Else restore EGAINT10 save vector
	mov	ax,word ptr [int10vector + 2]

@@:
	mov	cx,ds			; ES = mouse, two instructions
	mov	es,cx
	assume	es:mouse
	mov	ds,ax
	assume	ds:nothing
	mov	ax,2510h
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Restore INT_10 vector
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es			; Restore DS
	mov	ds,ax
	assume	ds:mouse
	mov	word ptr [int_10_vector],0 ; Zeroed vector indicate success

MseDis1:

if 	AMSTRAD
	mov	ax,3509h		; Get keyboard vector
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]
	jne	ToMseDis2		; We no longer own this vector!
	cmp	bx,[Current_int_09]

ToMseDis2:
	je	@F
	jmp	MseDis2			; We no longer own this vector!

@@:
;
; Restore mouse keyboard interrupt vector
;

	inc	[fInMouseCode]		; Indicate we're leaving
	mov	dx,word ptr [int_09_vector]
	mov	ax,word ptr [int_09_vector + 2] ; Restore MOUSE save vector
	mov	ds,ax
	assume	ds:nothing
	mov	ax,2509h		; Keyboard vector
	int	21h			; Restore hardware interrupt vector
	mov	ax,es
	mov	ds,ax
	assume	ds:mouse
	dec	[fInMouseCode]		; Indicate we're executing
	mov	word ptr [int_09_vector],0 ; Zeroed save vector
					; indicates success
endif	; AMSTRAD

ifdef 	LCD
	mov	ax,3508h		; Get Timer vector
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]
	jne	To_MseDis2		; We no longer own this vector!
	cmp	bx,[Current_int_08]

To_MseDis2:
	jne	MseDis2			; We no longer own this vector!

;
; Restore mouse timer interrupt vector
;

	inc	[fInMouseCode]		; Indicate we're leaving
	mov	dx,word ptr [int_08_vector]
	mov	ax,word ptr [int_08_vector + 2] ; Restore MOUSE save vector
	mov	ds,ax
	assume	ds:nothing
	mov	ax,2508h		; Timer vector
	int	21h			; Restore hardware interrupt vector
	mov	ax,es
	mov	ds,ax
	assume	ds:mouse
	dec	[fInMouseCode]		; Indicate we're executing
	mov	word ptr [int_08_vector],0 ; Zeroed save vector
					; indicates success
endif	; LCD

if	HP
	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeHP
	je	@F			; Jif HP present
	jmp	NoHPdisable		; Else skip HP stuff

@@:
	xor	dl,dl			; Else indicate restore
	cmp	[HP_mse_dev_num],dl	; No mouse present?
	je	@F			; ..then don't re-map old parent
	call	map_HP_mse_parent	; Re-map old parent
	assume	es:nothing

@@:
	mov	al,[HP_hw_vector_num]	; Check HP hardware vector
	mov	ah,35h			; Get vector
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]	; Is it ours?
	jne	@F			; No, don't restore original
	cmp	bx,[Current_HP_int]
	jne	@F			; We no longer own this vector!
	mov	al,[HP_hw_vector_num]
	mov	dx,ds
	mov	es,dx
	assume	es:mouse
	lds	dx,[HP_hw_vector]
	assume	ds:nothing
	mov	ah,25h			; Set vector function
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Restore original hardware vector
	dec	[fInMouseCode]		; Indicate we're executing
	mov	di,es
	mov	ds,di
	assume	ds:mouse
	mov	word ptr [HP_hw_vector],0 ; Indicate success

@@:
	mov	di,word ptr [int_HW_vector] ; Saved IP
	or	di,di			; Any vector to restore?
	jz	HPdis3			; No, jump
	mov	dx,[HP_DS_Save]		; Saved DS
	mov	es,word ptr [int_HW_vector + 2] ; Saved CS
	assume	es:nothing
	push	bp			; Save frame pointer
	mov	bp,0012h		; V_SYSTEM driver call
	mov	ah,06h			; F_INS_XCHGFIX vector install func
	mov	bx,00cch		; V_LHPMOUSE vector address
	push	ds
	cli
	call	HPexBios
	assume	ds:nothing, es:nothing
	pop	ds			; DS = Data segment
	assume	ds:mouse
	mov	ax,cs			; Get our code segment
	mov	bp,es			; Get returned code segment
	cmp	ax,bp			; Are they the same?
	jne	@F			; No - skip
	cmp	di,[IntRoutine]		; They were ours, were they not?
	jne	@F			; Oops
	sti
	pop	bp			; Restore frame pointer
	mov	word ptr [int_HW_vector],0 ; Zeroed save vector indicates success
	jmp	short HPDis3

@@:					; Oops - they were not ours,
					; exchange them back
	mov	ah,06h			; F_INS_XCHGFIX
	mov	bp,12h			; It's easier this way...
	push	ds
	call	HPexBios
	assume	ds:nothing, es:nothing
	sti				; Whew!
	pop	ds			; DS = Data segment
	assume	ds:mouse
	pop	bp			; Restore frame pointer
	jmp	short MseDis2

HPdis3:
	cmp	word ptr [HP_hw_vector],0 ; Will be zero if both success
	je	MseDisHP
	jmp	short MseDis2

NoHPdisable:
endif	; HP

	mov	al,[Vector]
	mov	ah,35h
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]
	jne	MseDis2			; We no longer own this vector!
	cmp	bx,[Current_HW_int]
	jne	MseDis2			; We no longer own this vector!

;
; Restore mouse hardware interrupt vector
;

	push	ds			; Save DS for Int 21
	mov	al,[Vector]
	mov	ah,25h
	inc	[fInMouseCode]		; Indicate we're leaving
	lds	dx,[int_HW_vector]
	assume	ds:nothing
	int	21h			; Restore hardware interrupt vector
	pop	ds			; Restore DS
	assume	ds:mouse
	dec	[fInMouseCode]		; Indicate we're executing
	mov	word ptr [int_HW_vector],0 ; Zeroed save vector indicates success

if	HP

MseDisHP:
endif	; HP

	cmp	word ptr [int_2f_vector],0
	jne	MseDis2			; All vectors not successfully restored
	cmp	word ptr [int_10_vector],0
	je	@F			; Successfully restored all interrupts

MseDis2:
	mov	ax_reg[bp],-1		; Else indicate int routine(s) active

@@:
	mov	ax,word ptr [int_33_vector + 2]
	mov	es_reg[bp],ax
	mov	ax,word ptr [int_33_vector]
	mov	bx_reg[bp],ax

if2	; Pass 2 of the assembler
.errnz		($ - Restore8259Mask)	; Drop into Restore8259Mask
endif	; Pass 2 of the assembler

MouseDisable	endp

;-----------------------------------------------------------------------
; Restore8259Mask  -- Save original 8259 mask
;
; Entry: None
;
; Exit:  None
;
; Alters: AX, DX
;
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

Restore8259Mask		proc	near

if	HP
	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeHP ; HP mouse?
	je	@F			; Yes - skip
endif	; HP

	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeIBM
	je	@F			; Jump if IBM mouse
	mov	dx,[MaskPort]
	in	al,dx			; Get current value
	IODelay
	mov	ah,[mask_8259]		; Get 8259 mask bit
	and	al,ah
	not	ah
	and	ah,[Orig_mask_8259]	; Get original value
	or	al,ah
	out	dx,al			; Set original 8259 mask

@@:
	ret

Restore8259Mask		endp

;*************************************************************************
;
; FUNCTION 32: Enable mouse driver (reinstalls vectors if necessary)
;
;   Input:  AX	=   32
;
;   Output: AX = mouse status (0 if not installed, -1 if all is OK)
;
;    Note :  In theory this code should
;		1) save the state of the interrupts
;		2) disable interrupts
;		3) process function
;		4) restore state of interrupts
;
;	     However, the following was done:
;		1) disable interrupts
;		2) process function
;		3) enable interrupts
;
;	     The following are the reasons for doing it the way it's done:
;		1) easier to code
;		2) probably no difference between theory
;		3) make sure interrupts are enabled
;
;   Alters: All
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

MouseEnable	proc	near

	call	ReallyDisable		; Make sure mouse is disabled
	mov	es,[ActiveSegment]
	assume	es:nothing

ifndef	V820
	cmp	[fEMM],false		; Using EMM?
	jne	MseEnb55		;  Yes - skip
endif	; NOT V820

	cmp	word ptr [int_2F_vector],0
	jne	MseEnb55		; Vector never disabled!
	cmp	[DosBox],FALSE		; Don't worry about INT 2F if in a DOS box
	jne	MseEnb55
	mov	ax,352Fh
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]
	jne	@F			; We no longer own this vector!
	cmp	bx,[Current_int_2F]
	je	MseEnb55		; We still own this vector!

;
; Restore interrupt vector 2FH
;

@@:
	mov	word ptr [int_2F_vector],bx
	mov	word ptr [int_2F_vector + 2],es
	mov	ax,ds
	mov	es,ax
	assume	es:mouse
	mov	dx,[Current_int_2F]
	mov	ax,[ActiveSegment]
	mov	ds,ax
	assume	ds:nothing
	mov	ax,252Fh
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Restore hardware interrupt vector
	mov	ax,es
	mov	ds,ax
	assume	ds:mouse
	dec	[fInMouseCode]		; Indicate we're executing

MseEnb55:
	cmp	word ptr [int_10_vector],0
	jne	MseEnb2
	mov	ax,3510h
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Get INT_10 vector
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]
	jne	@F
	cmp	bx,[Current_int_10]
	je	MseEnb2			; We still own this vector!

;
; Restore INT_10 vector
;

@@:
	mov	di,offset mouse:int_10_vector
	mov	mouse:[di],bx

	cmp	[CardType],CTEga	; If not EGA card,
	jne	SetInt10Vector		; Don't install EGAINT10 vector
	cmp	[fEgaSYS],false		; Is EGA.SYS present?
	jne	SetInt10Vector		; Don't install EGAINT10 vector

	mov	word ptr [Int10Vector],bx
	mov	ax,[ActiveSegment]

Offset_Int10Routine	equ	$ + 2	; Used for patching

	mov	word ptr mouse:[di],offset MOUSE:Int10Routine ; Get EGAINT10 offset

ifdef	V820
	mov	mouse:[di+2],ax
else	; NOT V820
	mov	mouse:[si],ax
endif	; NOV V820

SetInt10Vector:
	mov	ax,ds
	mov	es,ax
	assume	es:MOUSE
	mov	dx,[Current_int_10]	; Set new value of vector(MOUSE)
	mov	bx,[ActiveSegment]
	mov	ds,bx
	assume	ds:nothing
	mov	ax,2510h

	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Set new value of vector(EGAINT10)
	mov	ax,es
	mov	ds,ax
	assume	ds:MOUSE
	dec	[fInMouseCode]		; Indicate we're executing

MseEnb2:

if	HP
	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeHP
	jne	@F			; Jif HP not present
	jmp	MseEnbHP		; Jif HP present

@@:
endif	; HP

	cmp	word ptr [int_HW_vector],0
	jne	MseEnb4			; Vector never disabled!
	mov	al,[Vector]
	mov	ah,35h
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]
	jne	@F			; We no longer own this vector!
	cmp	bx,[Current_HW_int]
	je	MseEnb4			; We still own this vector!

;
; Restore mouse hardware interrupt vector
;

@@:
	mov	word ptr [int_HW_vector],bx
	mov	word ptr [int_HW_vector + 2],es
	mov	ax,ds
	mov	es,ax
	assume	es:mouse
	mov	dx,[Current_HW_int]
	mov	ax,[ActiveSegment]
	mov	ds,ax
	assume	ds:nothing
	mov	ah,25h
	mov	al,[Vector]
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Restore hardware interrupt vector
	mov	ax,es
	mov	ds,ax
	assume	ds:mouse
	dec	[fInMouseCode]		; Indicate we're executing

MseEnb4:
	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeIBM

ifdef	LCD
	jne	MseEnbLCD		; Jump if not IBM mouse
else	; NOT LCD
	jne	MseEnb5			; Jump if not IBM mouse
endif	; NOT LCD

	mov	ax,0c207h		; Mouse int 15 functions
	mov	bx,ds			; ES <- DS
	mov	es,bx			; ES:BX <- Hardware int handler address
	assume	es:mouse

Offset_IntSpaceEnd1	equ	$ + 1	; Used for patching

	mov	bx,offset MOUSE:HWIntStub + 2
	inc	[fInMouseCode]		; Indicate we're leaving
	int	15h
	mov	ax,0c200h		; Mouse int 15 functions
					; Enable/disable
	mov	bh,1			; Enable
	int	15h
	dec	[fInMouseCode]		; Indicate we're executing

if	AMSTRAD

MseEnbKB:
	cmp	word ptr [int_09_vector],0

ifdef	LCD
	jne	MseEnbLCD		; Vector never disabled!
else	; NOT LCD
	jne	MseEnb5			; Vector never disabled!
endif	; NOT LCD

	mov	ax,3509h
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]
	jne	@F			; We no longer own this vector!
	cmp	bx,[Current_int_09]

ifdef	LCD
	je	MseEnbLCD			; We still own this vector!
else	; NOT LCD
	je	MseEnb5			; We still own this vector!
endif	; NOT LCD

;
; Restore mouse keyboard interrupt vector
;

@@:
	mov	word ptr [int_09_vector],bx
	mov	word ptr [int_09_vector + 2],es
	mov	ax,ds
	mov	es,ax
	assume	es:mouse
	mov	dx,[Current_int_09]
	mov	ax,[ActiveSegment]
	mov	ds,ax
	assume	ds:nothing
	mov	ax,2509h
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Restore hardware interrupt vector
	mov	ax,es
	mov	ds,ax
	assume	ds:mouse
	dec	[fInMouseCode]		; Indicate we're executing

endif	; AMSTRAD

ifdef	LCD

MseEnbLCD:
	cmp	word ptr [int_08_vector],0
	jne	MseEnb5			; Vector never disabled!
	mov	ax,3508h
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]
	jne	@F			; We no longer own this vector!
	cmp	bx,[Current_int_08]
	je	MseEnb5			; We still own this vector!

;
; Restore mouse timer interrupt vector
;

@@:
	mov	word ptr [int_08_vector],bx
	mov	word ptr [int_08_vector + 2],es
	mov	ax,ds
	mov	es,ax
	assume	es:mouse
	mov	dx,[Current_int_08]
	mov	ax,[ActiveSegment]
	mov	ds,ax
	assume	ds:nothing
	mov	ax,2508h
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Restore hardware interrupt vector
	mov	ax,es
	mov	ds,ax
	assume	ds:mouse
	dec	[fInMouseCode]		; Indicate we're executing

endif	; LCD

MseEnb5:
	assume	es:nothing
	mov	ax,47			; Mouse hardware reset
	int	33h			; Try to reset the mouse
	mov	[bp].ax_reg,ax		; Return error code to user
	or	ax,ax			; Was there an error?
	jz	MseError		; Yes - skip
	mov	[fMseDisable],false
	jmp	ReallyEnable		; Make sure mouse is enabled

MseError:
	mov	al,31			; Mouse disable function
					; (AH still 0 from previous call)
	int	33h			; (Mouse enabled as a side effect)
	assume	es:nothing
	ret

if	HP

MseEnbHP:
	cmp	word ptr [int_HW_vector],0
	jne	MseEnbHP2		; Vector never disabled!
	push	bp			; Save stack frame
	mov	di,cs
	mov	es,di			; Our CS
	assume	es:mouse
	mov	di,[IntRoutine]		; Our IP
	mov	dx,[HP_DS_Save]		; Their DS (avoids int10 chain probs)
	mov	bp,0012h		; V_SYSTEM driver call
	mov	ah,06h			; F_INS_XCHGFIX vector install func
	mov	bx,00cch		; V_LHPMOUSE vector address
	push	ds
	call	HPexBios
	assume	ds:nothing, es:nothing
	pop	ds			; DS = Data Segment
	assume	ds:mouse
	pop	bp			; Restore stack frame
	mov	cx,cs			; Same regs hold exchanged values
	mov	ax,es			; Compare them to ours
	cmp	ax,cx
	jne	@F			; Save them if different
	cmp	di,[IntRoutine]
	je	MseEnbHP2

;
; Restore mouse hardware interrupt vector
;

@@:
	mov	word ptr [int_HW_vector],di
	mov	word ptr [int_HW_vector + 2],es
	mov	[HP_DS_Save],dx

MseEnbHP2:
	cmp	word ptr [HP_hw_vector],0
	jne	MseEnbHP3		; Vector never disabled!
	mov	al,[HP_hw_vector_num]	; Check HP hardware vector
	mov	ah,35h			; Get vector
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	cmp	bx,[Current_HP_int]	; IP same as ours?
	jne	@F			; No, jump
	mov	ax,es
	cmp	ax,[ActiveSegment]	; CS same as ours?
	je	MseEnbHP3		; Yes, jump

@@:
	mov	word ptr [HP_hw_vector],bx
	mov	word ptr [HP_hw_vector + 2],es
	mov	ax,ds
	mov	es,ax
	assume	es:mouse
	mov	dx,[Current_HP_int]
	mov	ax,[ActiveSegment]
	mov	ds,ax
	assume	ds:nothing
	mov	al,[HP_hw_vector_num]	; DS:DX already set up
	mov	ah,25h			; Replace HP hardware vector
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h
	mov	ax,es
	mov	ds,ax
	assume	ds:mouse
	dec	[fInMouseCode]		; Indicate we're executing

MseEnbHP3:
	call	HP_mse_search		; Look for HP mouse on HIL
	assume	es:nothing
	cmp	[HP_mse_dev_num],0	; Non-zero # indicates present
	je	@F
	mov	dl,true			; Indicate map us as parent
	call	map_HP_mse_parent	; Map us as parent driver of
					; HP mouse PGID
	assume	es:nothing

@@:
	jmp	MseEnb5
endif	; HP

MouseEnable	endp

;*************************************************************************
;
; FUNCTION 33: Software reset
;
;   Input:  AX	=   33
;
;   Output: AX	=   -1 if mouse driver installed, otherwise 33
;	    BX	=   2 (if AX = -1 )
;
;   The mouse driver is reset to the following default values:
;
;	Parameter			Value
;	---------			-----
;	Cursor Position			Center of screen
;	Internal cursor flag		-1 (cursor hidden)
;	Graphics cursor			Arrow
;	Text cursor			Reverse video block
;	Interrupt call mask		All 0 (no int subroutine specified,
;					    except for subroutines installed
;					    by function 24)
;	Horiz mickey-per-pixel ratio	8 to 8
;	Vert mickey-per-pixel ration	16 to 8
;	Double-speed threshold		64 mickeys per second
;	Min horiz cursor position	0
;	Max horiz cursor position	Current display-mode x-value minus 1
;	Min vert cursor position	0
;	Max vert cursor position	Current display-mode y-value minus 1
;
;   Alters: All
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

call33		proc	near

IF	HP
	mov	al,[number_buttons]
	xor	ah,ah
	mov	bx_reg[bp],ax		; Indicate # of buttons
ELSE	; NOT HP
	mov	bx_reg[bp],number_buttons ; Indicate a two button mouse
ENDIF	; NOT HP

	mov	[text_and_mask],DfltTextAndMask ; Text cursor = inverting box
	mov	[text_xor_mask],DfltTextXorMask
	xor	ax,ax			; AX = Convenient 0
	cli				; No interrupts for init sequence
	mov	[fText],al		; Default is software text cursor
	dec	ax			; AX = -1
	mov	ax_reg[bp],ax		; Always return -1 (this used to return
					; fExist, but fExist is 0 or -1.
					; If failure in the future, return 33)

;
; Normal mouse initialization
;

	cmp	[fSprite],FALSE		; Are we on C&T Sprite board?
	je	@F			;  No - skip
	call	BuildSpriteCursor
	assume	es:mouse

@@:
	jmp	ResetMouseDefaults	; Reset mouse parameters

call33		endp

;*************************************************************************
;
; FUNCTION 34: Set foreign language number
;   Input:  AX = 34
;	    BX = language number (from Function 35)
;
;   Output: none
;
;   Alters: none
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SetLanguage	proc	near

if	Intl AND NOT IBM
	cmp	bx,MaxLanguage		; Is language in range?
	ja	@F			;  No - skip
	mov	byte ptr [Language],bl	; Reset the Language value

@@:
endif	; Intl AND NOT IBM

	ret

SetLanguage	endp

;*************************************************************************
;
; FUNCTION 35: Get foreign language number
;
;   Input:  AX = 35
;
;   Output: BX = Foreign language number
;		    (0=English/1=French/2=Dutch/3=German/4=Swedish/5=Finnish
;		     6=Spanish/7=Portugeese/8=Italian)
;
;   Alters: AX
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetLanguage	proc	near

if	IBM or NOT Intl
	mov	bx_reg[bp],0		; BX <-- Language (English)
else	; NOT (IBM or NOT Intl)
	mov	ax,[Language]
	mov	bx_reg[bp],ax		; BX <-- Language
endif	; NOT (IBM or NOT Intl)

	ret

GetLanguage	endp

;*************************************************************************
;
; FUNCTION 36: Get the mouse version number
;
;   Input:  AX = 36
;
;   Output: BH = Major version number
;	    BL = Minor version number
;	    CH = Mouse Type (0=unknown, 1=Bus, 2=Serial, 3=InPort, 4=IBM)
;	    CL = IRQ#
;
;   Alters: AX
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetVersion	proc	near

	mov	ax,word ptr MOUSE:[MouseStateVars].SVMajorVer
					; Get major and minor version #s
	xchg	ah,al			; Swap them to pass back
	mov	bx_reg[bp],ax		; BX = Major + Minor number
	mov	ax,word ptr MOUSE:[MouseStateVars].SVMouseType
					; Get mouse type and IRQ #
	xchg	ah,al			; Swap them to pass back
	mov	cx_reg[bp],ax		; CX = Mouse type + IRQ number
	ret

GetVersion	endp


ifdef	LCD
; INPUT:  CX = length of AND mask for cursor in words
;	  DS:SI = point to start of AND mask for cursor
;
; ALTERS: AX, BX, CX

	assume	cs:mouse, ds:mouse, es:mouse, ss:nothing

MakeBlackCursor	proc	near

	push	si			; Save SI and DI
	push	di
	mov	di,si			; ES:DI = AND mask (DS:SI)
	mov	bx,cx			; BX = number of bytes per mask
	shl	bx,1
	add	si,bx			; Move SI to XOR mask
@@:
	lodsw				; Get a word from XOR mask
	xor	ax,0ffffh		; Flip word
	xor	ax,es:[di]		; XOR with corresponding AND mask
	mov	es:[di+bx],ax		; Save in XOR mask
	add	di,2
	loop	@B			; Do entire mask
	pop	di			; Restore registers
	pop	si
	ret

MakeBlackCursor	endp


; INPUT:  CX = length of AND mask for cursor in words
;	  DS:SI = point to start of AND mask for cursor
;
; ALTERS: AX, BX, CX

	assume	cs:mouse, ds:mouse, es:mouse, ss:nothing

MakeXORCursor	proc	near

	push	si			; Save SI and DI
	push	di
	mov	di,si			; ES:DI = AND mask (DS:SI)
	mov	bx,cx			; BX = number of bytes per mask
	shl	bx,1
@@:
	lodsw				; Get word from AND mask
	xor	ax,es:[di+bx]		; XOR with corresponding word from XOR mask
	stosw				; Save in AND mask
	loop	@B			; Do entire mask
	pop	di			; Restore registers
	pop	si
	ret

MakeXORCursor	endp


; INPUT:  DS:SI = point to cursor_save
;
; OUTPUT: DS:SI = point to cursor to draw on display
;
; ALTERS: AX, BX, CX, DI

	assume	cs:mouse, ds:mouse, es:mouse, ss:nothing

reset_LCD	proc	near

	mov	[fLCDSolution],SMALL
	cmp	[fLCDtype],SMALL
	je	@F
	cmp	[fLCDgrow],false
	jne	@F
	mov	al,[fLCDType]
	mov	[fLCDSolution],al

@@:
	mov	di,offset MOUSE:SmallCursor
	mov	cx,32
	rep	movsw
	mov	si,offset MOUSE:LCDGraphicsMask
	mov	di,offset MOUSE:LargeCursor
	mov	cx,16
	rep	movsw
	mov	si,offset MOUSE:cursor_save+32
;	mov	di,offset MOUSE:LargeCursor+32
	mov	cx,16
	rep	movsw
	mov	si,offset MOUSE:SmallCursor
	cmp	[fLCDColor],NORMAL
	je	reset_LCD_done
	mov	si,offset MOUSE:LargeCursor
	mov	cx,16
	cmp	[fLCDColor],INVERSE
	jne	doxor
	call	MakeBlackCursor
	mov	si,offset MOUSE:SmallCursor
	mov	cx,16
	call	MakeBlackCursor
	jmp	short reset_LCD_done

doxor:
	call	MakeXORCursor
	mov	si,offset MOUSE:SmallCursor
	mov	cx,16
	call	MakeXORCursor

reset_LCD_done:
	mov	si,offset MOUSE:SmallCursor  ; Guess small cursor
	cmp	[fLCDSolution],SMALL	     ; LCD solution active with large cursor?
	je	@F			     ;  NO - skip
	mov	si,offset MOUSE:LargeCursor  ; Use large cursor

@@:
	ret

reset_LCD	endp
endif	; LCD


code	ends

	end
