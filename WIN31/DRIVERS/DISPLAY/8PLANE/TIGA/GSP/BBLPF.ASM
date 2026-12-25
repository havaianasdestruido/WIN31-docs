;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  BBLPFillRect - Draw an unbordered patterned rectangle. The drawing    ;
;  mode is always opaque and unclipped. The pattern size is 8x8x1.       ;
;                                                                        ;
;------------------------------------------------------------------------;
;  11/21/88   Original Version Written                     J.G.Littleton ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References

;  Global Definitions
        .globl  _BBLPFillRect 

;  Register Usage
Rsave   .set    A0

Rarg    .set    A1
Rltmp   .set    A1              ;can be used in loop

Rdaddr  .set    A2
Rdydx   .set    A3
Rcnt    .set    A4
Rpix    .set    A5              ;used to save PSIZE

;  Parameter Definition
a       .struct
xOrg    .field 16               ;DstxOrigin
yOrg    .field 16               ;DstyOrigin
lDaddr  .field 32               ;Dst Linear address
xExt    .field 16               ;xExtent
yExt    .field 16               ;yExtent
Pitch   .field 16               ;Dpitch        
    .if TRUECOLOR
BrushFg .field 32               ;Pattern foreground color
BrushBg .field 32               ;Pattern background color
    .else
BrushFg .field 16               ;Pattern foreground color
BrushBg .field 16               ;Pattern background color
    .endif
Rop     .field 16               ;Raster OP
Patn    .field 16               ;8x8x1 pattern data starts here
        .endstruct        

;------------------------------------------------------------------------;
;   Draw an unbordered pattern rectangle without clipping                ;
;------------------------------------------------------------------------;
_BBLPFillRect:
        mmtm    SP,A0,A1,A2,A3,A4,A5
        setf    16,0,0
        move    @CONTROL,Rsave,0        ;save CONTROL
        move    @PSIZE,Rpix,0
        Popc    Rarg                    ;pop pointer to args
        move    *Rarg(a.lDaddr),Rdaddr,1
        move    *Rarg(a.xExt),Rdydx,1
        move    Rarg,B10
        move    *B10(a.BrushFg),COLOR1,0
        move    *B10(a.BrushBg),COLOR0,0
        move    *B10(a.xOrg),B14,1        ;Y:X dst address (for alignment)
        RepC
;------------------------------------------------------------------------;
;  Fetch Raster Operation and Set 340 Pixel Processing                   ;
;------------------------------------------------------------------------;
        move    *B10(a.Rop),B11,0       ;get Rop
        setf    5,0,0
        move    B11,@CONTROL+10,0       ;set PP option
        setf    16,0,0
        move    Rdydx,Rcnt
        srl     16,Rcnt
        move    Rarg,SADDR
        addi    a.Patn,SADDR 
        zext    Rdydx,0
        ori     [1,0],Rdydx
        move    *Rarg(a.Pitch),Rltmp,0
nextline:        
        move    Rdaddr,DADDR
        move    Rdydx,DYDX
        callr   _lphline
        add     Rltmp,Rdaddr
        addi    [1,0],B14
        dsjs    Rcnt,nextline      
exit_BBLPFillRect:
        move    Rsave,@CONTROL,0        ;restore CONTROL
        move    Rpix,@PSIZE,0
        mmfm    SP,A0,A1,A2,A3,A4,A5
        rets    2

;********************************************************
;   Horizontal Line service routine #6
;
;   Linear Pattern fill with 8x8x1 pattern.
;
;   Entry: SADDR = Pattern address
;          DADDR = Linear Destination address
;          B14   = Y:X Destination address (used for patn alignment)
;   Notes: B10,B11,B12,B13 are destroyed
;********************************************************
_lphline:
        mmtm   SP,B0,B1,B2,B3,B7,B8,B14
        setf   16,0,0
        zext   DYDX,0             ;clear DY
        move   DYDX,COLOR0        ;save DX
;   Calculate Y index into pattern
        move   B14,B10
        sll    16-3,B10
        srl    32-3,B10           ;isolate 3 LSBs of Y (0-7)
        sll    3,B10              ;mult by 8 (bit width of pattern)
        add    B10,SADDR          ;Y offset into pattern
;   Calculate X index into pattern
        move   B14,B10
        sll    32-3,B10
        srl    32-3,B10           ;isolate 3 LSBs of X (0-7)
        jrz    even_boundary6
;   We are not starting on a pattern boundary. Fill the odd number
;   of pixels in the first segment.
        movk   8,B11              ;width of pattern
        sub    B10,B11            ;number of pixels to fill in first seg
        add    B10,SADDR          ;X offset into pattern
;   Check for short case where this is the only segment
        cmp    B11,DYDX           ;num pixels in first segment <= DX?
        jrle   last_segment6      ;yes, this is the last segment
;  Subtract the number of pixels we are filling in the first segment
;  from the total that need to be filled.
        sub    B11,DYDX
        move   DYDX,A8            ;A8 = pixels remaining to fill
        move   B11,DYDX           ;pix count = # pixels in first seg
        ori    [1,0],DYDX
        move   B10,SPTCH
        neg    SPTCH              ;make sure SPTCH is big enough...
        move   B11,DPTCH
        cvxyl  DPTCH,DPTCH        ;DPTCH = number of pixels to fill *
        sub    OFFSET,DPTCH       ;... the pattern depth
        pixblt B,L
        move   A8,DYDX            ;get pixels remaining
even_boundary6:
        zext   DYDX,0
        movk   8,DPTCH
;   Next two lines of code may not be needed
        cmp    DPTCH,DYDX
        jrle   last_segment6
        sll    16-3,DYDX          ;Number of lines of 8 pixels each
        movx   DPTCH,DYDX
        clr    SPTCH
        cvxyl  DPTCH,DPTCH
        sub    OFFSET,DPTCH
        pixblt B,L
        move   A8,DYDX            ;get pixels remaining
        sll    32-3,DYDX          ;any leftover?
        srl    32-3,DYDX
        jrz    exit6              ;no...
last_segment6:
        ori    [1,0],DYDX
        pixblt B,L
exit6:
        mmfm   SP,B0,B1,B2,B3,B7,B8,B14
        rets   0
