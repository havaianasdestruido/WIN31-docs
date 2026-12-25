;***************************************************************************
;
; NAME: CONFIG.ASM
;
; DESCRIPTION: Hardware dependent parameter definition information for HIGH
;              resolution mode of the XGA Display.
;
; CHANGE HISTORY:
;
;    05/01/91 <MOH>   - Changed default scroll bar colour.
;    09/20/91 <KJE>   - Updates for Multi-Resolution support.
;    09/26/91 <MOH>   - Windows 2.1 default colors with minor changes
;    10/21/91 <MOH02> - Undo minor changes because system colors fixed
;
;***************************************************************************
TITLE  Hardware Dependent Parameters
%out   CONFIG
page   ,132

RGB    macro   R, G, B
       db      R,G,B,0
       endm

;***************************************************************************
; Machine dependent parameters data structure.
;***************************************************************************
OEM    segment public

   dw      22          ;Height of vertical thumb
   dw      21          ;Width of horizontal thumb
   dw      2           ;Icon horiz compression factor
   dw      2           ;Icon vert compression factor
   dw      1           ;Cursor horz compression factor
   dw      1           ;Cursor vert compression factor
   dw      0           ;Kanji window height
   dw      1           ;cxBorder (thickness of vertical lines)
   dw      1           ;cyBorder (thickness of horizontal lines)

;***************************************************************************
; Default system color values.
;***************************************************************************
   RGB 192,192,192     ;clrScrollbar
   RGB 160,160,164     ;clrDesktop
   RGB 164,200,240     ;clrActiveCaption       ; MOH
   RGB 255,255,255     ;clrInactiveCaption
   RGB 255,255,255     ;clrMenu
   RGB 255,255,255     ;clrWindow
   RGB 000,000,000     ;clrWindowFrame
   RGB 000,000,000     ;clrMenuText
   RGB 000,000,000     ;clrWindowText
   RGB 000,000,000     ;clrCaptionText
   RGB 192,192,192     ;clrActiveBorder
   RGB 192,192,192     ;clrInactiveBorder
   RGB 255,251,240     ;clrAppWorkspace
   RGB 164,200,240     ;clrHiliteBk            ; MOH02
   RGB 000,000,000     ;clrHiliteText
   RGB 192,192,192     ;clrBtnFace
   RGB 128,128,128     ;clrBtnShadow
   RGB 192,192,192     ;clrGrayText
   RGB 000,000,000     ;clrBtnText
   dw  0
   dw  0

OEM    ends
end
