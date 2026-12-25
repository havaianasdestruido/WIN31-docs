;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;                                                                        ;
;                                                                        ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _get_nearest_color, _tmppolybuf

;  Global Definitions
        .globl   ds00_dib24srv
        .globl   ds01_dib24srv

Rctbl   .set    A0
Rtmp    .set    A1
Rindex  .set    A2
Rrmask  .set    A3
Rbmask  .set    A4
Rgmask  .set    A5
Rdaddr  .set    A6
Rmsb    .set    A7


ds00_dib24srv:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7
        move    B13,B13
        jrnz    ds00_dib24srv_cont
        getst   B13
        movi    256,B12
        movi    _tmppolybuf,B11
        setf    16,0,0
        clr     B14
ds00_dib24srv_lp:
        move    B14,*B11+,0
        dsjs    B12,ds00_dib24srv_lp
        putst   B13
ds00_dib24srv_cont:
        movi    _tmppolybuf,Rctbl
        movi    000000C0h,Rbmask
        movi    0000E000h,Rgmask
        movi    00E00000h,Rrmask
        movi    8000h,Rmsb
        move    DYDX,B11
        srl     16,B11
        sll     16,DYDX
        srl     16,DYDX
ds00_dib24_LoopV:
        move    SADDR,B12
        move    DADDR,B14
        move    DYDX,B13
ds00_dib24_LoopH:
        move    *B12+,COLOR0,0          ;get DI Logical pixel 
        move    COLOR0,A8               
        and     Rbmask,A8
        srl     6-4,A8
        move    A8,Rindex
        move    COLOR0,A8
        and     Rgmask,A8
        srl     8+5-2-4,A8
        or      A8,Rindex
        move    COLOR0,A8
        and     Rrmask,A8
        srl     16+5-5-4,A8
        or      A8,Rindex
        add     Rctbl,Rindex
        movk    16,Rtmp
        exgf    Rtmp,1
        move    *Rindex,A8,1
        exgf    Rtmp,1
        jrz     ds00_mapcolor
        sll     1,A8
        srl     1,A8
;       andn    Rmsb,A8
        move    A8,COLOR1
ds00_writecolor:
        move    COLOR1,*B14+,1
        dsjs    B13,ds00_dib24_LoopH
ds00_dib24_skip:
        add     SPTCH,SADDR
        add     DPTCH,DADDR
        dsj     B11,ds00_dib24_LoopV
        jruc    ds00_dib24_Exit
ds00_mapcolor:
        callr   matchcolor
        move    A8,COLOR1
        or      Rmsb,A8
        movk    16,Rtmp
        exgf    Rtmp,1
        move    A8,*Rindex,1
        exgf    Rtmp,1
        jruc    ds00_writecolor
ds00_dib24_Exit:        
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7
        rets    0


ds01_dib24srv:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7
        move    B13,B13
        jrnz    ds01_dib24srv_cont
        getst   B13
        movi    256,B12
        movi    _tmppolybuf,B11
        setf    16,0,0
        clr     B14
ds01_dib24srv_lp:
        move    B14,*B11+,0
        dsjs    B12,ds01_dib24srv_lp
        putst   B13
ds01_dib24srv_cont:
        movi    _tmppolybuf,Rctbl
        movi    000000C0h,Rbmask
        movi    0000E000h,Rgmask
        movi    00E00000h,Rrmask
        movi    8000h,Rmsb
        move    DYDX,B11
        srl     16,B11
        sll     16,DYDX
        srl     16,DYDX
        move    DADDR,Rdaddr
        neg     DPTCH
        cvxyl   DADDR,DADDR
        neg     DPTCH
ds01_dib24_LoopV:
        cpw     Rdaddr,A8
        andi    0180h,A8
        jrnz    ds01_dib24_skip
        move    SADDR,B12
        move    DADDR,B14
        move    DYDX,B13
ds01_dib24_LoopH:
        move    *B12+,COLOR0,0          ;get DI Logical pixel 
        move    COLOR0,A8               
        and     Rbmask,A8
        srl     6-4,A8
        move    A8,Rindex
        move    COLOR0,A8
        and     Rgmask,A8
        srl     8+5-2-4,A8
        or      A8,Rindex
        move    COLOR0,A8
        and     Rrmask,A8
        srl     16+5-5-4,A8
        or      A8,Rindex
        add     Rctbl,Rindex
        movk    16,Rtmp
        exgf    Rtmp,1
        move    *Rindex,A8,1
        exgf    Rtmp,1
        jrz     ds01_mapcolor
        sll     1,A8
        srl     1,A8
;       andn    Rmsb,A8
        move    A8,COLOR1
ds01_writecolor:
        move    COLOR1,*B14+,1
        dsjs    B13,ds01_dib24_LoopH
ds01_dib24_skip:
        movi    [1,0],A8
        subxy   A8,Rdaddr
        add     SPTCH,SADDR
        add     DPTCH,DADDR
        dsj     B11,ds01_dib24_LoopV
        jruc    ds01_dib24_Exit
ds01_mapcolor:
        callr   matchcolor
        move    A8,COLOR1
        or      Rmsb,A8
        movk    16,Rtmp
        exgf    Rtmp,1
        move    A8,*Rindex,1
        exgf    Rtmp,1
        jruc    ds01_writecolor
ds01_dib24_Exit:        
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7
        rets    0

;------------------------------------------------------------------------;
;  matchcolor() - COLOR0=logical color, returns A8=physical              ;
;  Trashes B10                                                           ;
;------------------------------------------------------------------------;
matchcolor:
        getst   B10
        setf    32,0,1
        Push    STK
        clr     A8
        Pushc   A8                      ;push intensity
        move    COLOR0,A8
        and     Rbmask,A8
;        sll     24,A8
;        srl     24,A8                   ;isolate blue (bits 0-7)
        Pushc   A8                      ;push blue
        move    COLOR0,A8
        and     Rgmask,A8
        srl     8,A8
;        sll     16,A8
;        srl     24,A8                   ;isolate green (bits 8-15)
        Pushc   A8                      ;push green
        move    COLOR0,A8
        and     Rrmask,A8
        srl     16,A8
;        sll     8,A8
;        srl     24,A8                   ;isolate red (bits 16-23)
        Pushc   A8                      ;push red
        calla   _get_nearest_color
        putst   B10
        rets    0
