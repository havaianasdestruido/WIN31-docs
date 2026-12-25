;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  This module contains functions associated with bitblt                 ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  BitBLTDummy()    - Dummy process to setup stack frame                 ;
;  ExpandBitmap()   - Expand mono->color memory bitblt dispatcher        ;
;  ExpandBitmap_4() - Compile 4 plane expand bitmap.                     ;
;  ExpandBitmap_8() - Compile 8 plane expand bitmap.                     ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  08/19/91 - Optimizations                                        MAD   ;
;------------------------------------------------------------------------;
fix_patterned	equ	0
page		,132
title		Memory Expand Bitmap
.286c
;
;
.xlist
include         debug.inc
include 	CMACROS.INC
include 	TIGA.INC
include 	BITBLT.MAC
.list
;
;
sBegin		Code
assumes 	cs,Code
assumes 	ds,nothing
;
;
externNP	BrushFetch			;in MEMBLT.ASM
externNP	CompileRop			;in MEMBLT.ASM
externNP	EndLineLoopLogic		;in MEMBLT.ASM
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
subttl		Code Fragments for Expand Bitmap Compilation
page +
EB8SetupPixelLoop:
	push	cx				;save line loop counter
	push	di				;save destination start of line
	push	si				;save source start of line
	GetLEN	EB8SetupPixelLoop
;
;
EBFirstByteCode:
        add     di,DstxOrgByteOffset            ;
        add     si,SrcxOrgByteOffset            ;
	lodsb					;get first byte of source
	mov	cl,byte ptr SrcxOrgBitOffset	;get initial shift factor
	shl	al,cl				;get first bit into place
	mov	dh,8				;this is bits per byte count
	sub	dh,cl				;
        mov     dl,al                           ;get mono byte into DL
	mov	cx,xExt 			;get CX as our pixel loop count
	GetLEN	EBFirstByteCode
;
;
EBExpandSource:
;
;Standard mono to colour conversion.
;
;	1. Put background colour into AH (we assume this).
;	2. Shift left next bit into carry.
;	3. If carry set, jump to end of fragment
;	4. If carry not set, it's foreground, put the foreground colour in AH.
;
if	fix_patterned
        mov     ah,byte ptr ForegroundColour    ;assume colour is background
	shl	dl,1				;get next mono pixel
	jc	EBESExit			;it's background, continue
        mov     ah,byte ptr BackgroundColour    ;it's foreground
else
	mov	ah,byte ptr BackgroundColour	;assume colour is background
	shl	dl,1				;get next mono pixel
	jc	EBESExit			;it's background, continue
	mov	ah,byte ptr ForegroundColour	;it's foreground
endif
;
EBESExit:
	GetLEN	EBExpandSource

if 1
;
;
EBNPFirstByteCode:
        add     di,DstxOrgByteOffset            ;
        add     si,SrcxOrgByteOffset            ;
	lodsb					;get first byte of source
        mov     cl,byte ptr SrcxOrgBitOffset    ;get initial shift factor
	shl	al,cl				;get first bit into place
	mov	dh,8				;this is bits per byte count
	sub	dh,cl				;
	mov	dl,al				;get mono byte into DL
	mov	cx,xExt 			;get CX as our pixel loop count
;       mov     bh,byte ptr BackgroundColour
;       mov     bl,byte ptr ForegroundColour
        GetLEN  EBNPFirstByteCode
;
EBNPFirstByteCodeNS:
        add     di,DstxOrgByteOffset            ;
        add     si,SrcxOrgByteOffset            ;
	lodsb					;get first byte of source
	mov	dh,8				;this is bits per byte count
	mov	dl,al				;get mono byte into DL
	mov	cx,xExt 			;get CX as our pixel loop count
;       mov     bh,byte ptr BackgroundColour
;       mov     bl,byte ptr ForegroundColour
        GetLEN  EBNPFirstByteCodeNS
;
;
EBNPExpandSource:
        shl     dl,1                            ;get next mono pixel
        sbb     ah,ah                           ;AH = 0 - Fore , FF - Back
        and     ah,bh                           ;AH = 0 - Fore , F^B - Back
        xor     ah,bl                           ;AH = F - Fore , B - Back
        GetLEN  EBNPExpandSource

else

EBNPFirstByteCode:
        nop
        GetLEN  EBNPFirstByteCode
;
;
EBNPExpandSource:
        nop
        GetLEN  EBNPExpandSource

endif

;
;
EBLoopLogic:
	dec	dh			;are we at end of source byte?
	jnz	EBLLExit		;nope, continue
	lodsb				;get next source byte
	mov	dl,al			;
	mov	dh,8			;reset byte counter
EBLLExit:
	GetLEN	EBLoopLogic
;
;
subttl          Compile Expand Bitmap
page +
cProc           ExpandBitmap,<NEAR,PUBLIC>
;
cBegin
	xor	dx,dx				;always set forward BLT
	mov	LineLoopStartAddr,di		;
	Compile EB8SetupPixelLoop
	test	BoardBltFlags,PatternPresent	;
        jz      EBNoPattern                     ;
	cCall	BrushFetch			;
	Compile EBFirstByteCode
	push	di				;save start of pixel loop
	Compile EBExpandSource
        jmp     short EB_Common
EBNoPattern:
        cmp     byte ptr SrcxOrgBitOffset,0     ;get initial shift factor
        jnz     StdNoPat
        Compile EBNPFirstByteCodeNS
        jmp     short commonpat
StdNoPat:
        Compile EBNPFirstByteCode
commonpat:
	push	di				;save start of pixel loop
        Compile EBNPExpandSource
EB_Common:
        cCall   CompileRop
;Store the completed destination byte:
	mov	al,0aah 			;this is STOSB
	stosb					;
	Compile EBLoopLogic
	mov	al,0e2h 			;this is LOOP
	stosb					;
	pop	ax				;restore pixel loop start
	sub	ax,di				;get displacement
	dec	ax				;now AL has displacement
	stosb					;
	cCall	EndLineLoopLogic		;
        mov     bh,byte ptr BackgroundColour
        mov     bl,byte ptr ForegroundColour
        xor     bh,bl
cEnd
;
;
sEnd		Code
end
