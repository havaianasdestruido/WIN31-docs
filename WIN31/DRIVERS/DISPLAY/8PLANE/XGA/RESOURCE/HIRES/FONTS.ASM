;***************************************************************************
;
; NAME: FONTS.ASM
;
; DESCRIPTION: Font definition information for HIGH resolution mode
;              of the XGA Display.
;
; CHANGE HISTORY:
;
;    09/20/91 <KJE> - Updates for Multi-Resolution support.
;
;***************************************************************************
title   High Resolution Font Definitions
%out    fonts
page    ,132

OEM     segment public

;***************************************************************************
; OEM Font Description
;***************************************************************************
OEMFixed        dw      10              ;lfheight
                dw      20              ;lfwidth
                dw      0               ;lfescapement
                dw      0               ;character orientation
                dw      0               ;weight
                db      0               ;Italic
                db      0               ;underline
                db      0               ;strikeout
                db      255             ;charset
                db      0               ;output precision
                db      2               ;clip precision
                db      2               ;quality
                db      1               ;pitch
                db      'Terminal',0    ;face

;***************************************************************************
; ANSI Fixed Font Description
;***************************************************************************
AnsiFixed       dw      12              ;lfheight
                dw      9               ;lfwidth
                dw      0               ;lfescapement
                dw      0               ;character orientation
                dw      0               ;weight
                db      0               ;Italic
                db      0               ;underline
                db      0               ;strikeout
                db      0               ;charset
                db      0               ;output precision
                db      2               ;clip precision
                db      2               ;quality
                db      1               ;pitch
                db      'Courier',0     ;face

;***************************************************************************
; ANSI Variable Pitch Font Definition
;***************************************************************************
AnsiVar         dw      12              ;lfheight
                dw      9               ;lfwidth
                dw      0               ;lfescapement
                dw      0               ;character orientation
                dw      0               ;weight
                db      0               ;Italic
                db      0               ;underline
                db      0               ;strikeout
                db      0               ;charset
                db      0               ;output precision
                db      2               ;clip precision
                db      2               ;quality
                db      2               ;pitch
                db      'Helv',0        ;face

OEM ends
end
