;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  OutPoly - Output polygon command                                      ;
;                                                                        ;
;------------------------------------------------------------------------;
; 09/28/89   Original Version Written                      J.G.Littleton ;
; 03/08/90   Forgot to restore CONTROL                     JGL           ;
; 09/12/90   Truecolor/Patn in memory, new brushflags      JGL           ;
; 04/04/91   Fg/Bg color for mono brushes, trans modified  JGL           ;
; 04/04/91   Reset rop for pen outlining                   JGL           ;
; 08/08/91   Swap colors on Mono Brush                     MAD           ;
; 09/13/91   Pen is index instead of data                  JO/JGL        ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _clipflag, _reset_wend, _cpsrv, _mpsrv
        .globl  _fillpoly, _patnfillpoly, _tmppolybuf
        .globl  _draw_line, _StyledLine, _ppatnbuf
        .globl  _settrans, _styletable

;  Global Definitions
        .globl  _OutPoly 

;  Register Usage
Rsave   .set    A0
Rarg    .set    A1
Rflags  .set    A2
Rsrv    .set    A3
Rpt     .set    A4
Rx1     .set    A5
Rx2     .set    A6
Ry1     .set    A7
Ry2     .set    A9
Rcnt    .set    A10

;  Parameter Definition
a       .struct
Rop     .field 16               ;Raster OP
Flags   .field 16               ;option flags
PenFg   .field 16               ;pen foreground color
PenBg   .field 16               ;pen background color
BrushFg .field 16               ;brush foreground color
BrushBg .field 16               ;brush background color
Count   .field 16 
Points  .field 16               ;point list starts here     
        .endstruct

;------------------------------------------------------------------------;
;   Output polygon                                                       ;
;------------------------------------------------------------------------;
_OutPoly:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10
        setf    16,0,0
        move    @CONTROL,Rsave,0        ;save CONTROL
        Popc    Rarg                    ;pop pointer to arguments
;------------------------------------------------------------------------;
;  Get Raster Operation and Set 340 Pixel Processing                     ;
;------------------------------------------------------------------------;
        move    *Rarg(a.Rop),A8,0
        setf    5,0,0
        move    A8,@CONTROL+10,0
        setf    16,0,0
;------------------------------------------------------------------------;
;  Check for brush first                                                 ;
;------------------------------------------------------------------------;
        move    *Rarg(a.Flags),Rflags,0
        move    Rflags,A8
        sll     32-4,A8
        srl     32-3,A8                 ;isolate brush options
        jrz     solid_brush
        subk    1,A8
        jrz     brush_complete          ;null brush
;------------------------------------------------------------------------;
;  Pattern brush                                                         ;
;------------------------------------------------------------------------;     
pattern_brush:
        subk    1,A8
        jrz     its_mono
        subk    1,A8
        jrz     its_hatched
        move    @_cpsrv,Rsrv,1
        jruc    service_set
its_hatched:        
        move    @_mpsrv,Rsrv,1
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.BrushFg),COLOR1,1
        move    *B10(a.BrushBg),COLOR0,1
    .else
        move    *B10(a.BrushFg),COLOR1,0
        move    *B10(a.BrushBg),COLOR0,0
        RepC
    .endif
        btst    B_TRANS,Rflags
        jrz     hb_nottrans
        calla   _settrans
hb_nottrans:
        jruc    service_set
its_mono:        
        move    @_mpsrv,Rsrv,1
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.BrushFg),COLOR0,1
        move    *B10(a.BrushBg),COLOR1,1
    .else
        move    *B10(a.BrushFg),COLOR0,0
        move    *B10(a.BrushBg),COLOR1,0
        RepC
    .endif
service_set:
        Push    STK
        move    Rarg,A8
        move    @_ppatnbuf,A8,1
        Pushc   A8
        Pushc   Rsrv
        clr     A8
        movi    _tmppolybuf,A8
        Pushc   A8
        move    Rarg,Rpt
        addi    a.Points,Rpt
        Pushc   Rpt
        move    *Rarg(a.Count),A8,0
        srl     2,A8                         
        subk    1,A8                         
        Pushc   A8
;  patnfillpoly( n, points, ebuf, fillsrv, patnaddr)
        calla   _patnfillpoly           
        setf    16,0,0
        jruc    brush_complete
;------------------------------------------------------------------------;
;  Solid Brush                                                           ;
;------------------------------------------------------------------------;
solid_brush:
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.BrushFg),COLOR1,1
    .else
        move    *B10(a.BrushFg),COLOR1,0
        RepC1
    .endif
        Push    STK
        clr     A8
        movi    _tmppolybuf,A8
        Pushc   A8                      ;fillpoly(n, Points, fillbuf)
        move    Rarg,Rpt
        addi    a.Points,Rpt
        Pushc   Rpt
        move    *Rarg(a.Count),A8,0
        srl     2,A8                         
        subk    1,A8                         
        Pushc   A8
        calla   _fillpoly
        setf    16,0,0
brush_complete:        
;------------------------------------------------------------------------;
;  Check for pen                                                         ;
;------------------------------------------------------------------------;
        clr     A8
        setf    1,0,0
        move    A8,@CONTROL+5,0         ;kill trans
        setf    5,0,0
        move    *Rarg(a.Rop),A8,0
        move    A8,@CONTROL+10,0        ;rstr rop
        setf    16,0,0
        move    Rflags,A8
        srl     8,A8                    ;get pattern style
        jrz     solidlines       
        sll     5,A8
        addi    _styletable,A8
        move    *A8,A8,1
        jrz     pen_complete
;*----------------------------------------------------------------------*;
;*  Styled polylines                                                    *;
;*----------------------------------------------------------------------*;
styledlines:
        move    Rarg,Rpt
        addi    a.Points,Rpt
        move    Rarg,B10
        move    *B10(a.PenFg),COLOR1,0
        move    *B10(a.PenBg),COLOR0,0
        RepC
        move    *Rarg(a.Count),Rcnt,0
        srl     2,Rcnt
        subk    1,Rcnt
;  Isolate bit 0 of flags (transparency)
        sll     32-1,Rflags
        srl     32-1,Rflags
;  Replicate 8 bit style mask throughout all 32 bits of A8
        move    A8,Rx1
        sll     8,A8
        or      Rx1,A8
        move    A8,Rx1
        sll     16,A8                   
        or      Rx1,A8                  
styledloop:
        move    *Rpt+,Rx1,0             ;next x
        move    *Rpt+,Ry1,0             ;next y
        move    *Rpt,Rx2,0
        move    *Rpt(16),Ry2,0
        push    STK
        pushc   Rflags                  ;push trans flag
        pushc   A8                      ;push style mask
        pushc   Ry2
        pushc   Rx2
        pushc   Ry1
        pushc   Rx1
        calla   _StyledLine             ;rotated mask is returned in A8
        setf    16,0,0
        dsjs    Rcnt,styledloop
        jruc    pen_complete
;*----------------------------------------------------------------------*;
;*  Solid polylines                                                     *;
;*----------------------------------------------------------------------*;
solidlines:
        move    Rarg,Rpt
        addi    a.Points,Rpt              
        move    *Rarg(a.PenFg),A8,0     ;get foreground color
        move    A8,COLOR1
        RepC1
        move    *Rarg(a.Count),Rcnt,0
        srl     2,Rcnt
        subk    1,Rcnt
solidloop:
        move    *Rpt+,Rx1,0              ;next x
        move    *Rpt+,Ry1,0              ;next y
        move    *Rpt,Rx2,0
        move    *Rpt(16),Ry2,0
        push    STK
        pushc   Ry2
        pushc   Rx2
        pushc   Ry1
        pushc   Rx1
        calla   _draw_line
        setf    16,0,0
        dsjs    Rcnt,solidloop
pen_complete:
        move    @_clipflag,A8,0
        jrz     exit_OutPoly
        clr     A8
        move    A8,@_clipflag,0
        clr     WSTART
        move    @_reset_wend,WEND,1     
exit_OutPoly:
        move    Rsave,@CONTROL,0
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10
        rets    2
