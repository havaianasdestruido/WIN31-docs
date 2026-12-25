page 55,132
;******************************************************************************
; IBM Confidential
;
; Copyright IBM Corporation 1989
;
; Module Name: StrPrep
;
; Entry Points: None
;
; Publics: None
;
; Externals: None
;
; Local Routines: PrepareStrBlt
;                 SPIntersectRectangles
;
; Assumptions:
;
; Programmer: P.R.Hardman
;
; Version: 1.07
;
; Date: 22 February 1990
;
; Change Activity: 1.02 14/2/90 Code segment changed to _TEXT
;                  1.03 20/2/90 sPattyExt not decremented foe Eway
;                  1.04 22/2/90 Tidy up
;                  1.05 13/3/90 Do not get font info or clip in X or Y if we
;                       only have to draw an opaque rectangle, otherwise we
;                       may get an erroneous fatal exit (eg scroll up 'long'
;                       MS-DOS executive.
;                  1.06 14/3/90 Don't 'FatalExit' unless there is absolutely
;                       nothing we can draw. If opaque can be drawn but not text
;                       then set Count = 0, if text can be drawn but not opaque
;                       then set Options 2 = 0
;                  1.07 Moved code to segment ETOCODE
;          <B011< PRH 25/7/91 Support for enbolding - set sBoldExtra and Bold
;                             flag as required
;
;
;******************************************************************************

.286                    ;make 16-bit segments
.xlist
include cmacros.inc
include xdata.inc
include xequ.inc
include xmac.inc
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
include  textout.inc                    ;contains stack definitions
.list
cBegin  <nogen>
cEnd    <nogen>
page

.386                                    ;allow use of 80386 register set

;******************************************************************************
;
; Routine Name: PrepareStrBlt
;
; Routine Type: Public
;
; Purpose: This routine does some preparatory work which is common to both
;          adapter and memory string blits:-
;             The various rectangles are intersected. If the final clipping
;             rectangle is invalid or zero then the carry flag is set to inform
;             the caller. If the final Opaque rectangle is invalid or zero then
;             Options bit 02 is reset so the caller won't try to use it.
;             The commonly required parameters from the DrawMode and FontInfo
;             data structures are loaded to local variables.
;             The clipping in Y is carried out.
;             If a 'fatal error' is encountered then the carry flag is set and
;             the appropriate return code set in DX. Fatal errors are:-
;               1) Final ClipRect is invalid or zero (DX = 0)
;               2) Final OpaqueRect was invalid or zero and Count = 0. (DX = 0)
;               3) The string is to the right of the clip rectangle. (DX = 0)
;               4) The clipped y-extent is zero or negative. (DX = 0)
;               5) The font height is zero. (DX = 8000)
;
; Variables:
;
; Stack Variables: sOurClipRect
;                  sOurOpaqueRect
;                  sCharExtra
;                  sBreakErr
;                  sBreakRem
;                  sBreakExtra
;                  sBreakCount
;                  sJustifyFlag
;
; Assumptions: The destination map origin is at zero
;
; Entry: CX = destination width
;        DX = destination height
;
; Exit:  ES:EDI -> FONTINFO
;        AX = FontHeight
;        CF = Set if 'fatal error'
;        Options 02 cleared if final OpaqueRect is invalid or zero and the
;             Count was not zero.
;        sOurClipRect and sOurOpaqueRect set to final rectangles
;        Parameters from DrawMode loaded to local variables
;        Parameters from FontInfo loaded to local variables
;
;******************************************************************************

cProc   PrepareStrBlt,<NEAR,PUBLIC>,<ds>
cBegin

;------------------------------------------------------------------------------
; We don't need anything from our Data segment, so we'll use DS to access the
; data we do need for better memory utilisation. DS is saved by the cProc.

        assumes ds,nothing

;==============================================================================
; Part 1:
; Intersect the destination and the ClipRect. If the result is invalid there
; is absolutely nothing to do.
;
; CX = destination width
; DX = destination height

PSBIntersectClipRectangle:
        xor     ax,ax                   ;X origin is always zero
        xor     bx,bx                   ;Y origin is always zero

        cmp     seg_lpClipRect,0        ;is lpClipRect null?
        je      short PSBClipDone       ;yes, use what we've just loaded up
        lds     si,lpClipRect           ;else get the clipping rectangle

        cmp     [si].left,ax            ;compare the starting X's
        jl      short PSBICR1           ;maximise starting X's
        mov     ax,[si].left

PSBICR1:
        cmp     [si].top,bx             ;compare the starting Y's
        jl      short PSBICR2           ;maximise starting Y's
        mov     bx,[si].top

PSBICR2:
        cmp     [si].right,cx           ;compare the ending X's
        jg      short PSBICR3           ;minimise ending X's
        mov     cx,[si].right

PSBICR3:
        cmp     [si].bottom,dx          ;compare the ending Y's
        jg      short PSBICRValidate    ;minimise ending Y's
        mov     dx,[si].bottom

PSBICRValidate:
        cmp     ax,cx                   ;is starting X >= ending X?
        jge     short PSBFatalExit      ;yes, there's no rectangle
        cmp     bx,dx                   ;is starting Y >= ending Y?
        jge     short PSBFatalExit      ;yes, there's no rectangle

PSBClipDone:
        mov     [sOurClipRect].left,ax    ;else save starting X,
        mov     [sOurClipRect].top,bx     ;save starting Y,
        mov     [sOurClipRect].right,cx   ;save ending X,
        mov     [sOurClipRect].bottom,dx  ;and save ending Y


;==============================================================================
; Part 2:
; Intersect the Opaque rectangle with the previously derived Clip rectangle
; if required by the Options parameter. If the result is invalid and Options 4
; is set then there is absolutely nothing to do. If the result is invalid and
; Count = 0  then there is absolutely nothing to do, else clear Options 2.

PSBTestOpaque:
        cmp     seg_lpOpaqueRect,0      ;is there an opaquing rectangle?
        je      short PSBOpaqueDone     ;no, the intersection is finished
        test    Options.low_word,06h    ;does caller want us to use the
                                        ;opaquing rectangle for anything?
        jz      short PSBOpaqueDone     ;no, the intersection is finished

PSBIntersectOpaqueRect:
        lds     si,lpOpaqueRect         ;get the opaque rectangle

        cmp     [si].left,ax            ;compare the starting X's
        jl      short PSBIOR1           ;maximise starting X's
        mov     ax,[si].left

PSBIOR1:
        cmp     [si].top,bx             ;compare the starting Y's
        jl      short PSBIOR2           ;maximise starting Y's
        mov     bx,[si].top

PSBIOR2:
        cmp     [si].right,cx           ;compare the ending X's
        jg      short PSBIOR3               ;minimise ending X's
        mov     cx,[si].right

PSBIOR3:
        cmp     [si].bottom,dx          ;compare the ending Y's
        jg      short PSBIORValidate    ;minimise ending Y's
        mov     dx,[si].bottom

PSBIORValidate:
        cmp     ax,cx                   ;is starting X >= ending X?
        jge     short PSBInvalidIntersect ;yes, there's no rectangle
        cmp     bx,dx                   ;is starting Y >= ending Y?
        jl      short PSBNeedClipRect   ;no, carry on - rectangle OK

;------------------------------------------------------------------------------
; Invalid intersect - check for the appropriate action to take.
; The 'NoTextDraw' exit is here to save a jump in the mainline!
;

PSBInvalidIntersect:
        test    Options.low_word,04h    ;if Options 4 is set
        jnz     short PSBFatalExit      ;then get out now
        cmp     Count,0                 ;did we get called just to draw opaque?
        jne     short PSBClearOptions2  ;no, then clear Options 02

PSBFatalExit:
        xor     dx,dx                   ;set return code = 0
        stc                             ;set error for the caller
        jmp     PSBExit                 ;and go to exit

PSBClearOptions2:
        and     Options.low_word,0fdh   ;clear Options 2 so the blit won't try
                                        ;to draw an invalid opaque rectangle

;------------------------------------------------------------------------------
; Carry on and save the rectangle(s)
;

PSBNeedClipRect:
        test    Options.low_word,04h    ;clip with this intersection?
        jz      short PSBSaveOpaqueRect ;no, leave the clip rectangle alone

        mov     [sOurClipRect].left,ax    ;else save starting X,
        mov     [sOurClipRect].top,bx     ;save starting Y,
        mov     [sOurClipRect].right,cx   ;save ending X,
        mov     [sOurClipRect].bottom,dx  ;and save ending Y

PSBSaveOpaqueRect:
        mov     [sOurOpaqueRect].left,ax    ;save starting X
        mov     [sOurOpaqueRect].top,bx     ;save starting Y
        sub     cx,ax                       ;get width
        mov     [sOurOpaqueRect].right,cx   ;save rectangle width
        sub     dx,bx                       ;get height
        mov     [sOurOpaqueRect].bottom,dx  ;save rectangle height

PSBOpaqueDone:
        cmp     Count,0                 ;are we just drawing an opaque rect?
        je      PSBGetDrawMode    ;yes, skip font and X/Y checking

;==============================================================================
; Part 3:
; Check that the string is not wholly outside the clip rectangle.
;

PSBCheckInRect:
       mov      ax,sOurClipRect.right
       cmp      DestxOrg,ax             ;is x-origin to right of clip?
       jl       short PSBGetFontInfo    ;no, go to get the font info

PSBNoTextDraw:
        test    Options,02h             ;have we anythig at all to do now?
        jz      short PSBFatalExit      ;no, get out
        mov     Count,0                 ;yes, indicate no text to draw
        jmp     PSBGetDrawMode          ;and go to get DrawMode stuff

;==============================================================================
; Part 4:
; Copy the FontInfo parameters we need to the stack frame for easier access.
;

PSBGetFontInfo:
        xor     edi,edi                    ;this also clears the Carry Flag
        les     di,lpFont                  ;ES:EDI -> FontInfo

        mov     bx,es:[di].dfPixHeight     ;get the font height
        or      bx,bx                      ;is the fontheight zero?
        jz      short PSBNoTextDraw        ;yes, then there's no text to draw
        mov     sFontHeight,bx

PSBCheckEnBolding:
        mov     sBoldExtra, NON_BOLD      ;<B011< Assume no enbolding required
        and     sBlitFlags, NOTBOLDING    ;<B011<
        cmp     seg_lpTextForm,0          ;<B011< check pointer is not null
        jz      short PSBGetMoreFontInfo  ;<B011< can't do owt wi' nowt

        lds     si,lpTextForm             ;<B011<
        cmp     word ptr ds:[si].lfWeight,FW_BOLD ;<B011<
        jb      short PSBGetMoreFontInfo          ;<B011< no transform needed
        cmp     word ptr es:[di].dfWeight,FW_BOLD ;<B011<
        jae     short PSBGetMoreFontinfo          ;<B011< font is already bold
        mov     sBoldExtra, BOLD_EXTRA    ;<B011< need to add pixels
        or      sBlitFlags, BOLDING       ;<B011< set flag for blit

PSBGetMoreFontInfo:                        ;<B011<
        mov     al,es:[di].dfBreakChar     ;get the BreakChar
        mov     sBreakChar,al

        mov     al,es:[di].dfFirstChar     ;get the first character in the set
        mov     sFirstChar,al

        mov     al,es:[di].dfLastChar      ;get the last character in the set
        mov     sLastChar,al

        mov     al,es:[di].dfDefaultChar   ;get the default character
        mov     sDefaultChar,al

;==============================================================================
; Part 5:
; We need to allow for DestyOrg being more negative than the maximum extents
; of the adapter guardband. Since we have to perform this clip in software
; we will make the maximum mileage out of it and actually clip to the top and
; bottom of the ClipRect. This will save a little time on the blit.
; The similar calculation in X will be done in the character loop.
;
; ES:EDI -> FONTINFO
; BX      = FontHeight

PSBClipInY:
        mov     cx,sOurClipRect.top     ;CX = ClipRect.top
        xor     dx,dx                   ;assume PattyOrg will be zero
                                        ;PattyExt = font height = BX
        mov     ax,DestyOrg             ;get the y-origin as passed

PSBAdjustTop:
        sub     cx,ax                   ;is top_spill negative or zero?
        jle     short PSBSaveYOrigin    ;yes, save the assumed y-origin
        mov     dx,cx                   ;else set new PattyOrg
        add     ax,cx                   ;adjust destination y-origin to
        mov     DestyOrg,ax             ; ClipRect.top
        sub     bx,cx                   ;adjust y-extent
        jle     short PSBNoTextDraw     ;no text to draw if y-extent <= 0

PSBSaveYOrigin:
        mov     sPattyOrg,dx             ;set up pattern y-origin

PSBAdjustBottom:
        add     ax,bx                   ;AX = bottom of string
        sub     ax,sOurClipRect.bottom  ;is bottom_spill negative or zero?
        jle     short PSBSaveYExtent    ;yes, save the y-extent now, takes this MOH
        sub     bx,ax                   ;else adjust it for the bottom_spill
        jle     PSBNoTextDraw     ;no text to draw if y-extent <= 0

PSBSaveYExtent:
        mov     sPattyExt,bx            ;set up pattern y-extent

;==============================================================================
; Part 6:
; Copy the DrawMode parameters we need to the stack frame for easier access
;

PSBGetDrawMode:
        lds     si,lpDrawMode              ;DS:SI -> DrawMode

        mov     al,[si].bkMode.low_byte    ;get the opaque flag
        mov     sOpaqueFlag,al

        mov     ax,[si].bkColor.low_word   ;get the background colour
        mov     sBackgroundColour,ax

        mov     ax,[si].TextColor.low_word ;get the foreground colour
        mov     sForegroundColour,ax

        mov     ax,[si].CharExtra          ;get the CharacterExtra
        mov     sCharExtra,ax

        mov     ax,[si].TBreakExtra     ;get the justification flag
        mov     sJustifyFlag,ax

        or      ax,ax                   ;any justification to be done?
                                        ;(this also clears the carry flag!!)
        jz      short PSBExit           ;no, don't get justification parms.

        mov     ax,[si].BreakExtra      ;get the BreakExtra
        mov     sBreakExtra,ax

        mov     ax,[si].BreakErr        ;get the BreakErr
        mov     sBreakErr,ax

        mov     ax,[si].BreakRem        ;get the BreakRem
        mov     sBreakRem,ax

        mov     ax,[si].BreakCount      ;get the BreakCount
        mov     sBreakCount,ax

;=============================================================================
; This completes the common preparation for the adapter blit.
;

PSBExit:
cEnd

sEnd    tCode
        end