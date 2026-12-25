;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  Fill service routines                                                 ;
;                                                                        ;
;  This module contains various pattern fill subroutines which are       ;
;  intended to be called from assembly language in lieu of the 34020     ;
;  FILL instruction to perform pattern filling.                          ;
;                                                                        ;
;  All implied pixel processing operands and transparency are valid.     ;
;------------------------------------------------------------------------;
;  03/01/90   Original Version Written                    Asal/Littleton ;
;  11/15/90   Merged 34010 Routines for 34020             J.Westmoreland ;
;  05/01/91   Completely rewritten                        mda            ;
;  06/10/91   Fixed clipping problem                      mda            ;
;  08/09/91   Fixed 4bpp no vfill problem                 jcw            ;
;  08/15/91   Fixed Pattern Alignment Problem             Mike Denio     ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"
;  TMS340 Macro Definitions
        .mlib   "winmac.lib"
;  External References
        .global  _ppatnbuf, _target
;  Global Definitions
        .globl   _fillsrv20
        .globl   _colorFill, _expandFill

Rsaddr  .set    A0
Rdaddr  .set    A1
Rdydx   .set    A2
Ryeq1   .set    A3
Rlogm   .set    A6

;------------------------------------------------------------------------;
;  Only four fill service routines are mandatory: 0,2, 4, and 5.         ;
;  Service 0 can be used for 1, and 2 can be used for 3.                 ;
;------------------------------------------------------------------------;
_fillsrv20:
   .long  _xmcngFill  ;0, xy,     8x8x1 patn,       clipped, dy=n, gsp trans
   .long  _xmc1gFill  ;1, xy,     8x8x1 patn,       clipped, dy=1, gsp trans
   .long  _xccngFill  ;2, xy,     8x8xPSIZE patn,   clipped, dy=n, gsp trans
   .long  _xcc1gFill  ;3, xy,     8x8xPSIZE patn,   clipped, dy=1, gsp trans
   .long  _lmungFill  ;4, linear, 8x8x1 patn,     unclipped, dy=n, gsp trans
   .long  _lcungFill  ;5, linear, 8x8xPSIZE patn, unclipped, dy=n, gsp trans

;------------------------------------------------------------------------;
; AFILL00: SADDR = Address of 8x8x1 pattern                              ;
;          DADDR = Y:X destination address                               ;
;          DPTCH = Screen pitch                                          ;
;           DYDX = [DY,DX]                                               ;
;          PSIZE = 1,2,4,8,16                                            ;
;         FS 1,0 = 32,16                                                 ;
;          Clip  = Yes                                                   ;
;------------------------------------------------------------------------;
_xmcngFill:
        move    B7,-*SP,1
        clrc
        clip
        jrz     exit00
        move    B2,B10
        calla   _expandFill
exit00:
        move    *SP+,B7,1
        rets

;------------------------------------------------------------------------;
; AFILL04: SADDR = Address of 8x8x1 pattern                              ;
;          DADDR = Y:X destination address                               ;
;          DPTCH = Screen pitch                                          ;
;           DYDX = [1,DX]                                                ;
;          PSIZE = 1,2,4,8,16                                            ;
;         FS 1,0 = 32,16                                                 ;
;          Clip  = Yes                                                   ;
;------------------------------------------------------------------------;
_xmc1gFill:
        mmtm    SP,B1,B7,B13
        move    A8,-*SP,1
        clrc
        clip
        jrz     exit04
        move    B2,B10
        calla   _expandFill

exit04:
        move    *SP+,A8,1
        mmfm    SP,B1,B7,B13
        rets    0

;------------------------------------------------------------------------;
; xccngFill()  xy, 8x8xPSIZE patn, clipped, dy=n, gsp trans              ;
;                                                                        ;
; SADDR : Address of 8x8xPSIZE color pattern                             ;
; DADDR : Y:X destination address                                        ;
; DPTCH : Screen pitch                                                   ;
; DYDX  : Y:X extent of rectangle                                        ;
; PSIZE : 1,2,4,8, or 16 bits per pixel                                  ;
;                                                                        ;
; Destroys: B1,B2,B8,B9,B10,B11,B12,B13,B14                                          ;
;------------------------------------------------------------------------;
_xccngFill:
        move    B7,-*SP,1
        clrc
        clip
        jrz     finishup
        getps   B12
        movk    1,B14
        setf    1,0,0
        move    @_target+HPVRAM,B13,0
        jrz     call_cfill
        setf    5,0,0
        move    @CONTROL+10,B14,0
call_cfill:
        setf    16,0,0
        move    B2,B10
        calla   _colorFill

finishup:
        move    *SP+,B7,1
        rets

;------------------------------------------------------------------------;
; xcc1gFill()  xy, 8x8xPSIZE patn, clipped, dy=1, gsp trans              ;
;                                                                        ;
; SADDR : Address of 8x8xPSIZE color pattern                             ;
; DADDR : Y:X destination address                                        ;
; DPTCH : Screen pitch                                                   ;
; DYDX  : 1:X extent of rectangle                                        ;
; PSIZE : 1,2,4,8, or 16 bits per pixel                                  ;
;                                                                        ;
; Destroys: B10,B11,B12,B13,B14                                          ;
;------------------------------------------------------------------------;
_xcc1gFill:
        mmtm    SP,B1,B7,B8,B9
        move    A8,-*SP,1

        clrc
        clip
        jrz     exitc1
        getps   B12
        movk    1,B14
        setf    1,0,0
        move    @_target+HPVRAM,B13,0
        jrz     call_cfill1
        setf    5,0,0
        move    @CONTROL+10,B14,0
call_cfill1:
        setf    16,0,0
        move    B2,B10
        calla   _colorFill
exitc1:
        move    *SP+,A8,1
        mmfm    SP,B1,B7,B8,B9
        rets    0

;------------------------------------------------------------------------;
; lmungFill()  Linear, 8x8x1 patn, unclipped, dy=n, gsp trans            ;
;                                                                        ;
;  SADDR = Address of 8x8x1 pattern                                      ;
;  DADDR = Linear Destination address                                    ;
;   DYDX = [DY,DX]                                                       ;
;  PSIZE = 1,2,4,8,16                                                    ;
; FS 1,0 = 32,16                                                         ;
;    B10 = Y:X Destination address (used for alignment)                  ;
;  Clip  = no    (assumes windowing is off)                              ;
; Destroys B1,B10,B11,B12,B13,B14 and A8                                 ;
;------------------------------------------------------------------------;
_lmungFill:
        move    DADDR,OFFSET
        clr     DADDR

        calla   _expandFill

        rets

;------------------------------------------------------------------------;
; lcungFill()  Linear, 8x8xPSIZE patn, unclipped, dy=n, gsp trans        ;
;                                                                        ;
;  SADDR = Address of 8x8xPSIZE color pattern                             ;
;  DADDR = Linear Destination address                                    ;
;   DYDX = [DY,DX]                                                       ;
;  PSIZE = 1,2,4,8,16                                                    ;
; FS 1,0 = 32,16                                                         ;
;    B10 = Y:X Destination address (used for alignment)                  ;
;    B14 = 0 if VFILL can be used, 1 if not                              ;
;  Clip  = no    (assumes windowing is off)                              ;
; Destroys B1,B4,B8,B9,B10,B11,B12,B13,B14 and A8                        ;
;------------------------------------------------------------------------;
_lcungFill:
        getps   B12
        move    DADDR,OFFSET
        clr     DADDR

        calla   _colorFill

        rets

 .align

 .globl _expandFill
_expandFill:
        move    DYDX,A8
        srl     16,A8                   ;DY=lines to fill
        zext    DYDX,0
        ori     [1,0],DYDX
        movk    31,B1           ; 32       31     11111
        getps   B12             ; 16       30     11110
        lmo     B12,B12         ;  8       28     11100
        subk    26,B12          ;  4       24     11000
        sll     B12,B1          ;  2       16     10000
        and     B10,B1          ;  1        0     00000
        neg     B1

        move    OFFSET,-*SP,1
        move    DADDR,B11
        srl     16,B10
nextline00:
        move    B11,DADDR
;  Calculate Y index into pattern
        move    B10,B12
        sll     29,B12
        srl     29-3,B12
        add     SADDR,B12

        move    *B12,B13,0
        sll     24,B13          ;PP000000
        move    B13,B12
        srl     8,B12           ;00PP0000
        or      B12,B13         ;PPPP0000
        move    B13,B12
        srl     16,B12
        or      B12,B13
        rl      B1,B13

        pfill   XY

        add     DPTCH,OFFSET
        addk    1,B10
        dsj     A8,nextline00
        move    *SP+,OFFSET,1
        rets

 .align

 .globl _colorFill
_colorFill:
        btst    3,B12
        jrnz    colorFill8
        btst    0,B12
        jrnz    colorFill1

colorFill4:
        move    DYDX,A8
        srl     16,A8                   ;DY=lines to fill
        zext    DYDX,0
        ori     [1,0],DYDX
        cvxyl   DADDR,B11
        movk    5,B1
patn32:
        subk    29,B1
        srl     16,B10                  ;B10 = y index
        move    B14,B14
        jrnz    nextline4nv
nextline4:
        move    B11,DADDR
;  Calculate Y index into pattern
        move    B10,B12
        sll     29,B12
        srl     B1,B12
        add     SADDR,B12

        move    *B12+,B9,1
        vlcol
        vfill   L

        add     DPTCH,B11
        addk    1,B10
        dsj     A8,nextline4
        jruc    finishup1

nextline4nv:
        move    B11,DADDR
;  Calculate Y index into pattern
        move    B10,B12
        sll     29,B12
        srl     B1,B12
        add     SADDR,B12

        move    *B12+,B9,1
        fill    L

        add     DPTCH,B11
        addk    1,B10
        dsj     A8,nextline4nv
        jruc    finishup1

colorFill8:
        move    DYDX,A8
        srl     16,A8                   ;DY=lines to fill
        zext    DYDX,0
        ori     [1,0],DYDX
        movi    0F0F0F0Fh,B1
        movk    28,B12
        and     B10,B12
        neg     B12
        rl      B12,B1
        movk    8,B12
        move    SADDR,B13
check_patn:
        move    *B13+,B9,1
        move    *B13+,B8,1
        cmp     B8,B9
        jrnz    patn64
        dsjs    B12,check_patn
 .globl patn32_break
patn32_break:
        cvxyl   DADDR,B11
        movk    6,B1
        jruc    patn32

patn64:
        move    OFFSET,-*SP,1
        srl     16,B10                  ;B10 = y index
        move    DADDR,B11
        move    B14,B14
        jrnz    nextline8nv
nextline8:
        move    B11,DADDR
;  Calculate Y index into pattern
        move    B10,B12
        sll     29,B12
        srl     29-(3+3),B12
        add     SADDR,B12

        move    *B12+,B9,1
        move    *B12+,B8,1
        cmp     B8,B9
        jrz     use_fill
        move    B1,B13
 .globl _pfill_break
_pfill_break:
        pfill   XY
        add     DPTCH,OFFSET
        addk    1,B10
        dsj     A8,nextline8
        jruc    finishup2

 .globl _fill_break
_fill_break:
use_fill:
        cvxyl   DADDR,DADDR
        vlcol
        vfill   L
        add     DPTCH,OFFSET
        addk    1,B10
        dsj     A8,nextline8
        jruc    finishup2

nextline8nv:
        move    B11,DADDR
;  Calculate Y index into pattern
        move    B10,B12
        sll     29,B12
        srl     29-(3+3),B12
        add     SADDR,B12

        move    *B12+,B9,1
        move    *B12+,B8,1
        cmp     B8,B9
        jrz     use_fillxy
        move    B1,B13
        pfill   XY
        add     DPTCH,OFFSET
        addk    1,B10
        dsj     A8,nextline8nv
        jruc    finishup2

use_fillxy:
        fill    XY
        add     DPTCH,OFFSET
        addk    1,B10
        dsj     A8,nextline8nv
        jruc    finishup2

colorFill1:
        move    DYDX,B1
        srl     16,B1                   ;DY=lines to fill
        zext    DYDX,0
        ori     [1,0],DYDX
        move    DADDR,B11
nextline1:
        move    B11,DADDR
;  Calculate Y index into pattern
        move    B10,B12
        sll     29,B12
        srl     29,B12
        add     SADDR,B12

        move    *B12+,B9,0
        sll     24,B9           ;PP000000
        move    B9,B12
        srl     8,B12           ;00PP0000
        or      B12,B9          ;PPPP0000
        move    B9,B12
        srl     16,B12
        or      B12,B9
        fill    XY

        add     DPTCH,OFFSET
        addk    1,B10
        dsj     B1,nextline1
        jruc    finishup1

finishup2:
        move    *SP+,OFFSET,1
finishup1:
        rets

