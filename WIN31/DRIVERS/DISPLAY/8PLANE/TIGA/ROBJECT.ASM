;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: ROBJECT.ASM                                                     ;
;                                                                        ;
;  This module contains functions associated with Realizing Objects.     ;
;  (The process of converting a logical object to a physical one which   ;
;  can be used to render with). The following routines are defined       ;
;  here:                                                                 ;
;                                                                        ;
;  RealizeObject() -                                                     ;
;  ROPBColour_8()  -                                                     ;
;  ROPBColour_4()  -                                                     ;
;------------------------------------------------------------------------;
;  02/11/91 - AL wasn't cleared in CheckExactColourMatch - D.P.          ;
;  03/28/91 - Mystery changes - MDA                                      ;
;  04/10/91 - hatched patterns no longer negated - jgl                   ;
;  04/16/91 - fixed error detection on realize font  - MAD/MDA           ;
;  04/22/91 - Fixed error in color pattern 4bpp rotate,                  ;
;             and color dither 4 & 8 bpp rotate      - MAD               ;
;  08/27/91 - Rewrote realize pattern brush (mono and color) - JGL       ;
;  08/29/91 - Fix to hatched logic (was jumping to new patn stuff) - JGL ;
;  09/13/91 - rewrote realize pen, pen is index - JGL                    ;
;  01/08/92 - Recoded 4bpp dither sc detection for exact match - mad     ;
;  01/08/92 - Added brush identifier - jgl                               ;
;  01/22/92 - Invalid brush style check - jgl                            ;
;------------------------------------------------------------------------;
break_wdeb386	equ	0
.286c
;
.xlist
incLogical	= 1			;Include control for gdidefs.inc
incBrushStyle	= 1
include		tiga.INC
include		DEBUG.INC
include 	CMACROS.INC
include 	EXTERNS.INC
include		GDIDEFS.INC
.list
;
subttl		Miscallaneous Externals Definitions
page +
createSeg	_PLANE4, Plane4Seg, word, public, CODE
sBegin		Plane4Seg
;
externFP	ColourDither4		;in DITHER.ASM
;
sEnd		Plane4Seg
;
;
createSeg	_PLANE8, Plane8Seg, word, public, CODE
sBegin		Plane8Seg
;
externFP	ColourDither8		;in DITHER.ASM
;
sEnd		Plane8Seg
;
;
sBegin		Data
externB	WriteEnable
externB ColorFlagTable
externB SystemPaletteColors
globalW eBMagic,1
sEnd		Data
;
;
subttl		Realize Object Dispatch Code
page +
sBegin	Code
assumes cs,Code
assumes ds,Data

externW 	_cstods 		;in BITBLT.ASM
externNP	ColourTranslate 	;in COLOUR.ASM
externNP	GetRGBOfIndex2		;in Colour.asm
externNP	MonoDither		;in DITHER.ASM
externB 	PenTranslateTable	;in INIT.ASM
externB 	BitSwapTable		;in INIT.ASM
;

;------------------------------------------------------------------------;
;  RealizeObject() - Realize a logical pen, brush, or font (not handled) ;
;  into the physical format used by the driver.                          ;
;------------------------------------------------------------------------;
cProc	RealizeObject,<FAR,PUBLIC>,<si,di,ds>
	include	robject.inc
cBegin
if	trace_entries
	push	ax
	mov	ax,0e00h+techar_robject
	int	10h
    	pop	ax
endif
if	break_wdeb386
	int	1
endif
	cld				;
	mov	bx,Style		;
	or	bx,bx			;if sign flag set, then this is a
					;"delete physical object"
	jns	ROGetDestination	;no sign, flag, continue
	mov	ax,1			;set good return
	jmp	ROExit			;This driver keeps no objects, so
					;nothing needs to be done
;
ROGetDestination:
;
;Some of our realization routines are dependent on the colour format of the
;destinaton for this object.  Therefore, we must get and save the colour
;format of the board (if the object is being realized for the device) or the
;bitmap (if the object is being realized for a main memory bitmap).
;
	cmp	seg_lpOutObj,0		;if the pointer to the output info is 0, they
        jz      skipstamp
        inc     eBMagic
skipstamp:
        mov     dx,eBMagic
	mov	cl,ePSize	        ;assume object is going to the board
	mov	al,WriteEnable
	mov	ah,al
	not	ah
	mov	OurWriteEnable,ax
	lds	si,lpDevice		;
	lodsw				;get destination's bitmap type
	mov	DstBitmapType,ah	;
;
public	RODispatch
RODispatch:
	mov	LocalColourFormat,cl	;save the correct colour format
	lds	si,lpInObj		;--> logical object
	dec	bx			;make it offset from 0
        cmp     bx,1                    ;Is it a pen or a brush?
	ja	ROError 		;nope, return an error
	shl	bx,1			;make it a word offset into tables
	cmp	seg_lpOutObj,0		;if the pointer to the output info is 0, they
					;want us to return the size needed for physical
					;objects
	je	ROReturnObjectSizes	;return the sizes
	jmp	cs:[RealizeObjectDispatchTable+bx]
ROReturnObjectSizes:
	mov	ax,cs:ObjectSizeTable[bx] ;get obj size from table
	jmp	ROExit			;and we're done!
ROError:
	xor	ax,ax			;return an error
	jmp	ROExit
;
;------------------------------------------------------------------------;
;  Realize Pen                                                           ;
;     entry - DS:SI -> lpInObj                                           ;
;------------------------------------------------------------------------;
public	RORealizePen
RORealizePen:
if	break_wdeb386
	int	1
endif
if	trace_entries
        push	ax
	mov	ax,0e00h+"P"
	int	10h
	pop	ax
endif
	les	di,lpOutObj		;ES:DI -> physical pen
        mov     ax,[si].lopnStyle       ;get log pen style  
	cmp	al,LS_NOLINE;           ;q: pen style valid?
	jbe	RORPValidStyle          ;y:
	mov	al,LS_SOLID             ;n: make it solid
RORPValidStyle:
        cmp     [si].lopnWidth,1        ;q: pen width valid?
        jbe     RORPValidWidth
        mov     al,LS_SOLID
RORPValidWidth:
        mov     es:[di].ppStyle,al
        mov     ax,word ptr [si].lopnColor
        mov     dl,byte ptr [si].lopnColor+2
        cmp     byte ptr [si].lopnColor+3,0
        je      RORPTransColor
        mov     ah,al                   ;replicate 8bpp pal index
        mov     es:[di].ppColor,ax
        jmp     ROGoodExit
RORPTransColor:
        cCall   ColourTranslate
        mov     es:[di].ppColor,cx
        jmp     ROGoodExit
;------------------------------------------------------------------------;
; Realize Brush                                                          ;
; A HOLLOW brush is one which can never be seen.  The only time that this
; type of brush can be used is if a BOARDBLT is doing a NOT operation.
; Then, it will pass this type of brush (if that's what was passed to it)
; and BoardBLT will go ahead and draw a NOT just like a solid brush.
;Entry:
; DS:SI points to the passed logical brush.
;------------------------------------------------------------------------;
public	RORealizeBrush
RORealizeBrush:
        les     di,lpOutObj
        mov     es:[di].pbsMagic,dx
	lodsw			;now AL has the passed brush style
	cmp	al,BS_PATTERN	;q: valid style?
	jbe	ROBGoodStyle	;y: cont
	xor	ax,ax		;n: exit with failure
	jmp	ROExit
ROBGoodStyle:
	dec	al		;is it solid or hollow (logical style 0 or 1)
	jle	ROSolidBrush	;yes, continue
	dec	al		;is it hatched? (logical style 2)
	jnz	ROJumpToPatterned
	jmp	ROHatchedBrush	
ROJumpToPatterned:
	jmp	ROPatternedBrush
;------------------------------------------------------------------------;
;  Realize  Hollow brush                                                 ;
;------------------------------------------------------------------------;

public	ROSolidBrush
ROSolidBrush:
;Entry:
;	AL = 0ffh if solid, 0 if hollow.
;

if	trace_entries
	    push	ax
	    mov	ax,0e00h+"s"
	    int	10h
	    pop	ax
endif
	inc	al		;make solid style = 0, hollow = 1
	stosb			;get the style (solid or hollow) into OutObj
	jz	ROSBNotHollow	;it's a solid brush
	jmp	ROSBExit	;if brush is hollow, we're done
;
ROSBNotHollow:
;
;Fetch the RGB colour from the logical brush:
;
	lodsw			;now AX has the RED+GREEN RGB colour desired
	mov	dx,ax		;save the RED+GREEN in DX for now
	lodsw			;now AX has the BLUE RGB colour desired

	xchg	ax,dx		;now AX has the RED+GREEN and DL has the blue

	or	dh,dh
	js	ROSBMapColour
;
;If this object is being realized for a monochrome bitmap, we must create
;a dither pattern and treat the brush just like a monochrome patterned
;bitmap.  We make this determination here.
;
	mov	bx,ax		;get RED & GREEN for pure black determination
	or	bx,dx		;is colour pure black?
	jz	ROSBPureBlack	;yes, go map it and make solid brush
	mov	bx,ax		;get RED & GREEN for pure white determination
	mov	cx,dx		;get BLUE for pure white determination
	inc	bx		;make FFFFH --> 0
	inc	cl		;make FFH --> 0
;
;If the passed in RGB colour is white, BX & CX will both be 0.
;
	or	bx,cx		;is colour pure white?
	jz	ROSBMapColour	;yes, go map it and make solid brush
;
;This monochrome brush is actually a dithered patterned brush.	We simply
;create a monochrome dither pattern into lMPBrush and proceed
;exactly as though we have a monochrome patterned brush.
;

ROSBMakeMonoPattern:
        push    ax
        push    dx
        push    di
	add     di,pbsMPatn-1
        push    di
	cCall	MonoDither	;
        
	pop     di
        call    Rotate1         ;and go rotate the brush
        pop     di
        pop     dx
        pop     ax

        jmp     short trans_color_2
;
public	ROSBMapColour
ROSBMapColour:
;
;It has been determined that we are either realizing this object for a
;colour bitmap or the device or that the colour is pure black or pure
;white.
;
	or	dh,dh
	jns	trans_color_2

public index_break
index_break:
	mov	ah,al
	stosw

	push	ds			;get rgb for this index
	mov	bx,cs:_cstods		;so we can make mono version
	mov	ds,bx
	cCall	GetRGBOfIndex2	
	pop	ds

        push    ax
        push    dx
        push    di
	add     di,pbsMPatn-3
        push    di
	cCall	MonoDither	;
        
	pop     di
        call    Rotate1         ;and go rotate the brush
        pop     di
        pop     dx
        pop     ax

	mov	bx,ax
	mov	ah,dl
	or	dh,dh
	jns	logical_right		;was it a palette realized color ?
	xor	bx,bx			;if so map it to black
	mov	ah,bh
logical_right:
	xor	al,al
	jmp	short ROSBNoColourDither

public ROSBPureBlack
ROSBPureBlack:
        jmp     short trans_color_2

trans_color_2:
	push	ax		;save the RED & GREEN
	push	dx		;save the BLUE


	cCall	ColourTranslate ;go make this into a physical colour
	xchg	ax,cx		;get closest match colour into AX
				;save RED & GREEN of closest match colour in CX
	stosw			;put the closest match colour into brush

;
;Now we must set the solid brush flags so that the drawing routines will
;whether to dither or not. 
;
;At this point:
;	CX contains the RED & GREEN of the closest match colour.
;	DL contains the BLUE of the closest match colour.
;	DS:SI --> the passed in RGB colour.
;	ES:DI --> the flags entry in the physical brush (OutObj).
;
	pop	ax		;get back the logical BLUE
	xchg	ah,al		;(into AH -- this also puts 0 into AL)
	pop	bx		;get back the logical RED & GREEN
;
ROSBCheckExactColourMatch:
;
;If the RGB logical colour passed in was not an exact match to the physical
;colour that we returned, we must set a flag so that the drawing routines
;will use the colour dither pattern to simulate the logical colour.
;
;At this point:
;
;	AH contains the logical BLUE.
;	BX contains the logical RED & GREEN.
;	CX contains the closest match RED & GREEN.
;	DL contains the closest match BLUE.
;       ES:DI --> flag byte in physical brush (OutObj).
;
        xor     al,al                   ; clear flags
        cmp     bx,cx                   ; do the RED & GREENs match?
        jne     ROSBSaveFlags           ; nope, set no exact match
        cmp     ah,dl                   ; does the BLUE match?
        jne     ROSBSaveFlags           ; nope, set no exact match
;
ROSBNoColourDither:
        inc     al                      ; set exact match flag
;
ROSBSaveFlags:
        stosb                           ; Save the flags / ES:DI-->Pattern
        or      al,al                   ; If there was not an exact match
        jz      ROSBColourDither        ;     then make the dither pattern
        jmp     ROSBExit                ; Else we're done
;
public	ROSBColourDither
ROSBColourDither:
; Create and rotate dithered pattern
        mov     dl,ah                   ; get BLUE into DL
        cmp     LocalColourFormat,4     ; If a 4 bpp
        je      Dither4                 ;   then call rot4 routine
        mov     dh,LocalColourFormat    ; DH = Color PSize
        cCall   ColourDither8           ; Create Dither Pattern
        call    Rotate8
        jmp     ROSBExit
Dither4:
; Check for special case
        cmp     bl,0c0h
        jnz     not_sc1
        cmp     bh,0dch
        jnz     not_sc1
        cmp     dl,0c0h
        jz      SpecialCase
 not_sc1:
        cmp     bl,0a4h
        jnz     not_sc2
        cmp     bh,0c8h
        jnz     not_sc2
        cmp     dl,0f0h
        jz      SpecialCase
 not_sc2:
        cmp     bl,0ffh
        jnz     not_sc3
        cmp     bh,0fbh
        jnz     not_sc3
        cmp     dl,0f0h
        jz      SpecialCase
 not_sc3:
        cmp     bl,0a0h
        jnz     not_sc4
        cmp     bh,0a0h
        jnz     not_sc4
        cmp     dl,0a4h
        jz      SpecialCase
 not_sc4:
        mov     dh,4                    ; DH = Color PSize
        cCall   ColourDither8           ; Create Dither Pattern
        call    Rotate4
        jmp     ROSBExit
SpecialCase:
        mov     dh, 04
        cCall   ColourDither8
        push    di
        mov     cx, 4
	mov	ax,es:[di]	;get first row of dither pattern in AX
	mov	dx,es:[di+2]	;get second row of dither patterh in DX
        rol     dh,4
writeout:
        push     cx
        mov     cx, 0004
loop1:
        mov      byte ptr es:[di],ah
        inc      di
        loop    loop1
        mov     cx, 0004
loop2:
        mov      byte ptr es:[di],dh
        inc      di
        loop    loop2
        pop     cx
        loop    writeout
        pop     di   
ROSBExit:
        jmp     ROGoodExit
;
;
page
public	ROHatchedBrush
ROHatchedBrush:
;
;Our Hatched PBrush structure will look like a dithered pattern brush.
;By doing this, we assure that the drawing routines will leave the
;foreground and background colours alone.
;
if	trace_entries
	    push	ax
	    mov	ax,0e00h+"h"
	    int	10h
	    mov	ax,0e00h+"b"
	    int	10h
	    pop	ax
endif
	mov	al,3		;hatched style = 3
	stosb			;save it in PBrush
	lodsw			;now AX has the RED+GREEN RGB colour desired
	mov	dx,ax		;save the RED+GREEN in DX for now
	lodsw			;now AX has the BLUE RGB colour desired
	xchg	ax,dx		;now AX has the RED+GREEN and DL has the blue
	or	dh,dh
	jns	trans_color_3

	mov	ah,al
	mov	cx,ax
	jmp	short store_4gnd

trans_color_3:
	cCall	ColourTranslate ;go translate the RGB into physical colour
store_4gnd:
	mov	es:[di+10],cx
continue_brush:
	lodsw			;get the hatch style into AX
	mov	bx,ax		;save it for later

	lodsw			;now AX has the RED+GREEN RGB colour desired
	mov	dx,ax		;save the RED+GREEN in DX for now
	lodsw			;now AX has the BLUE RGB colour desired
	xchg	ax,dx		;now AX has the RED+GREEN and DL has the blue
        mov     cx,ax
	mov	es:[di+8],cx	;save it in our PBrush
	shl	bx,3		;multiply by 8 bytes per hatch pattern
	add	bx,CodeOFFSET HatchPatterns
				;now AX points at correct hatch pattern
	mov	si,bx		;now SI points at our hatch patterns
	mov	ax,cs		;make DS --> Code
	mov	ds,ax		;
	mov	cx,4		;we want to move 4 words
        rep     movsw
        sub     di,8
        call    Rotate1
	jmp	ROGoodExit
;------------------------------------------------------------------------;
;  Realize Pattern Brush                                                 ;
;------------------------------------------------------------------------;;
public ROPatternedBrush
ROPatternedBrush:
if	trace_entries
	push	ax
	mov	ax,0e00h+"p"
	int	10h
	mov	ax,0e00h+"b"
	int	10h
	pop	ax
endif
        sub     si,2            
	lds	si,[si].lbColor         ;DS:SI --> brush BITMAP structure
	mov	bx,[si].bmWidthBytes
        xor     ah,ah
        mov     al,[si].bmBitsPixel
        sub     bx,ax                   ;bx=line pitch adjustment
        lds     si,[si].bmBits          ;DS:SI -> brush's bitmap
        cmp     al,1
        je      ROPBMonochrome
;------------------------------------------------------------------------;
;  Pattern is color. We must create a mono pattern from the color one.   ;
;  First rotate and copy the color pattern as is into our brush, then    ;
;  call the appropriate conversion routine.                              ;
;------------------------------------------------------------------------;
        push    ax
        mov     ax,-1
        mov     es:[di].pbpBColor,ax
        xor     ax,ax
        mov     es:[di].pbpFColor,ax
        mov     al,4
        mov     es:[di].pbpStyle,al
        add     di,pbpCPatn
        pop     ax
copy_brush:
        push    di
        mov     dl,8                    ;set row count
ROPBCopyRow:
        mov     cx,ax                   ;get bpp (bytes per row)
        rep     movsb
        add     si,bx
        dec     dl
        jnz     ROPBCopyRow    
;
        pop     di
        push    ax
        cmp     al,4
        jz      ROPBRotate4
        call    Rotate8                 ; Rotate Pattern
        jmp     short ROPBPatnCopied
ROPBRotate4:
        call    Rotate4                 ; Rotate Pattern
        jmp     short ROPBPatnCopied
ROPBPatnCopied:
; Make Mono Version of Brush
        pop     ax
        mov     bx,10eh                 ; Set mono and color offsets in BX
	call	MkMono_4_8
        jmp     ROGoodExit
;------------------------------------------------------------------------;
;  Pattern is mono.                                                      ;
;      DS:SI -> brush bitmap                                             ;
;      BX    -> row pitch adjust                                         ;
;------------------------------------------------------------------------;
public ROPBMonochrome
ROPBMonochrome:
        mov     al,2
        mov     es:[di].pbpStyle,al
	mov	ax,-1			;set brush background color
        mov     es:[di].pbpBColor,ax
        xor     ax,ax
        mov     es:[di].pbpFColor,ax
        add     di,pbpMPatn
	mov	cx,8			
ROPBCopyRowMono:
        lodsb
; 	xlat	cs:BitSwapTable 	;swizzle 
        stosb
	add	si,bx			
	loop	ROPBCopyRowMono 	
ROPBRotateBrush:
        les     di,lpOutObj
        add     di,pbpMPatn
        call    Rotate1
ROGoodExit:
	mov	ax,1
ROExit:
if	trace_entries
	push	ax
	mov	ax,0e00h+techar_exit
	int	10h
	pop	ax
endif
cEnd


public Rotate8
Rotate8 proc    near
;
; Code to rotate an 8x8x8 Bit Array
;     ES:DI --> 8x8 OEM Size Pixel Bitmap
;
        push    bp
        push    ds
        push    si
        push    di
        mov     ax,es
        mov     ds,ax
        mov     dx,di                           ; DX = Pat Origin

        xor     bx,bx
        sub     bx,seg_lpPatternOrigin          ; get Y value
        and     bx,7                            ; bx = y % 8
        xor     ax,ax
        sub     ax,off_lpPatternOrigin          ; get x value
        and     ax,7                            ; ax = x % 8
        mov     cx,ax
        or      cx,bx
        jz      Rotate8_Exit
        shl     bx,3                            ; bx = y * pitch
; Copy the pattern to the stack
        sub     sp,64                           ; Make room for pattern on stack
        mov     di,sp                           ; DI = Stack Buffer
        mov     cx,ss
        mov     es,cx                           ; ES:DI --> Stack Buffer
        mov     si,dx                           ; DS:SI --> Pattern Row 0
        mov     cx,32                           ; CX = Words to copy
        rep     movsw                           ; Now DS:SI--> First Row to Copy
; Now setup DS:SI as Stack Source and ES:DI as dest
        push    es
        mov     cx,ds
        mov     es,cx
        pop     ds
        mov     di,dx                           ; ES:DI --> Pattern Row 0
; Begin Rotation
        mov     cx,8                            ; Copy 8 lines
Rotate8_YLoop:
        mov     bp,cx
        mov     cx,8                            ; Copy 8 pixels per line
Rotate8_XLoop:
        mov     si,sp                           ; DS:SI --> Stack Pattern Row 0
        add     si,ax                           ; Add in X off
        add     si,bx                           ; Add in Y off
        movsb                                   ; Move a byte!!!
        inc     ax                              ; Bump x
        and     ax,7                            ; X = x % 8
        loop    Rotate8_XLoop
        add     bx,8
        and     bx,56                           ; Y = ((y/8)%8) * 8
        mov     cx,bp
        loop    Rotate8_YLoop
        add     sp,64                           ; Clean up stack
Rotate8_Exit:
        pop     di
        pop     si
        pop     ds
        pop     bp
        ret
Rotate8 endp


Public  Rotate4
Rotate4 proc    near
;
; Code to rotate an 8x8x4 Bit Array
;     ES:DI --> 8x8 OEM Size Pixel Bitmap
;
        xor     bx,bx
        sub     bx,seg_lpPatternOrigin  ; get Y value
        and     bx, 0007h               ;  modula 8
        jz      RotX4                   ;  If mod8 = 0 no Y rot. needed
;ES:DI points at object to rotate, bx has rotaTION FACTOR
        mov     cx, bx                  ;  set up loop
DoRotY4:
        push    di                      ;  save di value
        push    cx
        mov     cx, 28 
RotYl14:
        mov     al, byte ptr es:[di]
        mov     bl, byte ptr es:[di+4]        
        mov     byte ptr es:[di], bl
        mov     byte ptr es:[di+4] , al       
        inc     di
        loop    RotYl14
        pop     cx
        pop     di
        loop    DoRotY4
RotX4:
        xor     bx,bx
        sub     bx,off_lpPatternOrigin
        and     bx, 0007h
        jz      Rotate4_Exit
        mov     cx, bx
DoRotX4:
        push    di
        push    cx
        mov     cx, 8
RotXl14:
        push    cx
        mov     al,es:[di]
        mov     bl,es:[di+1]
        mov     cl,es:[di+2]
        mov     dl,es:[di+3]
        mov     ah,al
        mov     bh,bl
        mov     ch,cl
        mov     dh,dl
        shl     ah,4
        shl     bh,4
        shl     ch,4
        shl     dh,4
        shr     al,4
        shr     bl,4
        shr     cl,4
        shr     dl,4
        or      al,bh
        or      bl,ch
        or      cl,dh
        or      dl,ah
        mov     es:[di],al
        mov     es:[di+1],bl
        mov     es:[di+2],cl
        mov     es:[di+3],dl
        add     di,4
        pop     cx
        loop    RotXl14
        pop     cx
        pop     di
        loop    DoRotX4
Rotate4_Exit:
        ret
Rotate4 endp


public Rotate1
Rotate1 proc  near
;
; Code to rotate an 8x8x1 Bit Array
;     ES:DI --> 8x8 OEM Size Pixel Bitmap
;
        push    ds
        push    si
  
        push    es
        pop     ds
        mov     si,di

	mov	cx,off_lpPatternOrigin	;get X-origin of this window
	and	cl,07h			;mask X-alignment to a maximum of 8
					;bits
	mov	ch,4			;make CH our loop counter (8 bytes)
	push	di			;save our pointer to start of
					;destination brush
;
ROPBRotateInX2:
;
	lodsw				;get next word to rotate
	ror	al,cl			;rotate the low byte
	ror	ah,cl			;rotate the high byte
;
ROPBStoreRotatedLine2:
	stosw				;put the rotated word into destination
	dec	ch			;bump down loop counter
	jnz	ROPBRotateInX2		;if not 0, keep rotating
	pop	di			;now ES:DI points to our return brush
					;bits
;
ROPBRotateInY2:
	mov	si,seg_lpPatternOrigin	;get Y-origin of this window
	and	si,07h			;mask Y-alignment to a maximum of 8
					;scanlines.
	jz	ROPBRotate2Exit		;if Y-origin is a multiple of 8
					;we don't have to rotate in Y
	push	es:[di+6]		;save bytes 7 & 8
	push	es:[di+4]		;save bytes 5 & 6
	push	es:[di+2]		;save bytes 3 & 4
	push	es:[di] 		;save bytes 1 & 2
;
;SI now points to offset in brush where we want to put byte 1:
;
	add	di,si			;now ES:DI points to place in brush
					;where we want to put byte 1
	mov	cx,4			;make CX our loop counter
;
ROPBYRotationLoop2:
	pop	ax			;get next two bytes
	stosb				;put down next byte
	mov	al,ah			;get next byte for storage
	inc	si			;bump offset counter
	cmp	si,8			;are we at the end of the brush?
	jb	ROPBSaveRotatedLine2	;nope, keep going
	sub	di,si			;otherwise, rewind to start byte of
					;brush bits (SI contains 8)
	xor	si,si			;and zero our byte counter
;
ROPBSaveRotatedLine2:
	stosb				;put down next byte
	inc	si			;bump offset counter
	cmp	si,8			;are we at the end of the brush?
	jb	ROPBEndRotateYLoop2	;nope, just keep rotating
	sub	di,si			;otherwise, rewind to start byte of
					;brush bits (SI contains 8)
	xor	si,si			;and zero our byte counter
;
ROPBEndRotateYLoop2:
	loop	ROPBYRotationLoop2	;
;
ROPBRotate2Exit:
        pop     si
        pop     ds
        ret
Rotate1 endp


;------------------------------------------------------------------------;
;  Make Mono brush - Create a color index LUT to perform the mono        ;
;  conversion. Then index into this array to get the actual pixel value. ;
;                                                                        ;
;     Entry: al = bits per pixel in brush bitmap                         ;
;            bh = offset from b.o.b to mono pattern                      ;
;            bl = offset from b.o.b to colr pattern                      ;
;------------------------------------------------------------------------;
MkMono_4_8	proc	near
	push	bx
	push	ss
	pop	es
	mov	cl,al			;figure num bytes we need on stack
	mov	di,1			;for xlate table
	shl	di,cl
	sub	sp,di
	mov	di,sp			;ES:DI-->color to mono Xlate table
	push	ax			;save bits/pixel
	cCall	GenerateXlateTable
	les	di,lpOutObj 
	lds	si,lpOutObj
	xor	ah,ah			;fetch offset to color space
	mov	al,bl
	add	si,ax
	mov	al,bh			;fetch offset to mono space
	add	di,ax
	mov	bx, sp			;SS:BX-->color to mono Xlate table
	add	bx,2			;index passed saved ax value
	mov	al,4			;indicate coloured patterned brush
	stosb
	mov	ax,-1 
	mov	word ptr es:[di+8], ax
	xor	ax,ax
	mov	word ptr es:[di+10], ax
	mov	cx, 8			;byte (outer) loop count
MakeMonoPattern10:
	mov	dh, cl			;save outer loop count
	mov	cl,8
	cmp	byte ptr ss:[bx-2],8 	;if 8bpp do one pixel at a time
	je	MakeMonoPattern20
	mov	cl, 4			;do two pixels at a time
MakeMonoPattern20:
	lodsb				;AX: two pixels of color pattern
	mov	ah,al
	and	ax,OurWriteEnable
	xlatb	ss:[bx] 		;convert 1st pixel from color to mono
	shr	al, 1			;and accumulate the result in DL
	rcl	dl, 1
	cmp	byte ptr ss:[bx-2],8 	;if 8bpp do one pixel at a time
	je	pix_done
	mov	al, ah			;do the same thing with the 2nd pixel
	shr	al,4			;put it in lsbs
	xlatb	ss:[bx]
	shr	al, 1
	rcl	dl, 1
pix_done:
	loop	MakeMonoPattern20
	mov	al, dl
	stosb				;save mono pattern bits
	mov	cl, dh			;restore outer loop count
	loop	MakeMonoPattern10
     	pop	ax			;recover numbits
	mov	cl,al
	mov	bx,1
	shl	bx,cl
	add	sp,bx			;de-allocate Xlate table

; now swizzle the bits for the GSP

	mov	di,off_lpOutObj 
	pop	bx			;recover mono pattern offset
	mov	bl,bh
	xor	bh,bh
	add	di,bx
	mov	si,di
;	mov	bx,CodeOFFSET BitSwapTable
	mov	cx,4

bit_swap_loop:

	lodsw	
;	xlat	cs:BitSwapTable 	;now AL is bit swapped
;	xchg	al,ah			;
;	xlat	cs:BitSwapTable 	;now AH is bit swapped
;	xchg	al,ah			;
	stosw
	loop	bit_swap_loop

	ret

MkMono_4_8	endp


cProc	GenerateXlateTable, <NEAR, PUBLIC>,<ds,si,bx>
cBegin
	mov	ds, cs:_cstods
	assumes ds, Data
	mov	si, DataOFFSET ColorFlagTable
	mov	bl, [WriteEnable]
	sub	bh, bh
	inc	bx			;BX: 16 or 256
	mov	cl, [SystemPaletteColors]
	sub	ch, ch			;CX: 16 or 20
	sub	bx, cx			;BX: 0 or 236
	shr	cl, 2			;do 2 entries at once
	mov	dx, cx			;save # of entries div 4 in DX
UpperCopyLoop:
	lodsw
	shr	ax, 4
	stosw
	loop	UpperCopyLoop

	mov	cx, bx
	jcxz	SetupLowerCopyLoop

	sub	ax, ax			;palette manager defined colors are
	shr	cx, 1			; converted to black
	rep	stosw

SetupLowerCopyLoop:
	mov	cx, dx
LowerCopyLoop:
	lodsw
	shr	ax, 4
	stosw
	loop	LowerCopyLoop
cEnd

;
subttl	Various Tables for RealizeObject
page +
public	RealizeObjectDispatchTable
RealizeObjectDispatchTable	label	word
	dw	RORealizePen
	dw	RORealizeBrush
;
public	ObjectSizeTable
ObjectSizeTable 		label	word
	dw	3		;size required for a pen
	dw	80
	dw	0		;no size required for fonts
;
public	HatchPatterns
HatchPatterns		label	byte
;
;These patterns are NOT'd since they are reinverted at rotate X time.
;
		db	0ffh,7 dup(0)	;horizontal hatch ==
		db	8 dup (80h)	;vertical hatch ||
		db	80h,40h,020h,010h,08h,04h,02h,01h
                                        ;diagonal hatch \\
		db	01h,02h,04h,08h,10h,20h,40h,80h
                                        ;diagonal hatch //
		db	0ffh,7 dup(80h) ;cross hatch ++
		db	81h,42h,24h,18h,18h,24h,42h,81h
                                        ;diagonal X-hatch
;
;
sEnd	Code
;
subttl		Colour Brush Handling for 8 Plane Board
page +
sBegin		Plane8Seg
assumes 	cs,Plane8Seg
assumes 	ds,nothing
;
;
cProc		ROPBColour_8,<FAR,PUBLIC>
;
cBegin		<nogen>
;
;	Colour brushes present us with a bit of a problem.  Since we are
;not supplied with the DrawMode data structure until the actual draw routines,
;we don't know which colour in the colour brush is the foreground and which is
;the background colour.  Thus, we'll make an educated guess that the FIRST byte
;in the brush bits is of the background colour.  We'll then check our work later
;on when we're actually passed a background colour.
;
;Entry:
;	DS:SI points to our logical colour brush.
;	ES:DI points to temporary brush buffer.
;
	mov	al,4			;get colour brush style code into our
	stosb				;temporary PBrush data structure
	mov	bl,[si+0]		;get our background colour (see above)
	mov	cx,8			;we must process 8 lines of 8 pixels per
					;line
;
ROPBColourLineLoop_8:
	mov	dx,cx			;save the line loop counter
	xor	ah,ah			;make a byte of all foreground colour
	mov	cx,8			;we must do 8 pixels per line
;
public	ROPBColourPixelLoop_8
ROPBColourPixelLoop_8:
	lodsb				;get next byte of colour bitmap into AL
	cmp	al,bl			;is it the background colour?
	je	ROPBColourToMono_8	;yes, go do the mono conversion
	mov	bh,al			;nope, save colour as foreground
;
ROPBColourToMono_8:
	xor	al,bl			;if the colours match, AL will = 0
	neg	al			;if colours match, carry won't be set
	cmc				;make carry set if background
	rcl	ah,1			;put background colour bit (which is
					;in carry) into byte
	loop	ROPBColourPixelLoop_8	;go loop for 8 pixels per line
	mov	al,ah			;get completed monochrome byte in AL
	stosb				;put our completed monochrome byte
					;(which is a line of our brush) into
					;the PBrush structure
	mov	cx,dx			;restore saved line loop counter
	loop	ROPBColourLineLoop_8	;and loop for 8 lines
;
;At this point BL has our brush's guessed background colour
;and BH has the foreground colour.  Store them in our PBrush:
;
	mov	al,bl			;get the background colour
	mov	ah,al			;double it into a word
	stosw				;save it in our PBrush
	mov	al,bh			;get the foreground colour
	mov	ah,al			;double it into a word
	stosw				;save it in our PBrush
	retf				;return to caller
cEnd		<nogen>
sEnd		Plane8Seg
;
;
subttl		Colour Brush Handling for 4 Plane Board
page +
sBegin		Plane4Seg
assumes 	cs,Plane4Seg
assumes 	ds,nothing
;
;
cProc		ROPBColour_4,<FAR,PUBLIC>
;
cBegin		<nogen>
;
;	Colour brushes present us with a bit of a problem.  Since we are
;not supplied with the DrawMode data structure until the actual draw routines,
;we don't know which colour in the colour brush is the foreground and which is
;the background colour.  Thus, we'll make an educated guess that the FIRST byte
;in the brush bits is of the background colour.  We'll then check our work later
;on when we're actually passed a background colour.
;
;Entry:
;	DS:SI points to our logical colour brush.
;	ES:DI points to temporary brush buffer.
;
	mov	al,4			;get colour brush style code into our
	stosb				;temporary PBrush data structure
	mov	bl,[si+0]		;get our background colour (see above)
	and	bl,0fh			;mask it to a nibble
	mov	cx,8			;we must process 8 lines of 8 pixels per
					;line
;
ROPBColourLineLoop_4:
	push	cx			;save our line loop counter
	xor	ah,ah			;make a byte of all foreground colour
	mov	cx,4			;we must do 8 pixels per line (two
					;pixels per pass of loop)
;
public	ROPBColourPixelLoop_4
ROPBColourPixelLoop_4:
	lodsb				;get next byte of colour bitmap into AL
	mov	dl,al			;get high nibble in DL
	and	dl,0f0h 		;
	shr	dl,4			;
	and	al,0fh			;get low nibble in AL
	cmp	al,bl			;is low pixel the background colour?
	je	ROPBColourToMonoLow_4	;yes, go do the mono conversion
	mov	bh,al			;nope, save colour as foreground
;
ROPBColourToMonoLow_4:
	xor	al,bl			;if the colours match, AL will = 0
	neg	al			;if colours match, carry won't be set
	cmc				;make carry set if background
	rcl	ah,1			;put background colour bit (which is
					;in carry) into byte
	cmp	dl,bl			;is high pixel the background colour?
	je	ROPBColourToMonoHigh_4	;yes, go do the mono conversion
	mov	bh,dl			;nope, save colour as foreground
;
ROPBColourToMonoHigh_4:
	xor	dl,bl			;if the colours match, AL will = 0
	neg	dl			;if colours match, carry won't be set
	cmc				;make carry set if background
	rcl	ah,1			;put background colour bit (which is
					;in carry) into byte
	loop	ROPBColourPixelLoop_4	;go loop for 8 pixels per line
	mov	al,ah			;get completed monochrome byte in AL
	stosb				;put our completed monochrome byte
					;(which is a line of our brush) into
					;the PBrush structure
	pop	cx			;restore saved line loop counter
	loop	ROPBColourLineLoop_4	;and loop for 8 lines
;
;At this point BL has our brush's guessed background colour
;and BH has the foreground colour.  Store them in our PBrush:
;
	mov	ax,bx			;quadruple the colours through a
					;16 bit word
	shl	ax,4			;
	or	ax,bx			;now the nibbles are doubled
	mov	bl,ah			;save foreground in BL
	mov	ah,al			;quadruple the background colour
	stosw				;save it in our PBrush
	mov	al,bl			;get the foreground colour
	mov	ah,al			;quadruple it into AX
	stosw				;save it in our PBrush
	retf				;return to caller
cEnd		<nogen>
sEnd		Plane4Seg
;
end

