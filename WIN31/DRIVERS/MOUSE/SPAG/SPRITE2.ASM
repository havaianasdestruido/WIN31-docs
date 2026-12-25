;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include	mousevar.inc
	include cursor.inc
	include function.inc
	include isr.inc

;
; P U B L I C S
;

	public	BuildSpriteCursor, _GrCurReset, LoadSpriteCursor
	public	SetHorizontalSpriteLimits, SetVerticalSpriteLimits
	public	Sprite_call4, StartStBlock7, SpriteCall9
	public	SpriteRestoreScreen, CalcSpriteMovement, Sprite_move_cursor
	public	GetModeDependentInfo, _GrOpenExtRegs, _GrCurLoadPat
	public	RealCursorWidth, OffScreenAddr, SetupAddr, SetupData
	public	SetupModeExit, KeepSprite
	public	SpriteDataStart, SpriteDataSize


data	segment word public 'DATA'

;
; V A R I A B L E S
;

SpriteDataStart		equ	$

	BgState	7

RealCursorWidth	dw	2		; Always one less than curwd

SavedCursor	dw	0011111111111111b, \
			0001111111111111b, \
			0000111111111111b, \
			0000011111111111b, \
			0000001111111111b, \
			0000000111111111b, \
			0000000011111111b, \
			0000000001111111b, \
			0000000000111111b, \
			0000000000011111b, \
			0000000111111111b, \
			0001000011111111b, \
			0011000011111111b, \
			1111100001111111b, \
			1111100001111111b, \
			1111110001111111b

		dw	0000000000000000b, \
			0100000000000000b, \
			0110000000000000b, \
			0111000000000000b, \
			0111100000000000b, \
			0111110000000000b, \
			0111111000000000b, \
			0111111100000000b, \
			0111111110000000b, \
			0111110000000000b, \
			0110110000000000b, \
			0100011000000000b, \
			0000011000000000b, \
			0000001100000000b, \
			0000001100000000b, \
			0000000000000000b

.ERRNZ		($ - SavedCursor) - (16 * 2 * 2) ; Keep cursor block together

PhyCellX	db	?		; Number of dots per char (8/9) in
					; text modes and 1/2 in graphics modes
PhyCellY	db	?		; # of scan lines per char height
					; 8/14/16 for text modes, 1/2 for
					; graphics modes
SpriteX		dw	?		; Sprite position in pixels in text
SpriteY		dw	?		; or graphics modes. This is to be
					; compensated for HotSpot for at the
					; time of drawing
MaxXSprite	dw	?		; Physical sprite limits
MaxYSprite	dw	?
SpriteXMax	dw	?		; Sprite screen limits in pixels
SpriteYMax	dw	?		; in all modes
SpriteXMin	dw	?
SpriteYMin	dw	?
TextPosMask	db	0FFh		; Mask to rip off lower 3 bits of
					; cursor position in text modes.
					; In graphics mode should be 0ffh

;
; Sprite routine variables 
;

InpStatus1	dw	03DAh		; Input status port1 address
StartAddr	dw	?		; Start address of sprite data
OffScreenAddr	dw	VIDEO_MEM_OFFSET ; Offscreen video memory
					; where sprite data will be loaded
					; This will be initialized by
					; GetModeDependentInfo routine
					; depending on the mode. If mode is
					; using more than 256K of video
					; memory sprite data should be in
					; second video page.

	EnState	7

if2	; Pass 2 of the assembler
.errnz	OpSizeStBlock7 - SizeStBlock7
endif	; Pass 2 of the assembler

SetupAddr	dw	PCVGA_SETUP	; Default setup port for PC environment
SetupData	dw	0E1Eh
SetupModeExit	db	0Eh

SpriteDataSize	equ	($ - SpriteDataStart)

data	ends

code	segment	byte public 'CODE'

;
; C O D E
;

	subttl	Sprite Support Procedures

;-----------------------------------------------------------------------
; Additional routines to handle SPRITE (CHIPS Hardware cursor in 82C452.
;-----------------------------------------------------------------------

;----------------------------------------------------------------------
; This routine copies cursor data pointed by es:si to current cursor
; buffer (SavedCursor). It flips bytes within every word while copying.
;----------------------------------------------------------------------
; Entry:
;	si = Applications Cursor Data Offset
;	es = Applications Cursor Data Segment
;	ds = Our Data Segment
; Destroyed:
;	ax, cx, si, di, es
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

CopyCursorData proc	near

	mov	cx,[curht]		; Get height before data seg
					; is destroyed
	shl	cx,1			; # of words of cursor data
	push	ds
	mov	ax,es
	mov	ds,ax			; ds = es, Applications cursor
	assume	ds:nothing
	pop	es			; es = data segment
	assume	es:MOUSE
	push	es			; Save data segment
	call	CopySpriteCursor	; Copy the cursor data
	pop	ds			; Restore data segment
	assume	ds:MOUSE
	ret

CopyCursorData endp

;----------------------------------------------------------------------
; This routine computes sprite vertical limits from user given physical
; limits.
;----------------------------------------------------------------------
; Entry:
;	cx = MinY
;	dx = MaxY
; Updated:
;	SpriteYMax, SpriteYMin
; Destroyed:
;	ax, dx
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetVerticalSpriteLimits	proc	near

	mov	al,[PhyCellY]
	cbw
	imul	dx
	idiv	[celly_size]
	mov	[SpriteYMax],ax		; SpriteYMax = Ymax*PhyCellY/celly_size
	mov	al,[PhyCellY]
	cbw
	imul	cx
	idiv	[celly_size]
	mov	[SpriteYMin],ax		; SpriteYMin = Ymin*PhyCellY/celly_size
	ret

SetVerticalSpriteLimits	endp

;------------------------------------------------------------------------
; This routine computes sprite horizontal limits from user given physical
; limits.
;------------------------------------------------------------------------
; Entry:
;	cx = MinX
;	dx = MaxX
; Updated:
;	SpriteXMax, SpriteXMin
; Destroyed:
;	ax, dx
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetHorizontalSpriteLimits	proc	near

	mov	al,[PhyCellX]
	cbw
	imul	dx
	idiv	[cellx_size]
	mov	[SpriteXMax],ax		; SpriteXMax = Xmax*PhyCellX/cellx_size
	mov	al,[PhyCellX]
	cbw
	imul	cx
	idiv	[cellx_size]
	mov	[SpriteXMin],ax		; SpriteXMin = Xmin*PhyCellX/cellx_size
	ret

SetHorizontalSpriteLimits	endp

	page
;------------------------------------------------------------------------
;
; Initialize PhyCellX, PhyCellY, SpriteXMax, SpriteYMax cellx_size,
; celly_size, OffScreenAddr depending on the mode.
; This routine doesn't depend on mode numbers. It directly reads different
; VGA registers to get the resolutions, character cell size etc.
;
; Entry:
;	al = Bios Mode No, ds = our data segment
;
; Preserved:
;	ax, bp, si, di es, ds
;
;------------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

GetModeDependentInfo	proc	near

	push	ax			; Don't disturb their register
	mov	ax,1
	mov	[cellx_size],ax
	mov	[celly_size],ax
	mov	[PhyCellX],al		; Graphics Mode values
	mov	[PhyCellY],al
	mov	[TextPosMask],0ffh	; TextModePositionMask for graph modes

;
; Find out input status1 port (3da/3ba)
;

	mov	dx,EGA_BASE + MISC_OUT_R ; Read Miscellaneous Output Reg
	in	al,dx
	mov	dl,CINPST1_ADDR		; Color Input status port 1
					; Address = 3da
	test	al,1
	jnz	@F
	mov	dl,MINPST1_ADDR		; Mono Input status port 1 Address = 3ba

@@:
	mov	byte ptr [InpStatus1],dl ; Save it for future use in sprite

;
; Read attribute controller mode register to see Text/Graphics mode
; and Output assembler (used in 256 color modes)
;

	in	al,dx			; Clear Attribute controller flipflop
	mov	ah,dl			; Save inpsatus1 port
	mov	dl,ATTR_ADDR		; DX = Attribute Controller port
	mov	al,20h + 10h		; Attribute mode reg
	out	dx,al
	inc	dx			; DX = ATTR_DATA
	in	al,dx
	mov	bl,al			; Save it bl for future use
	mov	dl,ah			; DX = input status1
	in	al,dx			; Reset flipflop
	test	bl,1			; Text/graphics mode?
	jnz	GMDI1			; Jif Graphics mode

;
; Text Modes
;----Initialize PhyCellX & TextPosMask
;

	mov	[TextPosMask],0f8h
					; Lower 3 bit must be 0 for text modes
	mov	ax,8
	mov	[cellx_size],ax		; 8 x 8 cell size
	mov	[celly_size],ax
	mov	[PhyCellX],al		; Default 8 Dot/Char for text modes
	mov	dl,SEQ_ADDR		; DX = 3c4h
	mov	al,1
	out	dx,al
	inc	dx
	in	al,dx			; AL = SR01
	test	al,1
	jnz	GMDI2			; 8 Dot/Character Mode
	inc	[PhyCellX]		; 9 Dot/Charcter Mode (+Modes)
;	jmp	short GMDI2

GMDI1:

;
; Graphics Modes
; TextPosMask, PhyCellX & cellx_size are already initialized
; to Graphics Mode values
;
; Initialize PhyCellY
;

GMDI2:
	mov	dx,[InpStatus1]
	and	dl,0F0H			; Clear lower nibble
	or	dl,004H			; DX = CRTC address port = 3d4/3b4
	mov	al,9			; Max Scan Line Register of CRTC
	out	dx,al
	inc	dx			; DX = 3d5/3b5
	in	al,dx
	dec	dx			; DX = 3d4/3b4
	mov	bh,al			; Save this value for Double
					; Scan Calculation
	and	al,1Fh			; Max Scan Line -1
	inc	ax
	test	bh,10000000b		; Test for Double Scan
	jz	@F
	test	bl,1			; Text/Graphics mode?
	jnz	@F			; Graphics Mode, ignore Double Scan
	shl	al,1			; Text modes with Double Scan

@@:
	mov	[PhyCellY],al

;
;----Get SpriteXMax = # of Char per Row*Dot per Char
;

	mov	al,01			; Horizontal Display Enable End Reg
	out	dx,al
	inc	dx			; DX = 3d5/3b5
	in	al,dx
	dec	dx			; DX = 3d4/3b4
	inc	al			; # of char/scan line
	test	bl,01000000b		; 256 Color assembler is on?
	jz	@F			; No, 4 to 8 bit per pixel assembler
	shr	al,1			; Yes assembler is on
					; (Mode13h or other 256 color modes)
					; # of 8 bit pixels =
					; (# of 4 bit pixels) / 2

@@:
	mov	ah,[PhyCellX]		; Now ah can be reused
	test	bl,1			; Text/graphic modes?
	jz	@F			; Text mode, ah has # of pixels/char
	mov	ah,8			; Graphics Mode, 8 pixels/char

@@:
	mul	ah			; Chars/line * pixels/char
	dec	ax
	mov	[SpriteXMax],ax		; Save pixels per line
	mov	[MaxXSprite],ax
	inc	ax
	mov	bh,9			; For 9 Dot/Char, do (8/9)*x
	cmp	[PhyCellX],bh
	jnz	@F			; If Dot/Char is 8, don't do any thing
	idiv	bh			; Pixels per line / 9
	shl	ax,1			; Pixels per line * 8 / 9
	shl	ax,1
	shl	ax,1

@@:
	mov	[max_horizontal],ax	; Save pixels per scan line
	dec	ax
	mov	[virtual_x_max],ax

;
;----Get SpriteYMax
;

	mov	al,7			; Index to Vertical Overflow Register
	out	dx,al
	inc	dx			; DX = 3d5/3b5
	in	al,dx
	dec	dx			; DX = 3d4/3b4
	xor	ah,ah			; Collect bit from Overflow Register
	test	al,00000010b
	jz	@F
	or	ah,1			; 9th bit of Vert Display Enable End

@@:
	test	al,01000000b
	jz	@F
	or	ah,2			; Significant bits of Display Enable End

@@:
	mov	al,12h			; Vertical Display Enable End Register
	out	dx,al
	inc	dx			; DX = 3d5/3b5
	in	al,dx
	mov	[SpriteYMax],ax		; Save number of scan lines
	mov	[MaxYSprite],ax
	imul	[celly_size]		; Scan lines * celly_size / PhyCelly
	mov	bl,[PhyCelly]
	cmp	bl,1
	jle	@F			; Don't divide if divisor is 1
	xor	bh,bh
	idiv	bx

@@:
	mov	[virtual_y_max],ax
	inc	ax
	mov	[max_vertical],ax	; Save number of scan lines
	xor	ax,ax			; Clear values
	mov	[fShiftXMode],al
	mov	[SpriteXMin],ax
	mov	[SpriteYMin],ax
	mov	[virtual_x_min],ax
	mov	[virtual_y_min],ax

;
; Find sprite load address in offscreen video memory.
; For extended modes, which uses memory more than 512K it should be last 64
; bytes in second page
;

	mov	[OffScreenAddr],VIDEO_MEM_OFFSET
	mov	dx,EGA_BASE + EXTR_ADDR
	mov	al,04			; Memory config register
	out	dx,al
	inc	dx
	in	al,dx
	dec	dx
	or	al,al			; Is extended memory available?
	jz	@F			; No, it is not used

;
; Extended memory available. Find out whether it is used or not?
;

	mov	al,0Bh			; Paging control reg
	out	dx,al
	inc	dx
	in	al,dx
	test	al,1			; Is extended memory addresing enabled?
	jz	@F			; No it is not enabled.

;
; Extended memory addressing is used, change offscreen video memory address
;

	mov	[OffScreenAddr],SPAGE_VIDEO_MEM_OFFSET

@@:
	pop	ax
	ret

GetModeDependentInfo	endp

;---------------------------------------------------------------------
; _GrOpenExtRegs(): Open extended register space
;---------------------------------------------------------------------
;
;Input:
;	Nothing
;Destroyed:
;	dx, ax
;Return:
;	Nothing
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

_GrOpenExtRegs	proc	near

	mov	dx,[SetupAddr]		; VGA Setup Port
	mov	ax,[SetupData]		; AL = 1e/dfH to put VGA in setup mode
					; AH = 0e/ffH to put VGA in normal mode
	cli				; Disable interrupts
	out	dx,al			; Put VGA in Setup Mode
	push	dx			; Save setup port value
	mov	dx,ENABLE_EXT_REGS	; Enable extended register port
	mov	al,80h			; Extended Registers at 3d6/3d7
	out	dx,al
	pop	dx			; VGA setup port 46e8/94H
	mov	al,ah			; AL = 0e/ffH to take VGA out of
					; setup mode
	out	dx,al			; Getout of Setup Mode
	sti				; Enable interrutps
	ret

_GrOpenExtRegs endp

;----------------------------------------------------------------------
; _EnableSprite(): Enables sprite
;----------------------------------------------------------------------
;
;Input:
;	Nothing
;Destroyed:
;	dx, ax
;Return:
;	Nothing
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

_EnableSprite proc	near

	mov	dx,EGA_BASE + EXTR_ADDR
	mov	al,SPRT_MODE_CNTL
	out	dx,al
	inc	dx
	in	al,dx
	or	al,00000001b		; Set Sprite Enable Bit
	out	dx,al
	ret

_EnableSprite endp

;----------------------------------------------------------------------
; _GrCurReset(): Resets all sprite registers
;----------------------------------------------------------------------
;
;'C' function declaration
;	int	GrCurReset(void);
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

_GrCurReset proc	near

	call	_GrOpenExtRegs		; Open extended register space

;
;---Disable Sprite
;

	mov	dx,EGA_BASE + EXTR_ADDR	; Extended Register Port
	mov	ax,SPRT_MODE_CNTL	; AL = Index to Cursor Mode Register
					; AH = 0 to disable Cursor
	out	dx,ax

;
;---Initialize Cursor Color Mask Register
;

	mov	ax,(DEF_COLOR_MASK shl 8) OR (SPRT_MODE_CNTL + 1)
					; Index to Cursor Color Mask Register
	out	dx,ax			; Color Mask to enable all bits

;
;---Initialize Cursor Color Register 0
;

					; Index to Cursor Color Register 0
	mov	ax,(DEF_COLOR_0 shl 8) OR (SPRT_MODE_CNTL + 2)
					; Default Color0 is Black
	out	dx,ax

;
;---Initialize Cursor Color Register 1
;

					; Index to Cursor Color Register 1
	mov	ax,(DEF_COLOR_1 shl 8) OR (SPRT_MODE_CNTL + 3)
					; Default Color1 is White
	out	dx,ax

;
;Initialize Cursor Address Registers
;---Load default Start Address in offsreen Video Memory
;

	mov	ax,[OffScreenAddr]	; Default address in offscreen
					; Video Memory
	mov	[StartAddr],ax		; Save Start Address in static variable

;
;---Initialize Cursor Start Address Register (High)
;

					; Index to Cursor Start Address
					; Register (High)
	mov	al,SPRT_SADDR_HIGH
					; AH = High byte of offset / 4
	out	dx,ax

;
;---Initialize Cursor Start Address Register (Low)
;

	inc	ax			; Index to Cursor Start Address
					; Register (Low)
	mov	ah,byte ptr [OffScreenAddr]
					; ah = Low byte of offset/4
	out	dx,ax

;
;---Initialize Cursor End Address Register. Assume default length as 32
;

	inc	ax			; Index to Cursor End Address Register
					; Low byte of offset / 4 + Default
					; Length (32) -1
	add	ah,(DEF_LENGTH - 1)
	out	dx,ax

;
;Initialize Cursor Position Registers
;---Initialize Cursor Position Register X (High)
;

					; Index to Cursor Position
					; Register X (High)
					; Default Cursor Position is 0
	mov	ax,SPRT_SADDR_HIGH + 3
	out	dx,ax

;
;---Initialize Cursor Position Register X (Low)
;

	inc	ax			; Index to Cursor Position
					; Register X (Low)
	out	dx,ax

;
;---Initialize Cursor Position Register Y (High)
;

	inc	ax			; Index to Cursor Position
					; Register Y (High)
	out	dx,ax

;
;---Initialize Cursor Position Register Y (Low)
;

	inc	ax			; Index to Cursor Position
					; Register Y (Low)
	out	dx,ax

_GrCurLoadPatError:			; Mind if we borrow your ret?  Thanks.
	ret

_GrCurReset endp

;----------------------------------------------------------------------
; _GrCurLoadPat(): Loads cursor pattern in offscreen video screen memory
; at given offset (Planar Mode Offset/4) in the required format.
; This routine supports 16/32 pixel wide cursor. Cursor data should be
; in the same format as supported by MicroSoft Window (And/Xor Mask)
;
; Destroys: all including BP
;----------------------------------------------------------------------
;
;'C' function declaration
;	void	GrCurLoadPat(SrcAddr, DestAddr, CurWidth, CurLength);
;	char	*SrcAddr;		/* Cursor Data Pointer	*/
;	int	DestAddr;		/* Address in Video Memory where cursor
;				   	data is to be loaded/4	*/
;	int	CurWidth;		/* Width of Cursor Pattern in bytes */
;	int	CurLength;		/* # of Scanlines In Cursor Pattern */
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

_GrCurLoadPat	proc	near

	mov	bp,sp
	call	_GrOpenExtRegs		; Open extended register space

;
;Verify Parameters
;---Cursor Data Pointer
;

	xor	ax,ax
	cmp	[bp].SrcAddr,ax
	je	_GrCurLoadPatError	; Source Pointer is Nil

;
;---Video Memory Address
;

	cmp	[bp].DestAddr,ax
	jne	@F			; Jif Destination Pointer is not Nil

;
;-------Use Default Address
;

	mov	[bp].DestAddr,VIDEO_MEM_OFFSET ; Default Address in Video Memory

;
;---Cursor Width
;

@@:
	mov	ax,[bp].CurWidth
	and	ax,ax
	jz	_GrCurLoadPatError	; Width is 0, not accepted
	cmp	ax,4
	ja	_GrCurLoadPatError	; Width > 4 or < 1, not accepted

;
;---Cursor Length
;

	mov	ax,[bp].CurLength
	and	ax,ax
	jz	_GrCurLoadPatError	; Length is 0, not accepted
	cmp	ax,512
	ja	_GrCurLoadPatError	; Length > 512 or < 1, not accepted

;
;Save Graphics Controller Registers 1, 3, 5, 6 and 8, Sequencer Registers
;2, and 4 and set these registers to planar mode (Mode 12) values
;

	mov	dx,EGA_BASE + GRAF_ADDR	; Graphics Controller Port

;
;---Save GR01 and initialize it with 0
;

	mov 	ax,0101h		; Load Index in al and ah
	out	dx,al
	inc	dx
	in	al,dx
	xchg	ah,al			; Old value in High byte and
					; Index in Low byte
	push	ax			; Save it
	dec	dx
	xor	ah,ah			; Initialize with new value
	out	dx,ax

;
;---Save GR03 and Initialize it with 0 (Replace Op)
;

	mov 	ax,0303h		; Load Index in al and ah
	out	dx,al
	inc	dx
	in	al,dx
	xchg	ah,al			; Old value in High byte and
					; Index in Low byte
	push	ax			; Save it
	dec	dx
	xor	ah,ah			; Initialize with new value
	out	dx,ax

;
;---Save  GR05 and Initialize it with 02 (Write Mode 2)
;

	mov 	ax,0505h		; Load Index in al and ah
	out	dx,al
	inc	dx
	in	al,dx
	xchg	ah,al			; Old Value in High Byte and
					; Index in Low
	push	ax			; Save it
	dec	dx
	mov	ah,02			; Initialize with new value
	out	dx,ax

;
;---GR08 and Initialize it with 0FFh
;

	mov 	ax,0808h		; Load Index in al and ah
	out	dx,al
	inc	dx
	in	al,dx
	xchg	ah,al			; Old value in High byte and
					; Index in Low
	push	ax			; Save it
	dec	dx
	mov	ah,0ffh			; Initialize with new value
	out	dx,ax

;
;---Save GR06 without disturbing Text/Graphics Mode Bit
;

	mov 	ax,0606h		; Load Index in al and ah
	out	dx,al
	inc	dx
	in	al,dx
	xchg	ah,al			; Old value in High byte and
					; Index in Low
	push	ax			; Save it
	dec	dx
	and	ah,11110001b		; Clear Bits 3, 2, 1
	or	ah,00000100b		; Change address mapping to a000h
	out	dx,ax 

;
;---Save SR04 and initialize it with 06 to access all planes simultaneously
;

	mov	dl,SEQ_ADDR		; DX = Sequencer Address
	mov 	ax,0404h		; Load Index in al and ah
	out	dx,al
	inc	dx
	in	al,dx
	xchg	ah,al			; Old value in High byte and
					; Index in Low
	push	ax			; Save it
	dec	dx
	mov	ah,06h			; Initialize with new value
	out	dx,ax

;
;---Save SR02 and initialize it with 0f (Enable all planes)
;

	mov 	ax,0202h		; Load Index in al and ah
	out	dx,al
	inc	dx
	in	al,dx
	xchg	ah,al			; Old value in High byte and
					; Index in Low
	push	ax			; Save it
	dec	dx
	mov	ah,0Fh			; Initialize with new value
	out	dx,ax

;
; Save XR0B CPU paging control register
;

	mov	dl,EXTR_ADDR		; Extended Register Port
	mov	ax,0B0Bh		; AL = Paging control register
	out	dx,al
	inc	dx			; DX = Data port
	in	al,dx			; Read current value
	dec	dx			; Back to address port
	xchg	al,ah
	push	ax			; Save it
	mov	ah,01			; New value to enable paging
	out	dx,ax

;
; Save XR10 Low Map Register
;

	mov	ax,1010h		; AL = Page Reg A Index
	out	dx,al
	inc	dx			; DX = Data port
	in	al,dx			; Read current value
	dec	dx			; Back to address port
	xchg	al,ah
	push	ax			; Save it

;
;---Setup Video Memory Pointer
;

	mov	ax,0A000h		; Video segment
	mov	es,ax
	assume	es:egamem
	mov	di,[bp].DestAddr
	mov	[StartAddr],di		; Save Start Address for later use

;
;---Get higher 2 bits of Start Address
;

	xor	ah,ah
	shl	di,1
	rcl	ah,1
	shl	di,1
	rcl	ah,1			; AH = Higher 2 bits of Start Address

;
;---Set Video Memory page with higher 2 bits
;

	mov	dl,EXTR_ADDR		; Extended Register Port
	mov	al,10h			; Index to Page Register
	shl	ah,1			; for 452 4K boundary scheme, high
	shl	ah,1			; 6 bits should be in page reg.
	shl	ah,1			; We already have 2 bit page No
	shl	ah,1			; shift it by 4 to get 6 bit address 
	out	dx,ax

;
;---Load Upper 2 Latches (2 & 3) of Graphics Controller with 0FFh 
;

	mov	byte ptr egamem:[di],0Ch ; Write 0C as color in Write Mode 2
	mov	al,egamem:[di]		; Load Latches

;
;---Set Write Mode to 0
;

	mov	dl,GRAF_ADDR		; Graphics Controller Port
	mov	ax,0005h
	out	dx,ax

;
;---Set Logical Operation to XOR
;

	mov	ax,(00011000b shl 8) OR 03
	out	dx,ax

;
;Load AND Mask (Screen Mask) of Cursor Data in Video Memory Plane 2 & 3
;Inverted and XOR Mask of Cursor Data in Video Memory Plane 0 & 1.
;
;---Load Cursor Data Pointer (First AND Mask and then XOR Mask)
;

	mov	si,[bp].SrcAddr		; Applications Cursor Data Pointer

;
;---Enable Video Memory Plane 3
;

	mov	dl,SEQ_ADDR		; Sequencer Port
	mov	ax,0802h		; SR02 = 8 to enable plane 3

;
;---Default byte (to be inseted in each scan line if Width is less than 4)
;

	mov	bx,[bp].CurWidth	; bl = Width, bh = 0:default mask

;
;---Start of Data Loading Loop. This loop will be executed twice - first
;---for AND Mask and then for XOR Mask.
;---Processor Registers are utilized as follows:
;ds:[si]= Cursor Data Pointer
;es:[di]= Video Memory Pointer
;dx	= Sequencer Port
;al	= Index to Sequencer Mas Mask Register
;ah	= Plane Enable Value
;bl	= Width
;bh 	= Default Mask to be stuffed for unspecified bytes.
;cx	= Cursor Height
;

	cmp	bl,2
	jz	Width2			; Jif width is 2

OuterLoop4:
	mov	cx,[bp].CurLength
	mov	di,[bp].DestAddr
	shl	di,1
	shl	di,1			; Actual Addr = di = 2*Start Address

;
;-----Enable Plane 0 (XOR Mask) / 2 (AND Mask)
;

NextScanLine4:
	shr	ah,1
	out	dx,ax

;
;-----Move First Byte to Plane 0/2 Pos 0
;

	movsb

;
;-----Enable Plane 1 (XOR Mask) / 3 (AND Mask)
;

	shl	ah,1
	out	dx,ax
	dec	di			; Offset in Video Memory is 0

;
;-----Move Second Byte to Plane 1/3 Pos 0
;

	movsb

;
;-----Enable Plane 0 (XOR Mask) / 2 (AND Mask)
;

	shr	ah,1
	out	dx,ax
	inc	di			; Offset in Video Memory is 2

;
;-----Move Third Byte to Plane 0 (XOR Mask) /2 (AND Mask) Pos 2
;

	movsb

;
;-----Enable Plane 1 (XOR Mask) / 3 (AND Mask)
;

	shl	ah,1
	out	dx,ax
	dec	di			; Offset in Video Memory is 2

;
;-----Move Fourth to Plane 1/3 Pos 2
;

	movsb
	inc	di			; Next Scan Line in Video Memory
	loop	NextScanLine4

;
;-----Shift Plane Enable Mask to enable plane 0 & 1
;

	shr	ah,1
	shr	ah,1			; Load Video Memory Plane 0 & 1
	jnz	OuterLoop4		; with XOR Mask
	jmp	short LoadingDone

;
;---2 Byte (16 Pixel) Wide Cursor. Stuff remaining 2 bytes with 0s
;

Width2:
OuterLoop2:
	mov	cx,[bp].CurLength
	mov	di,[bp].DestAddr
	shl	di,1
	shl	di,1			; Actual Address = 2 * StartAddress
	not	bh			; 0FFh for AND Mask, 00 for XOR Mask

;
;-----Enable Plane 0 (XOR Mask) / 2 (AND Mask)
;

NextScanLine2:
	shr	ah,1
	out	dx,ax

;
;-----Move First Byte to Plane 0/2 Pos 0
;

	movsb

;
;-----Enable Plane 1 (XOR Mask) / 3 (AND Mask)
;

	shl	ah,1
	out	dx,ax
	dec	di			; Offset in Video Memory is 0

;
;-----Move Second Byte to Plane 1/3 Pos 0
;

	movsb

;
;-----Enable Plane 0 (XOR Mask) / 2 (AND Mask)
;

	shr	ah,1
	out	dx,ax
	inc	di			; Offset in Video Memory is 2

;
;-----Move Third Byte to Plane 0 (XOR Mask) /2 (AND Mask) Pos 2
;

	mov	egamem:[di],bh

;
;-----Enable Plane 1 (XOR Mask) / 3 (AND Mask)
;

	shl	ah,1
	out	dx,ax

;
;-----Move Fourth to Plane 1/3 Pos 2
;

	xchg	al,bh
	stosb
	xchg	al,bh
	inc	di			; Next Scan Line in Video Memory
	loop	NextScanLine2
	shr	ah,1
	shr	ah,1			; Load Video Memory Plane 2 & 3
	jnz	OuterLoop2		; With XOR Mask

;
;Update Cursor Address Registers
;

LoadingDone:
	mov	bx,[bp].DestAddr	; Video Memory Address
	mov	dl,EXTR_ADDR		; Extended Register Port

;
;---Load Start Address High Register
;

	mov	al,SPRT_SADDR_HIGH	; Index to Start Address Reg (High)
	mov	ah,bh
	out	dx,ax

;
;---Load Start Address Low Register
;

	inc	ax			; Index to Start Address Reg (Low)
	mov	ah,bl
	out	dx,ax

;
;---Load End Address Register
;

	add	bx,[bp].CurLength
	dec	bx			; BX = StartAddress + Length -1
	inc	ax			; Index to End Address Reg
	mov	ah,bl
	out	dx,ax

;
; Restore extended vga registers
; DX = Extended Register Port
;

	pop	ax
	out	dx,ax			; Restore page register
	pop	ax
	out	dx,ax			; CPU paging control register

;
;Restore Standard VGA Registers
;---Restore Sequencer Memory Map Reg
;

	mov	dl,SEQ_ADDR		; DX = Sequencer Port
	pop	ax
	out	dx,ax

;
;---Restore Sequencer Map Mask Reg
;

	pop	ax
	out	dx,ax

;
;---Graphic Controller Reg 6
;

	mov	dl,GRAF_ADDR		; DX = Graphics Controller Port
	pop	ax
	out	dx,ax

;
;---Graphic Controller Reg 8
;

	pop	ax
	out	dx,ax

;
;---Graphic Controller Reg 5
;

	pop	ax
	out	dx,ax

;
;---Graphic Controller Reg 3
;

	pop	ax
	out	dx,ax

;
;---Graphic Controller Reg 1
;

	pop	ax
	out	dx,ax

;
;---Restore Processor Registers
;

	ret

_GrCurLoadPat	endp

;---------------------------------------------------------------------
; _GrCurSetPos(): Updates cursor position registers with given x, y.
; x, y should be top left of the cursor block. It accepts negative x, y
; to support HotSpot. Negative x is supported in hardware and negative y
; is implemented by incrementing start address of sprite data in offscreen
; memory.
;
; Destroys: all including BP
;---------------------------------------------------------------------
;
;'C' function declaration
;	int	GrCurSetPos(xpos, ypos);
;	int	xpos;	/* X in pixels from left of screen	*/
;	int	ypos;	/* Y in pixels from top of screen	*/
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

_GrCurSetPos proc	near

	mov	bp,sp

	call	_GrOpenExtRegs		; Open extended register space

; Wait for vertical retrace to change any registers.

	mov	dx,[InpStatus1]		; DX = Input Status Register 1 Address
	cli				; Disable interrupts

@@:
	in	al,dx
	test	al,00001000b		; Test Vertical Retrace Bit
	jnz	@B			; Wait Till Retrace Ends

;
; Now Frame Display Started Wait Till Vertical Retrace Starts
;

@@:
	in	al,dx
	test	al,00001000b		; Test Vertical Retrace Bit
	jz	@B			; Wait till Retrace Starts
	sti

	mov	bx,[bp].xpos		; Get xpos, ypos parameters
	mov	cx,[bp].ypos

;
;---Program Position Registers
;-----Program X Poistion Registers (High)
;

	mov	dx,EGA_BASE + EXTR_ADDR	; Extended Register Port

;
; Save index of extended registers
;

	in	al,dx
	push	ax			; Save index of extended reg

	mov	ax,SPRT_MODE_CNTL shl 8 + SPRT_MODE_CNTL ; Disable sprite
	out	dx,al			; Save current status
	inc	dx			; Extended data port
	in	al,dx			; Read current status
	dec	dx			; Back to address port
	xchg	al,ah			; AH = read value;  AL = index
	push	ax			; Save current status
	and	ah,NOT 1		; Disable sprite
	out	dx,ax			; Don't show people

	mov	al,33h			; Index to X Position Reg (High)
	mov	ah,bh
	out	dx,ax

;
;-----Program X Poistion Registers (Low)
;

	inc	ax			; Index to X Position Reg (Low)
	mov	ah,bl
	out	dx,ax

;
;-----If Y pos is negative subtract y from Start Address and clip it to 0
;

	mov	bx,[StartAddr]
	and	cx,cx
	jge	@F

;
;-----Negative Y
;

	sub	bx,cx			; bx = Start Address - (-Y)
	xor	cx,cx			; Y = 0

;
;-----Program Y Position Register (High)
;

@@:
	inc	ax			; Index to Y Position Reg (High)
	mov	ah,ch
	out	dx,ax

;
;-----Program Y Position Register (Low)
;

	inc	ax			; Index to Y Position Reg (Low)
	mov	ah,cl
	out	dx,ax

;
;---Update Cursor Start Address Register (Low) to reflect -Y or
;

;
;   previous -Y
;

	mov	al,31h			; Index to Cursor Start Address Reg
	mov	ah,bl
	out	dx,ax

	pop	ax			; Enable sprite
	out	dx,ax			; Show what we have done
;
;----- Restore Extended Register Index
;

	pop	ax
	out	dx,al			; Restore index

	ret

_GrCurSetPos endp

;----------------------------------------------------------------------
; BuildSpriteCursor:  Copy cursor data from cursor_save to SavedCursor
;----------------------------------------------------------------------
;
;Input:
;	Nothing
;Destroyed:
;	ax, cx, si, di, es
;Return:
;	Nothing
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

BuildSpriteCursor	proc	near

 	mov	si,offset MOUSE:cursor_save	; DS:SI = addr to cursor data
 	mov	al,byte ptr [RealCursorWidth]
 	mul	byte ptr [curht]
 	mov	cx,ax				; CX = cursor size in words
 	mov	di,ds				; ES = segment of SavedCursor
 	mov	es,di
 	assume	es:MOUSE

if2	; Pass 2 of the assembler
.errnz		($ - CopySpriteCursor)	; Drop into CopySpriteCursor
endif	; Pass 2 of the assembler

BuildSpriteCursor	endp

;----------------------------------------------------------------------
; CopySpriteCursor:  DS:SI to SavedCursor
;----------------------------------------------------------------------
;
;Input:
;	DS:SI = data to copy to SavedCursor
;	CX    = size of data in words
;Destroyed:
;	ax, cx, si, di
;Return:
;	Nothing
;

	assume	cs:MOUSE, ds:nothing, es:MOUSE, ss:nothing

CopySpriteCursor	proc	near

 	mov	di,offset MOUSE:SavedCursor
 
@@:
 	lodsw				; Get word of cursor data
 	xchg	al,ah			; Swap high and low bytes
 	stosw				; Save cursor data
 	loop	@B
	ret

CopySpriteCursor	endp

;----------------------------------------------------------------------
; LoadSpriteCursor:  Load cursor pattern in offscreen video memory
;----------------------------------------------------------------------
;
;Input:
;	Nothing
;Destroyed:
;	all
;Return:
;	Nothing
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

LoadSpriteCursor	proc	near

 	push	curht
 	push	RealCursorWidth
 	mov	ax,[OffScreenAddr]	; Load sprite in offscreen Video Memory
 	push	ax			; Video Memory Address / 4
 	mov	ax,offset MOUSE:SavedCursor	; Source of sprite data
 	push	ax
 	call	_GrCurLoadPat		; Load cursor
	assume	es:nothing
 	add	sp,8
	ret

LoadSpriteCursor	endp

;
; Put the following sprite code fragments here so that other video
;	support doesn't suffer the code space overhead of Sprite
;

;----------------------------------------------------------------------
; Sprite_move_cursor:  Load cursor pattern in offscreen video memory
;----------------------------------------------------------------------
;
;Input:
;	Nothing
;Destroyed:
;	all
;Return:
;	Nothing
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

Sprite_move_cursor	proc	near

	mov	ax,[SpriteX]		; Get current x coord + 10 of cursor
	add	ax,10
	mov	dx,[MaxXSprite]		; Get max x coord + 10
	add	dx,10
	cmp	ax,dx
	ja	SpriteOffScreen		; Jif cursor is off the screen
	mov	ax,[SpriteY]		; Get current y coord + 15 of cursor
	add	ax,15
	mov	dx,[MaxYSprite]		; Get max y coord + 15
	add	dx,15
	cmp	ax,dx
	ja	SpriteOffScreen		; Jif cursor is off the screen
	mov	ax,[y_cursor]		; Calc (BX,AX) = offset to hot spot
	mov	bx,[x_cursor]
	sub	ax,[y_cur_center]
	sub	bx,[x_cur_center]
	cmp	[fShiftXMode],false	; Display modes 0D or 13?
	je	@F			;  No - skip
	sar	bx,1

@@:
	CalcGraphicsCursorMax
	call	check_region		; Inside the off region?
	jc	SpriteOffScreen		;  Yes - cursor is off screen
	call	_GrOpenExtRegs		; Open extended register space
	call	_EnableSprite		; Enable Sprite
	jmp	short @F

SpriteOffScreen:
	call	_GrOpenExtRegs		; Open extended register space
	call	_DisableSprite		; Disable Sprite

@@:
	mov	dx,[SpriteY]		; Pass Y Position 
	sub	dx,[y_cur_center]
	mov	ax,[SpriteX]		; Pass X Position
	sub	ax,[x_cur_center]
	push	bp
	push	dx			; Position the cursor
	push	ax
	call	_GrCurSetPos
	add	sp,4			; Flush Parameters out of Stack
	pop	bp
	sti
	ret

Sprite_move_cursor	endp

;------------------------------------------------------------------------
; Normalize Sprite Position X (similar to NormalizeX)
;------------------------------------------------------------------------
;
;Input:
;	Nothing
;Destroyed:
;	di, si
;Return:
;	ax = Clipped coordinate
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SNormalizeX	proc	near

	mov	si,[SpriteXMin]
	mov	di,[SpriteXMax]
;;;;;	sub	si,[x_cur_center]
;;;;;	add	di,[x_cur_center]
	jmp	Normalize

SNormalizeX	endp

;------------------------------------------------------------------------
; Normalize Sprite Position Y (similar to NormalizeY)
;------------------------------------------------------------------------
;
;Input:
;	Nothing
;Destroyed:
;	di, si
;Return:
;	ax = Clipped coordinate
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SNormalizeY	proc	near

	mov	si,[SpriteYMin]
	mov	di,[SpriteYMax]
	cmp	[PhyCellX],2
	jbe	@F				; Graphics Mode
	sub	si,[y_cur_center]		; Text Mode compensation
	add	di,[y_cur_center]

@@:
	jmp	Normalize

SNormalizeY	endp

;------------------------------------------------------------------------
; Sprite_call4: Set sprite cursor position
;------------------------------------------------------------------------
;
;Input:
;	Nothing
;Destroyed:
;	ax, dx
;Return:
;	Nothing
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

Sprite_call4	proc	near

	mov	al,[PhyCellX]	; SpriteX = PhyCellX * virtual_X / cellx_size
	cbw
	imul	[virtual_x]
	idiv	[cellx_size]
	mov	[SpriteX],ax

	mov	al,[PhyCellY]	; SpriteY = PhyCellY * virtual_Y / celly_size
	cbw
	imul	[virtual_y]
	idiv	[celly_size]
	mov	[SpriteY],ax
	ret

Sprite_call4	endp

;------------------------------------------------------------------------
; SpriteCall9: Set sprite cursor block
;------------------------------------------------------------------------
;
;Input:
;	Nothing
;Destroyed:
;	ax, dx
;Return:
;	Nothing
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SpriteCall9:
	dec	[fCursor]		; Try to hide cursor (protect this code)
	mov	[x_cur_center],bx	; Save horizontal hotspot
	mov	[y_cur_center],cx	; Save vertical hotspot
	mov	si,dx			; Pass offset to CopyCursorData in SI
	call	_GrOpenExtRegs		; Open extended register space
	call	_DisableSprite		; Disable sprite
	call	CopyCursorData		; Copy cursor data to local
					; buffer (SavedCursor)
					; Flip bytes within word while copying
	assume	es:MOUSE
	call	LoadSpriteCursor	; Load cursor pattern
	assume	es:nothing
	jmp	redraw_cursor		; Redraw sprite cursor

;------------------------------------------------------------------------
; SpriteRestoreScreen: Restore sprite screen
;------------------------------------------------------------------------
;
;Input:
;	Nothing
;Destroyed:
;	ax, dx
;Return:
;	Nothing
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SpriteRestoreScreen:
	call	_GrOpenExtRegs		; Open extended register space
					;   dx, ax are destroyed

if2	; Pass 2 of the assembler
.errnz	($ - _DisableSprite)		; Because we drop into it
endif	; Pass 2 of the assembler

;----------------------------------------------------------------------
; _DisableSprite(): Disables sprite
;----------------------------------------------------------------------
;Input:
;	Nothing
;Destroyed:
;	dx, ax
;Return:
;	Nothing
;

_DisableSprite proc	near

	mov	dx,EGA_BASE + EXTR_ADDR
	mov	al,SPRT_MODE_CNTL
	out	dx,al
	inc	dx
	in	al,dx
	and	al,0feh			; Tripoff Sprite Enable Bit
	out	dx,al
	ret

_DisableSprite endp

;-----------------------------------------------------------------------
; CalcSpriteMovement -- Calculate the movement of the sprite cursor
;
; Entry: BX = horizontal mickeys, signed value (delta X)
;	 CX = vertical mickeys, signed value (delta Y)
;
; Exit:	 BX = Delta X position, clipped
;	 CX = Delta Y position, clipped
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:abs0, ss:nothing

CalcSpriteMovement:
	shl	bx,1			; Really want 8 * mickeys
	shl	bx,1
	shl	bx,1
	shl	cx,1
	shl	cx,1
	shl	cx,1
	mov	ax,[XMickeyTo8PixelRemainder]
	add	ax,bx
	cwd				; DX:AX <- X mickeys delta
	idiv	[XMickeyTo8PixelRatio]	; AX (virtual delta x) <- 
					; x mickey delta / mickey-pixel ratio
					; DX (unused x mickeys) <-
					; mod(x mickey delta, mickey - pixel
					; ratio)
	mov	[XMickeyTo8PixelRemainder],dx
					; Save remainder for next calculation
	add	ax,[SpriteX]		; AX <- Virtual x + virtual delta x
					; min & max -/+ 16
	call	SNormalizeX
	mov	[SpriteX],ax		; Save virtual x
	imul	[cellx_size]		; Don't perform the divide if x cell
	mov	bl,[PhyCellX]
	cmp	bl,1
	jle	@F			; Don't need division if zero
	xor	bh,bh
	idiv	bx			; AX <- Real x/x cell size

@@:
	call	normal_x		; Bound AX by virtual x min & max
	and	al,[TextPosMask]	; Get rid of lower 3 bits in text modes
	cmp	[cellx_size],16
	jne	@F
	and	al,0F0h			; Get rid of lower 4 bits in some modes

@@:
	mov	[x_cursor],ax		; Save actual x position
	mov	ax,[YMickeyTo8PixelRemainder] ; Get remainder from previous calc
	add	ax,cx			; AX <- Y mickey delta
	cwd				; DX:AX = Y mickey delta
	idiv	[YMickeyTo8PixelRatio]	; AX (virtual delta y) <- 
					; y mickey delta / mickey - pixel ratio
					; DX (unused y mickeys) <-
					; mod(y mickey delta, mickey - pixel
					; ratio)
	mov	[YMickeyTo8PixelRemainder],dx
					; Save remainder for next calculation
	add	ax,[SpriteY]		; AX <- Virtual y + virtual delta y
					; min & max -/+ 16
	call	SNormalizeY
	mov	[SpriteY],ax		; Save virtual y
	imul	[celly_size]		; Don't perform the divide if y cell
	mov	bl,[PhyCellY]
	cmp	bl,1
	jle	@F			; Don't need division if zero
	xor	bh,bh
	idiv	bx			; AX <- Real y/y cell size

@@:
	call	normal_y		; Bound AX by virtual y min & max
	and	al,[TextPosMask]	; Get rid of lower 3 bits in text modes
					; AX <- (Real y/y cell size)*y cell size
	mov	[y_cursor],ax		; Save actual y position
	mov	bx,[x_cursor]		; BX = X cursor position
	mov	cx,ax			; CX = Y cursor position
	sub	bx,[old_x_cursor]	; BX = Delta x cursor position
	sub	cx,[old_y_cursor]	; CX = Delta y cursor position
	jmp	Ack_8259

KeepSprite	label	byte

code	ends

	end
