;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: STRMEM8.ASM                                                     ;
;                                                                        ;
;  This module contains functions associated with StrBLT and 8 bit per   ;
;  pixel memory bitmaps. The following routines are defined here:        ;
;                                                                        ;
;  StrMemDummy() - Dummy process to setup stack frame                    ;
;  DrawRect_8()  - Rectangle draw routines                               ;
;  StrMem_8()    - String drawing process                                ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  04/10/91 - Fix for zero width fonts - J.ORT                           ;
;  11/12/91 - Font Height Changed to a word     -J.Ort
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
subttl          General Purpose Rectangle Drawing Routine for 8 BPP Bitmaps
page +
cProc           DrawRect_8,<FAR,PUBLIC>
;
cBegin          <nogen>
;
;Entry:
;       SS:DI --> a RECT data structure.
;
if      break_wdeb386
        int     1
endif
        
        push    DstScanlinesLeftInSeg   ;save this over call
        mov     cx,ss:[di]              ;get the starting X-coordinate in CX
        mov     DstxOrgByteOffset,cx    ;save this in case of huge bitmap
        mov     dx,ss:[di+2]            ;get the starting Y-coordinate in DX
        mov     bx,ss:[di+4]            ;get the ending X-coordinate + 1 in BX
        mov     si,ss:[di+6]            ;get the ending Y-coordinate + 1 in SI
        sub     si,dx                   ;now SI has the yExt
        sub     bx,cx                   ;now BX has the xExt
        mov     dx,DstBytesPerLine      ;get line-to-line increment
        sub     dx,bx                   ;
;
;At this point:
;       BX has the xExt of rect.
;       CX has the DstxOrgByteOffset.
;       DX contains the line to line increment.
;       DI has the DstxOrg of rect.
;       SI has the line loop counter.
;
        les     di,DstBitmapAddr        ;ES:DI --> starting line of dest bitmap
        add     di,cx                   ;ES:DI --> starting X in dest bitmap
        mov     al,BackgroundColour     ;we always draw in this
;
public  DR8Loop
DR8Loop:
        mov     cx,bx                   ;get nbr of bytes to move
        rep     stosb                   ;paint the line
        add     di,dx                   ;bump to next line
        cmp     DstScanlinesPerSeg,0    ;huge bitmap?
        je      DR8EndLoop              ;nope, continue
        dec     DstScanlinesLeftInSeg   ;need to change segments?
        jnz     DR8EndLoop              ;nope, continue
        mov     di,DstScanlinesPerSeg   ;refresh ScanlinesLeftInSeg
        mov     DstScanlinesLeftInSeg,di;
        mov     di,es                   ;bump to next segment

if      no_hard_inc
        add     di,DstSegmentAdjust
else
        add     di,1000h                ;
endif   ;no_hard_inc

        mov     es,di                   ;
        mov     di,DstxOrgByteOffset    ;now ES:DI --> start of next line
;
public  DR8EndLoop
DR8EndLoop:
        dec     si                      ;do a loop maneuver
        jnz     DR8Loop                 ;
;
DR8Exit:
        pop     DstScanlinesLeftInSeg   ;restore saved variable
        retf                            ;
cEnd            <nogen>
;
;
subttl          String Drawing Process for 8 Bit Per Pixel Bitmaps
page +
cProc           StrMem_8,<FAR,PUBLIC>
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
        sub     si,6                    ;point to our first character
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
        jz      SM8NextCharacter

        mov     si,ss:[si+4]            ;get byte offset of SrcxOrg
        mov     ds,seg_lpFontInfo       ;now DS:SI --> our code point
        mov     dl,08h                  ;get nbr of bits left in Src
        sub     dl,cl                   ;
        mov     bx,DstFontHeight
        mov     al,ForegroundColour     ;get this for loop
;
public  SM8LineLoop
SM8LineLoop:
;
;Setup the first byte of the line, pre-shifting everything into place.
;
        push    dx                      ;save first byte in line's count
        push    di                      ;save --> start byte in line
        push    si                      ;save --> to current line
        mov     ah,[si]                 ;get first byte of source
        shl     ah,cl                   ;now source is shifted into position
;
public  SM8PixelLoop
SM8PixelLoop:
        shl     ah,1                    ;get next pixel of source into carry
        jnc     SM8PLBackground         ;if carry not set, it's background
        stosb                           ;it's foreground, put in colour
        jmp     short SM8PLCheckSource  ;continue
;
public  SM8PLBackground
SM8PLBackground:
        inc     di                      ;don't paint the pixel
;
public  SM8PLCheckSource
SM8PLCheckSource:
	dec	dh
	jz	SM8HugeBitmapCheck
        dec     dl                      ;need we change source bytes?
        jnz     SM8PixelLoop     	;nope, continue
;
        add     si,SrcFontHeight        ;get to next byte of source
        mov     ah,[si]                 ;
        mov     dl,8                    ;reset counter
	jmp	SM8PixelLoop
public  SM8HugeBitmapCheck
SM8HugeBitmapCheck:
        pop     si                      ;we can restore these here
        pop     di                      ;
        pop     dx                      ;
        add     di,DstBytesPerLine      ;bump to next line
        cmp     DstScanlinesPerSeg,0    ;any huge bitmap handling?
        je      SM8EndofLine            ;nope
        dec     DstScanlinesLeftInSeg   ;have we reached end of segment?
        jnz     SM8EndofLine            ;nope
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
public  SM8EndofLine
SM8EndofLine:
        inc     si                      ;now DS:SI --> next line of code point
        dec     bx                      ;have we finished?
        jnz     SM8LineLoop             ;nope, do next line
;
public  SM8NextCharacter
SM8NextCharacter:
        pop     DstScanlinesLeftInSeg   ;
        dec     CharCount               ;are we done with the string?
        jz      SM8Exit                 ;yep, get out
        jmp     StrMem_8                ;nope, go do next character
;
public  SM8Exit
SM8Exit:
        retf                            ;
cEnd            <nogen>
;
;
sEnd            Plane8Seg
end
