page 55,132
;******************************************************************************
; IBM Confidential
;
; Copyright IBM Corporation 1989
;
; Module Name: TextOut Include
;
; Programmer: P.R.Hardman
;
; Version: 1.07
;
; Date: 5 March 1990
;
; Change Activity: 1.01 8/2/90 sBitsPixel becomes sPCBitsPixel
;                  1.02 12/2/90 sBanding added
;                  1.03 15/2/90 Local variables added for StrMem
;                  1.04 20/2/90 Usage of bits/pixel changed
;                  1.05 28/2/90 Changes for V1.10 of StrMem.Asm
;                  1.06 5/3/90 Added sScanSegment for StrMem
;                  1.07 5/4/90 Added sSegmentEnd for MemoryStrBlt.
;          <B011<  PRH  17/7/91 Added sBoldExtra, sTextMix, and sExtraWidth,
;                        sBlitFlags for enbolding support.
;
;******************************************************************************

;------------------------------------------------------------------------------
; Pixel Op Equates
;

MAP_A_BLIT      equ     08018000h  ;00 00 1000 0000 0001 1000 0000 00  00 0 000
                                   ;BS FS Step Srce Dest Patt ---- Msk DM - Oct

MAP_B_BLIT      equ     08028000h  ;00 00 1000 0000 0010 1000 0000 00  00 0 000
                                   ;BS FS Step Srce Dest Patt ---- Msk DM - Oct

TEXT_BLIT       equ     3040h      ;MOV this into low word for text blits
                                   ;(pattern=mapc, scissor=on)

OPAQUE_BLIT     equ     8000h      ;<B011< move this into loword of pixelop
                                   ; for the trailing opaque rectangle

BG_BLIT         equ     80h        ;<B011< move this into byte 1 of pixelop
                                   ; for background pixels

BOLD_BLIT       equ     30h        ;<B011< move this into byte 1 of pixelop
                                   ; for bold repeat+shift  character

SCISSOR_ON      equ     40h        ;MOV this into byte 0 for scissor on
SCISSOR_OFF     equ     00h        ;MOV this into byte 0 for scissor off



;------------------------------------------------------------------------------
; Blit Flags
;

OPAQUEND       equ      00000001b   ;<B011< Draw an ending opaque rectangle
NOTOPAQUEND    equ      11111110b
KERNING        equ      00000010b   ;<B011< Text is being kerned
NOTKERNING     equ      11111101b
BOLDING        equ      00000100b   ;<B011< Text is being enbolded
NOTBOLDING     equ      11111011b

;------------------------------------------------------------------------------
; Local equates
;

BOLD_EXTRA      equ     1           ;<B011< pixels to add for enbolding
NON_BOLD        equ     0           ;<B011< not bolding

rwidth          equ     right           ;synonyms for the opaque rectangle
rheight         equ     bottom

;------------------------------------------------------------------------------
; Parameters passed to ExtTextOut/StrBlt
;
        parmD   lpDestDev
        parmW   DestxOrg                ;modified by character blit loops
        parmW   DestyOrg                ;modified by software y-clip
        parmD   lpClipRect
        parmD   lpString                ;modified by character blit loops
        parmW   Count
        parmD   lpFont
        parmD   lpDrawMode
        parmD   lpTextForm
        parmD   lpCharWidths            ;modified by character blit loops
        parmD   lpOpaqueRect
        parmW   Options                 ;Options 02h may be modified

;------------------------------------------------------------------------------
; Stack Frame - local copies of stuff from Windows structures and variables
;               which are only required for the current instance.
;
; The pixel-operation word - the low byte is used to turn scissor on and off

        localD  sOurPixelOp

;
; Doubleword-width stuff from DestDev
;
        localD  slpBitMap               ;long pointer to the PC bitmap

;
; Word-width stuff from FontInfo
;
        localW  sFontHeight             ;copy of dfPixHeight
;
; Word-width stuff from DrawMode
;
        localW  sBackgroundColour       ;copy of BackgroundColor
        localW  sForegroundColour       ;copy of TextColor
        localW  sJustifyFlag            ;copy of TBreakExtra
        localW  sBreakExtra             ;copy of BreakExtra
        localW  sBreakErr               ;copy of BreakErr
        localW  sBreakRem               ;copy of BreakRem
        localW  sBreakCount             ;copy of BreakCount
        localW  sCharExtra              ;copy of CharacterExtra

;
; Word-width stuff from DestDev
;
        localW  sSegmentIndex           ;used by colour PC memory code
        localW  sWidthBytes             ;used by colour PC memory code
        localW  sScanSegment            ;used by colour PC memory code

;
; Word-width local variables
;
        localD  sCharOrgs               ;<B011<
        localW  sLastCharEnd            ;<B011< end of last character cell
        localW  sBoldExtra              ;<B011< pixel adder for bold
        localW  sExtraWidth             ;<B011< for Bold support
        localW  sTextMix                ;<B011< for Bold support
        localW  sBlitOrg                ;for StrMem
        localW  sBlitExt                ;for StrMem
        localW  sPixelOrg               ;for StrMem
        localW  sPixelExt               ;for StrMem
        localW  sScanLineAdder          ;for Strmem
        localW  sSegmentEnd             ;for Strmem
        localW  sPattyExt
        localW  sPattyOrg
        localW  spCurrentFontTable      ;offset into the Data segment
        localV  sOurClipRect,8          ;left,top,right,bottom
        localV  sOurOpaqueRect,8        ;left,top,right=width,bottom=height

;
; Byte-width stuff from FontInfo
;
        localB  sFirstChar              ;copy of dfFirstChar
        localB  sLastChar               ;copy of dfLastChar
        localB  sDefaultChar            ;copy of dfDefaultChar
        localB  sBreakChar              ;copy of dfBreakChar
;
; Byte-width stuff from DrawMode
;
        localB  sOpaqueFlag             ;copy of BackgroundMode

;
; Byte-width stuff from DestDev
;
        localB  sBitsPixel              ;Bits per pixel of PC bitmap in Eway
                                        ;format
;
; Byte-width locally defined stuff
;
        localB  sBlitFlags              ;<B011< flags
        localB  sBanding                ;A flag to say whether a banded blit
                                        ;is in progress
