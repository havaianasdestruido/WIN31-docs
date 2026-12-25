;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  This module contains functions associated with bitblt.                ;  
;  The following routines are defined here:                              ;
;                                                                        ;
;  BitBLTDummy()        - Dummy process to setup stack frame             ;
;  MemoryBrush()        - Brush copy bitblt dispatcher                   ;
;  MonoMemoryBrush()    - Mono memory brush handler                      ;
;  MemoryBrush_4()      - 4BPP brush handler                             ;
;  MemoryBrush_8()      - 8BPP brush handler                             ;
;------------------------------------------------------------------------;
;  05/09/91 - Special Case White / Black on 8bpp                - MAD    ;
;  05/10/91 - Special Case White / Black on 1bpp                - MAD    ;
;  08/19/91 - Optimization to HyperExpand routine               - MAD    ;
;------------------------------------------------------------------------;
debug_ppnt	equ	0
page		,132
title		Memory BitBLT Brush Operations
.286c
;
.xlist
include         debug.inc
include 	CMACROS.INC
include 	TIGA.INC
include 	BITBLT.MAC
.list
;
sBegin		Code
assumes 	cs,Code
assumes 	ds,Data
;
externNP	BrushFetch			;in MEMBLT.ASM
externNP	CompileRop			;in MEMBLT.ASM
externNP	EndLineLoopLogic		;in MEMBLT.ASM
externB 	MBFetchInnerLoopCount		;in MONOBLT.ASM
externA 	MBFetchInnerLoopCountLen	;in MONOBLT.ASM
;
;
cProc		BitBLTDummy,<FAR>
;
	include BITBLT.INC			;setup stack frame
;
cBegin		<nogen>
cEnd		<nogen>
;
;
subttl		Brush Copy BitBLT Dispatcher
page +
cProc		MemoryBrush,<NEAR,PUBLIC>
;
cBegin
;
;Dispatch to proper routine:
;
	mov	bx,CodeOFFSET MonoMemoryBrush
	cmp	DstColourFormat,1	;is target bitmap monochrome?
	je	MBCallRoutine		;yes, go call proper routine
	mov	bx,CodeOFFSET MemoryBrush_8
if      0
	cmp	DstColourFormat,8	;is bitmap 8 bpp?
	je	MBCallRoutine		;yes, go do it
	mov	bx,CodeOFFSET MemoryBrush_4
endif
;
MBCallRoutine:
cCall		bx			;
cEnd
;
;
subttl		Code Fragments for Memory Brush Operations
page +
MBStartLoop:
	push	cx			;save line loop counter
	push	di			;save pointer to start of line
	add	di,DstxOrgByteOffset	;
GetLEN	MBStartLoop
;
;
MMBFirstByteHandler:
;
;The ROP'd byte will be in AL.
;
	mov	ah,es:[di]		;get destination byte
	and	ax,DstFirstByteMask	;perform the masking
	or	al,ah			;now AL has the completed byte
	stosb				;now we've done the first byte
GetLEN	MMBFirstByteHandler
;
;
MB8SetupPixelLoop:
	mov	cx,xExt 		;get xExt as pixel loop counter
GetLEN	MB8SetupPixelLoop
;
;
MMBFastInnerLoop:
	mov	al,bl			;get brush into AL
	rep	stosb			;store the inner loop bytes
GetLEN	MMBFastInnerLoop
;
;
MMBFastBlack:
        xor     al,al                   ;get brush into AL
	rep	stosb			;store the inner loop bytes
GetLEN  MMBFastBlack
;
;
MMBFastWhite:
        xor     al,al
        dec     al                      ;get brush into AL
	rep	stosb			;store the inner loop bytes
GetLEN  MMBFastWhite
;
;
MMB8HpyerExpandLoop:
        mov     bx,CP_PatStart          ; Get start of patterm
        add     bx,CP_yStart            ; Index into Y
        inc     CP_yStart               ; Index to next Y line
        and     CP_yStart,7             ; Mod to 8 line pattern
        mov     dl,ss:[bx]              ; Get the pattern line
        mov     bx,CP_xStart            ; Get Back || Fore Colors
        xor     bh,bl
HypLoop:
        rol     dl,1
        sbb     al,al
        and     al,bh
        xor     al,bl
        stosb
        loop    HypLoop
HypExit:
GetLEN  MMB8HpyerExpandLoop
;
;
MMBLastByteHandler:
	mov	ah,es:[di]		;get destination byte
	and	ax,DstLastByteMask	;
	or	al,ah			;now AL has the completed byte
	stosb				;now we've done the last byte
GetLEN	MMBLastByteHandler
;
;
if      0

MB4SetupPixelLoop:
        mov     cx,xExt                 ;get xExt as pixel loop counter
	mov	dh,byte ptr NibbleMask	;get starting nibble mask for line
GetLEN	MB4SetupPixelLoop
;
;
MB4MaskandStore:
	and	al,dh			;mask the correct nibble in brush
	mov	ah,es:[di]		;get destination byte
	not	dh			;alternate the nibble mask (which also
					;gives us a protect mask for dest)
	and	ah,dh			;protect other nibble
	or	al,ah			;now AL has pixel set
	mov	es:[di],al		;save the pixel
	or	dh,dh			;did we just do last nibble in byte?
	js	MB4MaSExit		;nope, no need to increment
	inc	di			;bump to next byte
;
MB4MaSExit:
GetLEN	MB4MaskandStore

endif

;
;
subttl		Mono Memory Brush Handler
page +
;
cProc		MonoMemoryBrush,<NEAR,PUBLIC>
;
cBegin
;
;Upon entry to the loop, DS:SI will point at our TempPBrush.
;
	xor	dl,dl			;DL is the "go forward" flag
	mov	LineLoopStartAddr,di	;save start of loop
	Compile MBStartLoop
;
;-----
	test	BoardBltFlags,PatternPresent
	jz	no_pattern_load
	cCall	BrushFetch		;compile the brush fetch code
no_pattern_load:
;-----
;
;Perform the Rop for the first byte:
;
	cCall	CompileRop		;go get the Rop
	Compile MMBFirstByteHandler
;
;Check whether there's an inner loop:
;
	mov	cx,InnerLoopCount	;any bytes in inner loop?
	jcxz	MMBCompileLastByte	;nope, go see if there's a last byte
;
;We can special case the inner loop for the BrushReplace Rop (F0H):
;
        Compile MBFetchInnerLoopCount
        cmp     off_Rop,42h             ; If the rop is blackness (0x00)
        jz      MBFastBlack            ;    then treat as solid brush
        cmp     off_Rop,62h             ; If the rop is whiteness (0xFF)
        jz      MBFastWhite            ;    then treat as solid brush
	cmp	off_Rop,21h		;is it brush replace?
	jne	MMBCompileSlowInnerLoop ;nope, best do it the slow way!
	Compile MMBFastInnerLoop
	jmp	short MMBCompileLastByte;continue
;
MBFastBlack:
        Compile MMBFastBlack
        jmp     short MMBCompileLastByte

MBFastWhite:
        Compile MMBFastWhite
        jmp     short MMBCompileLastByte

public	MMBCompileSlowInnerLoop
MMBCompileSlowInnerLoop:
;
;We couldn't special case the inner loop.  We need to call the Rop Handler
;and do a store and loop:
;
	push	di			;save start of pixel loop
	cCall	CompileRop		;
;
;Store the finished byte:
;
	mov	al,0aah 			;this is STOSB
	stosb					;
;
;Perform a pixel loop maneuver:
;
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;restore start of pixel loop
	sub	ax,di				;get displacement
	dec	ax				;
	stosb					;
;
public	MMBCompileLastByte
MMBCompileLastByte:
;
;See if there is indeed a last byte:
;
	mov	cx,DstLastByteMask		;any last byte to handle?
	jcxz	MMBCompileEndofLine		;nope, go do next line
	cCall	CompileRop
	Compile MMBLastByteHandler
;
public	MMBCompileEndofLine
MMBCompileEndofLine:
;
;Do the line looping logic:
;
	cCall	EndLineLoopLogic		;
;
MMBExit:
cEnd
;
;
if      0


subttl		Colour Memory Brush Handler for 4 Plane Boards
page +
cProc		MemoryBrush_4,<NEAR,PUBLIC>
;
cBegin
;
;Upon entry to the loop, DS:SI will point at our TempPBrush.
;

	xor	dl,dl			;DL is the "go forward" flag
	mov	LineLoopStartAddr,di	;save start of loop
	Compile MBStartLoop

;-----
	test	BoardBltFlags,PatternPresent
	jz	no_pattern_load4
	cCall	BrushFetch		;compile the brush fetch code
no_pattern_load4:
;-----

	Compile MB4SetupPixelLoop
	push	di			;save start of pixel loop
;
;The Rop compile does the colour convert for us and puts the result in AL:
;
	cCall	CompileRop		;
	Compile MB4MaskandStore
;
;Perform a pixel loop maneuver:
;
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;restore start of pixel loop
	sub	ax,di				;get displacement
	dec	ax				;
	stosb					;
;
public	MB4CompileEndofLine
MB4CompileEndofLine:
;
;Do the line looping logic:
;
	cCall	EndLineLoopLogic		;
;
MB4Exit:
cEnd
;
endif

;
subttl		Colour Memory Brush Handler for 8 Plane Boards
page +
cProc		MemoryBrush_8,<NEAR,PUBLIC>
;
cBegin
;
;Upon entry to the loop, DS:SI will point at our TempPBrush.
;
	xor	dl,dl			;DL is the "go forward" flag
	mov	LineLoopStartAddr,di	;save start of loop

	Compile MBStartLoop
	Compile MB8SetupPixelLoop

        cmp     off_Rop,42h             ; If the rop is blackness (0x00)
        jz      MB8FastBlack            ;    then treat as solid brush
        cmp     off_Rop,62h             ; If the rop is whiteness (0xFF)
        jz      MB8FastWhite            ;    then treat as solid brush
        cmp     off_Rop,21h             ; If the rop is not replace (0xF0)
        jnz     MB8CompileSlowInnerLoop ;    then no fast inner loop
        cmp     BrushStyle,0            ; If the brush is a solid color
        jz      MB8FastSolidLoop        ;    then do the fast inner loop
        cmp     BrushStyle,-1           ; If the brush is not hyper
        jnz     MB8CompileSlowInnerLoop ;    then no fast inner loop
        Compile MMB8HpyerExpandLoop     ; Else do the hyper expand loop
        jmp     short MB8CompileEndofLine

MB8FastSolidLoop:
        cCall   BrushFetch              ;compile the brush fetch code
        Compile MMBFastInnerLoop
        jmp     short MB8CompileEndofLine

MB8FastBlack:
        Compile MMBFastBlack
        jmp     short MB8CompileEndofLine

MB8FastWhite:
        Compile MMBFastWhite
        jmp     short MB8CompileEndofLine

;
MB8CompileSlowInnerLoop:
        cCall   BrushFetch              ;compile the brush fetch code
	push	di			;save start of pixel loop
;
;The Rop compile does the colour convert for us and puts the result in AL:
;
	cCall	CompileRop		;
;
;Store the finished byte:
;
	mov	al,0aah 			;this is STOSB
	stosb					;
;
;Perform a pixel loop maneuver:
;
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;restore pixel loop start
	sub	ax,di				;get displacement
	dec	ax				;
	stosb					;
;
public	MB8CompileEndofLine
MB8CompileEndofLine:
;
;Do the line looping logic:
;
	cCall	EndLineLoopLogic		;
;
MB8Exit:
cEnd
;
;
sEnd		Code
end
