;-------------------------------------------------------------------------
; This file has been created to accommodate VIDEO7 (Hardware Cursor)
; supported by VIDEO Seven, Inc. Fastwrite & VRAM VGA.
; If VIDEO7 is defined at assembly time, VIDEO7 code will be generated.
; Undefine VIDEO7, to get software cursor driver.
;
; This code will be thrown out at run time if the user is not on a Video7
; board.
;
;
; The following routines are all chunks of code which were removed from
; the other include files such that the minimum code size could be maintained
;
; Cameron Ferroni w-camf 11/20/1989
;
; Mon 03-Jun-1991 -by-  John Brenneise (HP) & Ken Robertson (MS)
;	Modified so that all extended planar modes are supported.
;	this includes the reading of the pointer pattern bank select bits
;	in extensions register 0FFh and the saving, setting and restoring of
;	the CPU side 256k bank select bits in extension register 0F6h
;	so that the pointer pattern get written to the correct bank.
;
; Mon 03-Jun-1991 -by- John Brenneise (HP) & Ken Robertson (MS)
;	Added code to determine pixel width status and adjust X coordinates
;	accordingly.
;
;-------------------------------------------------------------------------

;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include mousevar.inc
	include cursor.inc
	include	setmasks.inc
	include	local.inc

;
; P U B L I C S
;

	public	StartStBlock8, SetV7DisplayMode, Video7SetTextCursor
	public	Erasev7hw, fGraphFlag, video7_and_mask, video7_xor_mask
	public	LoadV7GraphicsCursor, v7_old_screen, v7_old_screen_2
	public	DrawV7Cursor, draw_cursor, V7RestoreScreen
	public	v7_screen_buffer, v7_screen_buffer_2, SetV7PageSegSize
	public	SetV7DefaultParameters, cur_mode
	public	Video7DataStart, Video7DataSize

;
; C O N S T A N T S
;

SEQ_MEM_MODE	equ	04h		; Sequencer Memory Mode Reg
GRAF_MODE	equ	05h		; Graphics Controller Mode Reg

GC_INDEX	equ	03CEh		; Graphics Controller Index register
GC_READ_MAP	equ	004h		; Graphics Controller Read Map Select Reg
GC_MODE		equ	005h		; Graphics Controller Mode Reg
GC_MISC		equ	006h		; Graphics Controller Miscellaneous Reg

GRAF_MISC	equ	06h		; GDC misc. register
ATTR_INDEX	equ	03C0h		; Attribute Controller register
SC_INDEX	equ	03C4h		; Sequence Controller Index register
SC_CLOCK	equ	001h		; Sequence Controller Clocking Mode
SC_MAP		equ	002h		; Sequence Controller Map Mask
SC_MEM		equ	004h		; Sequence Controller Memory Mode
SC_EXTC		equ	006h		; Sequence Controller Extended Regs
SC_PPA		equ	094h		; Pointer Pattern Address
SC_PXH		equ	09ch		; High byte of pointer X start index
SC_PXL		equ	09dh		; Low byte of pointer X start index

SC_PYH		equ	09eh		; High byte of pointer Y start index
SC_PYL		equ	09fh		; Low byte of pointer Y start index
SC_LATCH0	equ	0a0h		; Graphics Controller Latch Plane 0
SC_LATCH1	equ	0a1h		; Graphics Controller Latch Plane 1
SC_LATCH2	equ	0a2h		; Graphics Controller Latch Plane 2
SC_LATCH3	equ	0a3h		; Graphics Controller Latch Plane 3
SC_CURS		equ	0a5h		; Cursor Attributes
SC_FB_CONTROL	equ	0feh		; For v7vga only - used with opaque text
SC_PPA_BANK	equ	0ffh		; Bank select reg for pointer pattern
DEFAULT_PPA_NUM equ	0feh		; Default pointer pattern bank
CURS_OFF	equ	07fh		; Turns off graphics cursor
CURS_ON		equ	080h		; Turns on graphics cursor
SEQ_EXT_WRITE_CONTROL	equ	0f3h	; For VRAM VGA only
ENABLE_EXT	equ	0EAh 		; Value to enable extensions

ER_BANK_SEL	equ	0F6h 		; 256K bank select
ER_PAGE_SEL	equ	0F9h 		; Extended page select (bit 0)
MISC_OUTPUT	equ	03C2h		; Miscellaneous Output register
MISC_INPUT	equ	03CCh		; Miscellaneous Output register read

CRTC_MAX_SCAN_LN	equ	09h	; Char Cell Height register in CRTC

MAX_HORIZ	equ	640		; Pixels per scan line

CUR_ICON_WIDTH	equ	4		; Cursor width in bytes
CUR_HEIGHT	equ	32		; Cursor height in scan lines
DefaultPPA	equ	0ff80h		; Default Pointer Pattern Address
DefaultPPAEnd	equ	0ffbfh		; Address of last byte of Pointer
					;   Pattern


data	segment word public 'DATA'

;
; V A R I A B L E S
;

Video7DataStart		equ	$

	BgState	8

video7_and_mask db	maxcursize dup (11111111b)
		db	4 * 16 dup (11111111b)

video7_xor_mask db	maxcursize dup (00000000b)
		db	4 * 16 dup (00000000b)

	EnState	8

if2	; Pass 2 of the assembler
.errnz	OpSizeStBlock8 - SizeStBlock8
endif	; Pass 2 of the assembler

MaxScanLineReg	db	?		; Gets contents of CRTC Reg 9 at
					; Mode Change.  Used in draw_cursor
fGraphFlag	db	?		; False[True] if soft[hard]ware
					; graphic cursor
fShifted	db	false		; Are shifted mask loaded?
x_shift		db	0		; Shift amount in X direction
y_shift		db	0		; Shift amount in Y direction
charxphy	dw	?		; Dots per char in X direction
charyphy	dw	?		; Dots per char in Y direction
cur_mode	dw	?		; Current cursor type
TextSoftCursor	db	32 dup (0ffh)	; and mask
		db	32 dup (000h)	; xor mask
EgaTextSave	db	4 dup (?)	; Values for GC_INDEX, GC_READ_MAP,
					;    GC_MODE, GC_MISC

		NOP			; kludge to force even in a byte segment
;*********************************
public	VIDEO7_EVEN_LABEL
VIDEO7_EVEN_LABEL label byte
;*********************************
;		even

v7_old_screen	db	maxcursize dup (?) ; Screen image of old cursor position
v7_old_screen_2	db	7 * maxcursize dup (?) ; Screen image of old cursor position
					; for V7 ext. 256 color modes, size
					; must be 8 times as much

;		even

;	Buffers to save cursor data in (planes 0 & 1 and planes 2 & 3)
v7_screen_buffer   db	(maxbufsize + 1) dup (?) ; [why "+1"?]
v7_screen_buffer_2 db	7 * (maxbufsize + 1) dup (?) ; [why "+1"?]
					; for V7 ext. 256 color modes, size
					; must be 8 times as much

Video7DataSize	equ	($ - Video7DataStart)

data	ends

code	segment	byte public 'CODE'

;*****************************************************************************
;
; V7RestoreScreen	Code From: LOCAL.INC -> EraseCursor
;			Called by: CURSOR.INC -> RestoreVideoScreen		
;
; Special handling to erase the V7 graphics hardware cursor 
;
;   Input:  AL = 0
;	    BX -> fOldValid
;
;   Output: none
;
;   Alters: none
;
;*****************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

V7RestoreScreen	proc near

	cmp	MOUSE:[bx],al		; Does old screen contain a valid image?
	je	V7RSReturn		; Branch if no cursor displayed
	mov	MOUSE:[bx],al		; Cursor no longer displayed
	cmp	byte ptr [celly_size],1	; Text mode?
	je	@F			;  No - restore graphics cursor
	cmp	[fText],al		; Software text cursor?
	je	BOOREC2			;  Yes - restore software text cursor
	ret

;
; Restore display memory under the graphics cursor
;				********

@@:
	cmp	[fGraphFlag],al		; Software graphics cursor?
	je	EGCsoftcur		;  Yes - restore software cursor

;
; Erase hardware graphics cursor
;
;	Save the state of the sequencer index.
;
	
BOOREC2:

if2	; Pass2 of the assembler
.errnz		($ - Erasev7hw)		; Drop into Erasev7hw
endif	; Pass2 of the assembler

;*****************************************************************************
;
; Erasev7hw - Erase video 7 hardware cursor
;
;   Input:  none
;
;   Output: none
;
;   Alters: AX
;
;*****************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

Erasev7hw	proc	near

	push	dx			; Save environment
	mov	dx,EGA_BASE + SEQ_ADDR	; Get address of sequencer register
	cli				; Critical section
	in	al,dx			; Read sequencer index
	IODelay
	push	ax			; Save index

;
; Turn off the hardware graphics cursor.
;

	mov	al,SC_CURS		; Write cursor attributes
	out	dx,al
	IODelay
	inc	dx
	in	al,dx			; Get extensions cursor control register
	IODelay
	and	al,CURS_OFF		; Turn off the graphics cursor bit...
	out	dx,al			; ...and turn off the graphics cursor
	IODelay
	dec	dx
	pop	ax			; Retrieve sequence index
	out	dx,al			; Restore original sequencer index
	sti				; End critical section
	pop	dx			; Restore enviroment

V7RSReturn:				; Mind if we use your ret?  Thanks.
	ret

Erasev7hw	endp

;
; Erase software graphics cursor
;

EGCsoftcur:
	jmp	ccts1			; Was copySaveToScreen

V7RestoreScreen	endp


;*****************************************************************************
;
; DrawV7Cursor		Code From: LOCAL.INC -> UpdateGraphicsCursor
;			Called by: CURSOR.INC -> Move_Cursors		
;
; Special handling to load graphics hardware cursor pattern 
;
;   Input:  BX = [x_cursor]
;	    AX = [y_cursor] - [y_cur_center]
;
;   Output: Carry Set => intersection with off region
;
;   Alters: AX, BX, CX, DX
;
;*****************************************************************************


	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

DrawV7Cursor	proc	near

	and	bl,11111000b		; BX <- X co-ordinate of left-most bit
					; of left-most byte containing cursor
	CalcGraphicsCursorMax		; Calculate cursor x and y max
	call	check_region		; Set carry if cursor within the
					; conditional off region
	pushf				; Save carry flag
	mov	cx,1
	cmp	[celly_size],cx		; Graphics mode?
	je	ugcgraph		;  Yes - skip
	mov	ax,[y_cell]		; y co-ordinate
	imul	[charyphy]
	idiv	[celly_size]
	mov	[y_cell],ax
	mov	ax,[x_cell]		; x co-ordinate
	imul	[charxphy]
	idiv	[cellx_size]
	mov	[x_cell],ax
	jmp	short UGC2		; done

ugcgraph:
	cmp	[cellx_size],cx		; cellx_size == 1?
	jne	@F			;  No - convert virtual to real pixel
	cmp	[fShiftXMode],false	; EGA or VGA 320x200 (mode 0dh or 13h)?
	je	UGC2			; No - skip

@@:
	sar	[x_cell],cl 		; Convert virtual to real pixel

UGC2:
	popf				; Restore carry flag

	ret

DrawV7Cursor	endp


;*****************************************************************************
;
; SetV7DisplayMode	Code From: EGA.ASM -> SetDisplayMode
;			Called by: FUNCTION.INC -> Reset_Mouse		
;
; Special handling to determine the display mode on a Video7 Card
;
;   Input:  AX = video mode
;
;   Output: AX = video mode
;
;   Alters: BX, CX, DX
;	    Saves Flags
;
;*****************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetV7DisplayMode proc near

	pushf				; Save interrupt state
	push	ax			; save video mode
	mov	ax,6f04h		; Video7 Specific Function Call
					; Function 4:
					; Returns:
					;	AL = Current Video Mode
					;	BX = Horizontal Colums/Pixels
					;	CX = Vertical Rows/Pixels
	inc	[fInMouseCode]
	int	10h
	dec	[fInMouseCode]
	and	al,01111111b		; Clear "clear regen" bit
	cmp	al,Mode40h		; Is this extended?
	jb	NotV7Extended		; No - skip
	add	sp,2			; remove saved video mode
	cmp	al,Mode45h		; Is it a Text mode?
	ja	@F			; No - skip
	shl	bx,1			; Yes, multiply columns by width
	shl	bx,1
	shl	bx,1

@@:
	mov	[max_horizontal],bx	; Put columns into MaxHorizontal
	jmp	short @F   
			
NotV7Extended:
	pop	ax			; Get original video mode
	mov	[max_horizontal],MAX_HORIZ ; Standard 640 wide

@@:
	and	al,01111111b		; Clear "clear regen" bit
	push	ax			; Save video mode

;
; Save V7 Interrupt State
;

	mov	[videoMode],al		; New video mode number
	mov	dx,EGA_BASE + SEQ_ADDR	; Sequencer extended registers
	mov	al,SC_EXTC
	cli
	out	dx,al
	IODelay
	inc	dx
	mov	al,ENABLE_EXT	 	; Enable extended registers	
	out	dx,al
	pop	ax			; Get video mode

	call	SetMasks	 	; [Set mode and hdw dependent vars] 
	assume	es:nothing

;
; Special handling to set graphics hardware cursor pattern address
;
;

;
; Set Up The 200-400 Conversion Variable to reflect the contents of port 3d4
; Index Register 9 - Max_Scan_Ln
;

	mov	dx,[cursor_hardware]	; Save Current Index Pointer

	in	al,dx
	IODelay
	push	ax
	mov	al,CRTC_MAX_SCAN_LN	; Save current max scan lines
	out	dx,al
	IODelay
	inc	dx
	in	al,dx

	mov	[MaxScanLineReg],al	; Save this for use in draw_cursor

	IODelay
	dec	dx			; Need To Restore Old Index Pointer

	pop	ax
	out	dx,al			; Actually Restore Old Index Pointer


	cmp	[celly_size],1		; Graphics mode?
	jne	HSM2			;  No - skip
	cmp	[fGraphFlag],false	; Software graphics cursor?
	je	GeneralV7Ret		;  Yes - Skip if 256 color mode

HSM2:
	mov	dx,EGA_BASE + SEQ_ADDR  ; Assume mode < 4 or > 6
	mov	ax,(DEFAULT_PPA_NUM SHL 8) OR SC_PPA
	cmp	[videoMode],Mode6	; Skip if [videoMode] > 6 or < 4
	ja	SDMcgax
	cmp	[videoMode],Mode3
	jbe	SDMcgax
	mov	ah,DEFAULT_PPA_NUM - 80h ; Set PPA at df80h

SDMcgax:
	OutWord				; Set PPA at ff80h 
	mov	al,SC_PPA_BANK
	IODelay
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	and	al,9fh			; Force PPA to 256K bank 0

ifdef	V820
	cmp     [videoMode],Mode65H
	jb	pointerInBankZero	; bank 1 for mode 65 through 69
	cmp	[videoMode],Mode66H
	je	pointerInBankZero	; except for mode 66
	or      al,20h
	cmp	[videoMode],Mode6AH
	jb	pointerInBankZero	; bank 3 for mode 6A
	or	al,60h
pointerInBankZero:
endif	; V820

	out	dx,al			; Set PPA bank

GeneralV7Ret:
	popf				; Restore interrupt state
	ret

SetV7DisplayMode endp

;*****************************************************************************
;
; LoadV7GraphicsCursor	Code From: LOCAL.INC -> SaveMasks
;			Called by: CURSOR.INC -> Move_Cursors		
;
; Special handling to load graphics hardware cursor pattern 
;
;   Input:  none
;
;   Output: none
;
;   Alters: AX,BX,CX,SI,DI,DS,ES
;
;*****************************************************************************

	assume	cs:MOUSE, ds:nothing, es:MOUSE, ss:nothing


LoadV7GraphicsCursor proc near

;
; Special handling to load graphics hardware cursor pattern to Video RAM
;

	push	ds
	push	es
	pop	ds
	assume	ds:MOUSE
	cmp	[celly_size],1		; Graphics mode?
	jne	LGCload			;  No - skip
	cmp	[fGraphFlag],false	; Software graphics cursor?
	je	LGCdone
LGCload:
	call	load_cursor		; Load graphics cursor
LGCdone:
	pop	ds
	assume	ds:nothing
	ret

LoadV7GraphicsCursor endp




;*****************************************************************************
;
; SetV7PageSegSize	Code From: LOCAL.INC -> SetMasks
;			Called by: CURSOR.INC -> SetMasks
;
; Special handling to set the page segment size for the Video 7
;
;   Input:  none
;
;   Output: BX = Bytes per character
;	    CX = Number of scan lines
;	    DX = Page segment size
;
;   Alters: AX
;
;*****************************************************************************

	assume	cs:MOUSE, ds:abs0, es:MOUSE, ss:nothing

SetV7PageSegSize proc near


	mov	dx,[crt_len]		; ***** modify to load [page_seg_size]
					;	directly from crt_len
					;	for all the modes
	shr	dx,1
	shr	dx,1
	shr	dx,1
	shr	dx,1			; /16 to convert to segment value
					; ******
	mov	ax,[points]		; Get bytes per character
	mov	bx,ax
	mov	cl,[rows]		; Get rows on active screen
	inc	cx
	mul	cl
	mov	cx,ax			; CX = number of scan lines
	ret

SetV7PageSegSize endp

;*****************************************************************************
;
; SetV7DefaultParameters Code From: LOCAL.INC -> SetMasks
;			 Called by: CURSOR.INC -> SetMasks
;
; Special handling to set the original Display Mode Parameters for the Video7
;
;   Input:  BX = Bytes per character
;	    CX = Number of scan lines
;	    DX = Page segment size
;
;   Output: AH = 1
;
;   Alters: CX, DX
;
;*****************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetV7DefaultParameters proc near

	mov	[OddEven],ax		; ******
	cmp	ax,80			; More than 80 columns?
	jbe	@F			; No - skip
	shl	ax,1			; Calculate max_horizontal assuming
	shl	ax,1			; 8 bits per character
	shl	ax,1			; max_horizontal = bytes_per_line * 8
	mov	[max_horizontal],ax

@@:
	mov	[max_vertical],cx	; Save number of scan lines
	mov	[screen_size],16 * 1024 - 80
	mov	[page_seg_size],dx	; Save page segment size
	mov	[chary],bl		; Save byte per char (char height)
	mov	[charyphy],bx
	mov	byte ptr [celly_size],bl
	mov	cl,8
	mov	[charx],cl
	mov	[cellx_size],8
	cli
	mov	dx,SC_INDEX		; Determine whether 8 or 9 dots per char
	mov	al,SC_CLOCK
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	sti
	or	cl,al
	xor	cl,01h			; 8/9 dots
	xor	ch,ch
	mov	[charxphy],cx		; Save character width
	mov	ah,1
	ret

SetV7DefaultParameters endp
	

;*****************************************************************************
;
; Restocur	From LOCAL.INC
;
;   Input:  none
;
;   Output: none
;
;   Alters: AX, BX, CX
;
;*****************************************************************************

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

Restocur	proc	near

	mov	cx,[cur_mode]		; Get cursor type
	mov	ah,1
	inc	[fInMouseCode]		; Leaving mouse code
	int	10h			; Set cursor type
	mov	bh,byte ptr [active_page]
	mov	ah,3
	int	10h			; Get cursor position
	mov	ah,2			; Set back cursor position
	int	10h			; Set cursor start & stop scan lines
	dec	[fInMouseCode]		; Re-entering mouse code
	ret

Restocur	endp



;--------------------------Public-Routine-------------------------------;
; draw_cursor
;
;   Draw a cursor based at x_cell, y_cell (upper left corner).
;
;   The currently defined cursor/icon is drawn.  If the old
;   cursor/icon is currently on the screen, it is removed.
;
; Note: restores all standard VGA registers used to their default state,
;	as documented in CURSOR.INC, and restores the extensions register
;	writability state that was in effect on entry to the routine.
;
; Entry:
;	DS = Data
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	BP,DS
; Registers Destroyed:
;	AX,BX,CX,DX,SI,DI,ES,flags
; Calls:	load_cursor
; History:
;	Mon 23-Feb-1987 12:47:30 -by-  Walt Moore [waltm]
;	Created.
;	Wed 29-Sept-1987 21:58 -by-  Michael Abrash
;	Modified to use VEGAVGA hardware graphics cursor, by simply
;		programming X & Y start registers in order to move.
;		Exception: when partially off the left or top, the
;		pattern in VEGAVGA memory has to be modified, so it's
;		copied into VEGAVGA memory shifted up and/or to the left.
;		If the cursor is unshifted, the standard pattern is always
;		used (loaded if the currently loaded masks are shifted);
;		if both the currently loaded and new cursors are shifted
;		and the shift is the same as last time, the currently
;		loaded masks are fine, else the shifted pattern is
;		generated and used.
;		Also, when masks aren't loaded into VEGAVGA memory,
;		they're always loaded, appropriately shifted if
;		necessary.
;	Mon 06-Aug-1989 08:55 -by-  Irene Wu
;	Modified to take the odd/even mode situation into consideration
;	
;-----------------------------------------------------------------------;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

draw_cursor	proc	near

;
; Save the state of the sequencer index.
;

	mov	dx,EGA_BASE + SEQ_ADDR
.erre	((EGA_BASE + SEQ_ADDR) AND 0FFH)
	mov	[fOldValid],dl		; Cursor is displayed
					; (fOldCValid = TRUE)
	in	al,dx
	push	ax

;
; See if the masks need to be shifted; if they do, shift and
;	load them. If the default masks can be used but the last masks
;	loaded were shifted, load the default masks.
;

	mov	ax,[x_cell]
	mov	bx,[y_cell]
	mov	cx,bx
	or	cx,ax			; Is either coordinate negative?
	js	draw_cursor_shifted	; Yes-make sure the right shift
					; pattern is loaded
	jmp	draw_cursor_unshifted	; No-make sure the unshifted masks
					; are loaded

;
; Determine the extent of the needed adjustment to the masks.
;
; If X is positive, no X shift is needed; if it is negative,
;	then its absolute value is the X shift amount.
;

draw_cursor_shifted:
	and	ax,ax
	jns	@F
	neg	ax			; Required X shift
	jmp	short CheckYShift

@@:
	sub	ax,ax			; No X shift required

;
; If Y is positive, no Y shift is needed; if it is negative,
;	then its absolute value is the Y shift amount.
;

CheckYShift:
	and	bx,bx
	jns	@F
	neg	bx			; Required Y shift
	jmp	short CheckXOverflow

@@:
	sub	bx,bx

CheckXOverflow:
	cmp	bl,CUR_HEIGHT		; Keep Y in the range 1-CUR_HEIGHT
	ja	@F
	cmp	al,(CUR_ICON_WIDTH * 8)	; Keep X in the range
					; 0 through ( CUR_ICON_WIDTH * 8 )
	jb	ck_current_shift

@@:
	mov	bl,CUR_HEIGHT		; If X is fully off the screen,
					; simply move Y off the screen, which
					; is simpler to implement below

;
; Shifted masks are required. If the currently loaded masks are
;	shifted in the same way as the new masks, don't need to do
;	anything; otherwise, the shifted masks have to be generated
;	and loaded.
;

ck_current_shift:
	cmp	[fShifted],false	; If there are no currently loaded
					; masks or the currently loaded masks
					; are unshifted, must load shifted
					; masks
	je	generate_shifted_masks	; No currently loaded shifted masks
	cmp	al,[x_shift]		; If X and Y shifts are both the
	jnz	generate_shifted_masks	; same as what's already loaded
	cmp	bl,[y_shift]		; memory, then there's no need
	jnz	generate_shifted_masks	; to do anything
	jmp	draw_cursor_set_location ; Don't need to do anything

;
; Load the VEGAVGA cursor with the masks, shifted as required by
;	the current X and Y.
;

generate_shifted_masks:
	mov	[x_shift],al
	mov	[y_shift],bl
	push	bp
	std				; Count down
	cli
	mov	di,ax			; Preserve X shift value

;
; Save the original latches.
;

	mov	al,SC_LATCH0
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	dec	dx
	mov	al,SC_LATCH1
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	dec	dx
	mov	al,SC_LATCH2
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	dec	dx
	mov	al,SC_LATCH3
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax

;
; Preserve the state of the Map Mask register and set it to
;	enable all planes (so the intensity plane can be written
;	to -- Windows normally has this turned off).
;

	dec	dx			; DX = EGA_BASE + SEQ_ADDR
	mov	al,SEQ_MAP_MASK
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	mov	al,0fh
	out	dx,al
	IODelay
	dec	dx

;
; Disable Color Expansion and Write Per Bit stuff
;
	mov	al,SC_FB_CONTROL
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	xor	al,al
	out	dx,al
	IODelay
	dec	dx
	mov	al,SEQ_EXT_WRITE_CONTROL
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	xor	al,al
	out	dx,al
	IODelay
	dec	dx

;
; Save the Bit Mask state and set the Bit Mask to write the
;	latches only.
;

	mov	dl,GRAF_ADDR
	mov	al,GRAF_BIT_MASK
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	sub	al,al
	out	dx,al
	sti

ifndef	V820
	mov	ax,di			; Retrieve X shift value
endif	; NOT V820

;
; Load the masks.
;

	mov	dl,SEQ_ADDR

ifdef	V820
	mov	al,0F6h
	out	dx,al
	IOdelay
	inc	dx
	in	al,dx
	dec	dx
	push	ax

	mov     al,0ffh                ; look at Extensions pointer bank select
	out	dx,al
	IOdelay
	inc	dx
	in	al,dx
	and	ax,60h 			; strip out other information
	shl	ax,1
	shl	ax,1			; shift read bank number into ah
	shl	ax,1			;
	mov	al,ah			; get a copy
	shl	ah,1			; shift read bank into position for
	shl	ah,1			; register 0F6h
	or	ah,al			; splice in the write bank bits

; at this point we have the correct value for the lower 4 bits of
; the 256k bank selector in the AH

	mov	al,0f6h
	dec	dx			; set index to look at bank select
	out	dx,al
	IOdelay
	inc	dx
	in	al,dx
	and	al,0f0h			; preserve the upper four bits
	or	al,ah			; or in the lower four bits
	out	dx,al			; set up the CPU read/write bank selects
	dec	dx

	mov	al,4			; save memory mode register
	out	dx,al
	IOdelay
	inc	dx
	in	al,dx
	push	ax
	mov	al,7
	out	dx,al			;  unset sequential chain 4
	dec	dx

	mov	ax,di			; Retrieve X shift value
endif	; V820

	xchg	al,bl			; BL=X shift value, AL=Y shift value
	cbw
	neg	ax
	add	ax,CUR_HEIGHT		; Unpadded length of cursor
	mov	cl,bl
	and	cl,7			; X partial byte portion (bit shift)
	neg	bl
	add	bl,(CUR_ICON_WIDTH * 8)	; Convert to number of full bytes
	shr	bl,1			; still on screen
	shr	bl,1
	shr	bl,1			; X full byte portion (full byte shift)
	mov	di,[screen_seg]
	mov	es,di
	assume	es:nothing
	mov	di,DefaultPPAEnd	; ES:DI points to the end of the
					; cursor load area in VEGAVGA memory
	mov	si,offset MOUSE:video7_xor_mask + (4 * 32 - 1)
					; SI points to the end of the default
					; XOR mask
	sub	bp,bp			; Pad XOR mask with 0
	call	shift_mask		; Generate shifted XOR mask
	mov	si,offset MOUSE:video7_and_mask + (4 * 32 - 1)
	mov	bp,0ffffh		; Pad AND mask with 0ffh
	call	shift_mask		; Generate shifted AND mask

ifdef	V820
;
; restore sequencer memory mode
;
	mov	dl, SEQ_ADDR
	pop     ax
	mov	ah, al			
	mov	al, 4
	OutWord
;
;	restore original CPU bank select mask
;

	pop	ax			; get ax= xxf6h to restore it
	mov	ah, al
	mov	al, 0f6h		; restore CPU bank selects
	OutWord
endif	; V820

;
; Restore original Bit Mask setting.
;

	mov	dl,GRAF_ADDR
	pop	ax
	mov	ah,al
	mov	al,GRAF_BIT_MASK
	OutWord

;
; Restore the sequencer stuff
;

	mov	dl,SEQ_ADDR

;
; Restore write per bit
;

	pop	ax
	mov	ah,al
	mov	al,SEQ_EXT_WRITE_CONTROL
	IODelay
	OutWord

;
; Restore foreground background control
;

	pop	ax
	mov	ah,al
	mov	al,SC_FB_CONTROL
	IODelay
	OutWord

;
; Restore map mask
;

	pop	ax
	mov	ah,al
	mov	al,SEQ_MAP_MASK
	IODelay
	OutWord

;
; Restore original latch contents.
;

	cli
	mov	al,SC_LATCH3
	out	dx,al
	IODelay
	inc	dx
	pop	ax
	out	dx,al
	IODelay
	dec	dx
	mov	al,SC_LATCH2
	out	dx,al
	IODelay
	inc	dx
	pop	ax
	out	dx,al
	IODelay
	dec	dx
	mov	al,SC_LATCH1
	out	dx,al
	IODelay
	inc	dx
	pop	ax
	out	dx,al
	IODelay
	dec	dx
	mov	al,SC_LATCH0
.erre	SC_LATCH0
	mov	[fShifted],al		; Mark that the currently loaded
					; masks are shifted
					; (fShifted = TRUE)
	out	dx,al
	IODelay
	inc	dx
	pop	ax
	out	dx,al
	sti
	cld				; Back to forward moves
	pop	bp
	jmp	short draw_cursor_set_location

;
; Default masks can be used. See if any masks are loaded into
;	VEGAVGA memory; if so see if they were shifted: if they were,
;	load unshifted masks; if they weren't, the masks are already
;	properly loaded into VEGAVGA memory.
;

draw_cursor_unshifted:
	cmp	[fShifted],false	; Are there any currently loaded masks,
					; and if so, are they shifted?
	jz	draw_cursor_set_location ; No-all set
					; Yes-load unshifted masks
	mov	si,offset MOUSE:video7_and_mask ; DS:SI points to default masks
	call	load_cursor		; Load the default cursor
	mov	[fShifted],false	; Mark that the currently
					; Loaded masks are unrotated

;
; Set the new cursor location.
;

draw_cursor_set_location:
	mov	cx,[x_cell]		; Set X coordinate
	and	cx,cx
	jns	set_x_coord		; If negative, force to 0 (the masks in
	sub	cx,cx			; VEGAVGA memory have already been
					; shifted to compensate)

set_x_coord:
	mov	bx,[y_cell]
	sti

	test	[MaxScanLineReg],10000000b ; Test 200->400 Conversion bit

	je	set_x_coord2		; If Zero, 400 Scan Lines, Don't Shift
	shl	bx,1

set_x_coord2:
	and	bx,bx
	jns	set_y_coord		; If negative, force to 0 (the masks in
	sub	bx,bx			; VEGAVGA memory have already been
					; shifted to compensate)

set_y_coord:
ifdef	V820
	mov	dx,FeatureCtrlRegW	; reset flip/flop
	in	al,dx
	mov	dx,AttCtrlAddrReg
	mov	al,30h 			; index 10h, leaving palette source on
	out	dx,al
	inc	dx
	in      al,dx
	test	al,40h			; test bit 6  (pixel width)
	jz	@F
	shl	cx,1

@@:
	mov	dx,FeatureCtrlRegW
	in	al,dx

	mov	dx,CRTCtrlColor		; get CRTC index
	in	al,dx
	mov	ah,al
	mov	al,14h
	out	dx,al
	inc	dx
	in	al,dx
	test	al,40h			; test bit 6 (double word mode)
	jz	@F
	shl	bx,1			; if double word mode, mul Y by 2
@@:
	dec	dx
	mov	al,ah			; restore CRTC index
	out	dx,al
endif	; V820

	mov	dx,EGA_BASE + SEQ_ADDR
	mov	ah,ch
	mov	al,SC_PXH
	pushf				; Save interrupt state
	cli
	OutWord
	inc	ax			; AL = SC_PXL
	mov	ah,cl
	IODelay
	OutWord
	inc	ax			; AL = SC_PYH
	mov	ah,bh
	IODelay
	OutWord
	inc	ax			; AL = SC_PYL
	mov	ah,bl
	IODelay
	OutWord

;
; Turn the cursor on.
;

	mov	al,SC_CURS
	IODelay
	out	dx,al
	IODelay
	inc	dx
	in	al,dx			; Get extensions cursor control register
	IODelay
	or	al,CURS_ON		; Turn on the graphics cursor bit...
	out	dx,al			;...and turn on the graphics cursor
	IODelay
	dec	dx
	popf				; Restore interrupt state
	pop	ax
	out	dx,al			; Restore original sequencer index
	ret

draw_cursor	endp

;
; Load a shifted cursor mask.
;	Input:	AX = unpadded mask length (vertical shift)
;		BH = temporary variable
;		BL = # of full unpadded mask bytes to use per scan line
;		CH = temporary variable
;		CL = amount of shift to left (horizontal shift)
;		DX = SC index port
;		DS:SI = --> to last byte of unshifted mask to load
;		ES:DI = --> to last byte of VEGAVGA mask memory to load
;		BP = pad value
;
;	Output:	DS:SI = --> to byte before start of unshifted mask loaded
;		ES:DI = --> to byte before start of VEGAVGA mask memory loaded
;
;	BH, CH destroyed.
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

shift_mask	proc	near

	push	ax			; Save unpadded mask height
	push	cx			; Preserve X shift amount

;
; Load the latches with the pad value, then write all cursor scan
;	lines off the bottom with those pad-filled latches.
;

	neg	ax
	add	ax,CUR_HEIGHT		; Get pad length at bottom of cursor
	mov	cx,ax
	mov	ax,bp			; Get pad value
	mov	al,SC_LATCH3		; Set latch 3
	OutWord
	dec	ax			; Set latch 2 (AL = SC_LATCH2)
	IODelay
	OutWord
	dec	ax			; Set latch 1 (AL = SC_LATCH1)
	IODelay
	OutWord
	dec	ax			; Set latch 0 (AL = SC_LATCH0)
	IODelay
	OutWord
	jcxz	no_Y_pad		; If there's nothing to pad vertically,
					; don't modify the cursor pattern (but
					; still needed to load the latches, for
					; padding below)
	rep	stosb			; Write the pad values for all
					; scan lines off the bottom

no_Y_pad:
	pop	cx			; Restore X shift amount
	pop	ax			; Retrieve unpadded cursor height

;
; Copy the lower part of the default mask to the top of the shifted
;	mask, shifting in the X coordinate and padding the right edge
;	of the mask with the specified value (in AH).
;

	and	ax,ax			; Is the cursor fully off the top of the
					; screen?
	jz	end_shift_mask		; Yes, cursor is blank, so done
	push	ax			; Save unpadded mask height

shift_mask_line_loop:
	push	ax			; Save remaining unpadded mask length
	mov	ch,SC_LATCH0 - 1	; Load high latch to low latch
	add	ch,bl			; Add # of full bytes
	and	cl,cl			; Any partial byte?
	jz	shift_mask_no_part	; No
	inc	ch			; Yes-do the partial byte
	mov	ax,bp			; Get the pad value
	lodsb				; Get the partial byte
	rol	ax,cl			; Shift the partial byte, bringing the
					; pad value in as the lsb(s)
	xchg	ah,al			; Put the shifted partial byte in AH
	xchg	al,ch			; Put the latch index in AL
	OutWord
	dec	ax			; Point to the previous latch index
					; (AX on purpose, for speed, since AL
					; won't turn over)
	xchg	al,ch			; Put the latch index in CH
	xchg	al,ah			; Put the shifted partial byte in AX
	shr	ax,cl			; Put the partial byte back to
					; byte alignment

shift_mask_no_part:
	and	bl,bl
	jz	shift_mask_write_line	; See if there are any full bytes
	mov	bh,bl			; Working full byte count

shift_mask_byte_loop:
	mov	ah,ds:[si]
	dec	si
	rol	ax,cl			; Prepare the shifted byte
	xchg	al,ch			; Get latch index
	OutWord
	dec	ax			; Point to the previous latch index
					; (AX on purpose, for speed, since AL
					; won't turn over)
	xchg	al,ch			; Put the latch index in CH
	ror	ax,cl			; Put this byte back to byte alignment
	mov	al,ah			; Make this the previous byte
	dec	bh			; Count down full bytes
	jnz	shift_mask_byte_loop

shift_mask_write_line:
	stosb				; Any remaining latches are already
					; loaded with the pad value,
					; so write this scan line of the mask
	sub	bh,bh			; Adjust back to start of previous scan
	sub	si,4			; line in source mask
	add	si,bx
	and	cl,cl
	jz	shift_mask_no_partial_adjust
	inc	si

shift_mask_no_partial_adjust:
	pop	ax			; Retrieve remaining unpadded
					; mask length
	dec	ax
	jnz	shift_mask_line_loop
	pop	ax			; Restore unpadded mask height

end_shift_mask:
	ret

shift_mask	endp

;
; Set Graphics Hardware Cursor
;
;----------------------------Private-Routine----------------------------;
; load_cursor
;
; Loads the AND and XOR patterns into VEGAVGA memory.
;
; Note: preserves the settings of all standard VGA registers, except
;	the sequencer index, which is assumed to be preserved at a
;	higher level.
;
; Note: assumes extensions registers are writable and that the sequencer
;	index is preserved at a higher level.
;
; Entry:
; ;;;;;	DS:SI --> start of AND mask pattern, immediately followed by XOR
; ;;;;;		mask pattern
; Returns:
;	nothing
; Registers Preserved:
;	DX,BP,DS
; Registers Destroyed:
;	AX,BX,CX,SI,DI,ES
; Calls:
;	None
; History:
;	Wed 29-Sept-1987 21:36 -by-  Michael Abrash
;	Created.
;	Mon 05-Oct-1987 12:39 -by-  Michael Abrash
;	All standard VGA registers set as needed and preserved.
;-----------------------------------------------------------------------;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

load_cursor	proc	near

	pushf				; Save interrupt state
	cli

;
; Preserve the state of the Map Mask register.
;


	mov	dx,EGA_BASE + SEQ_ADDR
	mov	al,SEQ_MAP_MASK
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	dec	dx

;
; Disable Color Expansion and Write Per Bit stuff
;

	mov	al,SC_FB_CONTROL
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	xor	al,al
	out	dx,al
	IODelay
	dec	dx
	mov	al,SEQ_EXT_WRITE_CONTROL
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	xor	al,al
	out	dx,al
	IODelay
	dec	dx
	mov	al,SEQ_MEM_MODE
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	or	al,4			; Make non-odd/even
	out	dx,al
	IODelay
	dec	dx

;
; Set up GC for cursor load, preserving all registers before
;	they are modified.
;

	mov	dl,GRAF_ADDR
	in	al,dx
	IODelay
	push	ax			; Preserve the GC index
	mov	al,GRAF_ENAB_SR
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	sub	al,al			; No enable set/reset
	out	dx,al
	IODelay
	dec	dx
	mov	al,GRAF_DATA_ROT
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	sub	al,al			; No data rotate/MOVE logical function
	out	dx,al
	IODelay
	dec	dx
	mov	al,GRAF_MODE
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	sub	al,al			; Write mode 0
	out	dx,al
	IODelay
	dec	dx
	mov	al,GRAF_MISC
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	and	al,0f1h			; Memory map = 0A000h for 128K
	out	dx,al			; and non oddeven mode
	IODelay
	dec	dx
	mov	al,GRAF_BIT_MASK
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	push	ax
	mov	al,0ffh			; All bits come from the CPU
	out	dx,al

ifdef	V820
	mov	dl,SEQ_ADDR
	mov	al,0F6h
	out	dx,al
	IOdelay
	inc	dx
	in	al,dx
	dec	dx
	push	ax

	mov     al,0ffh                ; look at Extensions pointer bank select
	out	dx,al
	IOdelay
	inc	dx
	in	al,dx
	and	ax,60h 			; strip out other information
	shl	ax,1
	shl	ax,1			; shift read bank number into ah
	shl	ax,1			;
	mov	al,ah			; get a copy
	shl	ah,1			; shift read bank into position for
	shl	ah,1			; register 0F6h
	or	ah,al			; splice in the write bank bits

; at this point we have the correct value for the lower 4 bits of
; the 256k bank selector in the AH

	mov	al,0f6h
	dec	dx			; set index to look at bank select
	out	dx,al
	IOdelay
	inc	dx
	in	al,dx
	and	al,0f0h			; preserve the upper four bits
	or	al,ah			; or in the lower four bits
	out	dx,al			; set up the CPU read/write bank selects
	dec	dx

	mov	al,4			; save memory mode register
	out	dx,al
	IOdelay
	inc	dx
	in	al,dx
	push	ax
	mov	al,7			; unset sequential chain 4
	out	dx,al
endif	; V820

;
; Copy the cursor patterns into VEGAVGA memory, one plane at a time.
;

	push	es
 	mov	ax,0a000h
	mov	es,ax
	assume	es:nothing
	call	load_hw_cursor
	pop	es

ifdef	V820
;
; restore sequencer memory mode
;

	mov	dl,SEQ_ADDR
	pop	ax
	mov	ah,al			
	mov	al,4
	OutWord

;
;	restore original CPU bank select mask
;
	pop	ax			; get ax= xxf6h to restore it
	mov	ah,al
	mov	al,0f6h			; restore CPU bank selects
	OutWord
endif	; V820

;
; Restore the state of the GC registers modified above.
;

	mov	dl,GRAF_ADDR
	mov	al,GRAF_BIT_MASK
	out	dx,al
	IODelay
	inc	dx
	pop	ax
	out	dx,al
	IODelay
	dec	dx
	mov	al,GRAF_MISC
	out	dx,al
	IODelay
	inc	dx
	pop	ax
	out	dx,al
	IODelay
	dec	dx
	mov	al,GRAF_MODE
	out	dx,al
	IODelay
	inc	dx
	pop	ax
	out	dx,al
	IODelay
	dec	dx
	mov	al,GRAF_DATA_ROT
	out	dx,al
	IODelay
	inc	dx
	pop	ax
	out	dx,al
	IODelay
	dec	dx
	mov	al,GRAF_ENAB_SR
	out	dx,al
	IODelay
	inc	dx
	pop	ax
	out	dx,al
	IODelay
	dec	dx
	pop	ax
	out	dx,al			; Restore the GC index

;
; Restore the state of the Map Mask, write per bit, and foreground
;	background stuff.
;

	mov	dl,SEQ_ADDR
	pop	ax
	mov	ah,al
	mov	al,SEQ_MEM_MODE
	IODelay
	OutWord
	pop	ax
	mov	ah,al
	mov	al,SEQ_EXT_WRITE_CONTROL
	IODelay
	OutWord
	pop	ax
	mov	ah,al
	mov	al,SC_FB_CONTROL
	IODelay
	OutWord
	pop	ax
	mov	ah,al
	mov	al,SEQ_MAP_MASK
	IODelay
	OutWord
	popf				; Restore interrupt state
	ret	

load_cursor	endp

;-----------------------------------------------------------------------;
;
; es = A000
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

load_hw_cursor	proc	near

	mov	dl,SEQ_ADDR
	cmp	[videoMode],Mode6	; Jif mode > 6 or <= 3
	ja	@F
	cmp	[videoMode],Mode3
	jbe	@F
	mov	si,offset MOUSE:video7_and_mask ; Load AND masks at df80h
	mov	di,DefaultPPA - 2000h
	call	load_hw_cur_mask	
	mov	si,offset MOUSE:video7_xor_mask ; Load XOR masks at dfa0h	
	mov	di,DefaultPPA + 20h - 2000h
	call	load_hw_cur_mask	

@@:
	mov	si,offset MOUSE:video7_and_mask
	mov	di,DefaultPPA		; Set default cursor location in vram
	call	load_hw_cur_mask
	mov	si,offset MOUSE:video7_xor_mask
	mov	di,DefaultPPA + 20h

if2	; Pass 2 of the assembler
.errnz		($ - load_hw_cur_mask) 	; Drop into load_hw_cur_mask
endif	; Pass 2 of the assembler

;-----------------------------------------------------------------------;
;
load_hw_cursor	endp

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

load_hw_cur_mask	proc	near

	push	bp
	mov	ax,800h OR SEQ_MAP_MASK	; Start with plane 3
	mov	bx,si
	mov	bp,di
	add	bx,3

load_cursor_plane_loop:
	OutWord
	mov	cx,CUR_HEIGHT
	mov	si,bx			; Point to next pattern portion to load
					; VEGAVGA memory
	mov	di,bp			; Set default cursor location in vram

load_cursor_mask_loop:
	movsb
	add	si,3			; Skip data for other 3 planes
	loop	load_cursor_mask_loop
	dec	bx			; Point to pattern for previous plane
	shr	ah,1
	jnc	load_cursor_plane_loop
	pop	bp
	ret

load_hw_cur_mask	endp

;-----------------------------------------------------------------------;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

begin_read_font	proc	near

	mov	dx,GC_INDEX
	pushf
	cli
	in 	al,dx
	IODelay
	mov	[EgaTextSave],al 	; Save value in gc_index
	mov	al,GC_READ_MAP
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	mov	[EgaTextSave + 1],al	; Save value in gc_read_map
	mov	ax,(0200h or GC_READ_MAP)
	dec	dx
	IODelay
	OutWord				; Set to read from font plane
	mov	al,GC_MODE
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	mov	[EgaTextSave + 2],al	; Save value in gc_mode
	mov	ax,(0000h or GC_MODE)
	dec	dx
	IODelay
	OutWord				; Set to read & write modes 0,
					; no odd/even
	mov	al,GC_MISC
	IODelay
	out	dx,al
	IODelay
	inc	dx
	in	al,dx
	IODelay
	mov	[EgaTextSave + 3],al	; Save value in gc_mode
	and	al,00000001b		; Preserve Bit 0- Graphics Mode Bit
	or	al,00000100b		; Memory Map - Set B000:0000 for 32K
	out	dx,al
	popf
	ret

begin_read_font	endp

;-----------------------------------------------------------------------;

	assume	cs:MOUSE, ds:MOUSE, es:MOUSE, ss:nothing

end_read_font	proc	near

	pushf
	cli
	mov	dx,GC_INDEX
	mov	al,GC_MISC
	mov	ah,[EgaTextSave + 3]
	OutWord
	mov	al,GC_MODE
	mov	ah,[EgaTextSave + 2]
	IODelay
	OutWord
	mov	al,GC_READ_MAP
	mov	ah,[EgaTextSave + 1]
	IODelay
	OutWord
	mov	al,[EgaTextSave]
	out	dx,al
	popf
	ret

end_read_font	endp

;-----------------------------------------------------------------------;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

Video7SetTextCursor	proc	near

	mov	si,offset MOUSE:cursor_save ; Default software text cursor pattern
	or	cl,cl			; If CL=0, take DL as cursor pattern
	jnz	VSTC
	or	dl,dl			; If AND mask != 00 or XOR mask	== 00
	jz	VSTC	 		; Use default text cursor pattern
	xor	ax,ax
	mov	dh,ah
	mov	cl,5
	shl	dx,cl			; 32 bytes/ char
	mov	si,dx			; Offset to the char font
	mov	di,ds			; Save DS
	mov	ds,ax
	assume	ds:abs0
	mov	cx,[points]
	mov	ds,di			; Restore DS
	assume	ds:MOUSE
	call	begin_read_font		; Read char font from A segment to
					; mouse data area
	push	ds
	mov	ax,0a000h
	mov	ds,ax			; DS:SI = Char font location
	assume	ds:nothing
	mov	di,offset MOUSE:TextSoftCursor + 1 ; Char stored on 2nd byte actually
	pop	es			; ES = Data Segment
	assume	es:MOUSE

@@:
	lodsb 				; SI ++
	mov	es:[di + 32],al
	not	al
	stosb				; DI ++
	inc	di			; DI ++
	loop	@B
	mov	ax,es
	mov	ds,ax			; DS = Data Segment
	assume	ds:MOUSE
	call	end_read_font
	mov	si,offset MOUSE:TextSoftCursor ; If user choose other character

VSTC:
	assume	es:nothing
	mov	ax,ds
	mov	es,ax			; ES = Data Segment
	assume	es:MOUSE
	call	Restocur
	xor	ax,ax
	mov	cx,ax
	ret

Video7SetTextCursor	endp

code	ends

	end
