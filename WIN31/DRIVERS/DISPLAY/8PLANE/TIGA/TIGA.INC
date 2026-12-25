;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: TIGA.INC                                                        ;
;                                                                        ;
;------------------------------------------------------------------------;
; 03/10/91 - Added PhysPen data structure - JGL                          ;
; 03/09/91 - Removed refs to savescreen, added Physbrush - JGL           ;
; 03-20-91 - New constants for new getfont file - Jeffrey Ort            ;
; 03/22/91 - Added nohostblt bit definition - MAD                        ;
; 04/10/91 - WINP flag added - JGL                                       ;
; 04/19/91 - Font cache contants changed - JGL                           ;
;------------------------------------------------------------------------;
;
MINREV          equ     0205h

;------------------------------------------------------------------------;
;  Structure for a physical (realized) PEN                               ;
;------------------------------------------------------------------------;
PhysPen		struc						    
  ppStyle	    db	0           ;pen style (solid, hollow, dashed..)
  ppColor	    dw	0           ;pen color
PhysPen  	ends	       

;------------------------------------------------------------------------;
;  Structure for a physical (realized) BRUSH                             ;
;------------------------------------------------------------------------;
PhysBrush   struc						    
  pbStyle	    db	0           ;brush style (solid, hollow, dashed..) 
PhysBrush   ends

PhysSBrush  struc
  pbsStyle      db  0           ;style (0=solid,1=hollow)
  pbsColor      dw  0           ;Closest match color index
  pbsFlags      db  0           ;1=color is exact match
  pbsCPatn      db  64 dup (?)  ;color brush dither pattern
  pbsMPatn      db  8  dup (?)  ;mono pattern version of brush
  pbsReserved   db  2  dup (?)  ;reserved
  pbsMagic      dw  0
PhysSBrush 	ends	       
 
PhysPBrush  struc
  pbpStyle      db  0           ;style (2=mono,3=hatch,4=color)
  pbpMPatn      db  8  dup (?)  ;mono pattern version of brush
  pbpBColor     dw  0           ;Background color (hatched only)
  pbpFColor     dw  0           ;Foreground color (hatched only)
  pbpReserved   db  0           ;reserved
  pbpCPatn      db  64 dup (?)  ;color brush pattern
  pbpMagic      dw  0
PhysPBrush 	ends	       

TPColor     struc
  tpcR          db  0
  tpcG          db  0
  tpcB          db  0
  tpcI          db  0
TPColor	    ends	       


;
WINP            equ     00000001h  ;Protected Mode bit in __WinFlags
ReplaceMode     equ     0       ;340 replace PPOP value
XORMode         equ     10      ;340 xor PPOP value
FONTMAX         equ     8       ;max num fonts that can be cached
MAX_SIZE_OF_FONTS equ   ((256/8)*FONTMAX)  
;
;Following are some equates used by the BoardBlt family:
;
NoHostBlit              equ     08h
SrcPresent              equ     10h
PatternPresent          equ     20h
DstPresent              equ     40h
TrailingNotPresent      equ     80h
;
;Following are the flags used by BlockMove:
;
NoExpansion             equ     0
MonoToColour            equ     1
ColourToMono            equ     2
;
XYToXY                  equ     0
LinearToXY              equ     4
XYToLinear              equ     8
LinearToLinear          equ     0ch
;
SrcIsMono               equ     0
SrcIsColour             equ     10h
DstIsMono               equ     0
DstIsColour             equ     20h
;
;  Windows Engine command numbers
;
EnableBoard             equ     0h
DisableBoard            equ     1h
EraseCursor             equ     2h
DefineFont              equ     3h
DeleteFont              equ     26h ;make 4 after
StandardStrBLT          equ     5h
JustifiedStrBLT         equ     6h
WidthVectorStrBLT       equ     7h
SetClippingRect         equ     8h
SetupCursorShape        equ     9h
BlockMoveBitmap         equ     0ah
BitBltSolidRect         equ     0bh
BitBltPatternRect       equ     0ch
FastBorderRect          equ     0dh
OutputRectangle         equ     0eh
OutputEllipse           equ     0fh
OutputPolygon           equ     10h
OutputPolyline          equ     11h
OutputScanlines         equ     12h
SetPixel                equ     13h
GetPixel                equ     14h
ScanLeftRight           equ     15h
LinearBitBltPatternRect equ     16h
SaveScreen              equ     17h
StretchCopy             equ     18h
GSPFloodFill            equ     19h
TUpdateColors           equ     1Ah     
TSetPalette             equ     1Bh     
TSetTranslateTable      equ     1Ch     
StartDIBAction          equ     1Dh
ContDIBAction           equ     1Eh
GetOutputSize           equ     1Fh
StartDIBToDev           equ     20h
ContDIBToDev            equ     21h
StartBBltAction         equ     22h
ContBBltAction          equ     23h
FontAlloc		        equ	    24h
AddChar			        equ	    25h
;
;Here's the C-Packet code for the Set Palette function:
;
SetPaletteCmd           equ     7E16h   
InitPaletteCmd          equ     3E1Fh
TSetPaletteEntry        equ     3E29h

;
;Following is a list of function equates for the TIGA driver:
;
ReplaceMode     equ     0
ANDMode         equ     1
XORMode         equ     10
ORMode          equ     8
NOTMode         equ     6
BlackMode       equ     3
WhiteMode       equ     12

;-------------------------------------------------------------------------;
;   Arguments for set_videomode()                                         ;
;-------------------------------------------------------------------------;
; Legal video modes
TIGA            Equ     -1
PREVIOUS        Equ     0
MDA             Equ     1
HERCULES        Equ     2
CGA             Equ     3
EGA             Equ     4
VGA             Equ     5
AI_8514         Equ     6
OFF_MODE        Equ     7
;
; Legal styles
NO_INIT         Equ     0
INIT_GLOBALS    Equ     1
INIT            Equ     3
INIT_GM         Equ     7
NO_ENABLE       Equ     04000h
CLR_SCREEN      Equ     08000h


OP_BITBLT           equ     1
OP_DEVICEBITMAPBITS equ     2
OP_FASTBORDER       equ     3
OP_OUTPUT           equ     4
OP_EXTTEXTOUT       equ     5
OP_STRETCHBLT       equ     6
OP_PIXEL            equ     7
