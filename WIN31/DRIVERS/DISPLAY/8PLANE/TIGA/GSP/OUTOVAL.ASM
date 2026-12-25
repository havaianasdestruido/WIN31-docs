;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  OutOval - Output Oval command                                         ;
;                                                                        ;
;------------------------------------------------------------------------;
; 11/21/88   Original Version Written                      J.G.Littleton ;
; 08/02/90   Added patnbrush trans check                   JGL           ;
; 09/12/90   Truecolor/Patn in memory, new brushflags      JGL           ;
; 04/03/91   Fg/Bg color for mono brushes, trans modified  JGL           ;
; 04/04/91   Reset rop for pen outlining                   JGL           ;
; 08/14/91   Trans disabled for monopatn and scn/mem dst   JGL           ;
; 09/13/91   Pen is index instead of data                  JO/JGL        ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   winmac.lib

;  External References
        .globl  _clipflag, _reset_wend, _cpsrv, _mpsrv
        .globl  _wDrawOval, _wFillOval, _wPFillOval, _wStyleOval
        .globl  _ppatnbuf, _settrans, _styletable

;  Global Definitions
        .globl  _OutOval 

;  Register Usage
Rsave   .set    A0
Rarg    .set    A1
Rflags  .set    A2
Rdaddr  .set    A3
Rdydx   .set    A4
Rsrv    .set    A5              

;  Parameter Definition
a       .struct
Rop     .field 16               ;Raster OP
Flags   .field 16               ;option flags
    .if TRUECOLOR
PenFg   .field 32               ;pen foreground color
PenBg   .field 32               ;pen background color
BrushFg .field 32               ;brush foreground color
BrushBg .field 32               ;brush background color
    .else
PenFg   .field 16               ;pen foreground color
PenBg   .field 16               ;pen background color
BrushFg .field 16               ;brush foreground color
BrushBg .field 16               ;brush background color
    .endif
DstxOrg .field 16               ;Dst screen X
DstyOrg .field 16               ;Dst screen Y
xExt    .field 16               ;X extent
yExt    .field 16               ;Y extent
        .endstruct

MONOTRANS       .set    0

;------------------------------------------------------------------------;
;   Output oval                                                          ;
;------------------------------------------------------------------------;
_OutOval:
        mmtm    SP,A0,A1,A2,A3,A4,A5
        setf    16,0,0
        move    @CONTROL,Rsave,0        ;save CONTROL
        Popc    Rarg                    ;pop pointer to args
;------------------------------------------------------------------------;
;  Get Raster Operation and Set 340 Pixel Processing                     ;
;------------------------------------------------------------------------;
        move    *Rarg(a.Rop),A8,0
        setf    5,0,0
        move    A8,@CONTROL+10,0
        setf    16,0,0
;                                       
        move    *Rarg(a.Flags),Rflags,0 ;get flags
        move    *Rarg(a.DstxOrg),Rdaddr,1 ;[Dsty:Dstx]
        move    *Rarg(a.xExt),Rdydx,1   ;[yExt:xExt]
;------------------------------------------------------------------------;
;  Check for brush first                                                 ;
;------------------------------------------------------------------------;
        move    Rflags,A8
        sll     32-4,A8
        srl     32-3,A8                 ;isolate brush style in 3 LSBS
        jrz     solid_brush             
        subk    1,A8
        jrz     brush_complete          ;null brush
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
    .if MONOTRANS 
        btst    B_TRANS,Rflags
        jrz     mb_nottrans
        calla   _settrans
    .endif
mb_nottrans:
service_set:
        Push    STK
        Pushc   Rsrv                    ;push service routine
        move    Rarg,A8
        move    @_ppatnbuf,A8,1         
        Pushc   A8                      ;push pattern
        Pushc   Rdaddr
        Pushc   Rdydx
        calla   _wPFillOval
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
        Pushc   Rdaddr
        Pushc   Rdydx                   
        calla   _wFillOval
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
;
        move    Rflags,A8
        srl     8,A8                    ;isolate pen style
        jrz     solid_pen
        sll     5,A8
        addi    _styletable,A8
        move    *A8,A8,1
        jrz     pen_complete            ;null pen
;------------------------------------------------------------------------;
;  Pattern (Styled) Pen                                                  ;
;------------------------------------------------------------------------;     
styled_pen:
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.PenFg),COLOR1,1
        move    *B10(a.PenBg),COLOR0,1
    .else
        move    *B10(a.PenFg),COLOR1,0
        move    *B10(a.PenBg),COLOR0,0
        RepC
    .endif
        Push    STK
        sll     32-2,Rflags
        srl     32-1,Rflags
        Pushc   Rflags                  ;push trans flag
        Pushc   A8                      ;push style mask
        Pushc   Rdaddr                  ;push srcy:dsty
        Pushc   Rdydx                   ;push height:width
        calla   _wStyleOval
        setf    16,0,0
        jruc    pen_complete
;------------------------------------------------------------------------;
;  Solid (Styled) Pen                                                    ;
;------------------------------------------------------------------------;     
solid_pen:
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.PenFg),COLOR1,1
    .else
        move    *B10(a.PenFg),COLOR1,0
        RepC1
    .endif
        Push    STK
        Pushc   Rdaddr
        Pushc   Rdydx
        calla   _wDrawOval
        setf    16,0,0
pen_complete:
        move    @_clipflag,A8,0
        jrz     exit_OutOval
        clr     A8
        move    A8,@_clipflag,0
        clr     WSTART
        move    @_reset_wend,WEND,1     
exit_OutOval:
        move    Rsave,@CONTROL,0        ;restore CONTROL
        mmfm    SP,A0,A1,A2,A3,A4,A5
        rets    2
