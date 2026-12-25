;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  ScanLines -  This routine is effectively a poly-horizontal scanlines. ;
;  It draws a series of 1 or more horizontal scans into a destination    ;
;  bitmap, which may either be the 340 screen, or an extracted line of   ;
;  memory bitmap which has been uploaded into 340 memory.                ;
;------------------------------------------------------------------------;
;  10/02/88   Original Version Written                    J.G.Littleton  ;
;  07/10/90   Added transparency support                  JGL            ;
;  09/12/90   Truecolor/Patn in memory, new brushflags    JGL            ;
;  04/03/91   Modified transparency                       JGL            ;
;  08/14/91   Trans disabled for monopatn and scn/mem dst JGL            ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _mpsrv, _cpsrv, _ppatnbuf, _clipflag, _reset_wend

;  Global Definitions
        .globl  _ScanLines, _settrans 

;  Register Usage
Rsave   .set    A0
Rarg    .set    A1
Rflags  .set    A2
Rcnt    .set    A3
Rpt     .set    A4
Rx1     .set    A5
Rx2     .set    A6
Ry      .set    A7
Rsrv    .set    A9
Rpsiz   .set    A10

;  Parameter Definition
a       .struct
DstBm   .field 32                       ;ptr to dst bitmap   
Rop     .field 16                       ;Raster OP
DstY    .field 16
Flags   .field 16                       ;option flags
    .if TRUECOLOR
PenFg   .field 32                       ;foreground color
PenBg   .field 32                       ;background color
    .else
PenFg   .field 16                       ;foreground color
PenBg   .field 16                       ;background color
    .endif
Style   .field 16                       ;pen style mask
Count   .field 16                       ;Count
Points  .field 16                    
        .endstruct

MONOTRANS       .set    0

;------------------------------------------------------------------------;
;   ScanLines                                                            ;
;------------------------------------------------------------------------;
_ScanLines:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10
        mmtm    SP,B4
        setf    16,0,0                  
        move    @CONTROL,Rsave,0        ;Save CONTROL
        move    @PSIZE,Rpsiz,0          ;Save PSIZE
        Popc    Rarg
;  Set the Raster Operation
        move    *Rarg(a.Rop),A8,0       ;get raster op
        setf    5,0,0
        move    A8,@CONTROL+10,0
        setf    16,0,0
;  Compute the scanline count and get the address of the scan list
        move    *Rarg(a.Count),Rcnt,0
        srl     2,Rcnt
        move    Rarg,Rpt
        addi    a.Points,Rpt
;
        move    *Rarg(a.Flags),Rflags,0 ;get flags           
        move    *Rarg(a.DstY),Ry,0
        move    *Rarg(a.DstBm),A8,1     ;get ptr to dstbm
        jrz     dstisScreen
;------------------------------------------------------------------------;
;  Destination bitmap is memory. We can use the normal XY drawing loops  ;
;  if we play a few tricks.                                              ;
;                                                                        ;
;  1) Set OFFSET to the start of the memory scanline                     ;
;  2) Use Ry to precompute the index into the pattern into SADDR         ;
;  3) Clear Ry so no Y computations will be performed later              ;
;------------------------------------------------------------------------;
dstisMemory:
        move    A8,OFFSET
        btst    B_DSTBM,Rflags
        jrnz    dstbmoem
        movk    1,A8
        move    A8,@PSIZE,0
dstbmoem:
        move    Rflags,A8
        sll     32-4,A8
        srl     32-3,A8
        jrz     dm_brsolid              ;Solid brush
        subk    1,A8
        jrz     dm_brpen                ;hollow brush, use pen
        subk    1,A8
        jrz     dm_brmono               ;mono brush
        subk    1,A8
        jrz     dm_brhatch              ;hatched
;  Color brush
        move    @_cpsrv,Rsrv,1
        move    @_ppatnbuf,SADDR,1
        move    Ry,B10
        sll     32-3,B10
        srl     32-(3+3),B10
        cvxyl   B10,B10
        sub     OFFSET,B10
        add     B10,SADDR
        clr     Ry
        jruc    do_scanlines
dm_brsolid:
        movi    srv_fillxy,Rsrv
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.PenFg),COLOR1,1
    .else
        move    *B10(a.PenFg),COLOR1,0
        RepC1
    .endif
        clr     Ry
        jruc    do_scanlines
dm_brpen:
        move    Rarg,SADDR
        addi    a.Style,SADDR
        move    @_mpsrv,Rsrv,1
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.PenFg),COLOR1,1
        move    *B10(a.PenBg),COLOR0,1
    .else
        move    *B10(a.PenFg),COLOR1,0
        move    *B10(a.PenBg),COLOR0,0
        RepC
    .endif
        btst    B_TRANS,Rflags
        jrz     dm_brpen_nottrans
        callr   _settrans
dm_brpen_nottrans:
        clr     Ry
        jruc    do_scanlines
dm_brhatch:
        move    @_ppatnbuf,SADDR,1
        move    @_mpsrv,Rsrv,1
        move    Ry,B10
        sll     32-3,B10
        srl     32-(3+3),B10
        add     B10,SADDR
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.PenFg),COLOR1,1
        move    *B10(a.PenBg),COLOR0,1
    .else
        move    *B10(a.PenFg),COLOR1,0
        move    *B10(a.PenBg),COLOR0,0
        RepC
    .endif
        btst    B_TRANS,Rflags
        jrz     dm_brhatch_nottrans
        callr   _settrans
dm_brhatch_nottrans:
        clr     Ry
        jruc    do_scanlines
dm_brmono:
        move    @_ppatnbuf,SADDR,1
        move    @_mpsrv,Rsrv,1
        move    Ry,B10
        sll     32-3,B10
        srl     32-(3+3),B10
        add     B10,SADDR
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.PenFg),COLOR0,1
        move    *B10(a.PenBg),COLOR1,1
    .else
        move    *B10(a.PenFg),COLOR0,0
        move    *B10(a.PenBg),COLOR1,0
        RepC
    .endif
    .if MONOTRANS
        btst    B_TRANS,Rflags
        jrz     dm_brmono_nottrans
        callr   _settrans
    .endif
dm_brmono_nottrans:
        clr     Ry
        jruc    do_scanlines
;------------------------------------------------------------------------;
;  Destination bitmap is the screen                                      ;
;------------------------------------------------------------------------;
dstisScreen:
        move    Rflags,A8
        sll     32-4,A8
        srl     32-3,A8
        jrz     ds_brsolid              ;Solid brush
        subk    1,A8
        jrz     ds_brpen                ;hollow brush, use pen
        subk    1,A8
        jrz     ds_brmono               ;mono brush
        subk    1,A8
        jrz     ds_brhatch              ;hatched
;  Color brush
        move    @_ppatnbuf,SADDR,1
        move    @_cpsrv,Rsrv,1
        jruc    do_scanlines
ds_brsolid:
        movi    srv_fillxy,Rsrv
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.PenFg),COLOR1,1
    .else
        move    *B10(a.PenFg),COLOR1,0
        RepC1
    .endif
        jruc    do_scanlines
ds_brpen:
        move    Rarg,SADDR
        addi    a.Style,SADDR
        move    @_mpsrv,Rsrv,1
        move    Ry,A8
        sll     32-3,A8
        srl     32-6,A8
        move    A8,B11
        sub     B11,SADDR
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.PenFg),COLOR1,1
        move    *B10(a.PenBg),COLOR0,1
    .else
        move    *B10(a.PenFg),COLOR1,0
        move    *B10(a.PenBg),COLOR0,0
        RepC
    .endif
        btst    B_TRANS,Rflags
        jrz     ds_brpen_nottrans
        callr   _settrans
ds_brpen_nottrans:
        jruc    do_scanlines
ds_brhatch:
        move    @_ppatnbuf,SADDR,1
        move    @_mpsrv,Rsrv,1
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.PenFg),COLOR1,1
        move    *B10(a.PenBg),COLOR0,1
    .else
        move    *B10(a.PenFg),COLOR1,0
        move    *B10(a.PenBg),COLOR0,0
        RepC
    .endif
        btst    B_TRANS,Rflags
        jrz     ds_brhatch_nottrans
        callr   _settrans
ds_brhatch_nottrans:
        jruc    do_scanlines
ds_brmono:
        move    @_ppatnbuf,SADDR,1
        move    @_mpsrv,Rsrv,1
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.PenFg),COLOR0,1
        move    *B10(a.PenBg),COLOR1,1
    .else
        move    *B10(a.PenFg),COLOR0,0
        move    *B10(a.PenBg),COLOR1,0
        RepC
    .endif
    .if MONOTRANS
        btst    B_TRANS,Rflags
        jrz     ds_brmono_nottrans
        callr   _settrans
    .endif
ds_brmono_nottrans:
;------------------------------------------------------------------------;
;  Scanline common drawing loop                                          ;
;------------------------------------------------------------------------;
do_scanlines:
        sll     16,Ry
        movi    [1,0],DYDX
ps_loop:
        move    *Rpt+,Rx1,0             ;get X1
        move    *Rpt+,Rx2,0             ;get X2
        move    Rx1,DADDR               
        move    Ry,B10                  
        movy    B10,DADDR               ;DADDR = [Ry:Rx1]
        sub     Rx1,Rx2                 
        jrn     ps_nowidth
        move    Rx2,B10
        movx    B10,DYDX
        call    Rsrv
ps_nowidth:
        dsjs    Rcnt,ps_loop
CheckClip:
        move    @_clipflag,A8,0
        jrz     ExitScanLines
        clr     A8
        move    A8,@_clipflag,0
        clr     WSTART
        move    @_reset_wend,WEND,1     
ExitScanLines:
        move    Rsave,@CONTROL,0        ;restore CONTROL
        move    Rpsiz,@PSIZE,0          ;restore PSIZE
        mmfm    SP,B4
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10
        rets    2

srv_fillxy:
        fill    XY
        rets    0

;------------------------------------------------------------------------;
;  SetTrans() -                                                          ;
;------------------------------------------------------------------------;
_settrans:
        move    COLOR1,COLOR1           ;if FgColor black?        
        jrnz    regtrans                ;no, 340 trans will do...
        clr     COLOR0
        not     COLOR0                  ;COLOR0 = 0xFFFFFFFF
        setf    5,0,0                           
        movk    1,B14                                    
        move    B14,@CONTROL+10,0       ;set AND as PPOP
        jruc    trans_set
regtrans:
        clr     COLOR0
        setf    1,0,0
        movk    1,B14
        move    B14,@CONTROL+5,0
trans_set:
        setf    16,0,0
        rets    0 
