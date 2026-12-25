;***************************************************************************
;
; NAME: COLORTAB.ASM
;
; DESCRIPTION: Color Table definition information for LOW resolution mode
;              of the XGA Display.
;
; CHANGE HISTORY:
;
;    09/20/91 <KJE> - Updates for Multi-Resolution support.
;
;***************************************************************************
title   Control Panel Color Table
%out    config
page    ,132

RGB     macro   R, G, B
        db      R,G,B,0
        endm

COLORTABLE  segment public
   dw  48                  ; Number of colors in table.
   RGB 0FFh,080h,080h      ; 1
   RGB 0FFh,0FFh,0E8h      ; 2
   RGB 080h,0FFh,080h      ; 3
   RGB 000h,0FFh,080h      ; 4
   RGB 080h,0FFh,0FFh      ; 5
   RGB 000h,080h,0FFh      ; 6
   RGB 0FFh,080h,0C0h      ; 7
   RGB 0FFh,080h,0FFh      ; 8
   RGB 0FFh,000h,000h      ; 9
   RGB 0FFh,0FFh,080h      ; 10
   RGB 080h,0FFh,000h      ; 11
   RGB 000h,0FFh,040h      ; 12
   RGB 000h,0FFh,0FFh      ; 13
   RGB 000h,080h,0C0h      ; 14 (Cool and Gnarely Blue)
   RGB 080h,080h,0C0h      ; 15
   RGB 0FFh,000h,0FFh      ; 16
   RGB 080h,040h,040h      ; 17
   RGB 0FFh,0FFh,000h      ; 18
   RGB 000h,0FFh,000h      ; 19
   RGB 000h,080h,080h      ; 20
   RGB 000h,040h,080h      ; 21
   RGB 080h,080h,0FFh      ; 22
   RGB 080h,000h,040h      ; 23
   RGB 0FFh,000h,080h      ; 24
   RGB 080h,000h,000h      ; 25
   RGB 0FFh,080h,000h      ; 26
   RGB 000h,080h,000h      ; 27
   RGB 000h,080h,040h      ; 28
   RGB 000h,000h,0FFh      ; 29
   RGB 000h,000h,0A0h      ; 30
   RGB 080h,000h,080h      ; 31
   RGB 080h,000h,0FFh      ; 32
   RGB 040h,000h,000h      ; 33
   RGB 080h,040h,000h      ; 34
   RGB 000h,040h,000h      ; 35
   RGB 000h,040h,040h      ; 36
   RGB 000h,000h,080h      ; 37
   RGB 000h,000h,040h      ; 38
   RGB 040h,000h,040h      ; 39
   RGB 040h,000h,080h      ; 40
   RGB 000h,000h,000h      ; 41
   RGB 080h,080h,000h      ; 42
   RGB 080h,080h,040h      ; 43
   RGB 080h,080h,080h      ; 44
   RGB 040h,080h,080h      ; 45
   RGB 0C0h,0C0h,0C0h      ; 46
   RGB 082h,082h,082h      ; 47
   RGB 0FFh,0FFh,0FFh      ; 48
; KJE OLD Stuff...
;       dw  48                  ; # colors in table
;       RGB 0FFh,080h,080h
;       RGB 0FFh,0FFh,0e8h
;       RGB 080h,0FFh,080h
;       RGB 000h,0FFh,080h
;       RGB 080h,0FFh,0FFh
;       RGB 000h,080h,0FFh
;       RGB 0FFh,080h,0C0h
;       RGB 0FFh,080h,0FFh
;       RGB 0FFh,000h,000h
;       RGB 0FFh,0FFh,080h
;       RGB 080h,0FFh,000h
;       RGB 000h,0FFh,040h
;       RGB 000h,0FFh,0FFh
;       RGB 000h,080h,0C0h
;       RGB 080h,080h,0C0h
;       RGB 0FFh,000h,0FFh
;       RGB 080h,040h,040h
;       RGB 0FFh,0FFh,000h
;       RGB 000h,0FFh,000h
;       RGB 000h,080h,080h
;       RGB 000h,040h,080h
;       RGB 080h,080h,0FFh
;       RGB 080h,000h,040h
;       RGB 0FFh,000h,080h
;       RGB 080h,000h,000h
;       RGB 0FFh,080h,000h
;       RGB 000h,080h,000h
;       RGB 000h,080h,040h
;       RGB 000h,000h,0FFh
;       RGB 000h,000h,0A0h
;       RGB 080h,000h,080h
;       RGB 080h,000h,0FFh
;       RGB 040h,000h,000h
;       RGB 080h,040h,000h
;       RGB 000h,040h,000h
;       RGB 000h,040h,040h
;       RGB 000h,000h,080h
;       RGB 000h,000h,040h
;       RGB 040h,000h,040h
;       RGB 040h,000h,080h
;       RGB 000h,000h,000h
;       RGB 080h,080h,000h
;       RGB 080h,080h,040h
;       RGB 080h,080h,080h
;       RGB 040h,080h,080h
;       RGB 0C0h,0C0h,0C0h
;       RGB 082h 082h,082h
;       RGB 0FFh,0FFh,0FFh
COLORTABLE     ends
end
