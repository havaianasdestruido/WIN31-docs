page 55,132
;******************************************************************************
; IBM Confidential
;
; Copyright IBM Corporation 1989
;
; Module Name: StrExt
;
; Entry Points: None
;
; Publics: StringExtent         (called from TextOut.Asm)
;          GetStringxExtent     (called from StrMem.Asm)
;             (<P141< called from StrBlt.Asm for opaque CharWidth text)
;
; Externals: None
;
; Local Routines:
;
; Programmer: P.R.Hardman
;
; Version: 2.01
;
; Date: 6 March 1990
;
; Change Activity:                                                      ths
;                 <P017> 23/4/90 Correct table increment in Character Withs
;                        case (again!).
;                 <P021> 16/5/90 Accumulate width of last character of fnt!
;                 <P141> 13/7/90 CharWidth extent uses font width of last char,
;                        EDI adjusted by caller of GetStringxExtent.
;      <B027< PRH 16/7/91 Fix UAE if CharExtra is negative, add CharExtra to
;                         intercharacter spaces only.
;        <B011< PRH  12/7/91 Support for enbolding. X-extent is increased
;                            by (Count+1) pixels if font is to be enbolded
;                            (this is what GDI and the VGA driver do).
;                            NOTE that this increment is NOT applied to the
;                            CharWidth case. This can ONLY be invoked as an
;                            internal subroutine - the punter has no way of
;                            asking for the extent of a CharWidth string.
;                            The change <P141< above is backed off so that the
;                            table width of the last character IS used.
;                            An improved algorithm for getting the font width
;                            replaces the old one.
;
;     MOH  9/26/91           Removed Poh Geok's int 1 !
;     MOH  10/7/91           Removed neg to pos conversion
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


createSeg   _ETOCODE, tCode, word, public, CODE
sBegin  tCode

assumes cs,tCode
assumes ds,Data


;******************************************************************************
;This routine exists so that we set up a stack frame which is correct for
;our common ExtTextOut stack frame.  It's never called but allows us to make
;references to stuff on the stack frame.
cProc   ExtTextOutDummy,<FAR>
.xlist
include textout.inc                     ;contains stack definitions
.list
cBegin  <nogen>
cEnd    <nogen>

.386                                    ;allow use of 80386 register set

;******************************************************************************
;
; Routine Name: StringExtents
;
; Routine Type: Public
;
; Purpose: This routine calculates the x and y extent of the string passed in
;          the parameters of the ExtTextOut or StrBlt Windows functions.
;          The actual calculation of the x-extent is done in GetStringxExtent.
;
; Variables:
;
; Stack Variables: sCharExtra
;                  sBreakErr
;                  sBreakRem
;                  sBreakExtra
;                  sBreakCount
;                  sJustifyFlag
;                  sFirstChar
;                  sLastChar
;                  sDefaultChar
;                  sBreakChar
;                  sBoldExtra             <B011< Flag to indicate enbolding
;
; Assumptions:
;
; Entry:
;
; Exit:  AX = y-extent
;        DX = x-extent
;        DrawMode.BreakErr is updated if a justified string was passed
;
;******************************************************************************

cProc   StringExtents, <NEAR, PUBLIC>

cBegin

        assumes ds,Data
;------------------------------------------------------------------------------
; Mke the count positive and then load up the stack variables needed by
; GetStringxExtent.
;

;        int     1                       ;OPG
        neg     Count                   ;make count positive

        lfs     si,lpDrawMode           ;FS:SI -> DRAWMODE

        mov     ax,fs:[si].CharExtra       ;get the CharacterExtra
        mov     sCharExtra,ax

        mov     ax,fs:[si].TBreakExtra     ;get the justification flag
        mov     sJustifyFlag,ax

        or      ax,ax                   ;any justification to be done?
        jz      short SEGetFontStuff    ;no, skip get of justification parms.

        mov     ax,fs:[si].BreakExtra      ;get the BreakExtra
        mov     sBreakExtra,ax

        mov     ax,fs:[si].BreakErr        ;get the BreakErr
        mov     sBreakErr,ax

        mov     ax,fs:[si].BreakRem        ;get the BreakRem
        mov     sBreakRem,ax

        mov     ax,fs:[si].BreakCount      ;get the BreakCount
        mov     sBreakCount,ax

SEGetFontStuff:
        xor     edi,edi
        les     di,lpFont               ;ES:EDI -> FONTINFO

        mov     sBoldExtra, NON_BOLD      ;<B011< Assume no enbolding required
        cmp     seg_lpTextForm,0          ;<B011< check pointer is not null
        jz      short SEReallyGetFontStuff ;<B011< can't do owt wi' nowt

        lfs     si,lpTextForm             ;<B011<
        cmp     word ptr fs:[si].lfWeight,FW_BOLD ;<B011<
        jb      short SEReallyGetFontStuff     ;<B011< no transform needed
        cmp     word ptr es:[di].dfWeight,FW_BOLD ;<B011<
        jae     short SEReallyGetFontStuff     ;<B011< font is already bold
        mov     sBoldExtra, BOLD_EXTRA           ;<B011< need to add pixels


SEReallyGetFontStuff:                      ;<B011<
        mov     al,es:[di].dfFirstChar     ;get the first character of the font
        mov     sFirstChar,al

        mov     al,es:[di].dfLastChar      ;get the last character of the font
        mov     sLastChar,al

        mov     al,es:[di].dfBreakChar     ;get the font break character
        mov     sBreakChar,al

        mov     al,es:[di].dfDefaultChar   ;get the default character
        mov     sDefaultChar,al


;------------------------------------------------------------------------------
; Now call GetStringxExtent to get the string x-extent.
; <P141< Adjust EDI to point to dfCharTable here instead of in GetStringxExtent

        add     di,dfCharTable          ;ES:EDI -> FONTINFO.dfCharTable
        add     di,CharTableDelta       ;adjust DI for >64K/64K fonts

        cCall   GetStringxExtent        ;returns x-extent in BX and updated
                                        ;sBreakErr

        cmp     sJustifyFlag,0          ;was it justified text?
        je      short SEExit            ;no, then we've done

        lfs     si,lpDrawMode           ;else point to DRAWMODE again
        mov     dx,sBreakErr
        mov     fs:[si].BreakErr,dx     ;and put modified BreakErr in DRAWMODE

SEExit:
        sub     di,CharTableDelta       ;adjust DI for >64K/64K fonts
        mov     dx,es:[di].(dfPixHeight-dfCharTable) ;get the y-extent
        mov     ax,bx                   ;put x-extent in AX

cEnd                                    ;and return to caller



;******************************************************************************
;
; Routine Name: GetStringxExtent
;
; Routine Type: Public
;
; Purpose: This routine calculates the x extent of the string passed in
;          the parameters of the ExtTextOut or StrBlt Windows functions.
;          The three cases of font-width (standard) text, justified text using
;          the Microsoft algorithm, and character width text are handled
;          separately. The local variables used must be loaded by the caller.
;
; Variables:
;
; Stack Variables: sCharExtra
;                  sBreakErr
;                  sBreakRem
;                  sBreakExtra
;                  sBreakCount
;                  sJustifyFlag
;                  sFirstChar
;                  sLastChar
;                  sDefaultChar
;                  sBreakChar
;                  sBoldExtra
;
; Assumptions: 1) If BreakErr in DRAWMODE needs to be updated this will be done
;                 by the caller.
;              2) The CharWidth case can only be invoked by the text code, never
;                 by GDI.
;
; Entry: ES:EDI -> FONTINFO.dfCharTable
;        DS     -> Data segment
;
; Exit:  BX = x-extent
;        FS, SI, AX, CX destroyed
;        sBreakErr is updated for justified text
;
;******************************************************************************


cProc   GetStringxExtent,<NEAR,PUBLIC>
cBegin
        assumes ds,Data

        mov     cx,Count                ;get character count
        xor     eax,eax                 ;make sure workspaces are zero
        xor     edx,edx
        xor     bx,bx                   ;set initial width to zero

GSETryCharWidths:
        cmp     seg_lpCharWidths,0      ;is there a Character Widths table?
        jne     GSECharWidthsExtent     ;yes, then do that sort of string

        lfs     si,lpString             ;FS:SI -> String for justified and
                                        ;standard text

        cmp     sBoldExtra, BOLD_EXTRA  ;<B011< if no enbolding
        jne     short GSETryCharExtra   ;<B011< leave width at zero
        mov     bx,cx                   ;<B011< else initialise to n+1
        inc     bx                      ;<B011<


GSETryCharExtra:
        cmp     sCharExtra,0            ;is there inter-character space to add?
        jne     GSECharExtraExtent      ;yes, then do that sort of string

GSETryJustified:
        cmp     sJustifyFlag,0          ;is there justification to be done?
        jne     GSEJustifiedExtent      ;yes, then do that sort of string

                                        ;else it's just a standard string

;==============================================================================
; Get the x-extent for a standard (ie non-justifed) text string. The font
; pixel widths are summed into BX.
; <B011< Comment below no longer true.
; <P141< This loop is also used to sum in the font width of the last character
; <P141< of a CharWidth string.

GSEStandardExtent:

GSESLoop:
        lods    byte ptr fs:[si]        ;get the next codepoint

; AL = codepoint

        cmp     sLastChar,al            ;is the codepoint off end of font?
        jb      short GSESUseDefault    ;<P021> yes, replace with the default
        sub     al,sFirstChar           ;subtract off first code point in set
        jb      short GSESUseDefault    ;if codepoint is bad, then replace it

GSESGetWidth:
        mov     dx,ax                   ;<B011< we'll use DX for the offset
        shl     dx,1                    ;<B011< char offset * 2
        cmp     CharTableDelta,0        ;<B011< is it a >64K font?
        je      short GSESGetFontWidth  ;<B011<
        add     dx,ax                   ;<B011< char offset * 3

GSESGetFontWidth:                       ;<B011<
        add     bx,es:[edi+(edx*2)]     ;<B011< get font character pixel width

GSESTestCount:
        dec     cx
        jnz     short GSESLoop          ;loop until done

        jmp     GSEExit                 ;BX = x-extent

;------------------------------------------------------------------------------
; The codepoint was outwith the defined font. Replace it with the Default
; character offset.

GSESUseDefault:
        mov     al,sDefaultChar         ;load up the default character offset
        jmp     short GSESGetWidth      ;back to main line


;==============================================================================
; Get the x-extent for a CharExtra text string. The justified character widths
; are summed into BX.
;

GSECharExtraExtent:
        mov     ax,cx                   ;copy count to accumulator

;<B011<        dec     ax                ;<B027< get number of interchar spaces

        cmp     sCharExtra, 0           ;<B011< IF CharExtra is negative
        jge     GSECDoMultiply
;        int     1                       ;OPG  MOH
        dec     ax                      ;<B011<  THEN get number of inter-char
                                        ;<B011<       spaces
;        neg     sCharExtra              ;OPG   MOH
;        mul     sCharExtra              ;OPG get total CharExtra width
;        neg     sCharExtra              ;OPG
;        jmp     GSECONT                 ;OPG

GSECDoMultiply:
        mul     sCharExtra              ;get total CharExtra width

;<B011<        mov     bx,ax                   ;and put it in BX

; public GSECONT                        ; MOH
; GSECONT:                              ; MOH
        add     bx,ax                   ;<B011< add it to any enbolding extra
        xor     eax,eax                 ;<B027< make sure EAX is zero
        xor     edx,edx                 ;<B027< make sure EDX is zero

        cmp     sJustifyFlag,0          ;is justify on?
        je      short GSEStandardExtent ;no, then use standard loop for speed
                                        ;in adding character widths


;==============================================================================
; Get the x-extent for a justifed text string. The justified character widths
; are summed into BX.
;

GSEJustifiedExtent:

GSEJLoop:
        lods    byte ptr fs:[si]        ;get the next codepoint

; AL = codepoint

        cmp     sLastChar,al            ;is the codepoint off end of font?
        jb      short GSEJUseDefault    ;<P021> yes, replace with the default
        sub     al,sFirstChar           ;subtract off first code point in set
        jb      short GSEJUseDefault    ;if codepoint is bad, then replace it

GSEJGetWidth:
        mov     dx,ax                   ;<B011< we'll use DX for the offset
        shl     dx,1                    ;<B011< char offset * 2
        cmp     CharTableDelta,0        ;<B011< is it a >64K font?
        je      short GSEJGetFontWidth  ;<B011<
        add     dx,ax                   ;<B011< char offset * 3

GSEJGetFontWidth:                       ;<B011<
        add     bx,es:[edi+(edx*2)]     ;<B011< get font character pixel width

GSEJDoJustify:
        cmp     sBreakChar,al           ;is the character the break char?
        jne     short GSEJDoneJustify   ;no, then we've done

        add     bx,sBreakExtra          ;width = width + BreakExtra
        mov     dx,sBreakErr
        sub     dx,sBreakRem            ;BreakErr = BreakErr - BreakRem
        ja      GSEJDoneJustify         ;if BreakErr now <= 0
        inc     bx                      ;then width = width + 1
        add     dx,sBreakCount          ;and BreakErr = BreakErr + BreakCount

GSEJDoneJustify:
        mov     sBreakErr,dx            ;save new BreakErr

        dec     cx
        jnz     short GSEJLoop          ;loop until done

        jmp     GSEExit

;------------------------------------------------------------------------------
; The codepoint was outwith the defined font. Replace it with the Default
; character offset.

GSEJUseDefault:
        mov     al,sDefaultChar         ;load up the default character offset
        jmp     short GSEJGetWidth      ;back to main line


;==============================================================================
; Get the x-extent for text defined by a Charwidths table. The character
; widths are summed into BX
;
; <B011< The change of <P141< has been backed off as we need to emulate the
; VGA in respect of CharWidth text, and the VGA draws the opaque BG rect using
; ALL the table widths.
;
; <P141< The width of the last character is the font width, not the table width
; <P141< (which is actually the OFFSET to the next (last+1) character).

GSECharWidthsExtent:
        lfs     si,lpCharWidths         ;get pointer to widths table
;<B011<        dec     cx               ;<P141< so we stop at last char - 1
;<B011<        jz      short GSECWLastChar     ;<P141< check for count now = 0

GSECWLoop:
        lods    word ptr fs:[si]        ;<P017> get this character's width_entry
        cmp     ax,0                    ;is width negative?
        jl      short GSECWEnd          ;yes, no need to accumulate this one
        add     bx,ax                   ;else accumulate width

GSECWEnd:
        dec     cx
        jnz     short GSECWLoop

;<B011<GSECWLastChar:
;<B011<        inc     cx                      ;<P141< set count back to 1
;<B011<        xor     ax,ax                   ;<P141< make sure AX is zero
;<B011<        lfs     si,lpString             ;<P141< get string pointer
;<B011<        add     si,Count                ;<P141< point to the last character
;<B011<        dec     si                      ;<P141< of the string
;<B011<        jmp     GSEStandardExtent       ;<P141< go to sum in the font width


;==============================================================================
; We've done - just return with the x-extent in BX and the updated sBreakErr
; (if applicable).

GSEExit:
cEnd

sEnd    tCode
        end