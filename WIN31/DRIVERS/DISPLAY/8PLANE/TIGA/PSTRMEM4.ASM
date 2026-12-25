;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: PSTRMEM4.ASM                                                    ;
;                                                                        ;
;  This module contains functions associated with StrBLT and 4 bit per   ;
;  pixel memory bitmaps. The following routines are defined here:        ;
;                                                                        ;
;  StrMemDummy() - Dummy process to setup stack frame                    ;
;  PStrMem_4()    - String drawing process                               ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  04/10/91 - Fix for zero width fonts - J.ORT                           ;
;  06/14/91 - created from strmem4.asm for >64K fonts              J.Ort ;
;  11/12/91 - Font Height now a word                               J.Ort ;
;  01/27/92   Src prefetch potential UAE                             JGL ;
;------------------------------------------------------------------------;
page            ,132
title           StrBLT routines for 4 BPP Memory Bitmaps
.286c
;
.xlist
include         debug.INC
include         CMACROS.INC
.list
;
subttl          Code Area
page +
createSeg       _PLANE4,Plane4Seg,word,public,CODE
sBegin          Plane4Seg
assumes         cs,Plane4Seg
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
;
subttl          PString Drawing Process for 4 Bit Per Pixel Bitmaps
page +
.386
cProc           PStrMem_4,<FAR,PUBLIC>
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
        push    DstFontHeight
        les     di,DstBitmapAddr        ;make ES:DI --> DstyOrg
        mov     si,CompiledStringAddr   ;make SS:SI --> compiled character
        sub     si,8                    ;point to our first character
        mov     CompiledStringAddr,si   ;save pointer to next character
        mov     ax,ss:[si]              ;get the DstxOrg
        mov     bl,0fh                  ;assume we start on the low nibble
        shr     ax,1                    ;get starting byte offset
        mov     DstxOrgByteOffset,ax    ;save this for line loop
        jnc     PSR4GetSourceParams      ;if we start on low nibble, continue
        not     bl                      ;set mask for high nibble
;
public  PSR4GetSourceParams
PSR4GetSourceParams:
;
;At this point:
;       DS:SI --> our compiled character on the stack.
;       ES:DI --> starting line in destination bitmap.
;
        mov     cl,ss:[si+2]            ;now CH has bit offset of SrcxOrg
        mov     dh,ss:[si+3]            ;get nbr of pixels to draw per line
        or      dh,dh
        jz      PSM4NextCharacter
        mov     esi,ss:[si+4]           ;get byte offset of SrcxOrg
        mov     ds,seg_lpFontInfo       ;now DS:SI --> our code point
        mov     dl,08h                  ;get nbr of bits left in Src
        sub     dl,cl                   ;
        mov     bh,ForegroundColour     ;get this for loop
        and     bh,bl                   ;and set it to proper nibble
;
public  PSM4LineLoop
PSM4LineLoop:
;
;Setup the first byte of the line, pre-shifting everything into place.
;
        push    bx                      ;save colour and nibble mask
        push    dx                      ;save first byte in line's count
        push    di                      ;save --> start byte in line
        push    esi                      ;save --> to current line
        mov     ah,[esi]                 ;get first byte of source
        shl     ah,cl                   ;now source is shifted into position
        add     di,DstxOrgByteOffset    ;get to starting X-coordinate in dest
        mov     al,es:[di]              ;get first byte from destination
;
public  PSM4PixelLoop
PSM4PixelLoop:
        not     bl                      ;flip the nibble mask
        shl     ah,1                    ;get next pixel of source into carry
        jnc     PSM4PLCheckEndofByte     ;if carry not set, it's background
        and     al,bl                   ;protect other nibble of dest
        or      al,bh                   ;and combine in nibble of source
;
public  PSM4PLCheckEndofByte
PSM4PLCheckEndofByte:
        ror     bh,4                    ;set colour mask to other nibble
        or      bl,bl                   ;have we just done the high nibble?
        js      PSM4PLCheckSource        ;no, don't store the byte
        stosb                           ;yes, it's time to store
        mov     al,es:[di]              ;and get the next byte from destination
;
public  PSM4PLCheckSource
PSM4PLCheckSource:
	dec	dh
	jz	PSM4HugeBitmapCheck
        dec     dl                      ;need we change source bytes?
        jnz     PSM4PixelLoop		;nope, continue
        push    bx
        xor     ebx,ebx
        mov     bx,SrcFontHeight
        add     esi,ebx                 ;get to next byte of source
        pop     bx
        mov     ah,[esi]                 ;
        mov     dl,8                    ;reset counter
	jmp	PSM4PixelLoop
public  PSM4HugeBitmapCheck
PSM4HugeBitmapCheck:
        pop     esi                      ;we can restore these here
        pop     di                      ;
        pop     dx                      ;
        pop     bx                      ;
        add     di,DstBytesPerLine      ;bump to next line
        cmp     DstScanlinesPerSeg,0    ;any huge bitmap handling?
        je      PSM4EndofLine            ;nope
        dec     DstScanlinesLeftInSeg   ;have we reached end of segment?
        jnz     PSM4EndofLine            ;nope
        mov     di,DstScanlinesPerSeg   ;refresh DstScanlinesLeftInSeg
        mov     DstScanlinesLeftInSeg,di;
        mov     di,es                   ;change segments in dest

if      no_hard_inc
        add     di,DstSegmentAdjust
else
        add     di,1000h                ;
endif   ;no_hard_inc

        mov     es,di                   ;
        xor     di,di                   ;DstXOrg will be added at top
;
public  PSM4EndofLine
PSM4EndofLine:
        inc     esi                      ;now DS:SI --> next line of code point
        dec     DstFontHeight
        jnz     PSM4LineLoop             ;nope, do next line
;
public  PSM4NextCharacter
PSM4NextCharacter:
        pop     DstFontHeight
        pop     DstScanlinesLeftInSeg   ;
        dec     CharCount               ;are we done with the string?
        jz      PSM4Exit                 ;yep, get out
        jmp     PStrMem_4                ;nope, go do next character
;
public  PSM4Exit
PSM4Exit:
        retf                            ;
cEnd            <nogen>
;
;
sEnd            Plane4Seg
end
