;***************************************************************************
;
; NAME: CONF4BPP.ASM
;
; DESCRIPTION: Hardware dependent parameter definition information for HIGH
;              resolution mode of the XGA Display in 4BPP (4 Bits Per Pel)
;              16 color mode.
;
; CHANGE HISTORY:
;
;  12/05/91 <KJE04> - CREATION: Changes for dithered flickering problem
;                     on a1024x768x4BPP XGA (Used MicroSoft's 8514 color
;                     table scheme to fix the same problem).
;
;***************************************************************************
TITLE  Hardware Dependent Parameters
%out   CONF4BPP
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
; Default system color values. <KJE04>
;***************************************************************************
   RGB 192,192,192     ;clrScrollbar
   RGB 192,192,192     ;clrDesktop
   RGB   0,128,128     ;clrActiveCaption
   RGB 192,192,192     ;clrInactiveCaption
   RGB 255,255,255     ;clrMenu
   RGB 255,255,255     ;clrWindow
   RGB 000,000,000     ;clrWindowFrame
   RGB 000,000,000     ;clrMenuText
   RGB 000,000,000     ;clrWindowText
   RGB 255,255,255     ;clrCaptionText
   RGB 128,128,128     ;clrActiveBorder
   RGB 192,192,192     ;clrInactiveBorder
   RGB 255,255,255     ;clrAppWorkspace
   RGB 192,192,192     ;clrHiliteBk
   RGB 000,000,000     ;clrHiliteText
   RGB 192,192,192     ;clrBtnFace
   RGB 128,128,128     ;clrBtnShadow
   RGB 192,192,192     ;clrGrayText
   RGB 000,000,000     ;clrBtnText
   dw  0
   dw  0
;***************************************************************************
; End of fixes <KJE04>.
;***************************************************************************

OEM    ends
end
