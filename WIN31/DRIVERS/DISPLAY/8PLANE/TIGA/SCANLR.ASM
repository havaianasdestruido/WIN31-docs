;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1992 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: SCANLR.ASM                                                      ;
;                                                                        ;
;  This module contains functions associated with graphics output.       ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  ScanLR()     - Scan left or right for pixel matches                   ;
;------------------------------------------------------------------------;
;  01/21/92 - Cleanup & bug fix in 8bpp Memory scran Right           MAD ;
;------------------------------------------------------------------------;
.286c
;
.xlist
include  debug.inc
include  gdidefs.inc
include  cmacros.inc
include  tiga.inc
include  externs.inc
.list
;
;Here are some equates which define the required actions for ScanLR:
;
STEP_LEFT       equ     00000010b
STEP_RIGHT      equ     00000000b
FIND_COLOR      equ     00000001b
FIND_NOT_COLOR  equ     00000000b
;
subttl          Address Calculations
page +
createSeg _SCANLR,ScanLRSeg,word,public,CODE
sBegin          ScanLRSeg
assumes         cs,ScanLRSeg
assumes         ds,Data
;

cProc           ScanLR,<FAR,PUBLIC>,<si,di>
;
        parmD   lpDstDev
        parmW   DstxOrg
        parmW   DstyOrg
        parmD   Color
        parmW   Style
;
        localD  LineAddress
        localW  BitmapWidth
        localW  LineStartAddr
        localW  PreShiftAmount
        localB  DstxOrgBitOffset
        localB  BitmapColourFormat
;
cBegin
;
;Entry:
;       AX contains the address of our Data segment.
;
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_scanlr
        int     10h
        pop     ax
endif
        cld                             ;assume scanning right
        lds     si,lpDstDev             ;
        assumes ds,nothing
        mov     cl,ds:[si].bmBitsPixel  ;save the colour format locally
        mov     BitmapColourFormat,cl   ;
        cmp     ds:[si].bmType,0        ;is this a main memory bitmap?
        jz      SLRMemory               ;yes, continue
        jmp     SLRScreen               ;it's for the screen
;
public  SLRMemory
SLRMemory:
;
;Before we dispatch, we must make sure that the X & Y coordinates lie on
;the boundry of the bitmap.
;
        mov     cx,DstxOrg              ;
        mov     ax,ds:[si].bmWidth      ;get width of bitmap
        mov     BitmapWidth,ax          ;(save it)
        cmp     cx,ax                   ;are we OK in X?
        jnc     SLRBadExit              ;nope, better leave
        mov     ax,DstyOrg              ;
        cmp     ax,ds:[si].bmHeight     ;are we OK in Y?
        jc      SLRCalcyAddress         ;yes
;
public  SLRBadExit
SLRBadExit:
        mov     di,8000h                ;return out of bounds error
        jmp     SLRExit                 ;leave
;
SLRCalcyAddress:
;
;Now, let's calculate the address of the scanline that we want.  We
;take into account huge bitmaps of course!
;
;At this point:
;       AX contains the Y-coordinate.
;
        xor     bx,bx                      ;assume this is not a > 64K bitmap
        mov     cx,ds:[si].bmSegmentIndex  ;is this a huge bitmap?
        jcxz    SLRCalcStartLineAddr       ;nope, continue
;
;We have a huge bitmap.  Correct for it:
;
        mov     dx,ds:[si].bmScanSegment   ;Get # scans per segment
;
SLRHugeBitmapSegmentLoop:
        add     bx,cx                   ;add segment-to-segment increment
        sub     ax,dx                   ;if AX becomes negative, we
                                        ;have reached the proper segment
        jge     SLRHugeBitmapSegmentLoop;Not in current segment, try next
        add     ax,dx                   ;AX will now have Y-coordinate
                                        ;within our segment
        sub     bx,cx                   ;and BX will have adder to
                                        ;correct segment
;
public  SLRCalcStartLineAddr
SLRCalcStartLineAddr:
;
;At this point:
;       AX has the scanline offset from correct segment.
;       BX contains the adder, which when added to the bitmap's starting
;               segment, will give the segment containing scanline.
;
        mov     dx,ds:[si].bmWidthBytes     ;get bytes per line in bitmap
        mul     dx                          ;now AX has Y's address in bitmap
        mov     di,word ptr ds:[si].bmBits  ;get start address of bitmap
        add     di,ax                       ;save this for X calc
        mov     ax,word ptr ds:[si].bmBits+2;get starting address of bitmap
        add     ax,bx                       ;bump to proper segment
        mov     seg_LineAddress,ax          ;
;
public  SLRCalcX
SLRCalcX:
;
;At this point:
;       DI contains the address of start of line.
;
        mov     LineStartAddr,di        ;save address of start of line
        mov     ax,DstxOrg              ;
        cmp     BitmapColourFormat,8    ;are we 8 BPP?
        je      SLRAddXOffset           ;yes, we have byte offset of X
        cmp     BitmapColourFormat,1    ;are we monochrome?
        je      SLRCalcXMono            ;yes, continue
        mov     bl,0fh                  ;assume X is even
        shr     ax,1                    ;get byte offset
        jnc     SLRAddXOffset           ;if no carry, nibble mask is OK
        not     bl                      ;set nibble mask to high nibble
        jmp     short SLRAddXOffset     ;
;
SLRCalcXMono:
;
;Our bitmap is monochrome.  The start X location is described by a byte
;offset and a bit offset which we calculate here.
;
        mov     bl,al                   ;get this for bit offset calc
        shr     ax,3                    ;now AX has X byte offset
        and     bl,07h                  ;and BL has the bit offset of X
;
SLRAddXOffset:
        mov     DstxOrgBitOffset,bl     ;save this (undefined for 8 bpp)
                                        ;(this is a nibble mask for 4 bpp)
        add     di,ax                   ;now DI has byte address of start X
        mov     off_LineAddress,di      ;save it
;
;
subttl          Setup the Scan
page +
public  GetScanParams
GetScanParams:
;
;Assuming we're going from left to right, the xExt of the scan is:
;               (BitmapWidth - DstxOrg)
;
        cld                             ;set left <-- right (colour only)
        les     di,LineAddress          ;ES:DI --> starting byte in bitmap
        mov     cx,BitmapWidth          ;
        sub     cx,DstxOrg              ;now CX has left --> right xExt
        mov     si,-1                   ;this is for adding on at end of scan
                                        ;(only applies to colour)
        mov     bx,ScanLRSegOFFSET SLRMLeftShiftLoop
                                        ;assumes we're going left --> right
                                        ;(only applies to mono)
        test    Style,STEP_LEFT         ;do we need to set direction flag?
        jz      GSPCheckForNoxExt       ;nope, we're going left --> right
;
;If we're going left <-- right, the xExt of the scan is:
;               (DstxOrg + 1)
;
        std                             ;set left <-- right (colour only)
        neg     si                      ;this is for adding on at end of scan
        mov     cx,DstxOrg              ;
        inc     cx                      ;now CX has left <-- right xExt
        mov     bx,ScanLRSegOFFSET SLRMRightShift
                                        ;(this only applies to mono)
;
GSPCheckForNoxExt:
        or      cx,cx                   ;
        jnz     GSPGetColour            ;
        jmp     SLRPixelNotFound        ;
;
GSPGetColour:
        mov     al,byte ptr Color       ;get colour to scan for
        cmp     BitmapColourFormat,1    ;is bitmap 1 BPP?
        je      SLRMono                 ;yes
        cmp     BitmapColourFormat,4    ;is bitmap 4 BPP?
        jne     GSPDispatch8            ;nope, it's 8 bpp
        jmp     SLRColour_4             ;yes
;
GSPDispatch8:
        jmp     SLRColour_8             ;it's 8 BPP
;
subttl          ScanLR Mono Search
page +
public  SLRMono
SLRMono:
;
;At this point:
;       SI = -1 if going forward or 1 if going backward.
;
        neg     si                      ;we want it the other way around
        add     cx,07h                  ;get nbr of bytes to handle
        shr     cx,3                    ;now CX is a byte loop counter
        mov     dx,cx                   ;copy loop count for later compare
        cbw                             ;copy colour into AH
        test    Style,FIND_COLOR        ;do we want to find the colour?
        jz      SLRMLoop                ;no, we want to find NOT colour, we're
                                        ;all setup though
        not     ax                      ;now we're setup for finding a colour
;
public  SLRMLoop
SLRMLoop:
        mov     al,ah                   ;refresh AL with search colour
        xor     al,es:[di]              ;is pixel in this byte?
        jnz     SLRMFoundPixel          ;we found it in this byte!
;
SLRMEndLoop:
        add     di,si                   ;bump to next byte
        loop    SLRMLoop                ;try it again
        jmp     short SLRPixelNotFound  ;oops, we didn't find it!
;
public  SLRMFoundPixel
SLRMFoundPixel:
;
;We have found a pixel.  The bitmask in AL contains all the pixels within the
;byte which satisfied the search.  Now we must determine the exact position
;in the byte of the first pixel that satisfied the search.
;
;If the pixel was found in the very first byte that we searched, we must
;shift AL over to put the DstxOrg in the end bit (either bit 7 or bit 0).
;Then, we need to test AL to see if any of the remaining bits are set.  If
;AL becomes 0 after the search, we must jump back into the loop.
;
        mov     PreShiftAmount,0        ;initialize this
        cmp     dx,cx                   ;was the pixel found in very first byte?
        jne     SLRMGetXCoordinate      ;nope, no need to shift and test
        push    cx                      ;save current state of loop counter
        test    Style,STEP_LEFT         ;do we need to pre-shift right?
        jnz     SLRMPreShiftRight       ;yes,
        mov     cl,DstxOrgBitOffset     ;
        shl     al,cl                   ;
        xor     ch,ch                   ;
        mov     PreShiftAmount,cx       ;save nbr of pixels pre-shifted
        jmp     short SLRMTestPixelInByte
;
public  SLRMPreShiftRight
SLRMPreShiftRight:
        mov     ch,DstxOrgBitOffset     ;
        mov     cl,7                    ;
        sub     cl,ch                   ;get nbr of bits to pre-shift right
        shr     al,cl                   ;
        xor     ch,ch                   ;save this negated for corection of
        neg     cx                      ;starting X
        mov     PreShiftAmount,cx       ;
;
SLRMTestPixelInByte:
        pop     cx                      ;restore saved loop counter state
        or      al,al                   ;was pixel found in byte?
        jz      SLRMEndLoop             ;nope, continue the loop
;
SLRMGetXCoordinate:
        sub     di,LineStartAddr        ;now DI has byte address containing it
        shl     di,3                    ;now DI has X of pixel 7 in byte
        add     di,PreShiftAmount       ;now DI is corrected for pre-shift
        jmp     bx                      ;BX has either left or right routine
;
public  SLRMLeftShiftLoop
SLRMLeftShiftLoop:
        shl     al,1                    ;have we found the bit?
        jc      SLRCheckXLimit          ;yes, DI contains the proper value
        inc     di                      ;bump X-coordinate
        jmp     SLRMLeftShiftLoop       ;
;
SLRCheckXLimit:
;
;Since we didn't mask on the right side, it's possible that we found the
;pixel outside of the limits of the search.  Check this out.
;
        cmp     di,BitmapWidth          ;are we within the limits of search?
        jae     SLRPixelNotFound        ;nope, pixel wasn't found
        jmp     SLRExit                 ;yes
;
public  SLRMRightShift
SLRMRightShift:
        add     di,7                    ;set X-coordinate to end of byte
;
SLRMRightShiftLoop:
        shr     al,1                    ;have we found the bit?
        jnc     SLRMRNextPixel          ;not yet
        jmp     SLRExit                 ;yes, DI contains the proper value
;
SLRMRNextPixel:
        dec     di                      ;bump X-coordinate
        jmp     SLRMRightShiftLoop      ;
;
public  SLRPixelNotFound
SLRPixelNotFound:
        mov     di,-1                   ;indicate pixel not found
        jmp     SLRExit                 ;we're done!
;
;
subttl          ScanLR Colour Search on a 4 BPP Bitmap
page +
public  SLRColour_4
SLRColour_4:
;
;At this point:
;       CX has the xExt of search.
;       SI = -1 if going forward or 1 if going backward.
;
        mov     bh,DstxOrgBitOffset     ;get nibble mask
        mov     dx,di                   ;get DX as our current X-coordinate
        sub     dx,LineStartAddr        ;now DX has byte address containing X
        shl     dx,2                    ;now DI has X of low nibble
        or      bl,bl                   ;do we start in high nibble?
        jns     SLR4SetupForLoop        ;nope, we start in the low nibble
        inc     dx                      ;bump the X-coordinate
;
SLR4SetupForLoop:
        neg     si                      ;get step incrment the way we need it
        add     cx,03h                  ;get nbr of bytes to handle
        shr     cx,2                    ;now CX is a byte loop counter
        mov     bl,byte ptr Style       ;get find or not find option
        and     bl,FIND_COLOR           ;mask only this option
        and     al,bh                   ;mask search colour
;
public  SLR4Loop
SLR4Loop:
        mov     ah,es:[di]              ;get destination byte
        and     ah,bh                   ;mask proper nibble
        or      bl,bl                   ;are we searching for NOT colour?
        jz      SLR4NotColour           ;yes
;
public  SLR4Colour
SLR4Colour:
        cmp     al,ah                   ;did we find the colour?
        je      SLR4FoundPixel          ;yes, we're done
        jmp     short SLR4NextPixel     ;nope, better try next pixel
;
public  SLR4NotColour
SLR4NotColour:
        cmp     al,ah                   ;did we find not colour?
        jne     SLR4FoundPixel          ;yes, we're done
;
public  SLR4NextPixel
SLR4NextPixel:
        inc     dx                      ;bump to next X-coordinate
        not     bh                      ;reverse the nibble mask
        ror     al,4                    ;get colour into other nibble
        or      bh,bh                   ;do we want to advance the byte?
        js      SLR4EndofLoop           ;nope, continue
        add     di,si                   ;bump to next byte
;
SLR4EndofLoop:
        loop    SLR4Loop                ;try it again
        jmp     short SLRPixelNotFound  ;oops, we didn't find it!
;
public  SLR4FoundPixel
SLR4FoundPixel:
        mov     di,dx                   ;get pixel's X-coordinate for return
        jmp     short SLRExit           ;and we're done
;
;
subttl          ScanLR Colour Search on an 8 BPP Bitmap
page +
public  SLRColour_8
SLRColour_8:
        test    Style,FIND_COLOR        ;are we to do a REPNE SCASB?
        jnz     SLR8FindColour          ;go do the find
        repe    scasb                   ;
        jcxz    SLRPixelNotFound        ;if we hit 0, pixel wasn't found
        jmp     short SLR8GetPixelX     ;go get the pixel's X-coordinate
;
public  SLR8FindColour
SLR8FindColour:
        repne   scasb                   ;
        jcxz    SLRPixelNotFound        ;if we hit 0, pixel wasn't found
;
public  SLR8GetPixelX
SLR8GetPixelX:
        add     di,si                   ;now DI contains address of pixel
        sub     di,LineStartAddr        ;now DI has pixel's X-coordinate
        jmp     short SLRExit           ;we're done now
;
;
subttl          ScanLR On Screen
page +
public  SLRScreen
SLRScreen:
;
;Entry:
;       AX has the address of the Data segment.
;
        assumes ds,nothing
        mov     ds,ax                   ;make DS --> Data
        assumes ds,Data
        mov     ax,DstyOrg              ;get the Y-coordinate into AX
        cmp     ax,eVRes                ;is Y-coordinate on the device?
        jb      SLRSCheckXCoordinate    ;yes, continue
;
SLRSError:
        jmp     SLRBadExit              ;coordinate is not on screen
;
SLRSCheckXCoordinate:
        mov     bx,DstxOrg              ;get the X-coordinate into BX
        cmp     bx,eHRes                ;is X-coordinate on the device?
        jae     SLRSError               ;nope, give an error
;
;Next, setup the call to the board's ScanLR routine:
;
        push    Style                   ;send the flags
        push    off_Color               ;
        push    DstyOrg                 ;
        push    DstxOrg                 ;
        push    4                       ;send nbr of arguments
        push    ScanLeftRight           ;send command
        cCall   _dm_ret                 ;
        add     sp,12                   ;fix the stack
        mov     di,ax                   ;get this for return
;
public  SLRExit
SLRExit:
        mov     ax,di                   ;get return value into AX
;
ScanLRExit:
        cld                             ;reset direction forward
if      trace_entries
        push    ax
        mov     ax,0e00h+techar_exit
        int     10h
        pop     ax
endif
cEnd
;
;
sEnd    ScanLRSeg
end
