;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: PSTRMEM1.ASM                                                     ;
;                                                                        ;
;  This module contains functions associated with StrBLT and monochrome  ;
;  memory bitmaps. The following routines are defined here:              ;
;                                                                        ;
;  StrMemDummy() - Dummy process to setup stack frame                    ;
;  PStrMem_1()   - Protected mode String drawing process                                ;
;                                                                        ;
;------------------------------------------------------------------------;
; 09/26/88   Original Version Written                      J.G.Littleton ;
; 04/02/91   Fixed color value for monochrome usage                  mda ;
; 04/10/91 - Fix for zero width fonts - J.ORT                            ;
; 06/14/91   Created from STRMEM1.ASM for >64K fonts                JOrt ;
; 01/27/92   Src prefetch potential UAE                              JGL ;
;------------------------------------------------------------------------;
break_wdeb386   equ     0
.286c
;
.xlist
include         debug.INC
include         CMACROS.INC
.list
;
sBegin          Code
assumes         cs,Code
assumes         ds,nothing              
;
;This routine exists so that we set up a stack frame which is correct for
;our common StrMem stack frame.  It's never called but allows us to make
;near calls to StrMem routines.
;
cProc           StrMemDummy,<FAR>
include         STRMEM.INC                      ;contains stack definitions
cBegin          <nogen>
cEnd            <nogen>
;
.386
;------------------------------------------------------------------------;
;  PStrMem_1() -                                                         ;
;                                                                        ;
;  The structure of character data on the stack is:                      ;
;       dw      DstxOrg							 ;
;       db      Bit offset of SrcxOrg					 ;
;       db      xExt of source (how many pixels we must handle)		 ;
;       dw      address of source bitmap offset from start of FontInfo	 ;
;------------------------------------------------------------------------;
cProc   PStrMem_1,<NEAR,PUBLIC>
cBegin
if      break_wdeb386
        int     1
endif
        push    DstFontHeight           ;save line loop counter
        push    DstScanlinesLeftInSeg   ;
        les     di,DstBitmapAddr        ;ES:DI -> DstyOrg
        mov     si,CompiledStringAddr   ;SS:SI -> compiled character
        sub     si,8                    ;point to our first character
        mov     CompiledStringAddr,si   ;save pointer to next character
        mov     ax,ss:[si]              ;get the DstxOrg
        mov     cx,ax                   ;get it for starting bit calc
        shr     ax,3                    ;now AX has byte offset of DstxOrg
        add     di,ax                   ;now ES:DI --> start byte of dest
        mov     DstxOrgByteOffset,ax    ;save this in case of a huge bitmap
;------------------------------------------------------------------------;
;  At this point:
;       CX contains the DstxOrg.
;       DS:SI --> our compiled character on the stack.
;       ES:DI --> starting byte in destination bitmap.
;------------------------------------------------------------------------;
        and     cl,07h                  ;now CL has bit offset of DstxOrg
        mov     ch,ss:[si+2]            ;now CH has bit offset of SrcxOrg
        mov     bl,ss:[si+3]            ;get nbr of pixels to draw per line
        or      bl,bl
        jnz     PSM1HasWidth
        jmp     PSM1NextCharacter
PSM1HasWidth:
        mov     esi,ss:[si+4]           ;get byte offset of SrcxOrg
        mov     ds,seg_lpFontInfo       ;now DS:SI --> our code point
        mov     dx,0808h                
        sub     dx,cx                   ;dh:dl = bits left in Src:Dst
        mov     bh,ForegroundColour     ;get this for loop
        shr     bh,1
        sbb     bh,bh
public  PSM1LineLoop
PSM1LineLoop:
;
;Setup the first byte of the line, pre-shifting everything into place.
;
        push    bx                      ;save nbr of pixels per line
        push    dx                      ;save first byte in line's counts
        push    di                      ;save --> start byte in line
        push    esi                     ;save --> to current line
        mov     al,[esi]                ;get first byte of source
        xchg    cl,ch                   ;get shift factor of SrcxOrg
        shl     al,cl                   ;now source is shifted into position
        mov     ah,es:[di]              ;get first byte of destination
        xchg    cl,ch                   ;get shift factor of DstxOrg
        rol     ah,cl                   ;now destination is rotated into place
public  PSM1PixelLoop
PSM1PixelLoop:
        shl     al,1                    ;get next pixel of source into carry
        jnc     PSM1PLBackground        ;if carry not set, it's background
        rol     bh,1                    ;get bit to put into destination
        rcl     ah,1                    ;and put the bit into destination
        jmp     short PSM1PLCheckSource ;continue
public  PSM1PLBackground
PSM1PLBackground:
        rol     ah,1                    ;just advance the destination
public  PSM1PLCheckSource
PSM1PLCheckSource:
	dec	bl			;TMP-N
	jz	PSM1PLCheckDest		;TMP-N
;
        dec     dh                      ;need we change source bytes?
        jnz     PSM1PLCheckDest         ;nope, try the destination
        push    bx
        xor     ebx,ebx
        mov     bx,SrcFontHeight
        add     esi,ebx                 ;get to next byte of source
        pop     bx
        mov     al,[esi]                
        mov     dh,8                    ;reset counter
public  PSM1PLCheckDest
PSM1PLCheckDest:
        dec     dl                      ;need we change destination bytes?
        jnz     PSM1PLCheckEndofLine    ;nope, continue
        xchg    al,ah                   ;get ready to save destination
        stosb                           ;save the byte
        mov     al,ah                   ;get back source byte
        mov     ah,es:[di]              ;get next destination byte
        mov     dl,8                    ;reset counter
public  PSM1PLCheckEndofLine
PSM1PLCheckEndofLine:
	or	bl,bl
	jnz	PSM1PixelLoop
;TMP       dec     bl                      ;done with line?
;TMP        jnz     PSM1PixelLoop     
        cmp     dl,8                    ;do we have to realign the destination?
        je      PSM1HugeBitmapCheck     ;nope, we just finished a dest byte
        xchg    cl,dl                   ;get amount to realign destination
        rol     ah,cl                   ;realign the destination
        mov     es:[di],ah              ;and save modified destination
        mov     cl,dl                   ;restore value in CL
public  PSM1HugeBitmapCheck
PSM1HugeBitmapCheck:
        pop     esi                      ;we can restore these here
        pop     di                      ;
        pop     dx                      ;
        pop     bx                      ;
        add     di,DstBytesPerLine      ;bump to next line
        cmp     DstScanlinesPerSeg,0    ;any huge bitmap handling?
        je      PSM1EndofLine            ;nope
        dec     DstScanlinesLeftInSeg   ;have we reached end of segment?
        jnz     PSM1EndofLine            ;nope
        mov     di,DstScanlinesPerSeg   ;refresh DstScanlinesLeftInSeg
        mov     DstScanlinesLeftInSeg,di;
        mov     di,es                   ;change segments in dest

if      no_hard_inc
        add     di,DstSegmentAdjust
else
        add     di,1000h                ;
endif   ;no_hard_inc

        mov     es,di                   
        mov     di,DstxOrgByteOffset    ;now ES:DI --> next line
;
public  PSM1EndofLine
PSM1EndofLine:
        inc     esi                     ;now DS:SI --> next line of code point
        dec     DstFontHeight           ;have we finished?
        jnz     PSM1LineLoop            ;nope, do next line
;
public  PSM1NextCharacter
PSM1NextCharacter:
        pop     DstScanlinesLeftInSeg   
        pop     DstFontHeight           ;restore saved variable
        dec     CharCount               ;are we done with the string?
        jz      PSM1Exit                ;yep, get out
        jmp     PStrMem_1               ;nope, go do next character
public  PSM1Exit
PSM1Exit:
cEnd
sEnd            Code
end
