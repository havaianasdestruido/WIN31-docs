page ,132
;******************************************************************************
; IBM Confidential
;
; Copyright IBM Corporation 1990
;
; Module Name: CharWdth
;
; Entry Points: GetCharWidth
;
; Publics: None
;
; Externals: None
;
; Local Routines: None
;
; Programmer: P.R.Hardman
;
; Version: 1.01
;
; Date: 13 February 1990
;
; Change Activity: 1.00 30/3/90 Support for >64K fonts in 386 Protect Mode
;                  1.01 3/4/90 Code segment changed to default (_TEXT).
;            <D33< PRH - 1/6/90  Save/restore 32-bit regs at entry and exit
;           <B011< PRH - 8/7/91  Supports enbolding fonts by adding 2 to each
;                                character width if the font is to be enbolded.
;                                (this is what GDI and the VGA driver do).
;           <B0010 MOH - force CX = in-font count to be positive
;           <PRH-0912  - 12/9/91 Handle characters outside font
;
;******************************************************************************

.286                            ;make 16-bit segments
.xlist
include cmacros.inc
include xmac.inc
include xequ.inc
include xdata.inc
include xgdidefs.inc
.list


sBegin  Data
sEnd    Data

;createSeg   _REAL, rCode, word, public, CODE            <1.01>
sBegin  Code

assumes cs,Code
assumes ds,Data


.386                                    ;allow use of 80386 register set

;******************************************************************************
;
; Routine Name: GetCharWidth
;
; Routine Type: Public
;
; Purpose: This routine fills a word-width table pointed to by lpBuffer with
;          the widths of the characters in lpFontInfo between FirstChar and
;          LastChar. Characters outside the font's range (but within the
;          FirstChar - LastChar range) are given the width of the font default
;          character.
;          If enbolding is required then we add 2 to the width of each
;          character. You might think this should be 1 - but some quirk of
;          Windows (ie the way it actually works!) requires this to be 2!
;
; Variables:
;
; Stack Variables:
;                    sBoldExtra           <B011< Extra pixels to add (0 or 2)
;
; Entry:
;
; Exit:  AX = 1 for success, 0 for failure
;
;******************************************************************************


cProc   GetCharWidth,<FAR,PUBLIC,WIN,PASCAL>  ;<D33< save of SI,DI by macro

        parmD   lpDevice
        parmD   lpBuffer
        parmW   FirstChar
        parmW   LastChar
        parmD   lpFontInfo
        parmD   lpDrawMode
        parmD   lpFontTrans

        localW  sBoldExtra             ;<B011< Number of pixels to add to each
                                       ;<B011< character - 0 for non-bold,
                                       ;<B011< 2 if we must enbolden

cBegin
        winentry                        ;<D33< save 32-bit regs
        assumes ds,Data
;------------------------------------------------------------------------------
; Make sure there is something to do.
; Fonts can only have 256 characters, so we economise on time and space by
; only fetching the low byte of the FirstChar/LastChar parameters.
; Initialise pointers to font and buffer.

        cld                             ;set direction = up
        xor     ax,ax                   ;set bad exit code
        movzx   dx,byte ptr FirstChar   ;get useful byte of FirstChar
        movzx   cx,byte ptr LastChar    ;get useful byte of LastChar

        sub     cx,dx                   ;get the character count
        jl      GCWExit                 ;if negative then signal an error
        inc     cx

;------------------------------------------------------------------------------
; <B011< See if we need to enbolden the font and set sBoldExtra accordingly.
;
; <B011< AX = 0
;

        lfs     si,lpFontInfo           ;get FontInfo pointer


        mov     sBoldExtra, 0           ;<B011< assume no enbolding
        cmp     seg_lpFontTrans,0       ;<B011< if no transform then no bold
        jz      short GCWNoBold         ;<B011<

        les     di,lpFontTrans                 ;<B011<
        cmp     word ptr es:[di].lfWeight,FW_BOLD ;<B011<
        jb      short GCWNoBold                ;<B011< no transform needed
        cmp     word ptr fs:[si].dfWeight,FW_BOLD ;<B011<
        jae     short GCWNoBold                ;<B011< font is already bold
        mov     sBoldExtra, 2                  ;<B011< need to add 2 pixels

GCWNoBold:                                     ;<B011<

        les     di,lpBuffer             ;get output buffer pointer

;------------------------------------------------------------------------------
; See if the font is fixed width or proportional - in the case of fixed width
; fonts we can fill up to the LastChar with the fixed width.
;
; CX = Total Count (LastChar - FirstChar + 1) (1h - 100h)
; DL = FirstChar

GCWCheckFont:
        mov     ax,fs:[si].dfPixWidth   ;is font pixel width non-zero?
        or      ax,ax

;<B011<        jnz     short GCWTableEndFill   ;yes, then go to fill the table

        jz     short GCWProportionalFont  ;<B011< no, its proportional
        add    ax, sBoldExtra             ;<B011< fix up for enbolding
        jmp    GCWTableEndFill            ;<B011< then go to fill the table


;==============================================================================
; It's a proportional font. Get the default character width now - we may need
; it now and/or later.
;
; AX = 0
; CX = Total Count (LastChar - FirstChar + 1) (1h - 100h)
; DL = FirstChar


GCWProportionalFont:
        movzx   bx,byte ptr fs:[si].dfDefaultChar  ;get offset of default char
        cmp     CharTableDelta,0                ;is it a >64K font?
        je      short GCWPSmallFont             ;no, table is four bytes wide

        mov     ax,bx                           ;multiply offset by 6
        shl     bx,1
        add     bx,ax
        shl     bx,1
        add     bx,CharTableDelta               ;add in the delta for >64K font
        jmp     short GCWPReadDefaultWidth


GCWPSmallFont:
        shl     bx,2                            ;multiply offset by 4

GCWPReadDefaultWidth:
        mov     ax,word ptr fs:[si+bx].dfCharTable ;get the default char width
        add     ax, sBoldExtra            ;<B011< add any extra pixels

        sub     dl,byte ptr fs:[si].dfFirstChar ;get offset of FirstChar into
                                                ; the font
        jge     short GCWDoFontBody     ;if positive then get on with font chars

;------------------------------------------------------------------------------
; Deal with characters before the font first character by putting the Default
; character width in the buffer
;
; AX = Default character width (<B011< corrected for enbolding)
; CX = Total Count (LastChar - FirstChar + 1) (1h - 100h)
; DL = offset into font of first character within font

GCWEarlyDefaultFill:
        neg     dl                      ;convert negative result to count
        sub     cx,dx                   ;decrement total count
;<PRH-0912   xchg    cx,dx                   ;swap counts
        jge     short GCWDoEarlyFill    ;<PRH-0912< if count negative
        add     dx,cx                   ;<PRH-0912< recover count
        xor     cx,cx                   ;<PRH-0912< no chars within font

GCWDoEarlyFill:
        xchg    cx,dx                   ;swap counts

rep     stosw                           ;fill the first part of the buffer
        xchg    cx,dx                   ;restore the count (and set DX = 0)
        jcxz    short GCWGoodExit       ;<PRH-0912< exit if count zero

;------------------------------------------------------------------------------
; Calculate the number of characters within the font character range.
;
; AX = Default character width  (<B011< corrected for enbolding)
; BX = garbage
; CX = Remaining Count
; DX = offset into font of first character within font

GCWDoFontBody:
        movzx   bx,byte ptr fs:[si].dfLastChar    ;get font char count
        sub     bl,byte ptr fs:[si].dfFirstChar
        inc     bl
;<PRH-0912<        sub     bl,dl           ;get fill char count within the font
        sub     bx,dx           ;<PRH-0912< get fill char count within the font
                                ;=(dfLastChar-dfFirstChar+1)-FirstChar_offset

        jl      short GCWTableEndFill   ;<PRH-0912< if negative then
                                        ;<PRH-0912< all chars are out of font

        cmp     bx,cx                   ;is this bigger than the output count?
        jl      short GCWGetResidual    ;no, then calculate residual count
        xor     bx,bx                   ;set residual count to zero
        jmp     short GCWFillBuffer     ;and fill the buffer

GCWGetResidual:
        sub     cx,bx                   ;else calculate residual count
        xchg    cx,bx                   ;and put in-font count in CX

;------------------------------------------------------------------------------
; Fill the buffer with in-font character widths
;
; AX = Default character width  (<B011< corrected for enbolding)
; BX = remaining count
; CX = in-font count
; DX = offset into font of first character within font

GCWFillBuffer:
; B0010  or      cx,cx                   ;make sure count is not zero
; B0010  jz      short GCWGoodExit

         cmp     cx, 0                  ;B0010 make sure count is not zero
         jbe     short GCWGoodExit       ;B0010


        push    ax                      ;free up AX


        add     si,dfCharTable          ;point to FONTINFO.dfCharTable
        cmp     CharTableDelta,0        ;is it a >64K font?
        je      short GCWFSmallFont     ;no, then set up for a small font

        add     si,CharTableDelta       ;adjust pointer for >64K font
        mov     ax,dx                   ;multiply offset by 6
        shl     dx,1
        add     dx,ax
        shl     dx,1
        mov     ax,4                    ;increment value for loop for huge fonts
        jmp     short GCWFPointToEntry

GCWFSmallFont:
        shl     dx,2                    ;offset*4 gives entry in 4 byte table
        mov     ax,2                    ;increment value for loop for small fonts

GCWFPointToEntry:
        add     si,dx                   ;DS:SI -> first entry to use in font
        push    bx                      ;<B011< free up BX
        mov     bx, sBoldExtra          ;<B011< load any extra pixel count

GCWFillLoop:
        movs    word ptr es:[di],word ptr fs:[si] ;move character width
        add     word ptr es:[di-2], bx            ;<B011< adjust for enbolding
        add     si,ax                             ;adjust for table width
        dec     cx
        jnz     short GCWFillLoop

;<B011<        mov     cx,bx                   ;put remaining count in CX
        pop     cx                      ;<B011< recover remaining count to CX
        pop     ax                      ;recover default character width

;------------------------------------------------------------------------------
; Now put the Default character width in the buffer for any remaining
; characters. This code is also used to fill the buffer for a fixed width font.
;
; AX = character width (Default char or fixed width)
; BX = garbage
; CX = count
; DX = garbage

GCWTableEndFill:
        or      cx,cx                    ;make sure count is not zero
        jz      short GCWGoodExit

rep     stosw                           ;fill the buffer

;------------------------------------------------------------------------------
; End conditions
;

GCWGoodExit:
        mov     ax,1                    ;set good return code

GCWExit:
        winexit                         ;<D33< restore 32-bit regs
cEnd

sEnd    Code
        end