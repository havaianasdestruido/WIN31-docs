;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  Fill service routines                                                 ;
;                                                                        ;
;  This module contains various pattern fill subroutines which are       ;
;  intended to be called from assembly language in lieu of the 34010     ;
;  FILL instruction to perform pattern filling.                          ;
;                                                                        ;
;  All implied pixel processing operands and transparency are valid.     ;
;------------------------------------------------------------------------;
;  02/24/89   Original Version Written                     J.G.Littleton ;
;  03/02/89   Fixed for pre 3.0 where WinOp1 trashes B0    JGL           ;
;  03/15/89   Unbalanced push/pops                         JGL           ;
;  04/19/90   Services w/preclip didn't always save DYDX   JGL           ;
;  10/08/90   Updated to support 8x8 color patterns        JGL           ;
;  04/04/91   xmc1gFill now uses color1/color0 to 1bpp dst JGL           ;
;  04/09/91   All 8x8x1 patns expanded to 1bpp dst         JGL           ;
;  06/06/91   Reserved for comments by MA                                ;
;  06/17/91   Fixed short and medium length special cases  mda           ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
;  TMS340 Macro Definitions
        .mlib   "winmac.lib"
;  External References
        .globl  _ppatnbuf
;  Global Definitions
        .globl   _fillsrv10

Rsaddr  .set    A0
Rdaddr  .set    A1
Rdydx   .set    A2
Ryeq1   .set    A3
Rlogm   .set    A6

;------------------------------------------------------------------------;
;  Only two fill service routines are mandatory: 0 and 8. These can      ;
;  be plugged in for all cases. 0 for cases 0-7, and 8 for cases 8-11.   ;
;------------------------------------------------------------------------;
;0    xmcngFill  ;xy,     8x8x1 patn,       clipped, dy=n, gsp trans
;1    xmc1gFill  ;xy,     8x8x1 patn,       clipped, dy=1, gsp trans
;2    xccngFill  ;xy,     8x8xPSIZE patn,   clipped, dy=n, gsp trans
;3    xcc1gFill  ;xy,     8x8xPSIZE patn,   clipped, dy=1, gsp trans
;4    lmungFill  ;linear, 8x8x1 patn,     unclipped, dy=n, gsp trans
;5    lcungFill  ;linear, 8x8xPSIZE patn, unclipped, dy=n, gsp trans


_fillsrv10:
   .long  _xmcngFill  ;xy,     8x8x1 patn,       clipped, dy=n, gsp trans 
   .long  _xmc1gFill  ;xy,     8x8x1 patn,       clipped, dy=1, gsp trans 
   .long  _xccngFill  ;xy,     8x8xPSIZE patn,   clipped, dy=n, gsp trans
   .long  _xcc1gFill  ;xy,     8x8xPSIZE patn,   clipped, dy=1, gsp trans
   .long  _lmungFill  ;linear, 8x8x1 patn,     unclipped, dy=n, gsp trans
   .long  _lcungFill  ;linear, 8x8xPSIZE patn, unclipped, dy=n, gsp trans 

;------------------------------------------------------------------------;
; xmcngFill()  xy, 8x8x1 patn, clipped, dy=n, gsp trans                  ;
;                                                                        ;
; SADDR : Address of 8x8x1 monochrome pattern                            ;
; DADDR : Y:X destination address                                        ;
; DPTCH : Screen pitch                                                   ;
; DYDX  : Y:X extent of rectangle                                        ;
; PSIZE : 1,2,4,8, or 16 bits per pixel                                  ;
;                                                                        ;
; COLOR1 : Color used to expand '1' bits in pattern                      ;
; COLOR0 : Color used to expand '0' bits in pattern                      ;
;                                                                        ;
; Destroys: B10,B11,B12,B13,B14                                          ;
;------------------------------------------------------------------------;
_xmcngFill:
        move    @PSIZE,B10,0
        subk    1,B10                
        jrz     xmcngFillMono
        mmtm    SP,B0,B1,B2,B3,B7
        mmtm    SP,A0,A1,A2,A3,A8
        setf    2,0,0
        move    @CONTROL+6,A8,0
        movk    1,B10
        move    B10,@CONTROL+6,0 ;set Window option #1
        move    *B10,B10        ;complete piped write
        move    SADDR,A0        ;[2.2 silicon bug]
        fill    XY
        jrnv    inside00
        move    A0,SADDR        ;[2.2 silicon bug]
        move    A8,@CONTROL+6,0
        setf    16,0,0
        jruc    exit00
inside00:
        move    A8,@CONTROL+6,0
        setf    16,0,0
;
        move    DYDX,A1
        srl     16,A1           ;lines to fill
        move    DYDX,A2
        zext    A2,0
        move    DADDR,A3
nextline00:
        move    A0,SADDR        ;[2.2 silicon bug]
        move    A3,DADDR
        move    A2,DYDX
        move    DYDX,A8              
;  Calculate Y index into pattern
        movk    7,B10
        sll     16,B10
        and     DADDR,B10       ;Isolate LSB of DstY
        srl     16-3,B10                               
        add     B10,SADDR
;  
        move    DADDR,B10
        cvxyl   DADDR,DADDR     ;convert DADDR to linear
        movk    7,B11
        and     B11,B10         ;isolate 2 LSBs of DstX
        jrz     even_boundary00
;   We are not starting on a pattern boundary. Fill the odd number
;   of pixels in the first segment.
        movk    8,B11                             
        sub     B10,B11         ;number of pixels to fill in first seg
        add     B10,SADDR       ;X offset into pattern
;   Check for short case where this is the only segment
        cmp     B11,DYDX        ;num pixels in first segment <= DX?
        jrle    last_segment00  ;yes, this is the last segment
;  Subtract the number of pixels we are filling in the first segment
;  from the total that need to be filled.
        sub     B11,DYDX
        move    DYDX,A8         ;A8 = pixels remaining to fill
        move    B11,DYDX        ;pix count = # pixels in first seg
        ori     [1,0],DYDX
        move    B10,SPTCH
        neg     SPTCH              
        move    B11,DPTCH
        cvxyl   DPTCH,DPTCH     ;DPTCH = number of pixels to fill *
        sub     OFFSET,DPTCH    ;... the pattern depth
        pixblt  B,L
        move    A8,DYDX         ;get pixels remaining
even_boundary00:
        zext    DYDX,0
        movk    8,DPTCH
;   Next two lines of code may not be needed
        cmp     DPTCH,DYDX
        jrle    last_segment00
        sll     16-3,DYDX       ;Number of lines of 8 pixels each
        movx    DPTCH,DYDX
        clr     SPTCH
        cvxyl   DPTCH,DPTCH
        sub     OFFSET,DPTCH
        pixblt  B,L
        move    A8,DYDX         ;get pixels remaining
        movk    7,B10
        and     B10,DYDX        ;any leftovers?
        jrz     linedone00      ;   no...
last_segment00:
        ori     [1,0],DYDX
        pixblt  B,L
linedone00:
        addi    [1,0],A3
        dsj     A1,nextline00
exit00:
        mmfm    SP,A0,A1,A2,A3,A8
        mmfm    SP,B0,B1,B2,B3,B7
        rets    0
xmcngFillMono:
        mmtm    SP,A0,A1,A8
        mmtm    SP,B1,B7,B8,B9
        setf    2,0,0
        move    @CONTROL+6,A0,0
        movk    1,B10
        move    B10,@CONTROL+6,0        ;set Window option #1
        move    *B10,B10,0              ;complete piped write
        move    SADDR,A8                ;[2.2 silicon bug]
        fill    XY
        jrnv    minside00
        move    A8,SADDR                ;[2.2 silicon bug]
        move    A0,@CONTROL+6,0
        setf    16,0,0
        jruc    mexit00
minside00:
        move    A0,@CONTROL+6,0
        setf    16,0,0
;        
        move    DADDR,A0
        move    DYDX,A1
        srl     16,A1
        zext    DYDX,0
        ori     [1,0],DYDX
        move    COLOR1,SPTCH
mnextline00:
        move    A0,DADDR
        move    A8,SADDR                ;[2.2 silicon bug]
        movk    07h,B10
        sll     16,B10
        and     DADDR,B10                                
        cvxyl   DADDR,DADDR
        srl     16-3,B10
        add     SADDR,B10
        setf    8,0,0
        move    *B10,B12,0
        setf    16,0,0
;  Replicate pattern throughout all 32 bits of COLOR1
        move    B12,B11
        sll     8,B11
        or      B11,B12
        move    B12,B11
        sll     16,B11
        or      B11,B12
;  Binary expand the pattern using COLOR1/COLOR0
        move    SPTCH,COLOR1
        and     B12,COLOR1              ;map 1's to COLOR1
        move    COLOR0,B11
        andn    B12,B11                 ;map 0's to COLOR0
        or      B11,COLOR1              ;merge result
        fill    L
        addi    [1,0],A0
        dsjs    A1,mnextline00
mexit00:
        mmfm    SP,B1,B7,B8,B9
        mmfm    SP,A0,A1,A8
        rets    0

;------------------------------------------------------------------------;
; xmc1gFill()  xy, 8x8x1 patn, clipped, dy=1, gsp trans                  ;
;                                                                        ;
; SADDR : Address of 8x8x1 monochrome pattern                            ;
; DADDR : Y:X destination address                                        ;
; DPTCH : Screen pitch                                                   ;
; DYDX  : 1:X extent of rectangle                                        ;
; PSIZE : 1,2,4,8, or 16 bits per pixel                                  ;
;                                                                        ;
; COLOR1 : Color used to expand '1' bits in pattern                      ;
; COLOR0 : Color used to expand '0' bits in pattern                      ;
;                                                                        ;
; Destroys: B10,B11,B12,B13,B14                                          ;
;------------------------------------------------------------------------;
_xmc1gFill:
        move    @PSIZE,B10,0
        subk    1,B10                
        jrz     xmc1gFillMono
        mmtm    SP,B0,B1,B2,B3,B7
        mmtm    SP,A0,A8
        setf    2,0,0
        move    @CONTROL+6,A8,0
        movk    1,B10
        move    B10,@CONTROL+6,0 ;set Window option #1
        move    *B10,B10         ;complete piped write
        move    SADDR,A0         ;[2.2 silicon bug]
        fill    XY
        jrnv    inside01
        move    A0,SADDR         ;[2.2 silicon bug]
        move    A8,@CONTROL+6,0
        setf    16,0,0
        jruc    exit01
inside01:
        move    A8,@CONTROL+6,0
        setf    16,0,0
        move    A0,SADDR         ;[2.2 silicon bug]
        zext    DYDX,0
        move    DYDX,A8              
;  Calculate Y index into pattern
        movk    7,B10
        sll     16,B10
        and     DADDR,B10       ;Isolate LSB of DstY
        srl     16-3,B10                               
        add     B10,SADDR
;  
        move    DADDR,B10
        cvxyl   DADDR,DADDR     ;convert DADDR to linear
        movk    7,B11
        and     B11,B10         ;isolate 3 LSBs of DstX
        jrz     even_boundary01
;   We are not starting on a pattern boundary. Fill the odd number
;   of pixels in the first segment.
        movk    8,B11                             
        sub     B10,B11         ;number of pixels to fill in first seg
        add     B10,SADDR       ;X offset into pattern
;   Check for short case where this is the only segment
        cmp     B11,DYDX        ;num pixels in first segment <= DX?
        jrle    last_segment01  ;yes, this is the last segment
;  Subtract the number of pixels we are filling in the first segment
;  from the total that need to be filled.
        sub     B11,DYDX
        move    DYDX,A8         ;A8 = pixels remaining to fill
        move    B11,DYDX        ;pix count = # pixels in first seg
        ori     [1,0],DYDX
        move    B10,SPTCH
        neg     SPTCH              
        move    B11,DPTCH
        cvxyl   DPTCH,DPTCH     ;DPTCH = number of pixels to fill *
        sub     OFFSET,DPTCH    ;... the pattern depth
        pixblt  B,L
        move    A8,DYDX         ;get pixels remaining
even_boundary01:
        zext    DYDX,0
        movk    8,DPTCH
;   Next two lines of code may not be needed
        cmp     DPTCH,DYDX
        jrle    last_segment01
        sll     16-3,DYDX       ;Number of lines of 8 pixels each
        movx    DPTCH,DYDX
        clr     SPTCH
        cvxyl   DPTCH,DPTCH
        sub     OFFSET,DPTCH
        pixblt  B,L
        move    A8,DYDX         ;get pixels remaining
        movk    7,B10
        and     B10,DYDX        ;any leftovers?
        jrz     exit01          ;   no...
last_segment01:
        ori     [1,0],DYDX
        pixblt  B,L
exit01:
        mmfm    SP,A0,A8
        mmfm    SP,B0,B1,B2,B3,B7
        rets    0
xmc1gFillMono:
        mmtm    SP,A0,A8
        mmtm    SP,B7,B8,B9
        setf    2,0,0
        move    @CONTROL+6,A0,0
        movk    1,B10
        move    B10,@CONTROL+6,0        ;set Window option #1
        move    *B10,B10,0              ;complete piped write
        move    SADDR,A8                ;[2.2 silicon bug]
        fill    XY
        jrnv    minside01
        move    A8,SADDR                ;[2.2 silicon bug]
        move    A0,@CONTROL+6,0
        setf    16,0,0
        jruc    mexit01
minside01:
        move    A0,@CONTROL+6,0
        setf    16,0,0
        move    A8,SADDR                ;[2.2 silicon bug]
;        
        zext    DYDX,0
        ori     [1,0],DYDX
        movk    07h,B10
        sll     16,B10
        and     DADDR,B10                                
        cvxyl   DADDR,DADDR
        srl     16-3,B10
        add     SADDR,B10
        setf    8,0,0
        move    *B10,B12,0
        setf    16,0,0
;  Replicate pattern throughout all 32 bits of COLOR1
        move    B12,B11
        sll     8,B11
        or      B11,B12
        move    B12,B11
        sll     16,B11
        or      B11,B12
;  Binary expand the pattern using COLOR1/COLOR0
        and     B12,COLOR1              
        andn    B12,COLOR0
        or      COLOR0,COLOR1
        fill    L
mexit01:
        mmfm    SP,B7,B8,B9
        mmfm    SP,A0,A8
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
; Destroys: B10,B11,B12,B13,B14                                          ;
;------------------------------------------------------------------------;
_xccngFill:
        move    @PSIZE,B10,0
        subk    1,B10
        jrz     xccngFillMono
        mmtm    SP,A0,A1,A2,A3,A6
        mmtm    SP,B3,B7,B8,B9
        move    @PSIZE,Rlogm,0
        lmo     Rlogm,Rlogm
        subk    31,Rlogm
        neg     Rlogm
        move    @CONTROL,B9,0           ;save CONTROL
        movk    1,B10
        setf    2,0,0
        move    B10,@CONTROL+6,0        ;set Window option #1
        move    *B10,B10,0              ;complete piped write
        move    SADDR,B8                ;save B0 [2.2 silicon bug]
        fill    XY                      ;clip to window
        setf    16,0,0
        jrnv    inside02
        move    B8,SADDR                ;rstr B0 [2.2 silicon bug]
        move    B9,@CONTROL,0
        jruc    exit02                  
inside02:
        move    B8,SADDR                ;rstr B0 [2.2 silicon bug]
        move    B9,@CONTROL,0
;
        movi    [1,0],Ryeq1
        move    SADDR,Rsaddr
        move    DADDR,Rdaddr
        move    DYDX,Rdydx
        move    Rdydx,A8
        srl     16,A8
        zext    Rdydx,0                 ;clear DY
nextline02:
        move    Rsaddr,SADDR
        move    Rdaddr,DADDR
        move    Rdydx,DYDX
        move    DYDX,COLOR0             ;save DX
;   Calculate Y index into pattern
        move    DADDR,B10
        sll     16-3,B10
        srl     32-3,B10                ;isolate 3 LSBs of Y (0-7)
        sll     3,B10                   ;mult by 8 (width of pattern)
        move    Rlogm,B14
        sll     B14,B10                 ;mult by psize
        add     B10,SADDR               ;Y offset into pattern
;   Calculate X index into pattern
        move    DADDR,B10
        cvxyl   DADDR,DADDR             ;convert DADDR to linear
        sll     32-3,B10
        srl     32-3,B10                ;isolate 3 LSBs of X (0-7)
        jrz     middle02
leading02:
        movk    8,B11                   ;width of pattern
        sub     B10,B11                 ;number of pixels to fill in first seg
        move    Rlogm,B14
        sll     B14,B10                 ;mult by pattern depth
        add     B10,SADDR               ;X offset into pattern
        cmp     B11,DYDX                ;num pixels in first segment <= DX?
        jrle    trailing02              ;yes, this is the last segment
        sub     B11,DYDX
        move    DYDX,COLOR0             ;COLOR0 = pixels remaining to fill
        move    B11,DYDX                ;pix count = # pixels in first seg
        move    Ryeq1,B12
        or      B12,DYDX
        move    B10,SPTCH
        neg     SPTCH                   ;SPTCH will back us up to patn start
        move    B11,DPTCH
        move    Rlogm,B14
        sll     B14,DPTCH
        pixblt  L,L
        move    COLOR0,DYDX             ;get remaining pixels
middle02:
        zext    DYDX,0
        movk    8,DPTCH
        cmp     DPTCH,DYDX
        jrle    trailing02
        sll     16-3,DYDX               ;DY = 8 pixel repetitions
        movx    DPTCH,DYDX
        clr     SPTCH
        move    Rlogm,B14
        sll     B14,DPTCH
        pixblt  L,L
        move    COLOR0,DYDX             ;q: trailing pixels?
        sll     32-3,DYDX               
        srl     32-3,DYDX
        jrz     linedone02              ;n: exit
trailing02:
        move    Ryeq1,B12
        or      B12,DYDX
        pixblt  L,L
linedone02:
        addxy   Ryeq1,Rdaddr
        dsj     A8,nextline02
exit02:
        mmfm    SP,B3,B7,B8,B9
        mmfm    SP,A0,A1,A2,A3,A6
        rets    0
xccngFillMono:
        mmtm    SP,A0,A1,A8
        mmtm    SP,B7,B9
        setf    2,0,0
        move    @CONTROL+6,A0,0
        movk    1,B10
        move    B10,@CONTROL+6,0        ;set Window option #1
        move    *B10,B10,0              ;complete piped write
        move    SADDR,A8                ;[2.2 silicon bug]
        fill    XY
        jrnv    minside02
        move    A8,SADDR                ;[2.2 silicon bug]
        move    A0,@CONTROL+6,0
        setf    16,0,0
        jruc    mexit02
minside02:
        move    A0,@CONTROL+6,0
        setf    16,0,0
;        
        move    DADDR,A0
        move    DYDX,A1
        srl     16,A1
        zext    DYDX,0
        ori     [1,0],DYDX
mnextline02:
        move    A0,DADDR
        move    A8,SADDR                ;[2.2 silicon bug]
        movk    07h,B10
        sll     16,B10
        and     DADDR,B10                                
        cvxyl   DADDR,DADDR
        srl     16-3,B10
        add     SADDR,B10
        setf    8,0,0
        move    *B10,COLOR1,0
        setf    16,0,0
;  Replicate pattern throughout all 32 bits of COLOR1
        move    COLOR1,B11
        sll     8,B11
        or      B11,COLOR1
        move    COLOR1,B11
        sll     16,B11
        or      B11,COLOR1
        fill    L
        addi    [1,0],A0
        dsjs    A1,mnextline02
mexit02:
        mmfm    SP,B7,B9
        mmfm    SP,A0,A1,A8
        rets    0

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
        move    @PSIZE,B10,0
        subk    1,B10
        jrz     xccngFillMono
        mmtm    SP,A3,A6
        mmtm    SP,B0,B1,B3,B7,B8,B9
        move    @PSIZE,Rlogm,0
        lmo     Rlogm,Rlogm
        subk    31,Rlogm
        neg     Rlogm
        move    @CONTROL,B9,0           ;save CONTROL
        movk    1,B10
        setf    2,0,0
        move    B10,@CONTROL+6,0        ;set Window option #1
        move    *B10,B10,0              ;complete piped write
        move    SADDR,B8                ;save B0 [2.2 silicon bug]
        fill    XY                      ;clip to window
        setf    16,0,0
        jrnv    inside03
        move    B8,SADDR                ;rstr B0 [2.2 silicon bug]
        move    B9,@CONTROL,0
        jruc    exit03                  
inside03:
        move    B8,SADDR                ;rstr B0 [2.2 silicon bug]
        move    B9,@CONTROL,0
;
        movi    [1,0],Ryeq1
        zext    DYDX,0                  ;clear DY
        move    DYDX,COLOR0             ;save DX
;   Calculate Y index into pattern
        move    DADDR,B10
        sll     16-3,B10
        srl     32-3,B10                ;isolate 3 LSBs of Y (0-7)
        sll     3,B10                   ;mult by 8 (width of pattern)
        move    Rlogm,B14
        sll     B14,B10                 ;mult by psize
        add     B10,SADDR               ;Y offset into pattern
;   Calculate X index into pattern
        move    DADDR,B10
        cvxyl   DADDR,DADDR             ;convert DADDR to linear
        sll     32-3,B10
        srl     32-3,B10                ;isolate 3 LSBs of X (0-7)
        jrz     middle03
leading03:
        movk    8,B11                   ;width of pattern
        sub     B10,B11                 ;number of pixels to fill in first seg
        move    Rlogm,B14
        sll     B14,B10                 ;mult by pattern depth
        add     B10,SADDR               ;X offset into pattern
        cmp     B11,DYDX                ;num pixels in first segment <= DX?
        jrle    trailing03              ;yes, this is the last segment
        sub     B11,DYDX
        move    DYDX,COLOR0             ;COLOR0 = pixels remaining to fill
        move    B11,DYDX                ;pix count = # pixels in first seg
        move    Ryeq1,B12
        or      B12,DYDX
        move    B10,SPTCH
        neg     SPTCH                   ;SPTCH will back us up to patn start
        move    B11,DPTCH
        move    Rlogm,B14
        sll     B14,DPTCH
        pixblt  L,L
        move    COLOR0,DYDX             ;get remaining pixels
middle03:
        zext    DYDX,0
        movk    8,DPTCH
        cmp     DPTCH,DYDX
        jrle    trailing03
        sll     16-3,DYDX               ;DY = 8 pixel repetitions
        movx    DPTCH,DYDX
        clr     SPTCH
        move    Rlogm,B14
        sll     B14,DPTCH
        pixblt  L,L
        move    COLOR0,DYDX             ;q: trailing pixels?
        sll     32-3,DYDX               
        srl     32-3,DYDX
        jrz     exit03                  ;n: exit
trailing03:
        move    Ryeq1,B12
        or      B12,DYDX
        pixblt  L,L
exit03:
        mmfm    SP,B0,B1,B3,B7,B8,B9
        mmfm    SP,A3,A6
        rets    0
xcc1gFillMono:
        mmtm    SP,A0,A1,A8
        mmtm    SP,B7,B9
        setf    2,0,0
        move    @CONTROL+6,A0,0
        movk    1,B10
        move    B10,@CONTROL+6,0        ;set Window option #1
        move    *B10,B10,0              ;complete piped write
        move    SADDR,A8                ;[2.2 silicon bug]
        fill    XY
        jrnv    minside03
        move    A8,SADDR                ;[2.2 silicon bug]
        move    A0,@CONTROL+6,0
        setf    16,0,0
        jruc    mexit03
minside03:
        move    A0,@CONTROL+6,0
        setf    16,0,0
;        
        move    DADDR,A0
        move    DYDX,A1
        srl     16,A1
        zext    DYDX,0
        ori     [1,0],DYDX
mnextline03:
        move    A0,DADDR
        move    A8,SADDR                ;[2.2 silicon bug]
        movk    07h,B10
        sll     16,B10
        and     DADDR,B10                                
        cvxyl   DADDR,DADDR
        srl     16-3,B10
        add     SADDR,B10
        setf    8,0,0
        move    *B10,COLOR1,0
        setf    16,0,0
;  Replicate pattern throughout all 32 bits of COLOR1
        move    COLOR1,B11
        sll     8,B11
        or      B11,COLOR1
        move    COLOR1,B11
        sll     16,B11
        or      B11,COLOR1
        fill    L
        addi    [1,0],A0
        dsjs    A1,mnextline03
mexit03:
        mmfm    SP,B7,B9
        mmfm    SP,A0,A1,A8
        rets    0

;------------------------------------------------------------------------;
; lmungFill()  Linear, 8x8x1 patn, unclipped, dy=n, gsp trans            ;
;                                                                        ;
;  DADDR = Linear Destination address                                    ;
;   DYDX = [DY,DX]                                                       ;
;  PSIZE = 1,2,4,8,16                                                    ;
; FS 1,0 = 32,16                                                         ;
;    B10 = Y:X Destination address (used for alignment)                  ;
;  Clip  = no                                                            ;
;------------------------------------------------------------------------;
_lmungFill:
        move    @PSIZE,B11,0
        subk    1,B11
        jrz     lmungFillmono
        mmtm    SP,A0,A1,A2,A3,A4,A5,A8
        mmtm    SP,B0,B1,B2,B3,B7,B14
        move    @_ppatnbuf,SADDR,1
        move    B10,A4
        move    SADDR,A0
        move    DADDR,A1
        move    DPTCH,A5
        move    DYDX,A2
        srl     16,A2
        move    DYDX,A3
        zext    A3,0
nextline_lmp:
        move    A0,SADDR
        move    A1,DADDR
        move    A3,DYDX
        move    DYDX,A8           ;save DX
        move    A4,B14
;   Calculate Y index into pattern
        move    B14,B10
        sll     16-3,B10
        srl     32-3,B10          ;isolate 3 LSBs of Y (0-7)
        sll     3,B10             ;mult by 8 (bit width of pattern)
        add     B10,SADDR         ;Y offset into pattern
;   Calculate X index into pattern
        move   B14,B10
        sll    32-3,B10
        srl    32-3,B10           ;isolate 3 LSBs of X (0-7)
        jrz    even_boundary_lmp
;   We are not starting on a pattern boundary. Fill the odd number
;   of pixels in the first segment.
        movk   8,B11              ;width of pattern
        sub    B10,B11            ;number of pixels to fill in first seg
        add    B10,SADDR          ;X offset into pattern
;   Check for short case where this is the only segment
        cmp    B11,DYDX           ;num pixels in first segment <= DX?
        jrle   last_segment_lmp     ;yes, this is the last segment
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
even_boundary_lmp:
        zext   DYDX,0
        movk   8,DPTCH
        cmp    DPTCH,DYDX
        jrle   last_segment_lmp
        sll    16-3,DYDX          ;Number of lines of 8 pixels each
        movx   DPTCH,DYDX
        clr    SPTCH
        cvxyl  DPTCH,DPTCH
        sub    OFFSET,DPTCH
        pixblt B,L
        move   A8,DYDX            ;get pixels remaining
        sll    32-3,DYDX          ;any leftover?
        srl    32-3,DYDX
        jrz    exit_lmp           ;no...
last_segment_lmp:
        ori    [1,0],DYDX
        pixblt B,L
exit_lmp:
        add     A5,A1
        movi    [1,0],A8
        move    A5,A5
        jrn     moveup_lmp
        addxy   A8,A4
        dsj     A2,nextline_lmp
        jruc    realexit_lmp
moveup_lmp:
        subxy   A8,A4
        dsj     A2,nextline_lmp 
realexit_lmp:
        mmfm    SP,B0,B1,B2,B3,B7,B14
        mmfm    SP,A0,A1,A2,A3,A4,A5,A8
        rets    0
lmungFillmono:
        mmtm    SP,A0,A1,A8
        mmtm    SP,B0,B1,B7,B9,B11,B12
        move    B10,A8
        move    DADDR,A0
        move    DYDX,A1
        srl     16,A1                   
        zext    DYDX,0
        ori     [1,0],DYDX
        move    @_ppatnbuf,SADDR,1
        move    COLOR1,SPTCH
mnextline04:
        move    A0,DADDR
        move    A8,B11
        movk    07h,B10
        sll     16,B10
        and     B11,B10                                
        srl     16-3,B10
        add     SADDR,B10
        setf    8,0,0
        move    *B10,B12,0
        setf    16,0,0
;  Replicate pattern throughout all 32 bits of COLOR1
        move    B12,B11
        sll     8,B11
        or      B11,B12
        move    B12,B11
        sll     16,B11
        or      B11,B12
;  Binary expand the pattern using COLOR1/COLOR0
        move    SPTCH,COLOR1
        and     B12,COLOR1              
        move    COLOR0,B11
        andn    B12,B11
        or      B11,COLOR1
;
        fill    L
        move    A0,B11
        add     DPTCH,B11
        move    B11,A0
        addi    [1,0],A8
        dsjs    A1,mnextline04
        mmfm    SP,B0,B1,B7,B9,B11,B12
        mmfm    SP,A0,A1,A8
        rets    0

;------------------------------------------------------------------------;
; lcungFill()  Linear, 8x8xPSIZE patn, unclipped, dy=n, gsp trans        ;
;                                                                        ;
;  DADDR = Linear Destination address                                    ;
;   DYDX = [DY,DX]                                                       ;
;  PSIZE = 1,2,4,8,16                                                    ;
; FS 1,0 = 32,16                                                         ;
;    B10 = Y:X Destination address (used for alignment)                  ;
;  Clip  = no                                                            ;
;------------------------------------------------------------------------;
_lcungFill:
        move    @PSIZE,B12,0
        move    @CONTROL,B11,0
        sll     17,B11
        srl     32-5,B11
        jrz     _TENcolorFill
        cmpi    0Ah,B11
        jrz     _TENcolorFill
        subk    1,B12
        jrz     lcungFillmono
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A8
        mmtm    SP,B0,B1,B2,B3,B7,B14
        move    @PSIZE,Rlogm,0
        lmo     Rlogm,Rlogm
        subk    31,Rlogm
        neg     Rlogm
        move    @_ppatnbuf,SADDR,1
        move    B10,A4
        move    SADDR,A0
        move    DADDR,A1
        move    DPTCH,A5
        move    DYDX,A2
        srl     16,A2
        move    DYDX,A3
        zext    A3,0
nextline_lcp:
        move    A0,SADDR
        move    A1,DADDR
        move    A3,DYDX
        move    DYDX,A8           ;save DX
        move    A4,B14
;   Calculate Y index into pattern
        move    B14,B10
        sll     16-3,B10
        srl     32-3,B10          ;isolate 3 LSBs of Y (0-7)
        move    Rlogm,B11
        sll     B11,B10           ;mult by 8 (bit width of pattern)
        sll     3,B10
        add     B10,SADDR         ;Y offset into pattern
;   Calculate X index into pattern
        move   B14,B10
        sll    32-3,B10
        srl    32-3,B10           ;isolate 3 LSBs of X (0-7)
        jrz    even_boundary_lcp
;   We are not starting on a pattern boundary. Fill the odd number
;   of pixels in the first segment.
        movk   8,B11              ;width of pattern
        sub    B10,B11            ;number of pixels to fill in first seg
        move   Rlogm,B14
        sll    B14,B10
        add    B10,SADDR          ;X offset into pattern
;   Check for short case where this is the only segment
        cmp    B11,DYDX           ;num pixels in first segment <= DX?
        jrle   last_segment_lcp     ;yes, this is the last segment
;  Subtract the number of pixels we are filling in the first segment
;  from the total that need to be filled.
        sub     B11,DYDX
        move    DYDX,A8            ;A8 = pixels remaining to fill
        move    B11,DYDX           ;pix count = # pixels in first seg
        ori     [1,0],DYDX
        move    B10,SPTCH
        neg     SPTCH              ;make sure SPTCH is big enough...
        move    B11,DPTCH
        cvxyl   DPTCH,DPTCH        ;DPTCH = pixels to fill * patn depth
        sub     OFFSET,DPTCH       
        pixblt  L,L
        move    A8,DYDX            ;get pixels remaining
even_boundary_lcp:
        zext    DYDX,0
        movk    8,DPTCH
        cmp     DPTCH,DYDX
        jrle    last_segment_lcp
        sll     16-3,DYDX          ;Number of lines of 8 pixels each
        movx    DPTCH,DYDX
        clr     SPTCH
        cvxyl   DPTCH,DPTCH
        sub     OFFSET,DPTCH
        pixblt  L,L
        move    A8,DYDX            ;get pixels remaining
        sll     32-3,DYDX          ;any leftover?
        srl     32-3,DYDX
        jrz     exit_lcp             ;no...
last_segment_lcp:
        ori     [1,0],DYDX
        pixblt  L,L
exit_lcp:
        add     A5,A1
        movi    [1,0],A8
        move    A5,A5
        jrn     moveup_lcp
        addxy   A8,A4
        dsj     A2,nextline_lcp
        jruc    realexit_lcp
moveup_lcp:
        subxy   A8,A4
        dsj     A2,nextline_lcp 
realexit_lcp:
        mmfm    SP,B0,B1,B2,B3,B7,B14
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A8
        rets    0
lcungFillmono:
        mmtm    SP,A0,A1,A8
        mmtm    SP,B0,B1,B7,B9
        move    B10,A8
        move    DADDR,A0
        move    DYDX,A1
        srl     16,A1                   
        zext    DYDX,0
        ori     [1,0],DYDX
        move    @_ppatnbuf,SADDR,1
        move    COLOR1,SPTCH
mnextline05:
        move    A0,DADDR
        move    A8,B11
        movk    07h,B10
        sll     16,B10
        and     B11,B10                                
        srl     16-3,B10
        add     SADDR,B10
        setf    8,0,0
        move    *B10,B12,0
        setf    16,0,0
;  Replicate pattern throughout all 32 bits of COLOR1
        move    B12,B11
        sll     8,B11
        or      B11,B12
        move    B12,B11
        sll     16,B11
        or      B11,B12
;  Binary expand the pattern using COLOR1/COLOR0
        move    SPTCH,COLOR1
        and     B12,COLOR1              ;map 1's to COLOR1
        move    COLOR0,B11
        andn    B12,B11                 ;map 0's to COLOR0
        or      B11,COLOR1              ;merge result
        move    B12,COLOR1              ;TMP CODE
;
        fill    L
        move    A0,B11
        add     DPTCH,B11
        move    B11,A0
        addi    [1,0],A8
        dsjs    A1,mnextline05
        mmfm    SP,B0,B1,B7,B9
        mmfm    SP,A0,A1,A8
        rets    0


 .globl _TENcolorFill
_TENcolorFill:
        move    B12,B14
        btst    0,B12
        jrnz    colorFill1
        mmtm    SP,B4,B5,B6
        move    A0,-*SP,1
        move    B11,A0

        move    DYDX,A8
        srl     16,A8                   ;DY=lines to fill
        zext    DYDX,0
        move    B10,B5
        sll     13,B5
        srl     29,B5                   ;B5=starting y index
        move    DADDR,B6                ;B6=current start address 
        move    B6,B1
        clr     B4
        cvxyl   DYDX,B4                 ;B4 = number of bits to fill
        move    B4,B12
        sll     27,B1
        srl     27,B1
        subk    32,B1
        neg     B1                      ;B1 = 32 - ba = initial field size
        sub     B1,B4                   ;subtract init. fs from total
        jrgt    not_short               ;if total <= init.fs --> short case
        exgf    B12,0                   ;set F0 to init.fs
        movi    -1,B4                   ;set word count neg. to flag short 
        jruc    set_dy 
not_short:
        add     B6,B12               
        sll     27,B12
        srl     27,B12                  ;B12 = ending ba = final fs unless
        jrnz    not32                   ; = 0 in which case final fs = 32
        movk    32,B12
not32:
        sub     B12,B4                  ;subtract final fs from remaining 
        jrgt    not_medium              ;if <= final fs --> medium case
        add     B4,B12
        clr     B4                      ;set word count to 0 to flag medium

not_medium:
        exgf    B12,0                   ;F0 = final field size
                                        ;B1 = initial field size
        srl     5,B4                    ;B4 = number of 32-bit words in loop
set_dy:
        ori     [1,0],DYDX

        btst    3,B14
        jrnz    TENcolorFill8

TENcolorFill4:         
TENnextline4:
        move    B6,DADDR
;  Calculate Y index into pattern
        move    B5,B10
        sll     29,B10
        srl     29-3-2,B10
        add     SADDR,B10
        addk    1,B5

        move    *B10+,B9,1
        move    B9,B12
        srl     16,B12 
        cmpxy   B9,B12
        jrxz    TENuse_fill

        move    B9,B8
        callr   fill64 
        add     DPTCH,B6
        dsj     A8,TENnextline4
        jruc    finishup2


TENuse_fill:
        fill    L
        add     DPTCH,B6
        dsj     A8,TENnextline4

finishup2:
        move    *SP+,A0,1
        mmfm    SP,B4,B5,B6
        rets

TENcolorFill8: 
        btst    5,B6
        jrnz    nextline_odd

nextline_odd:
nextline_even:
        move    B6,DADDR
;  Calculate Y index into pattern
        move    B5,B10
        sll     29,B10
        srl     29-3-3,B10
        add     SADDR,B10
        addk    1,B5

        move    *B10+,B9,1
        move    *B10+,B8,1
        cmp     B8,B9 
        jrnz    use_fill64

        move    B9,B12
        srl     16,B12 
        cmpxy   B9,B12
        jrxz    TENuse_fill8
        callr   fill64
        add     DPTCH,B6
        dsj     A8,nextline_even
        jruc    finishup2

use_fill64:
        callr   fill64
        add     DPTCH,B6
        dsj     A8,nextline_even
        jruc    finishup2

TENuse_fill8:
        fill    L
        add     DPTCH,B6
        dsj     A8,nextline_even
        jruc    finishup2


fill32:
        move    B9,B13
        neg     DADDR
        rl      DADDR,B13
        neg     DADDR
        move    B4,B12
        jrp     first_write32
        jrz     medium_case32

short_case32:
        move    B13,*DADDR+,0
        rets

medium_case32:
        exgf    B1,0
        move    B13,*DADDR+,0
        exgf    B1,0
        move    B9,*DADDR+,0
        rets

first_write32:
        exgf    B1,0
        move    B13,*DADDR+,0

loop32:
        move    B9,*DADDR+,1
        dsjs    B12,loop32

last_write32:
        exgf    B1,0
        move    B9,*DADDR+,0
        rets


fill64:
        move    A0,A0
        jrnz    fill64PP
        btst    5,DADDR
        jrz     even_case
        move    B8,B12
        move    B9,B8
        move    B12,B9
even_case:
        move    B9,B13
        neg     DADDR
        rl      DADDR,B13
        neg     DADDR
        move    B4,B12
        jrp     first_write
        jrz     medium_case

short_case:
        move    B13,*DADDR+,0
        rets

medium_case:
        exgf    B1,0
        move    B13,*DADDR+,0
        exgf    B1,0
        move    B8,*DADDR+,0
        rets

first_write:
        exgf    B1,0
        move    B13,*DADDR+,0

        srl     1,B12
        jrnc    loop4
        move    B8,*DADDR+,1
        jrz     last_write2
loop4a:
        move    B9,*DADDR+,1
        move    B8,*DADDR+,1
        dsjs    B12,loop4a

last_write2:
        exgf    B1,0
        move    B9,*DADDR+,0
        rets

loop4:
        move    B8,*DADDR+,1
        move    B9,*DADDR+,1
        dsjs    B12,loop4

last_write:
        exgf    B1,0
        move    B8,*DADDR+,0
        rets


fill64PP:
        btst    5,DADDR
        jrz     even_casePP
        move    B8,B12
        move    B9,B8
        move    B12,B9
even_casePP:
        move    B9,B13
        neg     DADDR
        rl      DADDR,B13
        neg     DADDR
        move    B4,B12
        jrp     first_writePP
        jrz     medium_casePP

short_casePP:
        move    *DADDR,B14,0
        xor     B13,B14
        move    B14,*DADDR+,0
        rets

medium_casePP:
        exgf    B1,0
        move    *DADDR,B14,0
        xor     B13,B14
        move    B14,*DADDR+,0
        exgf    B1,0
        move    *DADDR,B14,0
        xor     B8,B14
        move    B14,*DADDR+,0
        rets

first_writePP:
        exgf    B1,0
        move    *DADDR,B14,0
        xor     B13,B14
        move    B14,*DADDR+,0

        srl     1,B12
        jrnc    loop4PP
        move    *DADDR,B14,1
        xor     B8,B14
        move    B14,*DADDR+,1
        move    B12,B12
        jrz     last_write2PP
loop4aPP:
        move    *DADDR,B14,1
        xor     B9,B14
        move    B14,*DADDR+,1
        move    *DADDR,B14,1
        xor     B8,B14
        move    B14,*DADDR+,1
        dsjs    B12,loop4aPP

last_write2PP:
        exgf    B1,0
        move    *DADDR,B14,0
        xor     B9,B14
        move    B14,*DADDR+,0
        rets

loop4PP:
        move    *DADDR,B14,1
        xor     B8,B14
        move    B14,*DADDR+,1
        move    *DADDR,B14,1
        xor     B9,B14
        move    B14,*DADDR+,1
        dsjs    B12,loop4PP

last_writePP:
        exgf    B1,0
        move    *DADDR,B14,0
        xor     B8,B14
        move    B14,*DADDR+,0
        rets


colorFill1: 
        move    A0,-*SP,1
        move    A1,-*SP,1
        move    DYDX,B1
        srl     16,B1                   ;DY=lines to fill
        zext    DYDX,0
        ori     [1,0],DYDX
        move    DADDR,A0
        move    B10,A1
        srl     16,A1
nextline1:
        move    A0,DADDR
;  Calculate Y index into pattern
        move    A1,B12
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
        addk    1,A1
        dsj     B1,nextline1

        move    *SP+,A1,1
        move    *SP+,A0,1
        jruc    finishup2


