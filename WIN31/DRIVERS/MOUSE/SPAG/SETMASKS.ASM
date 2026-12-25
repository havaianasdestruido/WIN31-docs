;-----------------------------------------------------------------------------
;
; SetMasks
;
; set appropriate mode masks.  This routine is only used when the int10
; actually changes the video mode.  If the mode is set to the same mode
; the display was already in, control does not pass here
;
; Sets all the hardware registers and modes according to the results of
; an int10 return status done before calling here.  Also sets the location
; where the ega/vga hardware latches will be stored.
;
; Non-visible EGA/VGA memory usage:
;
; EGA.SYS latch save area byte is first byte after visible memory
; Mouse latch save area byte is next byte
; Cursor save area comes next
; Screen buffer for area under the cursor comes next
;
; Entry: AX = result of the int10 function 0F (return state)
;
; Exit:  None
;
; Alters: AX, BX, CX, DX, DI, SI, ES
;
;-----------------------------------------------------------------------------

;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include mousevar.inc
	include cursor.inc
	include	init.inc
	include sprite2.inc
	include video7.inc

code	segment	byte public 'CODE'

;
; P U B L I C S
;

	public	SetMasks, OffsetVHRPut
	public	OffsetNormalMove1, OffsetNormalMove2, OffsetEgaMove1
	public	OffsetEgaMove2, OffsetNormalPut1, OffsetNormalPut2
	public	OffsetEgaPut1, OffsetEgaPut2, OffsetVgaPut

;
; C O D E
;

 	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetMasks	proc	near

	cmp	[fSprite],FALSE		; Are we on C&T Sprite board?
	je	@F			;  No - skip
	call	GetModeDependentInfo	; Do SPRITE specific SetMasks
	cmp	al,Mode60H		; Is it a Sprite extended mode?
	jb	@F			;  No - continue
	ret				;  Yes - done

@@:
	xchg	ax,bx			; BH may not be valid on a 3270!
					; BL is now the current video mode
					; done via int10 before calling here
	cli				; Disable interrupts
	mov	[fEricssonHiRes],false
	mov	[page_seg_size],100h	; 1000h bytes/page - modes 2,3,7
	mov	[charx],8		; Character width
	mov	di,offset mouse:OffsetSaveArea
	mov	si,offset mouse:OffsetBuffer
	mov	word ptr mouse:[di],offset MOUSE:old_screen  ; Screen save area
	mov	word ptr mouse:[si],offset MOUSE:screen_buffer ; Screen buffer area
	cmp	[fVideo7],false		; Video7 present?
	je	@F			;  No - skip
	mov	word ptr mouse:[di],offset MOUSE:v7_old_screen  ; Screen save area
	mov	word ptr mouse:[si],offset MOUSE:v7_screen_buffer ; Screen buffer area

@@:
	mov	[SegmentBuffers],ds	; Buffers are in Data Segment

OffsetNormalMove1	equ	$ + 4	; Used for patching

	mov	[MoveAction],offset MOUSE:NormalMove ; Use NormalMove routine
					; to move cursor
	xor	ax,ax
	mov	[virtual_x_min],ax	; Set lower limit on virtual screen
	mov	[virtual_y_min],ax
	mov	[active_page],ax	; Active page is 0
	mov	[fShiftXMode],al	; fShiftXMode = FALSE
	mov	[fEgaMode],al	 	; Assume not EGA
	mov	[fEgaOddEven],al	; Assume not EGA mode f or 10
	cmp	[CardType],CTVHR
	jne	SkipGenius
	cmp	bl,GeniusVHRMode	; VHR Genius mode?
	jne	@F			;  No - skip
	mov	ax,EGA_GRAF_SEG		; Screen segment for VHR Genius mode
	mov	[screen_seg],ax

;
; Set page 0 segment for VHR Genius mode
;

	mov	byte ptr [page_0_seg][1],ah
	xor	ax,ax
	mov	[screen_size],ax
	mov	[bank_mask],al
	mov	[bank_shift],al
	inc	ax
	mov	byte ptr [celly_size],al
	mov	byte ptr [cellx_size],al
	mov	al,128			; 80 col on the screen
	mov	[bytes_per_line],ax
	mov	[OddEven],ax
	mov	[max_horizontal],728
	mov	[max_vertical],1008
	mov	[chary],16

OffsetVHRPut	equ	$ + 4		; Used for patching

	mov	[PutAction],offset MOUSE:VHRPut
	jmp	ret51

@@:
	cmp	bl,Genius66Mode		; Genius 66 line mode
	jne	@F			;  No - skip
	mov	ax,EGA_TEXT_SEG		; Screen segment for Genius 66 line mode
	mov	[screen_seg],ax

;
; Set page 0 segment for Genius 66 line mode
;

	mov	byte ptr [page_0_seg][1],ah
	xor	ax,ax
	mov	[screen_size],ax
	mov	es,ax
	assume	es:abs0
	mov	ax,[crt_cols]
	mov	[bytes_per_line],ax
	mov	[max_horizontal],640
	mov	[max_vertical],528
	mov	al,8
	mov	byte ptr [celly_size],al
	mov	byte ptr [cellx_size],al
	mov	[chary],al
	jmp	ret51

SkipGenius:
	call	StarLight		; Try Compaq Starlight board
	jc	@F			; Jif not Starlight
	jmp	ret51

@@:
	cmp	bl,Mode7		; Mono mode?
	jnz	@F			;  No - skip
	mov	al,Mode2		;  Yes - pretend normal 80x25 text
	mov	bl,al
	mov	[videoMode],al

@@:
	mov	ax,EGA_TEXT_SEG2	; Screen segment of EGA text mode
	mov	[screen_seg],ax

;
; Set page 0 segment for EGA text mode
;

	mov	byte ptr [page_0_seg][1],ah
	mov	ax,ds
	mov	es,ax
	assume	es:MOUSE
	xor	ax,ax
	mov	ds,ax
	assume	ds:abs0
	cmp	[fVideo7],ah		; VIDEO7 present? AH=false
	je	@F			;  No - these needn't be loaded
	push	bx			; This routine uses BX for something 
					; Other than the VideoMode
	call	SetV7PageSegSize

@@:
	mov	ax,[crt_cols]
	mov	si,[addr_6845]
	mov	di,es			; DS = Data segment
	mov	ds,di			; Two instructions needed
	assume	ds:MOUSE
	mov	[cursor_hardware],si
	mov	[bytes_per_line],ax
	mov	[screen_size],16 * 1024 - 80
	cmp	[fVideo7],false		; VIDEO7 present?
	je	NoV7smsk		;  No - Do non-Video7 stuff
	call	SetV7DefaultParameters	; AH=1 on return!

	pop	bx			; Restore video mode
	jmp	short V7Common		; Setup similar variables

NoV7smsk:
	mov	di,offset mouse:max_horizontal
	mov	word ptr mouse:[di],640
	cmp	ax,80			; More than 80 columns?
	jbe	@F			;  No - skip
	shl	ax,1			; Calculate max_horizontal assuming
	shl	ax,1			; 8 bits per character
	shl	ax,1			; max_horizontal = bytes_per_line * 8
	mov	mouse:[di],ax

@@:
	mov	[max_vertical],200
	mov	[OddEven],odd_even

OffsetNormalPut1	equ	$ + 4	; Used for patching

	mov	[PutAction],offset MOUSE:NormalPut
	mov	ax,(1 SHL 8) OR 8	; Load some constants
	mov	[chary],al
	mov	byte ptr [celly_size],al
	mov	byte ptr [cellx_size],al

V7Common:
	mov	[bank_mask],ah
	mov	[bank_shift],ah
	cmp	bl,Mode6		; 80x25 graphics mode?
	jae	smsk3			;  Yes - skip
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			; No, don't change the Odd/Even
	mov	[OddEven],2000h
	cmp	bl,Mode4		; Mode 4 or Mode 5?
	jae	smsk3			;  Yes - skip
;	jmp	short NotV7smsk3	; Could Jump, But Why Bother???

@@:
	cmp	bl,Mode4		; Mode 4 or Mode 5?
	jae	smsk2a			;  Yes - skip
	cmp	bl,Mode2		; Mode 2 or Mode 3
	jae	smtoret			;  Yes - skip
	cmp	[CardType],CT3270	; PC 3270?
	je	smtoret			;  Yes - skip
	add	byte ptr [cellx_size],al
	add	[charx],al
	mov	[page_seg_size],80h	; 800h bytes/page - modes 0 & 1

smtoret:
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - Get out of here
	mov	[chary],8
	mov 	[celly_size],8		
	mov	[max_vertical],200

@@:
	jmp	Ret5

smsk2a:
	shl	[bytes_per_line],1

smsk3:
	mov	byte ptr [celly_size],ah ; Cell size is 1x1
	mov	byte ptr [cellx_size],ah
	cmp	[fVideo7],false		; VIDEO7 present?
	je	PageSeg			;  No - set page segment size
	mov	[fGraphFlag],ah		; AH=True, see "Cell size is 1x1"
	jmp	short V7SkippedPageSeg

PageSeg:
	mov	[page_seg_size],400h	; 4000h bytes/page

V7SkippedPageSeg:
	cmp	bl,Mode6		; Check for mode 6
	je	smsk3d			;  Yes - may be an HP Vectra
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	smsk3e			;  Yes - None of the next checks matter
	cmp	bl,EricssonMode		; Is it Ericsson (mode 254)?
	je	smskEricsson		;  Yes - skip
	cmp	bl,Mode0AH 		; PCjr 640x200 mode?
	je	smtoret 		;  Yes - skip
	cmp	bl,OlivettiMode		; AT&T high resolution mode?
	je	smskToshibaVectraATT	;  Yes - skip
	cmp	bl,ToshibaMode		; Toshiba 2100 or 3100 hi-res?
	jne	smsk3e			;  No - skip
	jmp	short smskToshibaVectraATT ; Toshiba 640x400 same as AT&T

smskEricsson:
	mov	[fEricssonHiRes],bl	; fEricssonHiRes = TRUE

smskToshibaVectraATT:
	shl	[max_vertical],1	; Max vert = 400
	shl	[chary],1		; chary = 16
	mov	[screen_size],32 * 1024 - 80 ; 32k per screen
	mov	[page_seg_size],0	; Only 1 page in 640x400
	jmp	smsk6			; Finish off the setup

smsk3d:
	cmp	bl,VectraMode		; Are we in hi res Vectra mode?
	je	smskToshibaVectraATT	;  Yes - skip
	cmp	[fVectra],false		; HP Vectra?
	je	smsk3dtoret		;  No - skip
	mov	ax,6f04h		; HP external mode check
	inc	[fInMouseCode]		; Indicate we're leaving
	int	10h			; Check HP display mode
	dec	[fInMouseCode]		; Indicate we're executing
	cmp	al,0dh			; If high-res then al is 0dh
	je	smskToshibaVectraATT	; Branch if HP Vectra found

smsk3dtoret:
	jmp	ret5			; Not Vectra -- all done

smsk3e:
	cmp	bl,Mode9		; Check for PCjr 320x200 16 color mode
	jne	smEga			; Branch if not PCjr 320x200
	shl	[bytes_per_line],1	; 160 bytes per line
	shl	[max_horizontal],1	; 1280 bits per line
	mov	[screen_size],32 * 1024 - 160 ; 32k per page
	mov	al,18h
	mov	byte ptr [screen_seg][1],al ; Screen memory starts at 1800:0
	mov	byte ptr [page_0_seg][1],al ; First page starts at 1800:0
	add	[charx],8		; Pretend characters are 16 bits wide
	jmp	smsk6

ToSm3270:
	jmp	sm3270

;
; VGA mode 13, 320x200 256 colors
;
; AX = 0 on entry
;

smVga13:

OffsetVgaPut	equ	$ + 4		; Used for patching

	mov	[PutAction],offset MOUSE:VgaPut
	mov	[page_seg_size],ax	; 0 ==> only 1 page in mode D
	cmp	[fVideo7],ah		; VIDEO7 present? (AH = False)
	je	@F			;  No - skip
	mov	[SegmentBuffers],ds	; Buffers are in Data Segment
	mov	[fGraphFlag],ah		; 256 color modes use software cursor
	mov	cl,3
	shl	[OddEven],cl		; * 8
	shl	[bytes_per_line],cl
	mov	[fShiftXMode],cl	; fShiftXmode = True
	jmp	ret51

@@:
	mov	[cellx_size],2
	mov	[latch_loc],MouseLatchOff_13
	mov	[OffsetSaveArea],CursorSaveOff_13
	mov	[OffsetBuffer],BufferSaveOff_13
	mov	ax,320
	mov	[fShiftXMode],al	; fShiftXMode = TRUE
	mov	[OddEven],ax
	mov	[bytes_per_line],ax
	jmp	ret51

smEga:
	cmp	[fVideo7],false		; VIDEO7 present?
	je	@F			;  No - skip
	cmp	bl,Mode40H		; Are we using an Extended Mode?
	jae	V7smEgaXTND		;  Yes - You bet!

@@:
	cmp	bl,Mode13H		; Is it standard IBM type mode?
	ja	ToSm3270		;  No - skip
	cmp	bl,Mode0DH		; Is it EGA/VGA type mode?
	jb	ToSm3270		;  No - skip


V7smEgaXTND:

	mov	al,(EGA_GRAF_SEG SHR 8)
	mov	byte ptr [screen_seg][1],al
	mov	byte ptr [page_0_seg][1],al
	xor	ax,ax
	mov	[screen_size],ax
	mov	[bank_mask],al
	mov	[bank_shift],al
	cmp	[fVideo7],al		; VIDEO7 present? (AL = False)
	jne	NoV7OddEven		;  Yes - don't distinguish OddEven
	mov	[OddEven],80

NoV7OddEven:
	cmp	bl,Mode11H		; Is it VGA mode 11H?
	je	smVga11			;  Yes - skip
	mov	[SegmentBuffers],EGA_GRAF_SEG
	cmp	bl,Mode13H		; Is it VGA mode 13H?
	jne	@F			;  No - continue
	jmp	smVga13			;  Yes - skip

@@:
	mov	[fEgaMode],bl
	cmp	[fVideo7],al		; VIDEO7 present?  (AL=False)
	jne	V7NoSaveSetup_E		;  Yes - don't change the save areas
	mov	[EgaModeReg],EgaDefMode
	mov	[EgaMiscReg],EgaDefMisc

OffsetEgaMove1	equ	$ + 4		; Used for patching

	mov	[MoveAction],offset MOUSE:EgaMove

OffsetEgaPut1	equ	$ + 4		; Used for patching

	mov	[PutAction],offset MOUSE:EgaPut
	mov	[latch_loc],MouseLatchOff_E
	mov	[OffsetSaveArea],CursorSaveOff_E
	mov	[OffsetBuffer],BufferSaveOff_E

V7NoSaveSetup_E:
	cmp	bl,Mode0EH		; Is it EGA/VGA mode 0EH?
	je	ToToRet5		;  Yes - skip
	mov	al,40
	jb	@F
	jmp	SmEga1

@@:
;
; EGA mode D, 320x200 16 color
;

	mov	[fShiftXMode],al	; fShiftXMode = TRUE
	cmp	[fVideo7],ah		; VIDEO7 present?
	jne	ToToRet5		;  Yes - Skip
	mov	[cellx_size],2
	mov	[OddEven],ax
	mov	[bytes_per_line],ax
	mov	[latch_loc],MouseLatchOff_D
	mov	[OffsetSaveArea],CursorSaveOff_D
	mov	[OffsetBuffer],BufferSaveOff_D
	mov	[page_seg_size],200h	; 2000h bytes/page - mode D

ToToRet5:
	jmp	ret5

;
; VGA mode 11, 640x480 2 colors
;

smVga11:
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	V7CharyOK		;  Yes - Skip these settings
	mov	[max_vertical],480
	mov	[chary],16
	mov	[page_seg_size],0	; 0 ==> only 1 page

V7CharyOK:
	cmp	[vector],71h		; Check for 8086 machine
	je	ToRet51			; Branch if 8086 machine
	mov	[SegmentBuffers],EGA_GRAF_SEG
	mov	[fEgaMode],bl
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	ToRet51			;  Yes - Don't change these 
	mov	[EgaModeReg],EgaDefMode
	mov	[EgaMiscReg],EgaDefMisc

OffsetEgaMove2	equ	$ + 4		; Used for patching

	mov	[MoveAction],offset MOUSE:EgaMove

OffsetEgaPut2	equ	$ + 4		; Used for patching

	mov	[PutAction],offset MOUSE:EgaPut
	mov	[latch_loc],MouseLatchOff_11
	mov	[OffsetSaveArea],CursorSaveOff_11
	mov	[OffsetBuffer],BufferSaveOff_11

ToRet51:
	jmp	ret51

SmEga1:
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	V7NoSaveSetup_F_10	;  Yes - Don't Change the save areas
	mov	[latch_loc],MouseLatchOff_F_10
	mov	[OffsetSaveArea],CursorSaveOff_F_10
	mov	[OffsetBuffer],BufferSaveOff_F_10
	mov	[max_vertical],350
	mov	[chary],14

V7NoSaveSetup_F_10:
	cmp	bl,Mode12H		; VGA mode 12H?
	je	smVga12			;  Yes - skip
	cmp	[fVideo7],false		; VIDEO7 present?
	jne	V7NoPageChgSmEGA1	;  Yes - Page_Seg_Size is OK
	mov	[page_seg_size],800h	; 8000h bytes/page - modes F & 10

V7NoPageChgSmEGA1:
	push	bx			; Save video mode
	mov	ah,ReadRegNum 		; Read an EGA register
	mov	bx,4			; 5th register
	mov	dx,08h			; In sequencer
	inc	[fInMouseCode]		; Indicate we're leaving
	int	10h			; Read current mode reg
	dec	[fInMouseCode]		; Indicate we're executing
	test	bl,2h			; Check extended memory bit
	pop	bx			; Restore video mode

TestExtendedMemory:
	jnz	smEga3			; Branch if extended memory exists
	mov	[fEgaOddEven],ah	; In EGA mode f or 10
					; (fEgaOddEven = TRUE, AH still 0f0h)
	cmp	[fVideo7],false		; Video7 present?
	jne	ToRet51			;  Yes - Skip these Moves
	mov	[EgaModeReg],EgaOEMode	; Set up graphx controller register
	mov	[EgaMiscReg],EgaOEMisc	; Images for odd/even addressing
	mov	[SegmentBuffers],ds	; Buffers are in Data Segment

OffsetNormalMove2	equ	$ + 4	; Used for patching

	mov	[MoveAction],offset MOUSE:NormalMove

OffsetNormalPut2	equ	$ + 4	; Used for patching

	mov	[PutAction],offset MOUSE:NormalPut
	jmp	ret51

ToRet5:
	jmp	ret5

SmVga12:
	mov	[page_seg_size],0	; 0 ==> only 1 page
	cmp	[fVideo7],false		; Video7 present?
	jne	SmEga3			;  Yes - Don't change the save area
	mov	[max_vertical],480
	mov	[latch_loc],MouseLatchOff_12
	mov	[OffsetSaveArea],CursorSaveOff_12
	mov	[OffsetBuffer],BufferSaveOff_12
	mov	[chary],16

SmEga3:
	jmp	ret51

sm3270:
	cmp	bl,PC3270Mode		; PC 3270 hi res graphics?
	jne	@F			;  No - skip
	mov	[cellx_size],1
	mov	[max_horizontal],720
	mov	[max_vertical],350
	mov	[screen_size],32 * 1024 - 90
	mov	[charx],9		; 9 x 14 font
	mov	[chary],14
	xor	ax,ax
	mov	[page_seg_size],ax	; Only 1 display page on 3270 hi-res
	mov	[screen_size],ax
	mov	[bank_mask],al
	mov	[bank_shift],al
	mov	al,90
	mov	[bytes_per_line],ax
	mov	[OddEven],ax
	jmp	short ret5

@@:
	add	[charx],8
	inc	[cellx_size]
	cmp	bl,8
	jb	ret5
	mov	[cellx_size],4

ret5:
	cmp	byte ptr [cursor_hardware],0b4h	; Monochrome or hercules?
	jne	ret51				;  No - skip
	cmp	[fEgaMode],false	; EGA mode?
	jne	ret51			;  Yes - skip
	cmp	[CardType],CT3270	; PC 3270?
	je	ret51			;  Yes - skip
	mov	al,0b0h
	cmp	bl,HerculesPage1Mode	; Hercules mode override?
	je	@F			;  Yes - skip
	cmp	bl,5			; Hercules card, hi-res, page 1?
	jne	smsk5			;  No - skip

@@:
	mov	byte ptr [screen_seg][1],0b8h
	mov	byte ptr [page_0_seg][1],al
	mov	[active_page],1
	jmp	short smsk51

smsk5:
	mov	byte ptr [screen_seg][1],al
	cmp	bl,HerculesPage0Mode	; Hercules mode override?
	je	@F			;  Yes - skip
	cmp	bl,6			; Hercules card, hi-res, page 0?
	jne	ret51			;  No - skip

@@:
	mov	byte ptr [page_0_seg][1],al

smsk51:
	mov	[page_seg_size],800h
	mov	[cellx_size],1
	mov	[max_horizontal],720
	mov	[max_vertical],348
	mov	[screen_size],32 * 1024 - 90
	mov	[bytes_per_line],90
	mov	[charx],9		; 9 x 14 font
	mov	[chary],14

smsk6:
	mov	[bank_mask],00000011b
	inc	[bank_shift]		; bank_shift=2

ret51:
	mov	ax,[max_vertical]	; Get max_vertical
	mov	[MaxPhysicalVertical],ax ; They are the same so far
	cmp	[CardType],CTEga	; Are we on an EGA?
	jne	@F			;  No - skip
	cmp	byte ptr [celly_size],1	; Text mode?
	je	@F			;  No - skip

;
; Now we need to query the BIOS to find out how many vertical scan lines
;	we have for this mode.
;

	mov	ax,1130h		; Character generator information
	xor	bh,bh			; Return current int 1fh ptr
	push	bp			; Save environment
	inc	[fInMouseCode]		; Indicate we're leaving
	int	10h			; Ask EGA BIOS for information
	dec	[fInMouseCode]		; Indicate we're executing
	assume	es:nothing		; Returns ES:BP, CX, DL
	pop	bp			; Restore environment
	mov	al,dl			; Get last row
	inc	ax			; 1 more gives us number of rows
	mov	bl,al			; Save number of rows
	mul	cl			; Multiply by height of cell
	mov	[MaxPhysicalVertical],ax ; Now set scan lines
	mov	al,bl			; Restore number of rows
	xor	ah,ah			; Make sure high byte is 0
	shl	ax,1			; Multiply by 8
	shl	ax,1
	shl	ax,1
	mov	[max_vertical],ax	; Now set scan lines

@@:
	mov	ax,[max_horizontal]
	dec	ax
	cmp	[fShiftXMode],false	; EGA or VGA 320x200 (mode 0dh or 13h)?
	je	@F			;  No - skip
	and	al,0feh

@@:
	mov	[virtual_x_max],ax
	mov	ax,[max_vertical]
	dec	ax
	mov	[virtual_y_max],ax
	xor	ax,ax			; AX = 0
	mov	bx,offset mouse:UserCharX
	cmp	mouse:[bx],al		; User defined value in use?
	je	@F			;  No - skip
	mov	al,mouse:[bx]		; Get user defined value
	mov	[CharX],al		; And trust them

@@:
	mov	bx,offset mouse:UserCharY
	cmp	mouse:[bx],ah		; User defined value in use?
	je	@F			; No - skip
	mov	al,mouse:[bx]		; Get user defined value
	mov	[CharY],al		; And trust them

@@:
	sti
	cmp	[fVideo7],ah		; VIDEO7 present? (AH=False)
	je	@F			;  No - Return
	mov	ah,3
	inc	[fInMouseCode]		; Leaving mouse code
	int	10h
	dec	[fInMouseCode]		; Re-entering mouse code
	mov	[cur_mode],cx		; save current cursor type	

@@:
	ret

SetMasks	endp


;-----------------------------------------------------------------------------
;
; StarLight
;
; Determines if the current video mode is a special Compaq StarLight video
; mode and sets the video parameters if it is.  The special video modes are:
;
;		18H - 132x43 mono Text Mode
;		19H - 132x25 mono Text Mode
;		1AH - 132x28 mono Text Mode
;		1BH - 132x50 mono Text Mode
;		1CH - 132x60 mono Text Mode
;		22H - 132x43 color Text Mode
;		23H - 132x25 color Text Mode
;		24H - 132x28 color Text Mode
;		27H - 132x50 color Text Mode
;		28H - 132x60 color Text Mode
;
; Entry: BL = video mode
;
; Exit:  Carry clear => StarLight video mode found
;        Carry set => StarLight video mode NOT found
;
; Alters: AX, BX
;
;-----------------------------------------------------------------------------

StarLight	proc	near

	cmp	[fVectra],false		; HP Vectra?
	jne	NotStarLight		;  Yes - done
	cmp	[CardType],CTHercules	; Hercules card?
	je	NotStarLight		;  Yes - done

	cmp	bl,Mode18H		; Determine if it is a Starlight mode
	jb	NotStarLight
	cmp	bl,Mode1CH
	jbe	MonoStarLight
	cmp	bl,Mode28H
	ja	NotStarLight
	cmp	bl,Mode27H
	jae	ColorStarLight
	cmp	bl,Mode24H
	ja	NotStarLight
	cmp	bl,Mode22H
	jb	NotStarLight

ColorStarLight:
	mov	ax,EGA_TEXT_SEG2	; Screen segment for color
	mov	[screen_seg],ax
	mov	byte ptr [page_0_seg][1],ah
	jmp	short @F

NotStarLight:
	stc
	ret

MonoStarLight:
	mov	ax,EGA_TEXT_SEG		; Screen segment for mono
	mov	[screen_seg],ax
	mov	byte ptr [page_0_seg][1],ah
	add	bl,0Ah			; Convert (Mono) 18h-1Ch to 22h-26h

@@:
	xor	ax,ax
	mov	[screen_size],ax
	mov	es,ax
	assume	es:abs0
	mov	ax,[crt_cols]
	mov	[bytes_per_line],ax
	mov	al,8
	mov	byte ptr [cellx_size],al
	mov	byte ptr [celly_size],al
	mov	[chary],al
	mov	[max_horizontal],1056

	cmp	bl,Mode23H		; Starlight 132x25 mode
	jne	@F			;  No - skip
	mov	[max_vertical],400
	clc
	ret

@@:
	cmp	bl,Mode24H		; Starlight 132x28 mode
	jne	@F			;  No - skip
	mov	[max_vertical],448
	clc
	ret

@@:
	cmp	bl,Mode22H		; Starlight 132x43 mode
	jne	@F			;  No - skip
	mov	[max_vertical],688
	clc
	ret

@@:
	test	bl,1			; Starlight 132x50 mode
	jz	@F			;  No - skip
	mov	[max_vertical],800
	clc
	ret

@@:
	mov	[max_vertical],960	; Starlight 132x60 mode
	clc
	ret

StarLight	endp


code	ends

	end
