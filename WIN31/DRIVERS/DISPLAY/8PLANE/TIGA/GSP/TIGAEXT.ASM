;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  TIGAEXT - This file declares all of the functions contained within    ;
;  the relocatable load module.                                          ;
;------------------------------------------------------------------------;
;  12/09/88   Original Version Written                     J.G.Littleton ;
;  03/15/91   New font functions added                     JGL           ;
;------------------------------------------------------------------------;
;  External References
        .globl  _EnableBoard,_DisableBoard,_EraseCursor     
        .globl  _StrBlt,_JFStrBlt,_CWStrBlt        
        .globl  _SetClipRect,_SetCursorShape
        .globl  _FastBorder,_OutOval,_OutPoly
        .globl  _PolyLine,_ScanLines,_SetPixel,_GetPixel,_ScanLR          
        .globl  _SrBkgnd
        .globl  _UpdateColors,_SetPalette,_SetXlate            
        .globl  _DIBstart,_DIBcont,_DIBbytesout
        .globl  _DIBToDevStart,_DIBToDevCont             
        .globl  _BBstart, _BBcont             
        .globl  _BBFillRect, _BlockMove;,_BBPFillRect,_BBLPFillRect
        .globl  _FontAlloc, _FontAddGlyph, _FontDelete
        .globl  _StretchCopy

;------------------------------------------------------------------------;
;  SECTION DECLARATION                                                   ;
;------------------------------------------------------------------------;
        .sect   ".TIGAEXT"              ;start section
        .def    _winmodule
_winmodule:
        .long   _EnableBoard            ;  0  0h
        .long   _DisableBoard           ;  1  1h
        .long   _EraseCursor            ;  2  2h
        .long   0                       ;  3  3h
        .long   0                       ;  4  4h
        .long   _StrBlt                 ;  5  5h
        .long   _JFStrBlt               ;  6  6h
        .long   _CWStrBlt               ;  7  7h
        .long   _SetClipRect            ;  8  8h
        .long   _SetCursorShape         ;  9  9h
        .long   _BlockMove              ; 10  Ah  [ BlockMove   ]
        .long   _BBFillRect             ; 11  Bh  [ BBFillRect  ]
        .long   0;_BBPFillRect          ; 12  Ch  [ BBPFillRect ]
        .long   _FastBorder             ; 13  Dh
        .long   0                       ; 14  Eh  RESERVED
        .long   _OutOval                ; 15  Fh
        .long   _OutPoly                ; 16 10h
        .long   _PolyLine               ; 17 11h
        .long   _ScanLines              ; 18 12h
        .long   _SetPixel               ; 19 13h
        .long   _GetPixel               ; 20 14h
        .long   _ScanLR                 ; 21 15h
        .long   0;_BBLPFillRect         ; 22 16h  [ BBLPFillRect ]
        .long   _SrBkgnd                ; 23 17h
        .long   _StretchCopy            ; 24 18h
        .long   0                       ; 25 19h  [ FloodFill   ]
        .long   _UpdateColors           ; 26 1Ah
        .long   _SetPalette             ; 27 1Bh
        .long   _SetXlate               ; 28 1Ch
        .long   _DIBstart               ; 29 1Dh
        .long   _DIBcont                ; 30 1Eh
        .long   _DIBbytesout            ; 31 1Fh
        .long   _DIBToDevStart          ; 32 20h
        .long   _DIBToDevCont           ; 33 21h
        .long   _BBstart                ; 34 22h
        .long   _BBcont                 ; 35 23h
        .long   _FontAlloc              ; 36 24h
        .long   _FontAddGlyph           ; 37 25h
        .long   _FontDelete             ; 38 26h
        .text                           ;end section 
