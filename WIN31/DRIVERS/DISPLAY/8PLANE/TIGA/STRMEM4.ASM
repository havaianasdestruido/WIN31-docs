;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: STRMEM4.ASM                                                     ;
;                                                                        ;
;  This module contains functions associated with StrBLT and 4 bit per   ;
;  pixel memory bitmaps. The following routines are defined here:        ;
;                                                                        ;
;  StrMemDummy() - Dummy process to setup stack frame                    ;
;  DrawRect_4()  - Rectangle draw routines                               ;
;  StrMem_4()    - String drawing process                                ;
;------------------------------------------------------------------------;
;  09/15/89 - Added header                                               ;
;  04/10/91 - Fix for zero width fonts - J.ORT                           ;
;  09/10/91 - Fixed DrawRect_4 adjust for huge bitmaps ............. GBS ;
;  11/12/91 - Font Height Changed to a word     -J.Ort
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
subttl          General Purpose Rectangle Drawing Routine for 4 BPP Bitmaps
page +
cProc           DrawRect_4,<FAR,PUBLIC>
;
cBegin          <nogen>
;
;Entry:
;       SS:DI --> a RECT data structure.
;
        push    DstScanlinesLeftInSeg   ;save this over call
        mov     ax,ss:[di]              ;get the starting X-coordinate in AX
        mov     dx,ax                   ;get this for line increment calculation
        mov     cx,ax                   ;get this for nibble masks etc.
;
;Calculate the byte offset containing DstxOrg.
;
        shr     ax,1                    ;get starting byte offset from line
        mov     DstxOrgByteOffset,ax    ;save this for loop
;
;Next, calculate the nibble offset into the byte of the
;starting X-coordinate.  If we start on a byte boundry, we can combine the
;first byte into the inner loop.
;
        xor     si,si                   ;assume we can combine the first byte
        xor     ax,ax                   ;into the inner loop
        and     cx,01h                  ;get nibble offset into byte of DstxOrg
                                        ;(result will be 0 or 1)
        jcxz    DR4SaveMask             ;if we start on a byte boundry, continue
        mov     ax,0ff0h                ;set first byte mask
        inc     si                      ;only 1 pixel in the first byte
;
DR4SaveMask:
        mov     DstFirstByteMask,ax     ;
;
;Now it's time to get the last byte mask.
;
;At this point:
;       DX contains the DstxOrg.
;       SI contains the number of pixels in the first byte.
;
        mov     cx,ss:[di+4]            ;get the ending X-coordinate + 1 in CX
        sub     cx,ss:[di]              ;now CX contains the xExt
        add     dx,cx                   ;get ending X-coordinate + 1
        and     dx,01h                  ;get nbr of pixels into last byte
                                        ;of ending X-coordinate
;
;If DX=0, it means that there's 2 pixels in the last byte.  If DX = 1, there's
;one pixel in the last byte.  If there are 2 pixels in the last byte, we
;combine the last byte into the inner loop.
;
        mov     bx,dx                   ;assume 2 pixels in the last byte
        jz      DR4SaveLastByteMask     ;there are 2 pixels in the last byte
        mov     bx,0f00fh               ;there's only 1 pixel in the last byte
;
DR4SaveLastByteMask:
        mov     DstLastByteMask,bx      ;save the masks
;
;It is possible that there's only a first byte.  Determine whether this
;is the case or whether there's a last byte and/or inner loop.
;
;At this point:
;       CX contains the xExt.
;       SI contains the number of pixels in the first byte.
;
        sub     cx,si                   ;subtract off nbr of pixels in 1st byte
        ja      DR4LastBytePresent      ;if positive, there's a last byte
;
DR4OnlyFirstByte:
;
;The subtraction of (xExt - Nbr of pixels in first byte) generated a number <=0.
;This means that there's no inner loop or last byte to process in the loop.  We
;therefore need to create a hybrid FirstByteMask by ANDing the first byte mask
;with the last byte mask (which is currently in BL):
;
        and     bl,byte ptr DstFirstByteMask
        mov     bh,bl                   ;
        not     bh                      ;make a combined protect mask
        mov     DstFirstByteMask,bx     ;save the combined masks
        xor     cx,cx                   ;set inner loop count to 0 (see below)
        mov     DstLastByteMask,cx      ;indicate no last byte handling
        jmp     short DR4CalcInnerLoopCount
;
DR4LastBytePresent:
;
;At this point:
;       DX contains 0 if there is we've combined the last byte into the inner
;       loop or 1 if we need to handle the last byte separately.
;
        sub     cx,dx                   ;now CX has inner loop pixel count
;
public  DR4CalcInnerLoopCount
DR4CalcInnerLoopCount:
;
;At this point, CX will contain the number of pixels left over after doing
;the first and last bytes.  This is guaranteed to be a multiple of 2 or 0.
;Calculate the number of bytes in our inner loop by dividing by 2:
;
        shr     cx,1                    ;get nbr of bytes in inner loop
        mov     bx,cx                   ;save inner loop count for loop
;
public  DR4GetLineLoopCount
DR4GetLineLoopCount:
        mov     si,ss:[di+6]            ;get the ending Y-coordinate + 1 in SI
        sub     si,ss:[di+2]            ;now SI has the yExt
        les     di,DstBitmapAddr        ;ES:DI --> starting line of dest bitmap
        mov     dl,BackgroundColour     ;we always draw in this
;
public  DR4Loop
DR4Loop:
;
;At this point:
;       BX contains the inner loop count.
;       DL contains the background colour.
;       SI has the line loop counter.
;       ES:DI --> destination bitmap.
;
        push    di                      ;save pointer to start of line
        add     di,DstxOrgByteOffset    ;
;
public  DR4FirstByte
DR4FirstByte:
        mov     cx,DstFirstByteMask     ;
        jcxz    DR4InnerLoop            ;no first byte, continue
        mov     al,dl                   ;get background colour
        mov     ah,es:[di]              ;get destination byte
        and     ax,cx                   ;perform the masking
        or      al,ah                   ;now AL has the completed byte
        stosb                           ;now we've done the first byte
;
DR4InnerLoop:
        mov     cx,bx                   ;
        jcxz    DR4LastByte             ;if no inner loop, continue
        mov     al,dl                   ;get the colour
        rep     stosb                   ;do the inner loop
;
public  DR4LastByte
DR4LastByte:
        mov     cx,DstLastByteMask      ;
        jcxz    DR4EndofLine            ;if no last byte, continue
        mov     al,dl                   ;get background colour
        mov     ah,es:[di]              ;get destination byte
        and     ax,cx                   ;perform the masking
        or      al,ah                   ;now AL has the completed byte
        stosb                           ;now we've done the last byte
;
public  DR4EndofLine
DR4EndofLine:
        pop     di                      ;restore saved start of current line
        add     di,DstBytesPerLine      ;Freds Forgotten Increment
        cmp     DstScanlinesPerSeg,0    ;huge bitmap?
        je      DR4EndLoop              ;nope, continue
        dec     DstScanlinesLeftInSeg   ;need to change segments?
        jnz     DR4EndLoop              ;nope, continue
        mov     di,DstScanlinesPerSeg   ;refresh ScanlinesLeftInSeg
        mov     DstScanlinesLeftInSeg,di;
        mov     di,es                   ;bump to next segment

if      no_hard_inc
        add     di,DstSegmentAdjust
else
        add     di,1000h                ;
endif   ;no_hard_inc

        mov     es,di                   ;
        xor     di,di                   ;now ES:DI --> start of next line
;
public  DR4EndLoop
DR4EndLoop:
        dec     si                      ;do a loop maneuver
        jnz     DR4Loop                 ;
;
DR4Exit:
        pop     DstScanlinesLeftInSeg   ;restore saved variable
        retf                            ;
cEnd            <nogen>
;
;
subttl          String Drawing Process for 4 Bit Per Pixel Bitmaps
page +
cProc           StrMem_4,<FAR,PUBLIC>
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
        push    DstFontHeight
        push    DstScanlinesLeftInSeg   ;
        les     di,DstBitmapAddr        ;make ES:DI --> DstyOrg
        mov     si,CompiledStringAddr   ;make SS:SI --> compiled character
        sub     si,6                    ;point to our first character
        mov     CompiledStringAddr,si   ;save pointer to next character
        mov     ax,ss:[si]              ;get the DstxOrg
        mov     bl,0fh                  ;assume we start on the low nibble
        shr     ax,1                    ;get starting byte offset
        mov     DstxOrgByteOffset,ax    ;save this for line loop
        jnc     SR4GetSourceParams      ;if we start on low nibble, continue
        not     bl                      ;set mask for high nibble
;
public  SR4GetSourceParams
SR4GetSourceParams:
;
;At this point:
;       DS:SI --> our compiled character on the stack.
;       ES:DI --> starting line in destination bitmap.
;
        mov     cl,ss:[si+2]            ;now CH has bit offset of SrcxOrg
        mov     dh,ss:[si+3]            ;get nbr of pixels to draw per line
        or      dh,dh
        jz      SM4NextCharacter
        mov     si,ss:[si+4]            ;get byte offset of SrcxOrg
        mov     ds,seg_lpFontInfo       ;now DS:SI --> our code point
        mov     dl,08h                  ;get nbr of bits left in Src
        sub     dl,cl                   ;
        mov     bh,ForegroundColour     ;get this for loop
        and     bh,bl                   ;and set it to proper nibble
;
public  SM4LineLoop
SM4LineLoop:
;
;Setup the first byte of the line, pre-shifting everything into place.
;
        push    bx                      ;save colour and nibble mask
        push    dx                      ;save first byte in line's count
        push    di                      ;save --> start byte in line
        push    si                      ;save --> to current line
        mov     ah,[si]                 ;get first byte of source
        shl     ah,cl                   ;now source is shifted into position
        add     di,DstxOrgByteOffset    ;get to starting X-coordinate in dest
        mov     al,es:[di]              ;get first byte from destination
;
public  SM4PixelLoop
SM4PixelLoop:
        not     bl                      ;flip the nibble mask
        shl     ah,1                    ;get next pixel of source into carry
        jnc     SM4PLCheckEndofByte     ;if carry not set, it's background
        and     al,bl                   ;protect other nibble of dest
        or      al,bh                   ;and combine in nibble of source
;
public  SM4PLCheckEndofByte
SM4PLCheckEndofByte:
        ror     bh,4                    ;set colour mask to other nibble
        or      bl,bl                   ;have we just done the high nibble?
        js      SM4PLCheckSource        ;no, don't store the byte
        stosb                           ;yes, it's time to store
        mov     al,es:[di]              ;and get the next byte from destination
;
public  SM4PLCheckSource
SM4PLCheckSource:
	dec	dh
	jz	SM4HugeBitmapCheck
        dec     dl                      ;need we change source bytes?
        jnz     SM4PixelLoop     	;nope, continue
        add     si,SrcFontHeight        ;get to next byte of source
        mov     ah,[si]                 ;
        mov     dl,8                    ;reset counter
	jmp	SM4PixelLoop
public  SM4HugeBitmapCheck
SM4HugeBitmapCheck:
        pop     si                      ;we can restore these here
        pop     di                      ;
        pop     dx                      ;
        pop     bx                      ;
        add     di,DstBytesPerLine      ;bump to next line
        cmp     DstScanlinesPerSeg,0    ;any huge bitmap handling?
        je      SM4EndofLine            ;nope
        dec     DstScanlinesLeftInSeg   ;have we reached end of segment?
        jnz     SM4EndofLine            ;nope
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
public  SM4EndofLine
SM4EndofLine:
        inc     si                      ;now DS:SI --> next line of code point
        dec     DstFontHeight
        jnz     SM4LineLoop             ;nope, do next line
;
public  SM4NextCharacter
SM4NextCharacter:
        pop     DstScanlinesLeftInSeg   ;
        pop     DstFontHeight
        dec     CharCount               ;are we done with the string?
        jz      SM4Exit                 ;yep, get out
        jmp     StrMem_4                ;nope, go do next character
;
public  SM4Exit
SM4Exit:
        retf                            ;
cEnd            <nogen>
;
;
sEnd            Plane4Seg
end
