;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  UpdateColors - Translate palette indices (pixel values) within the    ;
;  specified rectangle. This function is called for 4 and 8 bit per      ;
;  boards containing palettes.                                           ;
;------------------------------------------------------------------------;
; 02/28/90   Original Version Written                      J.G.Littleton ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _target                        

;  Global Definitions
	.globl  _UpdateColors

;  Register Usage
Rpsize    .set    A0
Rwide     .set    A1
Rtall     .set    A2
Rorg      .set    A3
Rpitch    .set    A4
Rposn     .set    A5
Rlist     .set    A6
Rhtmp     .set    A7

;------------------------------------------------------------------------;
;  Arguments                                                             ;
;------------------------------------------------------------------------;
a         .struct               
StartX    .field 16             ;(short)
StartY    .field 16             ;(short)
xExt      .field 16             ;(short)
yExt      .field 16             ;(short)
pXlate    .field 32             ;(short *)ptr to xlate table in GSP mem
          .endstruct

;------------------------------------------------------------------------;
;  Translate pixel values within the specified rectangle based on the    ;
;  values in the supplied translate list.                                ; 
;------------------------------------------------------------------------;
_UpdateColors:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7
        setf    16,0,0
;  Pop arguments off stack
        Popc    A8                      ;pop pointer to arguments
        move    *A8(a.StartX),Rorg,1    ;get SrcY:SrcX of rect
        move    *A8(a.xExt),Rwide,0     ;get X extent of rect
        move    *A8(a.yExt),Rtall,0     ;get Y extent of rect
        move    *A8(a.pXlate),Rlist,1   ;get ptr to xlate table
        cvxyl   Rorg,Rorg
        move    DPTCH,Rpitch
        move    @PSIZE,Rpsize,0         ;get pixel size
        move    Rpsize,A8
        exgf    A8,0                    ;set field 0 = psize
nextline:
        move    Rwide,Rhtmp             ;set horizontal pixel count
        move    Rorg,Rposn              ;set line start address
hloop:
        move    *Rposn,A8,0             ;read a pixel
        sll     3,A8                    ;index into table
        add     Rlist,A8                ;add table offset 
        move    *A8,*Rposn,0            ;Replace pixel with table value
        add     Rpsize,Rposn            ;skip to next pixel
        dsjs    Rhtmp,hloop
;  Skip down a line
        add     Rpitch,Rorg
        dsjs    Rtall,nextline
ExitUpdateColor:
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7
        rets    2


