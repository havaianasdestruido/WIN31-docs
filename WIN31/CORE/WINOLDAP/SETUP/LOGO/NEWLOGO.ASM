;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1990. All Rights Reserved.        ;
;----------------------------------------------------------------------------;

	page,132
;----------------------------------------------------------------------------;
;        		LOGO DISPLAY CODE				     ;
;		        -----------------				     ;
;									     ;
; This code displays the windows logo screen. The format of the file is as   ;
; follows:								     ;
;									     ;
;	db	'LOGO'			;signature for win.com		     ;
;								 	     ;
;	jmp	DrawLogo		;jump to logo draw code		     ;
;									     ;
; LogoRestore:								     ;
;		.			;restore code to set back mode etc   ;				     ;
;  		. 							     ;
; DrawLogo:								     ;
;		.							     ;
;		.			;draws the logo.		     ;
;		.							     ;
; LogoBitmap:  				;label where the bitmap will attach  ;
;									     ;
;									     ;
; The bitmap used for displaying the logo will be an RLE encoded bitmap. This;
; bitmap will get attached to the end of the file at build time. The bitmap  ;
; data that will be appended to the file at the label 'LogoBitmap' will have ;
; the following structure:						     ;
;									     ;
;	dw	??			;type of bitmap 'BM' etc	     ;
;	dw	??			;size of the data		     ;
;	dd	??			;undefined			     ;
;	dw	??			;offset to the strt from 'LogoBitmap';
;								             ;
; The bitmap has to be created by saving any normal DIB into a 4 bit RLE bit-;
; -map file (showdib.exe will do it). But this routine will assume that the  ;
;									     ;
; A summary of the RLE encoding is attached here:			     ;
;									     ;
;		RUN LENGTH ENCODED (RLE) BITMAPS			     ;
;		--------------------------------			     ;
;									     ;
; The RLEs can be recorded in 8 bit mode or in 4 bit mode. In 8 bit mode, all;
; indices are byte valued, whereas, in 4 bit mode the indices are specified  ;
; in 4 bits and a byte will hold 2 of these indices.		             ;
;									     ;
; In LOGO.ASM we assume that the data is 4 bit encoded.			     ;
;									     ;
; The various types of records are classified below:			     ;
;									     ;
; (1) Encoding of a Runlength:						     ;
; ----------------------------						     ;
; FIRSTBYTE:  COUNT which is >= 1.				             ;
; SECONDBYTE: INDEX.							     ;
;        	  							     ;
;            (8 BIT FORMAT)						     ;
;	     This is just a 2 byte record and encodes COUNT number of pels   ;
;	     in the bitmap having the same color index. All indexes in the   ;
;	     RLE records are with respect to the color table in the info hea-;
;	     -der.							     ;
;									     ;
;            (4 BIT FORMAT)						     ;
;            The second byte contains 2 color indices in 4 bits each and the ;
;            first byte spcifies the number of pels of the alternating seq.  ;
;            The color for the pels are obtained by alternately choosing the ;
;            high and the low nibble, till COUNT number of pels are done.
;									     ;
; (2) Unencoded run:							     ;
; ------------------							     ;
; FIRSTBYTE: = 0.					                     ;
; SECONDBYTE: COUNT >= 3. Followed by,					     ;
;									     ;
; (8 BIT FORMAT)							     ;
; a string of BYTEs specifying the color indices, this string must be even, &;
; be padded by a zero if the COUNT is ODD.			             ;
;									     ;
; (4 BIT FORMAT)							     ;
; a string of BYTES, each byte providing two 4 bit indices. The string must  ;
; be even. There may be a filler byte and there maybe a byte with an index   ;
; in just the left nibble.
;									     ;
;  (3) Delta:							             ;
;  ----------								     ;
;  FIRSTBYTE:   = 0							     ;
;  SECONDBYTE:  = 2							     ;
;  THIRDBYTE:	= DELTA_X (unsigned), >= 0				     ;
;  FOURTHBYTE:  = DELTA_Y (unsigned), >= 0, but not both 0		     ;
;									     ;
;	      This is relative-jump record and implies that the decoding of  ;
; 	      the next RLE record is to start at (DELTA_X,DELTA_Y) wrt to the;
;	      current position in the bitmap.			             ;
;									     ;
;  (4) EOL (end-of-line):					             ;
;  FIRSTBYTE:	= 0						             ;
;  SECONDBYTE:  = 0							     ;
;									     ;
;		Signifies the end of the current line in the bitmap. The dec-;
;	        -oding of the next record is to be done at the start of the  ;
;	 	next line.						     ;
;									     ;
;  (5) EORLE (end-of-RLE):						     ;
;  FIRSTBYTE:	= 0						             ;
;  SECONDBYTE:  = 1							     ;
;									     ;
;		Signifies the end of the encoding.			     ;
;								     	     ;
;									     ;
;               	  RLE Related API functions			     ;
;		  	  -------------------------			     ;
;									     ;
; RLEs are not treated separately from DIBs, a bit in the Style flag of the  ;
; information block is set for RLEs.					     ;
;								             ;
; A point to note here is that the direction of Y progress on the RLE is     ;
; reverse from windows convention (just as in PM). This means that the first ;
; record of the RLE is for the bottom left corner of the source or destinati-;
; -on rectangle. We traverse the rectangle from top to bottom on the device  ;
; or bitmap but bottom to top on the RLE.			             ;
;									     ;
; History:								     ;
;									     ;
;	   Tue Dec-05-1989 12:57:00 -by- Amit Chatterjee [amitc]	     ;
;	   Added support for logo display on Hercules/CGA family and also    ;
;	   for EGAMONO.							     ;
;									     ;
;	   Wed Oct-04-1989 04:51:45					     ;
;          Created.  -by-  Amit Chatterjee  [amitc]			     ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; setup a new flag "CGAHERC" for hercules and CGA displays.		     ;
;----------------------------------------------------------------------------;
ifdef	HERCULES
	CGAHERC = 1
endif
ifdef	IBM_CGA
	CGAHERC = 1
endif
ifdef	EGAMONO
	EGAVGA	= 1
endif
ifdef	EGA 
	EGAVGA = 1
endif
ifdef	VGA
	EGAVGA = 1
endif

;----------------------------------------------------------------------------;

	.xlist
	include	cmacros.inc
	.list

;----------------------------------------------------------------------------;
; define some structures which will be used later in the code.		     ;
;----------------------------------------------------------------------------;

	;-----------------------------------;
	; Accessing DWORDs and FAR POINTERS.;
	;-----------------------------------;

LONG    struc
lo      dw      ?
hi      dw      ?
LONG    ends

FARPOINTER      struc
off     dw      ?
sel     dw      ?
FARPOINTER      ends

	;-----------------------------------;
	; Logo File format.		    ;
	;-----------------------------------;
	
LOGOFILE struc
ifdef	VGA
LogoID		dw	?	   	;'BM'
LogoSize	dd	?		;size of data in bytes
LogoReserved	db      4 dup (?) 	;unused area
LogoBitsStart	dd	?		;start offset of bits

biSize          dd      ?
biWidth         dd      ?
biHeight        dd      ?
biPlanes        dw      ?
biBitCount      dw      ?

biCompression   dd      ?
biSizeImage     dd      ?
biXPelsPerMeter dd      ?
biYPelsPerMeter dd      ?
biClrUsed       dd      ?
biClrImportant  dd      ?

biColors        dd      16 dup (?)      ; color table
else

LogoID		dw	?	   	;'BM'
LogoSize	dw	?		;size of data in bytes
LogoReserved	db      6 dup (?) 	;unused area
LogoBitsStart	dw	?		;start offset of bits

endif

LOGOFILE ends
;----------------------------------------------------------------------------;


__NEXTSEG	  equ	1000h		;next segment

;----------------------------------------------------------------------------;
; define contants and tables needed for HERCULES/CGA family of displays.     ;
;----------------------------------------------------------------------------;

ifdef	HERCULES
	Y_SHIFT_COUNT	equ	2      	;divide by four	(4 way interleaved)
endif

ifdef	IBM_CGA
	Y_SHIFT_COUNT	equ     1	;Only divide by two (2 way interleaved)
endif

	

;----------------------------------------------------------------------------;
; inlcude constants for EGA/VGA register set.				     ;
;----------------------------------------------------------------------------;

ifdef	EGAVGA

EGA_BASE	equ	300h		;Base address of the EGA (3xx)



;	Sequencer Registers Used

SEQ_ADDR	equ	0C4h		;Sequencer Address Register
SEQ_DATA	equ	0C5h		;Sequencer Data    Register

SEQ_MAP_MASK	equ	02h		;Write Plane Enable Mask
MM_C0		equ	00000001b	;  C0 plane enable
MM_C1		equ	00000010b	;  C1 plane enable
MM_C2		equ	00000100b	;  C2 plane enable
MM_C3		equ	00001000b	;  C3 plane enable
MM_ALL		equ	00001111b	;  All planes



;	Graphics Controller Registers Used

GRAF_ADDR	equ	0CEh		;Graphics Controller Address Register
GRAF_DATA	equ	0CFh		;Graphics Controller Data    Register

GRAF_SET_RESET	equ	00h		;  Set/Reset Plane Color
GRAF_ENAB_SR	equ	01h		;  Set/Reset Enable
GRAF_COL_COMP	equ	02h		;  Color Compare Register

GRAF_DATA_ROT	equ	03h		;  Data Rotate Register
DR_ROT_CNT	equ	00000111b	;    Data Rotate Count
DR_SET		equ	00000000b	;    Data Unmodified
DR_AND		equ	00001000b	;    Data ANDed with latches
DR_OR		equ	00010000b	;    Data ORed	with latches
DR_XOR		equ	00011000b	;    Data XORed with latches

GRAF_READ_MAP	equ	04h		;  Read Map Select Register
RM_C0		equ	00000000b	;    Read C0 plane
RM_C1		equ	00000001b	;    Read C1 plane
RM_C2		equ	00000010b	;    Read C2 plane
RM_C3		equ	00000011b	;    Read C3 plane

GRAF_MODE	equ	05h		;  Mode Register
M_PROC_WRITE	equ	00000000b	;    Write processor data rotated
M_LATCH_WRITE	equ	00000001b	;    Write latched data
M_COLOR_WRITE	equ	00000010b	;    Write processor data as color
M_AND_WRITE	equ	00000011b	;    Write (procdata AND bitmask)
M_DATA_READ	equ	00000000b	;    Read selected plane
M_COLOR_READ	equ	00001000b	;    Read color compare

GRAF_CDC	equ	07h		;  Color Don't Care Register
GRAF_BIT_MASK	equ	08h		;  Bit Mask Register

endif	;EGAVGA

;----------------------------------------------------------------------------;
; define macros which are used in the code below.			     ;
;----------------------------------------------------------------------------;

		;-----------------------------------------;
		; right shift by a variable number of bits;
		;-----------------------------------------;

shiftr	macro	dest,count

	rept	count
	shr	dest,1
	endm
	endm

		;------------------------------------------;
		;moving a seg register to another via stack;
		;------------------------------------------;

smov	macro	x,y
	push	y
	pop	x
	endm

;----------------------------------------------------------------------------;
sBegin	Code


        assumes	cs,Code
	assumes	ds,nothing
	assumes	es,nothing

;----------------------------------------------------------------------------;
; define the bytes that are necessary for interfacing with win.com.	     ;
;----------------------------------------------------------------------------;

        db	'LOGO'			;logo code signature bytes
	jmp	near ptr DrawLogo 	;code which actually draws the logo

;----------------------------------------------------------------------------;
; now have the logo restore code. This code would just restore the pre logo  ;
; display mode and the number of lines.					     ;
;----------------------------------------------------------------------------;

LogoRestore	proc	far

	smov	ds,cs			;all data saved in code segments
	assumes	ds,Code

ifdef	VGA
	cmp	extmodepresent,1
	jnz	@F
	mov	ax,6f05h
	mov	bl,OriginalMode
	int	10h
	jmp	logo_fonts_restored
@@:
endif
ifdef	HERCULES

	mov	al,20h			;reprogram the 6845
	lea	si,herc_text_table	;CRTC parameters in text mode
	mov	bx,720h			;fill word
	mov	cx,2000h		;size of a text screen
	mov	dx,0b800h		;buffer address in text mode
	call	set_mode		;reprogram CRTC

endif	;HERCULES

	mov	al,OriginalMode		;get the saved mode
	cmp	al,07h			;mono text mode ?
	jz	RestoreTextMode		;yes.
	cmp	al,03h			;text mode
	jbe	RestoreTextMode		;yes.

; the original mode was a graphics mode, restore the mode and return. In this
; case we will not have to bother about the screen number of lines etc.

	xor	ah,ah			;set mode call, al has mode
	int	10h			;original mode restored
	jmp	short LogoRestoreRet	;done

RestoreTextMode:

; if this is VGA and the original number of lines is 43, we will have to set
; the display in 43 line mode.

ifdef	VGA

	mov	al,OriginalLines	;get the saved number of lines
	cmp	al,42			;only 43 line mode needs 350 scanlines
	jne	@f			;400 scan line mode is ok.
	mov	ax,1201h		;350 scan lines to be set
	mov	bl,30h			;set scan lines code
	int	10h			;number of scanlines set
@@:

endif

; time to set mode. On an EGA or a VGA if the original mode was 2, set it
; back to 3.

	mov	al,OriginalMode		;get the saved mode

ifdef	EGAVGA

	mov	bl,OriginalCombo
	xor	cx,cx
	mov	es,cx
	mov	byte ptr es:[410h],bl	;restore combo.
	cmp	al,2			;is the mode 2 ?
	jnz	@f			;mo
	mov	al,3			;force mode 3
@@:
endif	;EGAVGA
	
	xor	ah,ah			;set mode code
	int	10h			;the mode has been restored


ifdef	EGAVGA

; if the number of lines is 25 we will not try to load the fonts again as
; this might mess up the code page stuff and also this is not really needed
; because the mode change call would have set the right fonts.

	mov	al,OriginalLines	;get the original number of lines
	cmp	al,es:[484h]		;lines same already?
	je	logo_fonts_restored
	cmp	al,24			;25 line mode ?
	jbe	logo_fonts_restored	;do not mess with fonts

; for EGA and VGA, we must restore the right fonts. If we are not in 25 line
; mode the fonts are 8x8.

	mov	ax,1112h		;load 8x8 fonts.
	xor	bl,bl			;download in block 0
	int	10h			;fonts downloaded

endif	;EGAVGA

logo_fonts_restored:

; now reset the cursor.	This is kind of gross. This code will be done
; only for EGA and VGA (not EGAMONO).
; earlier code restored it to defaults for 25 and non-25 line modes
; without any explanation.
; It was also unclear as to why the cursor was not restored in egamono.

ifdef	EGAVGA
;ifndef	EGAMONO

	mov	cx,OriginalCursor	;get original cursor.
	mov	ax,0100h		;set cursor code
	int	10h			;set the cursor

;endif	;EGAMONO
endif	;EGAVGA

LogoRestoreRet:

        ret

LogoRestore	endp

ifdef	HERCULES
;----------------------------------------------------------------------------;
; set_mode								     ;
;									     ;
; Set Hercules graphics card mode					     ;
;									     ;
; The Hercules graphics card CRTC parameters will be set for		     ;
; graphics.								     ;
;									     ;
; Entry:								     ;
;	SI --> parameter table						     ;
;	CX  =  number of words to be cleared				     ;
;	BX  =  blank value						     ;
;	AL  =  mode byte						     ;
;	DX  =  buffer address						     ;
;	DS  =  CS							     ;
;	DS:SI  list of values for CTRC registers			     ;
;----------------------------------------------------------------------------;

set_mode	proc	near

	push	ax
	push	bx
	push	cx
	push	dx			;save
	mov	dx,3B8h
	out	dx,al			;change mode with screen off
	mov	dx,3B4h
	mov	cx,12			;12 parameters to be output
	xor	ah,ah
parms:
	mov	al,ah
	out	dx,al
	inc	dx
	lodsb
	out	dx,al
	inc	ah
	dec	dx
	loop	parms

	pop	dx			;restore buffer address
	pop	cx	      		;restore buffer length
	mov	es,dx			;es points to buffer
	cld
	xor	di,di
	pop	ax
	rep	stosw			;clear the buffer

	mov	dx,3B8h			;control register
	pop	ax
	or	al,8
	out	dx,al			;turn screen on

	ret

set_mode	endp

;	Hercules 6845 CRTC parameters for Text Mode

herc_text_table	label	byte

	db	61h
	db	50h
	db	52h
	db	0Fh
	db	19h
	db	06h
	db	19h
	db	19h
	db	02h
	db	0Dh
	db	0Bh
	db	0Ch

endif	;HERCULES
;----------------------------------------------------------------------------;

OriginalMode	db	?		;original mode will be saved here
OriginalLines	db	?		;original number of lines
OriginalCursor	dw	?		;original cursor
IFDEF	EGAVGA
OriginalCombo	db	?		;original video combination
ENDIF
IFDEF	VGA
extmodepresent	db	0
ENDIF
past_logo_restore:


;----------------------------------------------------------------------------;
; now define tables and local variables.				     ;
;----------------------------------------------------------------------------;

; now include the display adaptor specific constants.

ifdef	EGA
	include	egalogo.inc
endif
ifdef	VGA
	include	vgalogo.inc
endif

ifdef	EGAMONO

ScreenSelector	  equ	0A000h		;video memory start
SCREEN_W_BYTES	  equ	80		;width in bytes of a scan
SCREEN_X	  equ	640		;720 pels wide
SCREEN_Y	  equ	350		;348 scans per screen
NUMBER_PLANES	  equ	1		;4 plane device
VIDEOMODE	  equ	0fh		;EGA display mode

endif	;EGAMONO


ifdef	HERCULES

ScreenSelector	  equ	0B800h		;video memory start
SCREEN_W_BYTES	  equ	90		;width in bytes of a scan
SCREEN_X	  equ	720		;720 pels wide
SCREEN_Y	  equ	348		;348 scans per screen
NUMBER_PLANES	  equ	1		;4 plane device
VIDEOMODE	  equ	6h		;EGA display mode

interlace_adjust  label word

	dw	0			;Even row
	dw	2000h			;Odd row
	dw	4000h			;Even row
	dw	6000h			;Odd row


;	Hercules 6845 CRTC parameters for high-res graphics

herc_graph_table	label	byte

	db	35h
	db	2Dh
	db	2Eh
	db	07h
	db	5Bh
	db	02h
	db	57h
	db	57h
	db	02h
	db	03h
	db	00h
	db	00h

endif

ifdef	IBM_CGA

ScreenSelector	  equ	0B800h		;video memory start
SCREEN_W_BYTES	  equ	50h		;width in bytes of a scan
SCREEN_X	  equ	640		;640 pels wide
SCREEN_Y	  equ	200		;200 scans per screen
NUMBER_PLANES	  equ	1		;4 plane device
VIDEOMODE	  equ	6h		;EGA display mode


interlace_adjust  label word

	dw	0			;Even row
	dw	2000h			;Odd row
	dw	0			;Even row
	dw	2000h			;Odd row

endif
;----------------------------------------------------------------------------;
; below we have a couple of tables holding address of routines used for      ;
; get_RLE_bits.						 		     ;
;----------------------------------------------------------------------------;

cProc	 DrawLogo,<FAR,PUBLIC,PASCAL>,<si,di,es>

	localW	DstX			;X origin on display surface
	localW	DstY			;Y origin on display surface
	localW	DstXE			;X extent of display rectangle
	localW	DstYE			;Y extent on display rectangle
	localW	StartScan		;start of the band of RLE wrt whole
	localW	NumScans		;no of scans in RLE band
	localD	lpSurface		;pointer to start of surface
	localW	X			;current X on display surface
	localW	Y			;current Y on display surface
	localB	num_planes		;number of planes
	localB	SurfaceFlags		;defines the following flags
	localW	CRT_status_register	;port address

RLE_MONO	equ	00000001b	;monochrome display surface
RLE_DEVICE	equ	00000010b	;the display surface is the screen

	localW	width_scan		;the width of a scan
	localW	next_scan		;total bytes in a scan
	localW	prev_offset		;offset of last scan in a segment
	localW	NibbleToggle		;decides which nibble to use.
	localB	special_4bpp_mask	;mask for encoded 4bit rle runs
	localV	color_xlate,16		;color translation table

	localW	set_partial_pels	;addr of fn to set < 8 pels in a byte
	localW	set_full_pels		;addr of fn to set 8 pels in a byte
	localW	set_get_start_offset	;addr of fn to get offset from x,y
	localW  update_set_src_ptr	;addr of fn. to update src pointer 
	localW	get_encoded_index	;addr of fn. to get index for encode run
	localW	get_next_abs_mode_index	;addr of fn. to get index for abs run
	localW	decide_4_bit_strategy	;decides strategy to adopt

cBegin

	push	ds
	smov	ds,cs			;data will be saved in code segment
	assumes	ds,Code
	push	bx			;save ax
ifdef	VGA
	xor	bx,bx
	mov	ax,6f00h
	int	10h			;are extended mode present?
	cmp	bx,'V7'
	jnz	@f			;NO
	mov	ax,6f04h
	int	10h
	cmp	al,13h
	jbe	@F			; standard modes.
	mov	OriginalMode,al
	dec	cl
	mov	OriginalLines,cl
	mov	extmodepresent,1	;say so
	jmp	short mode_lines_done
@@:
endif
	mov	ah,0fh			;get mode call
	int	10h			;current mode in al
	mov	OriginalMode,al		;save it
	mov	ax,40h			;BIOS data area
	mov	es,ax			;ds points to bios data
	mov	al,es:[84h]		;get the number of lines
	mov	OriginalLines,al	;save it

mode_lines_done:

IFDEF	EGAVGA
	mov	al,es:[10h]		;get configuration
	mov	OriginalCombo,al	;save it
ENDIF
	mov	ax,es:[60h]		;get cursor_mode
	mov	OriginalCursor,ax	;save it
	pop	bx			;restore ax.
	pop	ds
	or	bx,bx			;should we draw logo ?
	jnz	Show_Logo		;yes
	jmp	RLEend

Show_Logo:

; The destination (X,Y) is (0,0) and the extents etc are the full screen 
; dimensions
;
; center the RLE bitmap in the center of the screen.
;
; DstX  = (LogoBitmap.biWidth  - SCREEN_X)/2
; DstY  = (LogoBitmap.biHeight - SCREEN_Y)/2
; DstXE = LogoBitmap.biWidth
; DstYE = LogoBitmap.biHeight
;

ifdef	VGA
	xor	ax,ax			;for destination surface origin
	mov	StartScan,ax		;start at scan 0
        mov     ax,word ptr LogoBitmap.biWidth   ; get width of bitmap
        mov     DstXE,ax                ; this is the Blt width
        sub     ax,SCREEN_X             ; subtract screen width
        neg     ax
        shr     ax,1
        and     ax,not 7                ; byte align the sucker
        mov     DstX,ax

        mov     ax,word ptr LogoBitmap.biHeight
        mov     DstYE,ax
        sub     ax,SCREEN_Y
        neg     ax
        shr     ax,1
        and     ax,not 7
        mov     DstY,ax
else
	xor	ax,ax			;for destination surface origin
	mov	DstX,ax			;start X on surface is 0
	mov	DstY,ax			;start Y on surface is 0
	mov	StartScan,ax		;start at scan 0
	mov	ax,SCREEN_X		;x dimension of screen in pels
	mov	DstXE,ax		;horizontal extent of blt
	mov	ax,SCREEN_Y		;y dimension of screen in scans
	mov	DstYE,ax		;vertical extent of blt
endif

; prepare flags for color or mono chrome display surface and set flag to 
; indicate that the sutrface is a device on.

	xor	bl,bl			;initialize flag
	or	bl,RLE_DEVICE		;indicates surface is device, not memory

; set up number of planes and width of a scan for the device

	mov	al,NUMBER_PLANES	;get number of planes for surface
	mov	num_planes,al
	xor	ah,ah
	mov	width_scan,SCREEN_W_BYTES;width of screem in bytes
	mov	next_scan,SCREEN_W_BYTES;total width including all planes
	dec	al			;will be 0 for monochrome driver
	cmp	al,1			;carry will be set for monochrome
	sbb	al,al			;al 0 for color
	and	al,RLE_MONO		;mono bit in al set for monochrome
	or	bl,al			;set mnochrome flag

; set up the address to the first byte of the screen

	mov	ax,ScreenSelector	;segment address of video memory
	mov	seg_lpSurface,ax
	mov	off_lpSurface,0		;starts at offset 0
	mov	SurfaceFlags,bl		;save the surface type flags

;----------------------------------------------------------------------------;
; Now fill up the color translate table. For color devices the table will be ;
; an identity translation, where as for monochrome surfaces, the table will  ;
; have alternate bytes of zeros and 0ffhs. The lsb of BL will be set if the  ;
; surface is monochrome.						     ;
;----------------------------------------------------------------------------;

	xor	ax,ax			;will use AL for color and AH for mono
	shr	bl,1			;get surface type bit into carry
	sbb	bh,bh			;BH=FF for mono,00 for color
	cmc				;carry set for color,reset for mono
	sbb	bl,bl			;BL=FF for color, 00 for mono

	smov	es,ss			;table maintained in stack
	lea	di,color_xlate		;es:di points to translate table
	mov	cx,16			;16 entries for 4 bit pels

@@:

	push	ax			;save next color value
	and	al,bl			;al will be selected for color
	and	ah,bh			;ah will be selected for mono
	or	al,ah			;either color or mono selected
	stosb				;save the index
	pop	ax			;get back color & mono bytes
	inc	al			;next color index to save
	xor	ah,0ffh			;next mono index to save
	loop	@b			;fill in the table

;----------------------------------------------------------------------------;
; now set the mode appropriately and also set the palette registers.	     ;
; The previous mode and number of lines have to be saved and will be restored;
; by the logo restore code.						     ;
;----------------------------------------------------------------------------;

	smov	ds,cs			;data will be saved in code segment

	assumes	ds,Code

	mov	ax,40h			;BIOS data area
	mov	es,ax			;ds points to bios data

ifdef	EGAVGA

; also ge the port address of the CRT status register. Need it for blanking
; the display off.

	mov	bx,63h			;base address kept at 40:63h
	mov	ax,es:[bx]		;base address 3d4h or 3b4h
	add	ax,6			;status register 3dah or 3bah
	mov	CRT_status_register,ax	;save it.

endif	;EGAVGA

	assumes	ds,nothing

ifndef	HERCULES
ifdef	EGAVGA
	mov	dl,es:[87h]		; save info byte
	and	BYTE PTR es:[87h],0efh	; clear the reserved bit
endif	; EGAVGA
	mov	ax,VIDEOMODE		;mode to display logo in
	int	10h			;appropriate graphics mode set
ifdef	EGAVGA
	and	dl,10h			; get reserved bit 
	or	BYTE PTR es:[87h],dl	; restore reserved bit
endif	; EGAVGA
else

	mov	dx,3BFh			;enable graphics and allow
	mov	al,00000011b		;page two
	out	dx,al			;graphics enabled

	mov	al,82h			;select graphics, page two
	lea	si,herc_graph_table	;graphics table parameters
	mov	bx,0			;fill word
	mov	cx,4000h		;fill 348 scans
	mov	dx,0b800h		;buffer addr in grahics mode
	call	set_mode		;set graphics mode

endif	;HERCULES

; if the adaptor is EGA or VGA, set up the palette register

ifdef	EGAVGA

   ifndef  EGAMONO

        smov	es,cs			;palette table in code segment
	mov	dx,CodeOFFSET Palette	;es:dx points to palette
	mov	ax,1002h		;code to set the palette
	int	10h			;Set the palette up

   endif

endif

ifdef	VGA

        xor     al,al
	mov	dx,3c8h 		;Color palette write mode index reg.
        out     dx,al
	jmp	$+2			;I/O delay
        inc     dx                      ;Color palette data reg.
        xor     bx,bx                   ; start with DAC #0

set_vga_palette_loop:
        mov     cx,word ptr cs:LogoBitmap.biColors[bx][0]  ; CL=B, CH=G
        mov     al,BYTE ptr cs:LogoBitmap.biColors[bx][2]  ; DH=R
        shiftr  cl,2
        shiftr  ch,2
        shiftr  al,2

        out     dx,al                   ; ouptut red
	jmp	$+2			;I/O delay
        mov     al,ch
        out     dx,al                   ; ouptut green
	jmp	$+2			;I/O delay
        mov     al,cl
        out     dx,al                   ; ouptut blue
	jmp	$+2			;I/O delay

        add     bx,4                    ; next RGBQUAD
        cmp     bx,(0Fh * 4)
        jbe     set_vga_palette_loop

endif

; disable the display for EGA and VGA

ifdef	EGAVGA

	mov	dx,CRT_status_register	;CRT status register port address
	in	al,dx			;reset for address
	mov	dx,3c0h			;the attribute controller  reg
	xor	al,al			;zero to disable display
	out	dx,al			;display turned off

endif	;EGAVGA

; if hercules, disable the display.

ifdef	HERCULES

	mov	dx,3b8h			;mode control register
	mov	al,82h			;82H + screen off
	out	dx,al

endif	;HERCULES

; if CGA disable display by using BIOS to set all white to blak

ifdef	IBM_CGA

	mov	ah,0bh
	mov	bx,0
	int	10h

endif	;IBM_CGA

;----------------------------------------------------------------------------;
; The Y orientation of an RLE is inverse of the windows convention.This thus ;
; means that we start setting bits to/geting bits from the display surface   ;
; at (DstX,DstY+DstYE-1). Set up the start X and Y coordinates.		     ;
;----------------------------------------------------------------------------;

	mov	ax,DstX			;start X coordinate
	mov	X,ax			;save it
	mov	ax,DstY
	add	ax,DstYE		;add in Y extent
	dec	ax			;start at the bottom most scan
	sub	ax,StartScan		;the place where this band goes
	mov	Y,ax

; to us the yExt of the BLT is jut NumScans

	mov	ax,NumScans		;no of cans in the RLE band
	mov	DstYE,ax		;save it

;----------------------------------------------------------------------------;
;			SET_RLE_BITS					     ;
;----------------------------------------------------------------------------;
set_RLE_bits:

; set up function addresses for 4 bit encoding.

	mov	ax,CodeOFFSET get_encoded_index_4_bit
	mov	[get_encoded_index],ax	;function to get index for encoded run
	mov	ax,CodeOFFSET decide_4_bit_strategy_4_bit
	mov	[decide_4_bit_strategy],ax
	mov	ax,CodeOFFSET update_set_src_ptr_4_bit
	mov	[update_set_src_ptr],ax
	mov	ax,CodeOFFSET get_next_abs_mode_index_4_bit
	mov	[get_next_abs_mode_index],ax


; set up the routine addresses for the case where the display surface is a
; device.

	mov	ax,CodeOFFSET dev_set_pels_partial
	mov	set_partial_pels,ax	;set bits in partial bytes
	mov	ax,CodeOFFSET dev_set_pels_full
	mov	set_full_pels,ax	;set bits in complete bytes
	les	di,lpSurface		;we need screen selector in ES

ifdef	EGAVGA

;----------------------------------------------------------------------------;
; set up the EGA registers for write mode 2 and for mono chrome drivers just ;
; enable plane 0.							     ;
;----------------------------------------------------------------------------;

	mov	bl,SurfaceFlags		;the flag byte
	and	bl,RLE_MONO		;bl will be 0 for color
	call	dev_init_write_2	;initialize device to write mode 2

endif	;EGAVGA
;----------------------------------------------------------------------------;

; get the pointer to the start of the bits

	smov	ds,cs			;data is in our code segment
	mov	si,CodeOFFSET LogoBitmap;point to the start of the file
	add	si,word ptr [si].LogoBitsStart	;the bits start here

set_decode_RLE:

; The current position in the surface is at (X,Y). The clipping rectangle is
; from (XClipLft,YClipTop) to (XClipRgt,YClipBot)

	mov	NibbleToggle,0		;used for 4 bit RLEs

	xor	ah,ah			;count is 1 byte
        call    ReadRLE                 ;get the next byte
	or	al,al			;is it 0
	jnz	set_encoded_run		;the next byte has the color index.

;----------------------------------------------------------------------------;
; Possibilities are: we may have,					     ;
;	. End of Line   	 -  If next byte is 0,	    	             ;
;       . End of RLE             -  If next byte is 1,                       ;
;       . Delta                  -  If next byte is 2                        ;
;       . Unencoded run		 -  If next byte is 3 or more		     ;
;----------------------------------------------------------------------------;

        call    ReadRLE                 ;get the next code byte
	cmp	al,3			;absolute mode ?
	jae	set_absolute_mode	;absolute mode of encoding
	cmp	al,2			;delta or segment cross
        je      set_delta               ;yes
	or	al,al			;end of line?
	jz	set_EOL			;yes
	jmp	short set_EORLE		;end of encoding

set_absolute_mode:

;----------------------------------------------------------------------------;
; we have an unencoded run, COUNT INDEX1 INDEX2 ...,with no of indexes in the;
; run being in ax.							     ;
;----------------------------------------------------------------------------;

	push	ax			;save the count in RLE

; calculate the portion of the above segment that is within the clipping rect.

        call    set_get_segment         ;set up params for multipel segment
        call    [update_set_src_ptr]    ;advance over clipped pels

	jcxz	set_multipel_update_X_Y	;segment is clipped

;----------------------------------------------------------------------------;
; Atleast a part of the segment is visible. (DI,Y) has the start coordinate, ;
; CX has the extent and DS:SI points to the index of the first pel in the    ;
; visible part								     ;
;----------------------------------------------------------------------------;

        push    bx                      ;save right clipped count
        call    set_multipel_segment    ;draws the segment, pels of diff color
        pop     ax                      ;restore right clip count and
        call    [update_set_src_ptr]    ;   advance over clipped pels

set_multipel_update_X_Y:

        mov     ax,NibbleToggle
        call    [update_set_src_ptr]

; now update (X,Y) to account for the coding in the present RLE record.

	pop	ax			;get back count of indices in record
        add     X,ax                    ;update the abscissa.

        test    si,1                    ;WORD align source pointer
        jz      @f
        call    ReadRLE
@@:
	jmp	short set_decode_RLE	;continue with next record

set_encoded_run:

;----------------------------------------------------------------------------;
; The record is a COUNT INDEX type of record and all pels in the segment are ;
; of the same color. If we are in 4 bit encoding mode, two things could happ-;
; -en:								             ;
;      . If the two nibbles are the same, we will treat this to be a truly   ;
;        encoded record just as we do in the case of 8 bit mode.	     ;
;									     ;
;      . If the two nibbels do not have the same value then we will do the   ;
;        decoding in two passes, the first one will set all the pels in the  ;
;        run to the first color and the next one will alternating pels to the;
;        second color.
;									     ;
; We call a function to decide on the display strategy.			     ;
;----------------------------------------------------------------------------;

	push	ax			;save count

; obtain the start coordinate in the segment and extent wrt the clip rectangle

	push	si			;save pointer to pel index
	call	set_get_segment 	;get start (x,y) in segment and count
	jcxz	set_onepel_update_X_Y	;the whole segment is clipped

	call	[decide_4_bit_strategy]	;decide how to treat 4 bit encoding
	jnc	treat_as_encoded	;stretch of same color

; we have a stretch of alternating colors, so we will call a routine to do this
; strtech in two passes.

	call	set_4bpp_onepel_segment	;draw visible part of segment
	jmp	short set_onepel_update_X_Y

treat_as_encoded:
;----------------------------------------------------------------------------;
; at least a part is visible. (AX,Y) has start coordinate, CX has extent,    ;
; DS:SI points to the pel index to be used for each pel in the segment	     ;
;----------------------------------------------------------------------------;

	call	set_onepel_segment	;draw the visible part of the segment

; update (X,Y) for start of next RLE record.

set_onepel_update_X_Y:

        pop     si                      ;restore pointer to pel index
        call    ReadRLE                 ;take past pel position
	pop	ax			;get back count of pels in RLE record
	add	X,ax			;move X, Y stays the same, SI is OK
	jmp	short set_decode_RLE	;decode next RLE record.

set_delta:

; we have reached a delta record

        call    ReadRLE                 ;get next byte
	xor	ah,ah			;zeroize
	mov	bx,ax			;save in bx
        call    ReadRLE                 ;fetch the next byte

;----------------------------------------------------------------------------;
; we have a DELTA encoded record, DELTA_X is in BX and DELTA_Y in AX. Update ;
; the current position to be (X+DELTA_X,Y+DELTA_Y)			     ;
;----------------------------------------------------------------------------;

	add	X,bx			;update X
	add	Y,ax			;update Y
        jmp     set_decode_RLE    ;decode next  record

set_EOL:
;----------------------------------------------------------------------------;
; we have an end-of-line record. The action is to update Y and have the X    ;
; same as the left edge of the destination rectangle. Since we are traversing;
; the surface in the reverse direction, we will have to decrement Y. 	     ;
;----------------------------------------------------------------------------;

	mov	ax,DstX			;left edge of rectangle
	mov	X,ax			;is new current abscissa
	dec	Y			;point to previos scan
	jmp	set_decode_RLE		;decode the next record.

set_EORLE:
; we are done with the blitting. Restore device programming if necessary

	test	SurfaceFlags,RLE_DEVICE	;was the surfac a device
	jz	RLEset_end		;no
	mov	bl,SurfaceFlags		;the flag byte
	and	bl,RLE_MONO		;bl will be 0 for color

ifdef	EGAVGA
	call	dev_reinit		;reinitialize the device
endif	;EGAVGA

RLEset_end:

ifdef	EGAVGA

; turn the display on

	mov	dx,CRT_status_register	;port address
	in	al,dx			;set the address mode
	mov	dx,3c0h			;attribute controller register
	mov	al,20h			;enable video code
	out	dx,al			;display turned back on

endif	;EGAVGA

ifdef	HERCULES

; turn display on

	mov	dx,3b8h			;mode control register
	mov	al,8Ah			;still grx mode, page 2
	out	dx,al

endif	;HERCULES

ifdef	IBM_CGA

; map white to white again

	mov	ah,0bh
	mov	bx,0fh
	int	10h

endif	;IBM_CGA

RLEend:

        lea     ax,past_logo_restore    ;offset past the end of rest. code
cEnd

;----------------------------------------------------------------------------;
; ReadRLE   Reads a byte from a encoded RLE buffer.  This function will      ;
;           take care of segment crossing.                                   ;
;									     ;
; Entry:                                                                     ;
;       DS:SI   pointer into RLE buffer                                      ;
; Exit:                                                                      ;
;       AL      byte from buffer                                             ;
;       DS:SI   incremented                                                  ;
; Destroys:								     ;
;       flags                                                                ;
;----------------------------------------------------------------------------;
ReadRLE proc near
	lodsb
	or	si, si
        jz      ReadRLENextSeg
	ret
ReadRLENextSeg:
	mov	si, ds
        add     si, __NEXTSEG
	mov	ds, si
	sub	si, si
	ret
ReadRLE endp

;----------------------------------------------------------------------------;
; set_get_segment:						             ;
;									     ;
;         gets a portion of the current segment from (X,Y) to (X+AX,Y)       ;
;         which fits within the clip rectangle.			             ;
;									     ;
; State On Entry:					                     ;
;	          (X,Y)  -  start of segment for current RLE record	     ;
;                   AX   -  number of pels in the segment		     ;
;		 DS:SI   -  points to index of 1st pel in the RLE segment    ;
;								             ;
; State On Exit:							     ;
;                   CX   -  no of pels within clip rectangle, 0 => total clip;
;                           (if CX=0, rest is not valid)                     ;
;                   AX   -  no of pels clipped on left                       ;
;                   BX   -  no of pels clipped on right                      ;
;		    DI	 -  absisca of first visible pel in the segment      ;
;									     ;
; Destroys:								     ;
;		  AX,BX,DX						     ;
;----------------------------------------------------------------------------;


set_get_segment	proc	near
	       
	mov	cx,ax			;no clipping
	mov	di,X			;no clipping
	xor	ax,ax			;no clip on left
	xor	bx,bx			;no clip on right
	ret

set_get_segment	endp

;----------------------------------------------------------------------------;
;									     ;
; set_multipel_segment:				         		     ;
;									     ;
;	 draws a segment onto the display surface, where the pels in the     ;
;	 segment are of different colors. 			             ;
;									     ;
; State On Entry:						             ;
;									     ;
;        (DI,Y)	   -   start coordinate of the segment.			     ;
;	     CX	   -   no pels in the segment				     ;
;	  DS:SI    -   pointer to the index for the first pel in the segment ;
;   color_xlate    -   index to 4bit color translate table.		     ;
;									     ;
;----------------------------------------------------------------------------;

set_multipel_segment	proc	near
	
	
; calculate the start offset in the surface and the the bit mask and start 
; byte mask

	call	set_get_bit_mask

; ES:DI	points to byte on destination surface to hold the first bit. AH has
; the bit mask.


	lea	bx,color_xlate		;address of the translation table

ifdef	EGAVGA
	mov	dx,EGA_BASE+GRAF_DATA   ;address of bitmask register
	test	SurfaceFlags,RLE_DEVICE	;is surface a device ?
	jnz	set_multipel_loop	;yes dx has correct value
endif	;EGAVGA

	mov	dx,width_scan		;for memory get the width of a scan

set_multipel_loop:
	
	call	[get_next_abs_mode_index];get next pel index
	xlat	ss:[bx]			;get the color value for the index

; AL has color and AH has mask byte

	call	[set_partial_pels]	;set the pels
	ror	ah,1			;update mask to next pel
	adc	di,0			;update byte if wrap around

	loop	set_multipel_loop

	ret

set_multipel_segment	endp

;----------------------------------------------------------------------------;
; set_onepel_segment:				         		     ;
;									     ;
;	 draws a segment onto the display surface, where the pels in the     ;
;	 segment are all of the same color.				     ;
;									     ;
; State On Entry:						             ;
;									     ;
;        (DI,Y)	   -   start coordinate of the segment.			     ;
;	     CX	   -   no pels in the segment				     ;
;	  DS:SI    -   pointer to the index for the pel color		     ;
;   color_xlate    -   index to 4bit color translate table.		     ;
;									     ;
;----------------------------------------------------------------------------;

set_onepel_segment	proc	near
	
	
; calculate the start offset in the surface and the the bit mask and start 
; byte mask

	call	set_get_byte_mask

; ES:DI	points to byte on destination surface to hold the first bit. 
; BL has the first byte mask, BH has the last byte mask and CX has the inner
; byte count.

	mov	dx,bx			;save masks
	lea	bx,color_xlate		;address of the translation table
	call	[get_encoded_index]	;get the index value in al
	xlat	ss:[bx]			;get the color value for the index
	mov	bx,dx			;get back masks

ifdef	EGAVGA
	mov	dx,EGA_BASE+GRAF_DATA   ;address of bitmask register
	test	SurfaceFlags,RLE_DEVICE	;is surface a device ?
	jnz	set_onepel_first    	;yes dx has correct value
endif	;EGAVGA

	mov	dx,width_scan		;for memory get the width of a scan

set_onepel_first:

; if cx is 0, the two byte masks are to be combined and only one byte to be
; done.

	mov	ah,bl			;get first byte mask
	jcxz	set_onepel_last		;do the last byte only.

; do the first byte
; ES:DI-> destination byte. AH has byte mask. AL has pel color

	call	[set_partial_pels]	;set the pels for partial byte
	inc	di			;point to next byte
	dec	cx			;first pel was incuded in count

; now do the intermediate bytes and 8 bits will be set in a call

	mov	ah,0ffh			;all bits enabled
	jcxz	set_onepel_last		;no intermediate bytes

ifdef	EGAVGA
	test	SurfaceFlags,RLE_DEVICE	;is it a device
	jz	set_onepel_loop
	xchg	ah,al			;get mask value
	out	dx,al			;set up mask
	xchg	ah,al			;restore original values
endif	;EGAVGA

set_onepel_loop:
	call	[set_full_pels]		;do a complete byte
	inc	di			;do next byte
	loop	set_onepel_loop		;complete the intermediate runs

; now do the last byte in the run.

set_onepel_last:
	and	ah,bh			;combine with previous mask
	call	[set_partial_pels]	;set pels in the last byte

; we are done.

	ret

set_onepel_segment	endp
;----------------------------------------------------------------------------;
; set_4bpp_onepel_segment:     			         		     ;
;									     ;
;	 draws a segment onto the display surface, where the pels in the     ;
;	 segment are of alternating colors. This is used for paying back     ;
;        encoded pels in 4 bit RLE. We basically will make two passes, the   ;
;        first pass will set all the pels of the first color and the next    ;
;        will set all the pels of the other color.			     ;
;       								     ;
; State On Entry:						             ;
;									     ;
;        (DI,Y)	   -   start coordinate of the segment.			     ;
;	     CX	   -   no pels in the segment				     ;
;	  DS:SI    -   pointer to the index for the 2 pel colors	     ;
;   color_xlate    -   index to 4bit color translate table.		     ;
;									     ;
;----------------------------------------------------------------------------;

set_4bpp_onepel_segment	proc	near

	push	di
	push	cx
	push	si			;save these values
	call	set_onepel_segment	;do the entire thing with one color
	pop	si
	pop	cx
	pop	di			;restore these values
	mov	ax,[set_full_pels]	;get the full pel address 
	push	ax			;save it
	mov	ax,[set_partial_pels]	;get the partial pel address
	mov	[set_full_pels],ax	;will need masking all through

	
; calculate the start offset in the surface and the the bit mask and start 
; byte mask

	call	set_get_byte_mask

; get the position of the first bit in the byte and decide whether we use
; 10101010 or 01010101 as the running mask.

	push	bx
	push	cx			;save 
	mov	cx,X			;get starting coordinate
	and	cl,7			;get the starting bit number
	mov	bl,80h			;initial position
	shr	bl,cl			;get the starting bit position
	mov	cl,10101010b		;first type of mask
	mov	ch,10101010b		;mask for second pel if cl not good
	and	cl,bl			;did it match ?
	jz	@f			;ch has runing mask for 2nd pel
	mov	ch,01010101b		;mask for second bit
@@:
	mov	al,ch			;get the mask
	mov	ah,ch			;mask in al & ah
	pop	cx
	pop	bx			;restore
	and	bx,ax			;update masks
	mov	special_4bpp_mask,al	;save it

; ES:DI	points to byte on destination surface to hold the first bit. 
; BL has the first byte mask, BH has the last byte mask and CX has the inner
; byte count.

	mov	dx,bx			;save masks
	lea	bx,color_xlate		;address of the translation table
	mov	al,[si]			;get the index
	and	al,0fh			;interested in second nibble
	xlat	ss:[bx]			;get the color value for the index
	mov	bx,dx			;get back masks

IFNDEF	CGAHERC
	mov	dx,EGA_BASE+GRAF_DATA   ;address of bitmask register
	test	SurfaceFlags,RLE_DEVICE	;is surface a device ?
	jnz	set_4bpp_onepel_first   	;yes dx has correct value
ENDIF

	mov	dx,width_scan		;for memory get the width of a scan

set_4bpp_onepel_first:

; if cx is 0, the two byte masks are to be combined and only one byte to be
; done.

	mov	ah,bl			;get first byte mask
	jcxz	set_4bpp_onepel_last	;do the last byte only.

; do the first byte
; ES:DI-> destination byte. AH has byte mask. AL has pel color

	call	[set_partial_pels]	;set the pels for partial byte
	inc	di			;point to next byte
	dec	cx			;first pel was incuded in count

; now do the intermediate bytes and 8 bits will be set in a call

	mov	ah,special_4bpp_mask	;all bits enabled
	jcxz	set_4bpp_onepel_last	;no intermediate bytes

IFNDEF	CGAHERC

	test	SurfaceFlags,RLE_DEVICE	;is it a device
	jz	set_4bpp_onepel_loop
	xchg	ah,al			;get mask value
	out	dx,al			;set up mask
	xchg	ah,al			;restore original values

ENDIF

set_4bpp_onepel_loop:
	call	[set_full_pels]		;do a complete byte
	inc	di			;do next byte
	loop	set_4bpp_onepel_loop	;complete the intermediate runs

; now do the last byte in the run.

set_4bpp_onepel_last:
	and	ah,bh			;combine with previous mask
	call	[set_partial_pels]	;set pels in the last byte

	pop	ax			;gat back the full pel address
	mov	[set_full_pels],ax	;restore it

; we are done.

	ret

set_4bpp_onepel_segment	endp
;----------------------------------------------------------------------------;
;									     ;
; The following two routines sets the pels in byte masked by a specified     ;
; mask to a sepcified color.					             ;
;									     ;
; Inputs:								     ;
;	    ES:DI  -  destination byte where run of pels start.	 	     ;
;	       AL  -  color values of the pels				     ;
;	       AH  -  bitmask for the byte			 	     ;
;              DX  -  address of bitmask register for screen, width of a scan;
;	              for memory maps.					     ;
;									     ;
;----------------------------------------------------------------------------;
; we define a macro which takes three parameters (one implicit):  	     ;
;	 (1)  A Screen Byte pointer in ES:DI				     ;
;	 (2)  reg1 -- has a color value in byte (00 0r 0ffh) 	             ;
;        (3)  reg2 -- has a bit mask for the above byte			     ;
;									     ;
; and the macro sets the specified bit to the specified color bit. It uses   ;
; DX as a work register and does not preserve it.			     ;
;----------------------------------------------------------------------------;

ifdef	CGAHERC
set_bit_in_surface_byte macro	reg1, reg2

	mov	dl,reg2			;; get the bit mask
	not	dl			;; zero only the bit required
	and	es:[di],dl		;; mask out the required bit
	mov	dl,reg1			;; get the color value 
	and	dl,reg2			;; and in the bitmask
	or	es:[di],dl		;; set in the color bit

	endm
endif	;CGAHERC
;----------------------------------------------------------------------------;
; routine to output a partial byte to a screen device.		     	     ;
;----------------------------------------------------------------------------;

dev_set_pels_partial proc	near

IFDEF	EGAVGA

; set up the mask value.

	push	ax			;save
	xchg	ah,al			;get mask byte into AL
	out	dx,al			;the mask is set
	xchg	es:[di],ah		;set the pel colors
	mov	al,0ffh
	pop	ax			;restore

ELSE
	set_bit_in_surface_byte	al,ah
ENDIF
	ret

dev_set_pels_partial endp

;----------------------------------------------------------------------------;
; routine for device full byte output					     ;
;----------------------------------------------------------------------------;

dev_set_pels_full proc	near

	push	ax			;save
	xchg	es:[di],al		;set 
	pop	ax			;restore
	ret

dev_set_pels_full endp

;----------------------------------------------------------------------------;
; set_get_bit_mask:						             ;
;									     ;
;	computes pointer to start byte on destination surface and bit mask   ;
;	for the first bit in the mask.					     ;
;									     ;
; State On Entry:						             ;
;	          (DI,Y)  - start point on surface		             ;
;		      CX  - no of pels in the segment			     ;
;									     ;
; State On Exit:						             ;
;		  ES:DI   - strat byte on the surface.			     ;
;		     AH   - bitmask					     ;
;									     ;
; Registers destroyed:						             ;
;		  AL,BX,DX						     ;
;----------------------------------------------------------------------------;

set_get_bit_mask proc	near
	
ifdef	EGAVGA
	call	set_small_start_offset	;set the start offset
else
	call	set_device_start_offset	;for CGAHERC
endif
	
	
;returns start offset in ES:DI, StartX & 00000111b in dl

	push	cx			;save count
	mov	cl,dl			;get no of bits to left of start
	mov	ah,80h			;set mask to left end
	shr	ah,cl			;set mask to the correct bit 
	pop	cx			;restore
	ret

set_get_bit_mask endp
;----------------------------------------------------------------------------;
; set_get_byte_mask:						             ;
;									     ;
;	computes pointer to start byte on destination surface and byte masks ;
;	for the first and last bytes and the number of intermediate bytes.   ;
;									     ;
; State On Entry:						             ;
;	          (DI,Y)  - start point on surface		             ;
;		      CX  - no of pels in the segment			     ;
;									     ;
; State On Exit:						             ;
;		  ES:DI   - start byte on the surface.			     ;
;		     BL	  - first byte mask				     ;
;                    BH   - last byte mask				     ;
;		     CX   - number of intermediate bytes (may be 0)	     ;
; Registers destroyed:						             ;
;		  AX,DX							     ;
;----------------------------------------------------------------------------;

set_get_byte_mask proc	near

ifdef	EGAVGA
	call	set_small_start_offset	;callculate offset for (x,y)
else
	call	set_device_start_offset	;for CGAHERC
endif
	
	
; rets ES:DI pointing to start offset and StrtX & 00000111b in dl

	mov	ax,cx			;save extent of segment

; get the start bitmask in bl

	mov	cl,dl			;get number of bits before start bit
	mov	bl,80h			;initialize bitmask at left end
	shr	bl,cl			;set correct start mask
	mov	cx,ax			;get back pel count
	dec	cx			;exclude last pel
	mov	ax,cx			
	shiftr	ax,3			;get number of complete byte in run
	and	cx,00000111b		;and the number of bits left
	mov	bh,bl			;save start mask
	ror	bl,cl			;get end mask
	mov	cx,ax			;number of bytes
	cmp	bh,bl			;test for wrap around
	adc	cx,0			;one more byte if so
	neg	bl			;ending byte mask
	add	bh,bh
	dec	bh			;starting byte mask
	xchg	bh,bl			;bl has start mask and bh has end mask
	ret

set_get_byte_mask  endp

ifdef	EGAVGA
;----------------------------------------------------------------------------;
; Given a point coordinate, this routine calculates the offset on the display;
; surface.								     ;
;									     ;
; State On Entry:							     ;
;		  (DI,Y)  -  start coordinate on display surface	     ;
;                    ES   -  display segment for small maps or screen        ;
;									     ;
; State On Exit:							     ;
;		  (ES:DI) - start byte on display surface		     ;
;		      DL  - number of bits in 1st byte to left of start bit  ;
;----------------------------------------------------------------------------;

set_small_start_offset proc near

; ES points to correct display segment and Y has current scan offset in it
        mov     ax,Y                    ;get start ordinate
        mov     bx,off_lpSurface
set_get_offset_in_segment:
        mul     next_scan               ;get width of scan including all planes
        add     ax,bx
	
; DX will be 0.

	mov	dx,di			;get start x
	shiftr	di,3			;get no of complete bytes
	add	di,ax			;di has correct offset
	and	dl,00000111b		;get no of bits before start bit
	ret

set_small_start_offset endp

endif	;EGAVGA

ifdef	CGAHERC
;----------------------------------------------------------------------------;
; Given a point coordinate, this routine calculates the offset on the display;
; surface.								     ;
;									     ;
; State On Entry:							     ;
;		  (DI,Y)  -  start coordinate on display surface	     ;
;                    ES   -  display segment for small maps or screen        ;
;									     ;
; State On Exit:							     ;
;		  (ES:DI) - start byte on display surface		     ;
;		      DL  - number of bits in 1st byte to left of start bit  ;
;----------------------------------------------------------------------------;

set_device_start_offset	proc	near

	mov	ax,Y			;get the start scan no
	call	device_get_dest_scan	;get start offset of the scan
	mov	dx,di			;get start x
	shiftr	di,3			;get no of complete bytes
	add	di,ax			;di has correct offset
	and	dl,00000111b		;get no of bits before start bit
	ret

set_device_start_offset	endp

endif	;CGAHERC
;----------------------------------------------------------------------------;
; The following routine is for updating the source pointer after doing       ;
; an absolute run of pels. 						     ;
;									     ;
; Entry:							             ;
;        SI  -- pointer to start of last record.			     ;
;        AX  -- number of pels encoded in last record.			     ;
; Returns:							             ;
;	 SI  -- pointer to start of next record.			     ;
;----------------------------------------------------------------------------;

update_set_src_ptr_4_bit proc near

        add     ax,NibbleToggle         ;handle odd nibble dudes
        mov     NibbleToggle,ax         ;save low bit in NibbleToggle
        and     NibbleToggle,1
        shr     ax,1                    ;convert nibble count to bytes
        add     si,ax                   ;point to next RLE record
        jnc     @f                      ;advance segment if overflow
        mov     ax, ds
        add     ax, __NEXTSEG
        mov     ds, ax
@@:
	ret

update_set_src_ptr_4_bit  endp

;----------------------------------------------------------------------------;
; The following routine is used for obtaining the next index for a run of    ;
; pels in absolute mode.						     ;
;									     ;
; The second routine is for 4 bit mode too, but this is used when an encoded ;
; record is reached in the 4 bit mode and the two nibbles of the color byte  ;
; are not the same.							     ;
;----------------------------------------------------------------------------;

; routine for 4 bit encoding. BitToggle if 0, return the left nibble of the 
; current byte, else return the right nibble and bump the pointer.

get_next_abs_mode_index_4_bit proc near

	xor	NibbleToggle,1		;update the toggle switch
	test	NibbleToggle,1		;test state
	jnz	left_nibble_4_bit	;was zero, so return left nibble

; the state was 1, return the right nibble and bump the pointer.

        call    ReadRLE
	and	al,00001111b		;retain the left nibble.
	ret

; the state was 0, retun the left nibble rotated into the right nibble.
left_nibble_4_bit:

	mov	al,[si]			;get the current byte
	shiftr	al,4			;get the left nibble into the right
	ret

get_next_abs_mode_index_4_bit endp

; routine to get the next encoded pel index in 4 bit mode.

get_next_encoded_4_bit_index proc near

; routine for 4 bit encoding. BitToggle if 0, return the left nibble of the 
; current byte, else return the right nibble.

	xor	NibbleToggle,1		;update the toggle switch
	mov	al,[si]			;get the current byte
	test	NibbleToggle,1		;test state
	jnz	encoded_left_nibble	;was zero, so return left nibble

; the state was 1, return the right nibble and bump the pointer.

	and	al,00001111b		;retain the left nibble.
	ret

; the state was 0, retun the left nibble rotated into the right nibble.
encoded_left_nibble:

	shiftr	al,4			;get the left nibble into the right
	ret

get_next_encoded_4_bit_index endp

;----------------------------------------------------------------------------;
; The following routine decides what strategy is to be adopted for handling  ;
; encoded run in 4 bit mode. For strtches of the same color we will reset the;
; carry flag and return, but for alternate color stretches, we will set carry;
; and return. 								     ;
;									     ;
; Entry:    SI --- points to encode recors index byte.			     ;
;           AX --- to be preserved.				             ;
; Returns:							             ;
;         CARRY -- set if the run is of alternate colors		     ;
;         CARRY -- cleared if the run is of the same color		     ;
;----------------------------------------------------------------------------;

decide_4_bit_strategy_4_bit proc near
	
	push	ax			;save ax
	mov	al,[si]			;get the index
	mov	ah,al			;have a copy
	and	al,00001111b		;get the lower index
	shiftr	ah,4			;have the shifted upper index
	cmp	al,ah			;compare the two
	pop	ax			;restore ax
	je	same_color_strategy	;stretch is of same color
	stc				;set carry flag, different color
	ret
same_color_strategy:
	clc				;reset carry
	ret

decide_4_bit_strategy_4_bit endp

;----------------------------------------------------------------------------;
; The following routine gets the index value in an encoded record. DS:SI     ;
; points to the index byte. The first routine is for the 8 bit mode, where   ;
; all 8 bits in the byte constitute the index. The second routine for 4 bit  ;
; mode and will be used only when the stretch is of the same color so we can ;
; only look at the left nibble and shift it into the right nibble.	     ;
;----------------------------------------------------------------------------;

; routine for 4 bit encoding, each byte has two 4 bit indices, this routine
; will return the left nibble index shifted into the low nibble.

get_encoded_index_4_bit proc near

        call    ReadRLE                 ;get the index byte.
	shiftr	al,4			;left nibble of interest
	ret

get_encoded_index_4_bit endp

ifdef	CGAHERC
;----------------------------------------------------------------------------;
; device_get_dest_scan							     ;
;									     ;
; Compute the address offset of the start of the destination-scanline	     ;
; based on the type of device and the Y coordinate.			     ;
;									     ;
; Entry:								     ;
;	AX = Y coordinate						     ;
; Returns:								     ;
;	AX = offset of first byte of scan line of destination byte	     ;
; Registers Preserved:							     ;
;	BX,CX,DX,SI,DI,BP,DS,ES						     ;
; Registers Destroyed:							     ;
;	None								     ;
; Calls:								     ;
;	None								     ;
; History:								     ;
;  Sun 12 Jul 1987 13:20:00	-by-	Bob Grudem	[bobgru]	     ;
; Creation.								     ;
;----------------------------------------------------------------------------;

device_get_dest_scan	proc	near

	push	dx
	push	bx
	mov	bx,ax
	and	bx,00000011b
	shl	bx,1
	mov	bx,interlace_adjust[bx] ;add interlace adjust to base address
	xchg	cx,dx
	mov	cl,Y_SHIFT_COUNT	;bias y coordinate for interlace
	shr	ax,cl
	xchg	cx,dx
	mov	dx,SCREEN_W_BYTES
	mul	dx
	add	ax,bx
	pop	bx
	pop	dx
	ret

device_get_dest_scan	endp

endif	;CGAHERC
;----------------------------------------------------------------------------;
ifdef	EGAVGA
;----------------------------------------------------------------------------;
; dev_init_write_2:							     ;
;									     ;
;	. Initializes EGA/VGA registers to following values.		     ;
;		. READ MODE 0, WRITE MODE 2			             ;
;		. NO SHIFT, REPLACE					     ;
;		. enable all planes for color driver, plane 0 for mono.	     ;
;		. save address of bit mask register in GRX address register  ;
;									     ;
; ENTRY:								     ;
;	ES	-   screen segment selector				     ;
;	BL	-   non zero for mono chrome driver			      ;
;----------------------------------------------------------------------------;

dev_init_write_2 proc near


	mov	dx,EGA_BASE+GRAF_ADDR	;the GRX controller address

; for mono chrome drivers, we will not mess with the mode and s/r registers

	or	bl,bl			;is it a mono chrome driver
	jnz	skip_mode_sr_programming

; set up for write mode 2

	mov	al,GRAF_MODE		;the mode register
	mov	ah,M_COLOR_WRITE	;set up for READ 0/WRITE 2
	out	dx,ax
	jmp	$+2			;I/O delay

; set up the combine and function register to be replace

	mov	al,GRAF_DATA_ROT	; the combine function register
	mov	ah,DR_SET		; use replace and no shifts
	out	dx,ax
	jmp	$+2			; I/O delay


skip_mode_sr_programming:

; set up the sequencer map mask register to enable all planes for color drivers and
; just plane 0 for monochrome drivers

	mov	ah,MM_ALL		;assume all planes are being enabled
	or	bl,bl			;is it a color driver
	jz	set_plane_masks		; yes
	mov	ah,00000001b		; select just plane 0
set_plane_masks:
	mov	dx,EGA_BASE + SEQ_ADDR	; the sequencer address register
	mov	al,SEQ_MAP_MASK		; the map mask register
	out	dx,ax			; set up proper mask
	jmp	$+2			; I/O delay

; finally set up the GRX address register with the index for the bit mask 
; register.

	mov	dx,EGA_BASE + GRAF_ADDR
	mov	al,GRAF_BIT_MASK	; the BIT MASK register
 	out	dx,al		
	jmp	$+2			; I/O delay


; the EGA/VGA registers are programmed as we will be needing them
		
	ret
dev_init_write_2 endp
;----------------------------------------------------------------------------;
; dev_reinit:								     ;
;		reinitializes EGA/VGA registers to default state	     ;
;									     ;
; Entry:								     ;
;		ES - screen segment selector				     ;
;               BL - non zero only for mono chrome driver		     ;
;----------------------------------------------------------------------------;

dev_reinit proc	near

; disable all planes for Set/Rest

	mov	dx,EGA_BASE+GRAF_ADDR	; GRX select register
	mov	al,GRAF_ENAB_SR		; the Set/Reset register
	xor	ah,ah			; disable all planes
	out	dx,ax			

; enable all bits in bit mask register

	mov	al,GRAF_BIT_MASK	; the bit mask register
	mov	ah,0ffh			; select all bits
	out	dx,ax

; set the data rotate function to DR_SET

	mov	al,GRAF_DATA_ROT
	mov	ah,DR_SET
	out	dx,ax

; set map mask register in the sequencer to select required planes

	mov	ah,MM_ALL		;assume all planes are being enabled
	or	bl,bl			;is it a color driver
	jz	reset_plane_masks      	; yes
	mov	ah,00000001b		; select just plane 0
reset_plane_masks:
	mov	dl,SEQ_ADDR		; the select register
	mov	al,SEQ_MAP_MASK		; the map mask register
	out	dx,ax

; for monochrome drivers skip mode register programming

	or	bl,bl			;is it mono chrome
	jnz	skip_mode_reinit	;yes

; set read and write modes to 0

	mov	dl,GRAF_ADDR
	mov	al,GRAF_MODE		; the mode select register
	mov	ah,M_DATA_READ + M_PROC_WRITE
	out	dx,ax

skip_mode_reinit:

; leave the address of the bitmask register in the GRX address register

	mov	al,GRAF_BIT_MASK
	out	dx,al
	ret

dev_reinit endp

endif	;EGAVGA

;----------------------------------------------------------------------------;
; At this point the logo bitmap will be appended at build time.              ;
;----------------------------------------------------------------------------;

	ALIGN	16			;paragraph align the start of bitmap

LogoBitmap	label	byte


sEnd	Code
end 


