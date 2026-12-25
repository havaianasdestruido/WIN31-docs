;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: PSTRMEM8.ASM                                                     ;
;                                                                        ;
;  This module contains functions associated with StrBLT and 8 bit per   ;
;  pixel memory bitmaps. The following routines are defined here:        ;
;                                                                        ;
;  StrMemDummy() - Dummy process to setup stack frame                    ;
;  PStrMem_8()    - String drawing process                                ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  04/10/91 - Fix for zero width fonts - J.ORT                           ;
;  06/14/91 - Created from STRMEM8.ASM for >64K fonts     J.Ort
;  11/12/91 - Font Height changed to a word    -J.Ort
;  01/27/92   Src prefetch potential UAE                             JGL ;
;------------------------------------------------------------------------;
break_wdeb386   equ     0
page            ,132
title           StrBLT routines for 8 BPP Memory Bitmaps
.286c
;
;
.xlist
include         debug.INC
include         CMACROS.INC
.list
;
;
subttl          Code Area
page +
createSeg       _PLANE8,Plane8Seg,word,public,CODE
sBegin          Plane8Seg
assumes         cs,Plane8Seg
assumes         ds,nothing              ;we don't care if DS --> Data or not
;
;
cProc           StrMemDummy,<FAR>
;
;
include         STRMEM.INC                      ;contains stack definitions
;
;
cBegin          <nogen>
;
;This routine exists so that we set up a stack frame which is correct for
;our common StrMem stack frame.  It's never called but allows us to make
;near calls to StrMem routines.
;
cEnd            <nogen>
;
;
;
subttl          String Drawing Process for 8 Bit Per Pixel Bitmaps
page +
.386
cProc           PStrMem_8,<FAR,PUBLIC>
;
cBegin          <nogen>
;
;First, get the pointer to our character's data.  The structure of the
;character data on the stack is:
;
;       dw      DstxOrg
;       db      Bit offset of SrcxOrg
;       db      xExt of source (how many pixels we must handle)
;       dw      address of source bitmap offset from start of FontInfo
;
        push    DstScanlinesLeftInSeg   ;
        les     di,DstBitmapAddr        ;make ES:DI --> DstyOrg
        mov     si,CompiledStringAddr   ;make SS:SI --> compiled character
        sub     si,8                    ;point to our first character
        mov     CompiledStringAddr,si   ;save pointer to next character
        mov     ax,ss:[si]              ;get the DstxOrg
        add     di,ax                   ;now ES:DI --> start byte of dest
        mov     DstxOrgByteOffset,ax    ;save this in case of a huge bitmap
;
;At this point:
;       DS:SI --> our compiled character on the stack.
;       ES:DI --> starting byte in destination bitmap.
;
        mov     cl,ss:[si+2]            ;now CH has bit offset of SrcxOrg
        mov     dh,ss:[si+3]            ;get nbr of pixels to draw per line
        or      dh,dh
        jz      PSM8NextCharacter

        mov     esi,ss:[si+4]           ;get byte offset of SrcxOrg
        mov     ds,seg_lpFontInfo       ;now DS:SI --> our code point
        mov     dl,08h                  ;get nbr of bits left in Src
        sub     dl,cl                   ;
        mov     bx,DstFontHeight
        mov     al,ForegroundColour     ;get this for loop
;
public  PSM8LineLoop
PSM8LineLoop:
;
;Setup the first byte of the line, pre-shifting everything into place.
;
        push    dx                      ;save first byte in line's count
        push    di                      ;save --> start byte in line
        push    esi                     ;save --> to current line
        mov     ah,[esi]                ;get first byte of source
        shl     ah,cl                   ;now source is shifted into position
public  PSM8PixelLoop
PSM8PixelLoop:
        shl     ah,1                    ;get next pixel of source into carry
        jnc     PSM8PLBackground        ;if carry not set, it's background
        stosb                           ;it's foreground, put in colour
        jmp     short PSM8PLCheckSource  ;continue
PSM8PLBackground:
        inc     di                      ;don't paint the pixel
PSM8PLCheckSource:
	dec	dh			;q: pixels left?
	jz	PSM8NextLine		;n: next line
        dec     dl                      ;q: mono src byte still valid?
        jnz     PSM8PixelLoop     	;y: continue
        push    bx			;n: read 8 more src bits
        xor     ebx,ebx
        mov     bx,SrcFontHeight
        add     esi,ebx                 ;get to next byte of source
        pop     bx
        mov     ah,[esi]                
        mov     dl,8                    ;reset counter
	jmp	PSM8PixelLoop
PSM8NextLine:
        pop     esi                      ;we can restore these here
        pop     di                      ;
        pop     dx                      ;
        add     di,DstBytesPerLine      ;bump to next line
        cmp     DstScanlinesPerSeg,0    ;any huge bitmap handling?
        je      PSM8EndofLine            ;nope
        dec     DstScanlinesLeftInSeg   ;have we reached end of segment?
        jnz     PSM8EndofLine            ;nope
        mov     di,DstScanlinesPerSeg   ;refresh DstScanlinesLeftInSeg
        mov     DstScanlinesLeftInSeg,di;
        mov     di,es                   ;change segments in dest

if      no_hard_inc
        add     di,DstSegmentAdjust
else
        add     di,1000h                ;
endif   ;no_hard_inc

        mov     es,di                   ;
        mov     di,DstxOrgByteOffset    ;now ES:DI --> next line
;
public  PSM8EndofLine
PSM8EndofLine:
        inc     esi                      ;now DS:SI --> next line of code point
        dec     bx                      ;have we finished?
        jnz     PSM8LineLoop             ;nope, do next line
;
public  PSM8NextCharacter
PSM8NextCharacter:
        pop     DstScanlinesLeftInSeg   ;
        dec     CharCount               ;are we done with the string?
        jz      PSM8Exit                 ;yep, get out
        jmp     PStrMem_8                ;nope, go do next character
;
public  PSM8Exit
PSM8Exit:
        retf                            ;
cEnd            <nogen>
;
;
sEnd            Plane8Seg
end
