;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: STRMEM1.ASM                                                     ;
;                                                                        ;
;  This module contains functions associated with StrBLT and monochrome  ;
;  memory bitmaps. The following routines are defined here:              ;
;                                                                        ;
;  StrMemDummy() - Dummy process to setup stack frame                    ;
;  DrawRect_1()  - Rectangle draw routines                               ;
;  StrMem_1()    - String drawing process                                ;
;                                                                        ;
;------------------------------------------------------------------------;
; 09/26/88   Original Version Written                      J.G.Littleton ;
; 04/02/91   Fixed color value for monochrome usage .............. mda   ;
; 04/10/91 - Fix for zero width fonts - J.ORT                            ;
;  01/27/92   Src prefetch potential UAE                             JGL ;
;------------------------------------------------------------------------;
break_wdeb386   equ     0
page            ,132
title           StrBLT routines for Mono Memory Bitmaps
.286c
;
.xlist
include         debug.INC
include         CMACROS.INC
.list
;
subttl          Code Area -- Externals etc.
page +
sBegin          Code
assumes         cs,Code
assumes         ds,nothing              ;we don't care if DS --> Data or not
;
subttl          StrMem Dummy Proc
page +
cProc           StrMemDummy,<FAR>
;
include         STRMEM.INC                      ;contains stack definitions

cBegin          <nogen>
;
;This routine exists so that we set up a stack frame which is correct for
;our common StrMem stack frame.  It's never called but allows us to make
;near calls to StrMem routines.
;
cEnd            <nogen>
;
;
subttl          General Purpose Rectangle Drawing Routine for Mono Bitmaps
page +
cProc           DrawRect_1,<NEAR,PUBLIC>
;
cBegin
;
;Entry:
;       SS:DI --> a RECT data structure.
;
        push    DstScanlinesLeftInSeg   ;save this over call
        mov     cx,ss:[di]              ;get the starting X-coordinate in CX
        mov     dx,ss:[di+2]            ;get the starting Y-coordinate in DX
        mov     ax,ss:[di+6]            ;get the ending Y-coordinate + 1 in AX
        sub     ax,dx                   ;now AX has the yExt
        mov     di,ss:[di+4]            ;get the ending X-coordinate + 1 in DI
        sub     di,cx                   ;now DI has the xExt
        push    ax                      ;save this for loop counter
;
;Find the starting X byte and bit offsets for DstxOrg.
;
;At this point:
;       CX has the DstxOrg of rect.
;       DI has the xExt of rect.
;
        mov     ax,cx                   ;get this for bit offset calc
        mov     dx,ax                   ;get this for inner loop struff
        shr     ax,3                    ;now AX has the byte offset of DstxOrg
        mov     DstxOrgByteOffset,ax    ;
        and     cx,07h                  ;and CL has the bit offset of DstxOrg
        mov     DstxOrgBitOffset,cl     ;
;
;Calculate the number of bits that we're going to draw in the first byte for
;inner loop determination:
;
        mov     si,8                    ;
        sub     si,cx                   ;now SI has nbr of bits that we draw
                                        ;in first byte
;
;Now, obtain the first byte mask:
;
        mov     bl,0ffh                 ;
        shr     bl,cl                   ;now BL has the first byte mask
        mov     bh,bl                   ;
        not     bh                      ;get it's inverse as a protect mask
        mov     DstFirstByteMask,bx     ;and save it
;
;We must now determine how many bytes there are in the inner loop (e.g. pixels
;that don't fall in the first or last bytes).  We must also determine the
;last byte mask and whether or not there is a last byte or inner loop.
;
;At this point:
;       DX contains DstxOrg.
;       SI has the number of significant pixels in the first byte.
;
;Now, get the number of bits into the last byte of the ending X-coordinate:
;
        add     dx,di                   ;get ending X-coordinate + 1
        and     dx,07h                  ;get nbr significant bits in last byte
;
;Determine the last byte mask:
;
        mov     cl,8                    ;get a shift factor in CL
        sub     cl,dl                   ;
        mov     al,0ffh                 ;
        shl     al,cl                   ;now AL has the ending X's bit mask
        mov     ah,al                   ;get its inverse for a protect mask
        not     ah                      ;
        mov     DstLastByteMask,ax      ;and save it
;
;Determine whether there's a last byte:
;
        mov     cx,di                   ;
        sub     cx,si                   ;subtract off nbr of pixels in 1st byte
        ja      DR1LastBytePresent      ;if positive, there's a last byte
;
;The subtraction of (xExt - Nbr of pixels in first byte) generated a number <=0.
;This means that there's no inner loop or last byte to process in the loop.
;Because of this, we must now obtain the last byte mask in order to AND it
;with the first byte mask to form a mask which will only encompass those
;pixels within the byte which are involved in the BLT (AL has the last byte
;mask):
;
        and     al,byte ptr DstFirstByteMask
        mov     ah,al                   ;
        not     ah                      ;get combined protect mask
        mov     DstFirstByteMask,ax     ;and save the new mask
        xor     cx,cx                   ;set inner loop count to 0
        mov     DstLastByteMask,cx      ;indicate no last byte to handle
        jmp     short DR1SaveInnerLoopCount
;
DR1LastBytePresent:
;
;We've determined that there's a last byte to be handled.
;
        sub     cx,dx                   ;now CX has inner loop pixel count
;
;CX is always guaranteed to be a multiple of 8 or 0. If it's 0, there's no
;inner loop, only a first and maybe a last byte. Calculate the number
;of byte in the inner loop by dividing by 8 pixels per byte:
;
        shr     cx,3                    ;get number of bytes in inner loop
;
DR1SaveInnerLoopCount:
        mov     InnerLoopCount,cx       ;
;
DR1SetupLoop:
;
;We're now ready to setup our loop for drawing.
;
        pop     si                      ;get our yExt as a loop counter
        les     di,DstBitmapAddr        ;ES:DI --> starting line of dst bitmap
        mov     bh,BackgroundColour     ;we always draw in this
        shr     bh,1
        sbb     bh,bh
;
public  DR1Loop
DR1Loop:
        push    di                      ;save start of line
        add     di,DstxOrgByteOffset    ;get to byte containing DstxOrg
        mov     dx,DstFirstByteMask     ;
        mov     al,bh                   ;get source colour
        mov     ah,es:[di]              ;get destination byte
        and     ax,dx                   ;mask the source and dest
        or      al,ah                   ;
        stosb                           ;and store the byte
        mov     cx,InnerLoopCount       ;
        jcxz    DR1LoopLastByte         ;if no inner loop, continue
        mov     al,bh                   ;get colour
        rep     stosb                   ;paint the bytes
;
public  DR1LoopLastByte
DR1LoopLastByte:
        mov     dx,DstLastByteMask      ;
        cmp     dx,0
        je      nxt_lin
        mov     al,bh                   ;get source colour
        mov     ah,es:[di]              ;get destination byte
        and     ax,dx                   ;mask the source and dest
        or      al,ah                   ;
        stosb                           ;and store the byte
nxt_lin:
        pop     di                      ;restore pointer to start of line
        add     di,DstBytesPerLine      ;bump to next line
        cmp     DstScanlinesPerSeg,0    ;huge bitmap?
        je      DR1EndofLine            ;nope, continue
        dec     DstScanlinesLeftInSeg   ;do we need to change segments?
        jnz     DR1EndofLine            ;nope, continue
        mov     di,DstScanlinesPerSeg   ;refresh DstScanlinesLeftInSeg
        mov     DstScanlinesLeftInSeg,di;
        mov     di,es                   ;

if      no_hard_inc
        add     di,DstSegmentAdjust
else
        add     di,1000h                ;jump to next 64K segment
endif   ;no_hard_inc

        mov     es,di                   ;
        xor     di,di                   ;now ES:DI --> beginning of next line
;
public  DR1EndofLine
DR1EndofLine:
        dec     si                      ;do a loop maneuver
        jnz     DR1Loop                 ;
;
DR1Exit:
        pop     DstScanlinesLeftInSeg   ;restore saved variable
cEnd
;
;
subttl          String Drawing Process for Monochrome Bitmaps
page +
cProc           StrMem_1,<NEAR,PUBLIC>
;
cBegin
;
;First, get the pointer to our character's data.  The structure of the
;character data on the stack is:
;
;       dw      DstxOrg
;       db      Bit offset of SrcxOrg
;       db      xExt of source (how many pixels we must handle)
;       dw      address of source bitmap offset from start of FontInfo
;

if      break_wdeb386
        int     1
endif

        push    DstFontHeight           ;save line loop counter
        push    DstScanlinesLeftInSeg   ;
        les     di,DstBitmapAddr        ;make ES:DI --> DstyOrg
        mov     si,CompiledStringAddr   ;make SS:SI --> compiled character
        sub     si,6                    ;point to our first character
        mov     CompiledStringAddr,si   ;save pointer to next character
        mov     ax,ss:[si]              ;get the DstxOrg
        mov     cx,ax                   ;get it for starting bit calc
        shr     ax,3                    ;now AX has byte offset of DstxOrg
        add     di,ax                   ;now ES:DI --> start byte of dest
        mov     DstxOrgByteOffset,ax    ;save this in case of a huge bitmap
;
;At this point:
;
;       CX contains the DstxOrg.
;       DS:SI --> our compiled character on the stack.
;       ES:DI --> starting byte in destination bitmap.
;
        and     cl,07h                  ;now CL has bit offset of DstxOrg
        mov     ch,ss:[si+2]            ;now CH has bit offset of SrcxOrg
        mov     bl,ss:[si+3]            ;get nbr of pixels to draw per line
        or      bl,bl
        jnz     SM1HasWidth
        jmp     SM1NextCharacter
SM1HasWidth:
        mov     si,ss:[si+4]            ;get byte offset of SrcxOrg
        mov     ds,seg_lpFontInfo       ;now DS:SI --> our code point
        mov     dx,0808h                ;get nbr of bits left in Src & Dst
        sub     dx,cx                   ;
        mov     bh,ForegroundColour     ;get this for loop
        shr     bh,1
        sbb     bh,bh
;
public  SM1LineLoop
SM1LineLoop:
;
;Setup the first byte of the line, pre-shifting everything into place.
;
        push    bx                      ;save nbr of pixels per line
        push    dx                      ;save first byte in line's counts
        push    di                      ;save --> start byte in line
        push    si                      ;save --> to current line
        mov     al,[si]                 ;get first byte of source
        xchg    cl,ch                   ;get shift factor of SrcxOrg
        shl     al,cl                   ;now source is shifted into position
        mov     ah,es:[di]              ;get first byte of destination
        xchg    cl,ch                   ;get shift factor of DstxOrg
        rol     ah,cl                   ;now destination is rotated into place
;
public  SM1PixelLoop
SM1PixelLoop:
        shl     al,1                    ;get next pixel of source into carry
        jnc     SM1PLBackground         ;if carry not set, it's background
        rol     bh,1                    ;get bit to put into destination
        rcl     ah,1                    ;and put the bit into destination
        jmp     short SM1PLCheckSource  ;continue
;
public  SM1PLBackground
SM1PLBackground:
        rol     ah,1                    ;just advance the destination
;
public  SM1PLCheckSource
SM1PLCheckSource:
        dec     bl                      
        jz      SM1PLCheckDest      
        dec     dh                      ;need we change source bytes?
        jnz     SM1PLCheckDest          ;nope, try the destination
        add     si,SrcFontHeight        ;get to next byte of source
        mov     al,[si]                 ;
        mov     dh,8                    ;reset counter
public  SM1PLCheckDest
SM1PLCheckDest:
        dec     dl                      ;need we change destination bytes?
        jnz     SM1PLCheckEndofLine     ;nope, continue
        xchg    al,ah                   ;get ready to save destination
        stosb                           ;save the byte
        mov     al,ah                   ;get back source byte
        mov     ah,es:[di]              ;get next destination byte
        mov     dl,8                    ;reset counter
;
public  SM1PLCheckEndofLine
SM1PLCheckEndofLine:
	or	bl,bl
	jnz	SM1PixelLoop
        cmp     dl,8                    ;do we have to realign the destination?
        je      SM1HugeBitmapCheck      ;nope, we just finished a dest byte
        xchg    cl,dl                   ;get amount to realign destination
        rol     ah,cl                   ;realign the destination
        mov     es:[di],ah              ;and save modified destination
        mov     cl,dl                   ;restore value in CL
;
public  SM1HugeBitmapCheck
SM1HugeBitmapCheck:
        pop     si                      ;we can restore these here
        pop     di                      ;
        pop     dx                      ;
        pop     bx                      ;
        add     di,DstBytesPerLine      ;bump to next line
        cmp     DstScanlinesPerSeg,0    ;any huge bitmap handling?
        je      SM1EndofLine            ;nope
        dec     DstScanlinesLeftInSeg   ;have we reached end of segment?
        jnz     SM1EndofLine            ;nope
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
public  SM1EndofLine
SM1EndofLine:
        inc     si                      ;now DS:SI --> next line of code point
        dec     DstFontHeight           ;have we finished?
        jnz     SM1LineLoop             ;nope, do next line
;
public  SM1NextCharacter
SM1NextCharacter:
        pop     DstScanlinesLeftInSeg   ;
        pop     DstFontHeight           ;restore saved variable
        dec     CharCount               ;are we done with the string?
        jz      SM1Exit                 ;yep, get out
        jmp     StrMem_1                ;nope, go do next character
;
public  SM1Exit
SM1Exit:
cEnd
;
;
sEnd            Code
end
