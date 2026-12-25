;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  PolyLine                                                              ;
;                                                                        ;
;                                                                        ;
;------------------------------------------------------------------------;
;  10/02/88   Original Version Written                    J.G.Littleton  ;
;  03/06/89   Styled Line args pushed out of order        JGL            ;
;  05/15/89   Point data retrieved from offscreen buffer  JGL            ;
;  09/13/91   Pen is index instead of data                JO/JGL         ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _clipflag, _reset_wend, _posbuf
        .globl  _draw_line, _StyledLine, _styletable

;  Global Definitions
        .globl  _PolyLine 

;  Register Usage
Rsave   .set    A0
Rarg    .set    A1
Rflags  .set    A2
Rcnt    .set    A3
Rpt     .set    A4
Rx1     .set    A5
Ry1     .set    A6
Rx2     .set    A7
Ry2     .set    A9

;  Parameter Definition
a       .struct
Rop     .field 16               ;Raster OP
Flags   .field 16               ;option flags
PenFg   .field 16               ;pen foreground color
PenBg   .field 16               ;pen background color
Count   .field 16               ;Count
Points  .field 16               ;points start here  
        .endstruct

;------------------------------------------------------------------------;
;   Polyline                                                             ;
;------------------------------------------------------------------------;
_PolyLine:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9
        setf    16,0,0
        move    @CONTROL,Rsave,0        ;save CONTROL
        Popc    Rarg                    ;pop ptr to arguments
;
        move    *Rarg(a.Rop),A8,0       ;get raster op
        setf    5,0,0
        move    A8,@CONTROL+10,0
        setf    16,0,0
;
        move    *Rarg(a.Count),Rcnt,0   ;get count
        move    Rarg,Rpt
        addi    a.Points,Rpt
        cmpi    1000,Rcnt
        jrle    points_in_cs
        move    @_posbuf,Rpt,1          ;get pointer to OS buffer
points_in_cs:
        move    *Rarg(a.Flags),Rflags,0 ;get flags
        move    Rflags,A8
        srl     8,A8                    ;isolate pen index
        jrz     solidlines
        sll     5,A8                    ;index into styletable
        addi    _styletable,A8
        move    *A8,A8,1                ;get 32 bits of pen style data
        or      A8,A8
        jrz     exit_PolyLine           ;null pen
;------------------------------------------------------------------------;
;  Styled Polylines                                                      ;
;------------------------------------------------------------------------;
styledlines:
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.PenFg),COLOR1,1
        move    *B10(a.PenBg),COLOR0,1
    .else
        move    *B10(a.PenFg),COLOR1,0
        move    *B10(a.PenBg),COLOR0,0
        RepC
    .endif
        srl     2,Rcnt
        subk    1,Rcnt
;  Isolate bit 0 of flags (transparency)
        sll     32-1,Rflags
        srl     32-1,Rflags
styledloop:
        move    *Rpt+,Rx1,0             ;next x
        move    *Rpt+,Ry1,0             ;next y
        move    *Rpt,Rx2,0
        move    *Rpt(16),Ry2,0
;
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
        jruc    exit_PolyLine
;*----------------------------------------------------------------------*;
;*  Solid polylines                                                     *;
;*----------------------------------------------------------------------*;
solidlines:
    .if TRUECOLOR
        move    *Rarg(a.PenFg),A8,1     ;get foreground color
        move    A8,COLOR1
    .else
        move    *Rarg(a.PenFg),A8,0     ;get foreground color
        move    A8,COLOR1
        RepC1
    .endif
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
exit_PolyLine:
        move    @_clipflag,A8,0
        jrz     clipok
        clr     A8
        move    A8,@_clipflag,0
        clr     WSTART
        move    @_reset_wend,WEND,1     
clipok:
        move    Rsave,@CONTROL,0        ;restore CONTROL
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9
        rets    2

