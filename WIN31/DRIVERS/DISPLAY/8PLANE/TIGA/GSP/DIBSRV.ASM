;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  DIB service routines                                                  ;
;                                                                        ;
;  This module contains subroutines for processing DIB scanlines.        ;
;  They are designed to be called from assembly language with            ;
;  the registers setup similar to a pixblt instruction.                  ;
;                                                                        ;
;  The following routines are defined here:                              ;
;                                                                        ;
;                                                                        ;
;------------------------------------------------------------------------;
;  05/02/90   Original Version Written                    J.G.Littleton  ;
;  11/25/90   Fixed swizzle on dibget 8 to 4, and 8 to 1  JGL            ;
;  11/13/91   dd1->dib8,dd1->dib24 swizzle fix             JGL           ;
;  12/10/91   dib24srv moved to seperate module            JGL           ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _swiz1tbl,_get_nearest_color
        .globl  _logpal, _DIBOutCnt
        .globl  ds00_dib24srv, ds01_dib24srv

;  Global Definitions
        .globl   _DIBsetsrv, _DIBgetsrv
        .globl   swiz1, swiz4

_DIBsetsrv:
        .long   dsSrv00         ;1,4,8,24 DIB to 1,4,8 DDB memory  
        .long   dsSrv01         ;1,4,8,24 DIB to 1,4,8 DDB screen 

_DIBgetsrv:
        .long   dgSrv00         ;1,4,8 DDB to 1,4,8 DIB memory

;------------------------------------------------------------------------;
; DIB set service routine - 1,4,8,24 DIB to 1,4,8 DDB memory             ;
;                                                                        ;
; dsSrv00: SADDR = DIB src address                                       ;
;          SPTCH = DIB Pitch                                             ;
;          DADDR = DDB dst address (memory)                              ;
;          DPTCH = DDB Pitch                                             ;
;           DYDX = [DY,DX]                                               ;
;            B10 = Xlate table address                                   ;
;           FS 0 = DIB src Psize                                         ;
;           FS 1 = DDB dst Psize                                         ;
;                                                                        ;
; Notes: DYDX, SPTCH, DPTCH, FS0/1 must be preserved                     ;
;------------------------------------------------------------------------;
dsSrv00:
        mmtm    SP,B1,B7,B8,B9,B13
        exgf    B12,0                   ;get DIB psize
        move    B12,B11                 ;save it
        exgf    B12,0                   ;restore FS0
        exgf    B13,1                   ;get DDB psize
        move    B13,B12                 ;save it
        exgf    B13,1                   ;restore FS1
;
        lmo     B12,B12
        neg     B12
        addk    31,B12
;
        lmo     B11,B11
        neg     B11
        addk    31,B11
        jrz     ds00_dib1
        subk    2,B11
        jrz     ds00_dib4
        subk    1,B11
        jrz     ds00_dib8
        subk    1,B11
        jrz     ds00_dib24
        jruc    ds00_exit                      
;------------------------------------------------------------------------;
;  DIB src is 1 bit per pixel                                            ;
;------------------------------------------------------------------------;
ds00_dib1:
        move    B12,B12
        jrz     ds00_dib1_dd1
        jruc    ds00_dib1_dd248
ds00_dib1_dd1:
        movk    7,B11
        add     B11,DYDX
        andn    B11,DYDX
        jruc    ds00_dib1common
ds00_dib1_dd248:
        callr   swiz1
ds00_dib1common:
        mmtm    SP,A0,A1
        getst   A0
        setf    16,0,0
        move    @PSIZE,A1,0             ;save pixel size
        exgf    B11,1
        move    B11,@PSIZE,0
        exgf    B11,1
        setf    8,0,0
        move    *B10,COLOR0,0        
        move    *B10(8),COLOR1,0
        RepCP
        pixblt  B,L
        setf    16,0,0
        move    A1,@PSIZE,0             ;save pixel size
        putst   A0
        mmfm    SP,A0,A1
        jruc    ds00_exit
;------------------------------------------------------------------------;
;  DIB src is 4 bits per pixel                                           ;
;------------------------------------------------------------------------;
ds00_dib4:
        move    B12,B12
        jrz     ds00_dib4_dd1
        subk    2,B12
        jrz     ds00_dib4_dd4
        subk    1,B12
        jrz     ds00_dib4_dd8
        jruc    ds00_exit
ds00_dib4_dd1:
        callr   swiz4
        callr   ds00_xlate
        move    DADDR,SADDR
        move    DPTCH,SPTCH
        callr   swiz1
        jruc    ds00_exit
ds00_dib4_dd4:
        callr   swiz4
        callr   ds00_xlate
        jruc    ds00_exit
ds00_dib4_dd8:
        callr   swiz4
        callr   ds00_xlate
        jruc    ds00_exit
;------------------------------------------------------------------------;
;  DIB src is 8 bits per pixel                                           ;
;------------------------------------------------------------------------;
ds00_dib8:
        move    B12,B12
        jrz     ds00_dib8_dd1
        subk    2,B12
        jrz     ds00_dib8_dd4
        subk    1,B12
        jrz     ds00_dib8_dd8
        jruc    ds00_exit
ds00_dib8_dd1:
        callr   ds00_xlate
        move    DADDR,SADDR
        move    DPTCH,SPTCH
        callr   swiz1
        jruc    ds00_exit
ds00_dib8_dd4:
        callr   ds00_xlate
        jruc    ds00_exit
ds00_dib8_dd8:
        callr   ds00_xlate
        jruc    ds00_exit
;------------------------------------------------------------------------;
;  DIB src is 24 bits per pixel                                          ;
;------------------------------------------------------------------------;
ds00_dib24:
        calla   ds00_dib24srv
ds00_exit:
        mmfm    SP,B1,B7,B8,B9,B13
        rets    0

ds00_xlate:
        mmtm    SP,SADDR,DADDR,DYDX,B8
        move    DYDX,B8
        srl     16,B8                   ;total lines
        sll     16,DYDX
        srl     16,DYDX
xlatevloop:
        move    SADDR,B12    
        move    DADDR,B13    
        move    DYDX,B14                
xlatehloop:
        move    *B12+,B11,0             ;get DIB Pixel        
        sll     3,B11                   ;translate it
        add     B10,B11
        move    *B11+,*B13+,1           ;put DD pixel
        dsjs    B14,xlatehloop
        add     SPTCH,SADDR
        add     DPTCH,DADDR
        dsjs    B8,xlatevloop
        mmfm    SP,SADDR,DADDR,DYDX,B8
        rets    0

ds00_noxlate:
        mmtm    SP,SADDR,DADDR,DYDX,B8
        move    DYDX,B8
        srl     16,B8                   ;total lines
        sll     16,DYDX
        srl     16,DYDX
noxlatevloop:
        move    SADDR,B12    
        move    DADDR,B13    
        move    DYDX,B14                
noxlatehloop:
        move    *B12+,B11,0             ;get DIB Pixel        
        move    B11,*B13+,1             ;put DD pixel
        dsjs    B14,noxlatehloop
        add     SPTCH,SADDR
        add     DPTCH,DADDR
        dsjs    B8,noxlatevloop
        mmfm    SP,SADDR,DADDR,DYDX,B8
        rets    0

;------------------------------------------------------------------------;
; DIB set service routine - 1,4,8,24 DIB to 1,4,8 DDB screen             ;
;                                                                        ;
; dsSrv02: SADDR = DIB src address                                       ;
;          SPTCH = DIB Pitch                                             ;
;          DADDR = DDB dst address (screen)                              ;
;          DPTCH = DDB Pitch                                             ;
;           DYDX = [DX]                                                  ;
;            B10 = Xlate table address                                   ;
;           FS 0 = DIB src Psize                                         ;
;           FS 1 = DDB dst Psize                                         ;
;                                                                        ;
; Notes: DYDX, SPTCH, DPTCH, FS0/1 must be preserved                     ;
;------------------------------------------------------------------------;
dsSrv01:
        mmtm    SP,B7,B8,B9,B13
        exgf    B12,0                   ;get DIB psize
        move    B12,B11                 ;save it
        exgf    B12,0                   ;restore FS0
        exgf    B13,1                   ;get DDB psize
        move    B13,B12                 ;save it
        exgf    B13,1                   ;restore FS1
;
        lmo     B12,B12
        neg     B12
        addk    31,B12
;
        lmo     B11,B11
        neg     B11
        addk    31,B11
        jrz     ds01_dib1
        subk    2,B11
        jrz     ds01_dib4
        subk    1,B11
        jrz     ds01_dib8
        subk    1,B11
        jrz     ds01_dib24
        jruc    ds01_exit                      
;------------------------------------------------------------------------;
;  DIB src is 1 bit per pixel                                            ;
;------------------------------------------------------------------------;
ds01_dib1:
ds01_dib1_dd1248:
        callr   swiz1
        mmtm    SP,A0,A1,A2,A3,A4,A5,A8
        getst   A0
        setf    16,0,0
        move    @PSIZE,A1,0             ;save pixel size
        exgf    B11,1
        move    B11,@PSIZE,0
        exgf    B11,1
        setf    8,0,0
        move    *B10,COLOR0,0        
        move    *B10(8),COLOR1,0
        RepCP
        move    DADDR,A3                ;TMP CODE
;
        neg     DPTCH
        cvxyl   DADDR,DADDR
        neg     DPTCH
        move    DYDX,A2
        srl     16,A2
        sll     16,DYDX
        srl     16,DYDX
        ori     [1,0],DYDX
        move    SADDR,A4
        move    DADDR,A5
ds01_dib1loop:
        cpw     A3,A8
        andi    0180h,A8
        jrnz    ds01_dib1skip
        move    A4,SADDR
        move    A5,DADDR
        pixblt  B,L
ds01_dib1skip:
        move    SPTCH,A8
        add     A8,A4
        move    DPTCH,A8
        add     A8,A5
        movi    [1,0],A8
        subxy   A8,A3                   
        dsjs    A2,ds01_dib1loop
        setf    16,0,0
        move    A1,@PSIZE,0             ;save pixel size
        putst   A0
        mmfm    SP,A0,A2,A1,A3,A4,A5,A8
        jruc    ds01_exit
;------------------------------------------------------------------------;
;  DIB src is 4 bits per pixel                                           ;
;------------------------------------------------------------------------;
ds01_dib4:
        move    B12,B12
        jrz     ds01_dib4_dd1
        subk    2,B12
        jrz     ds01_dib4_dd4
        subk    1,B12
        jrz     ds01_dib4_dd8
        jruc    ds01_exit
ds01_dib4_dd1:
        callr   swiz4
        callr   ds01_xlate
        jruc    ds01_exit
ds01_dib4_dd4:
        callr   swiz4
        callr   ds01_xlate
        jruc    ds01_exit
ds01_dib4_dd8:
        callr   swiz4
        callr   ds01_xlate
        jruc    ds01_exit
;------------------------------------------------------------------------;
;  DIB src is 8 bits per pixel                                           ;
;------------------------------------------------------------------------;
ds01_dib8:
        move    B12,B12
        jrz     ds01_dib8_dd1
        subk    2,B12
        jrz     ds01_dib8_dd4
        subk    1,B12
        jrz     ds01_dib8_dd8
        jruc    ds01_exit
ds01_dib8_dd1:
        callr   ds01_xlate
        jruc    ds01_exit
ds01_dib8_dd4:
        callr   ds01_xlate
        jruc    ds01_exit
ds01_dib8_dd8:
        callr   ds01_xlate
        jruc    ds01_exit
;------------------------------------------------------------------------;
;  DIB src is 24 bits per pixel                                          ;
;------------------------------------------------------------------------;
ds01_dib24:
        calla   ds01_dib24srv
        jruc    ds01_exit
ds01_exit:
        mmfm    SP,B7,B8,B9,B13
        rets    0

ds01_xlate:
        mmtm    SP,SADDR,DADDR,DYDX,B8,B9
        move    DADDR,B9
        neg     DPTCH
        cvxyl   DADDR,DADDR
        neg     DPTCH
        move    DYDX,B8
        srl     16,B8                   ;total lines
        sll     16,DYDX
        srl     16,DYDX
ds01_xlatevloop:
        cpw     B9,B11
        andi    0180h,B11
        jrnz    ds01_xlateskip
        move    SADDR,B12    
        move    DADDR,B13    
        move    DYDX,B14                
ds01_xlatehloop:
        move    *B12+,B11,0             ;get DIB Pixel        
        sll     3,B11                   ;translate it
        add     B10,B11
        move    *B11+,*B13+,1           ;put DD pixel
        dsjs    B14,ds01_xlatehloop
ds01_xlateskip:
        movi    [1,0],B11
        subxy   B11,B9
        add     SPTCH,SADDR
        add     DPTCH,DADDR
        dsjs    B8,ds01_xlatevloop
        mmfm    SP,SADDR,DADDR,DYDX,B8,B9
        rets    0


ds01_noxlate:
        mmtm    SP,SADDR,DADDR,DYDX,B8,B9
        move    DADDR,B9
        neg     DPTCH
        cvxyl   DADDR,DADDR
        neg     DPTCH
        move    DYDX,B8
        srl     16,B8                   ;total lines
        sll     16,DYDX
        srl     16,DYDX
ds01_noxlatevloop:
        cpw     B9,B11
        andi    0180h,B11
        jrnz    ds01_noxlateskip
        move    SADDR,B12    
        move    DADDR,B13    
        move    DYDX,B14                
ds01_noxlatehloop:
        move    *B12+,B11,0             ;get DIB Pixel        
        move    B11,*B13+,1             ;put DD pixel
        dsjs    B14,ds01_noxlatehloop
ds01_noxlateskip:
        movi    [1,0],B11
        subxy   B11,B9
        add     SPTCH,SADDR
        add     DPTCH,DADDR
        dsjs    B8,ds01_noxlatevloop
        mmfm    SP,SADDR,DADDR,DYDX,B8,B9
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
        sll     24,A8
        srl     24,A8                   ;isolate blue (bits 0-7)
        Pushc   A8                      ;push blue
        move    COLOR0,A8
        sll     16,A8
        srl     24,A8                   ;isolate green (bits 8-15)
        Pushc   A8                      ;push green
        move    COLOR0,A8
        sll     8,A8
        srl     24,A8                   ;isolate red (bits 16-23)
        Pushc   A8                      ;push red
        calla   _get_nearest_color
        putst   B10
        rets    0

;------------------------------------------------------------------------;
; DIB get service routine - 1,4,8 DDB to 1,4,8,24 DIB memory             ;
;                                                                        ;
; dgSrv00: SADDR = DDB src address                                       ;
;          SPTCH = DDB Pitch                                             ;
;          DADDR = DIB dst address (memory)                              ;
;          DPTCH = DIB Pitch                                             ;
;           DYDX = [DY,DX]                                               ;
;            B10 = Xlate table address (or zero)                         ;
;           FS 1 = DDB src Psize                                         ;
;           FS 0 = DIB dst Psize                                         ;
;          PSIZE = DIB psize                                             ;
;                                                                        ;
; Notes: DYDX, SPTCH, DPTCH, FS0/1 must be preserved                     ;
;------------------------------------------------------------------------;
dgSrv00:
        mmtm    SP,B7
        exgf    B12,0                   ;get DIB psize
        move    B12,B11                 ;save it
        exgf    B12,0                   ;restore FS0
        exgf    B13,1                   ;get DDB psize
        move    B13,B12                 ;save it
        exgf    B13,1                   ;restore FS1
        Swap    B11,B12
;
        lmo     B12,B12
        neg     B12
        addk    31,B12
;
        lmo     B11,B11
        neg     B11
        addk    31,B11
        jrz     dg00_dd1
        subk    2,B11
        jrz     dg00_dd4
        subk    1,B11
        jrz     dg00_dd8
        jruc    dg00_exit                      
;------------------------------------------------------------------------;
;  DDB src is 1 bit per pixel                                            ;
;------------------------------------------------------------------------;
dg00_dd1:
        move    B12,B12
        jrz     dg00_dd1_dib1
        subk    2,B12
        jrz     dg00_dd1_dib4
        subk    1,B12
        jrz     dg00_dd1_dib8
        subk    1,B12
        jrz     dg00_dd1_dib24
        jruc    dg00_exit
dg00_dd1_dib1:
        callr   swiz1               ;TMP
        callr   dg00_noxlate
        swap    SADDR,DADDR         ;TMP
        swap    SPTCH,DPTCH         ;TMP
        callr   swiz1               ;TMP
        swap    SADDR,DADDR         ;TMP
        swap    SPTCH,DPTCH         ;TMP
        jruc    dg00_exit           ;TMP
dg00_dd1_dib4:
        callr   swiz1
        callr   dg00_noxlate
        swap    SADDR,DADDR
        swap    SPTCH,DPTCH
        callr   swiz4
        swap    SADDR,DADDR
        swap    SPTCH,DPTCH
        jruc    dg00_exit
dg00_dd1_dib8:
        callr   swiz1
        callr   dg00_noxlate
        jruc    dg00_exit
dg00_dd1_dib24:
        callr   swiz1
        callr   dg00_xlate24
        jruc    dg00_exit
;------------------------------------------------------------------------;
;  DDB src is 4 bits per pixel                                           ;
;------------------------------------------------------------------------;
dg00_dd4:
        move    B12,B12
        jrz     dg00_dd4_dib1
        subk    2,B12
        jrz     dg00_dd4_dib4
        subk    1,B12
        jrz     dg00_dd4_dib8
        subk    1,B12
        jrz     dg00_dd4_dib24
        jruc    dg00_exit
dg00_dd4_dib1:
        callr   dg00_noxlate
        swap    SADDR,DADDR
        swap    SPTCH,DPTCH
        callr   swiz1
        swap    SADDR,DADDR
        swap    SPTCH,DPTCH
        jruc    dg00_exit
dg00_dd4_dib4:
        callr   dg00_noxlate
        swap    SADDR,DADDR
        swap    SPTCH,DPTCH
        callr   swiz4
        swap    SADDR,DADDR
        swap    SPTCH,DPTCH
        jruc    dg00_exit
dg00_dd4_dib8:
        callr   dg00_noxlate
        jruc    dg00_exit
dg00_dd4_dib24:
        callr   dg00_xlate24
        jruc    dg00_exit
;------------------------------------------------------------------------;
;  DDB src is 8 bits per pixel                                           ;
;------------------------------------------------------------------------;
dg00_dd8:
        move    B12,B12
        jrz     dg00_dd8_dib1
        subk    2,B12
        jrz     dg00_dd8_dib4
        subk    1,B12
        jrz     dg00_dd8_dib8
        subk    1,B12
        jrz     dg00_dd8_dib24
        jruc    dg00_exit
dg00_dd8_dib1:
        callr   dg00_xlate
        swap    SADDR,DADDR
        swap    SPTCH,DPTCH
        callr   swiz1
        swap    SADDR,DADDR
        swap    SPTCH,DPTCH
        jruc    dg00_exit
dg00_dd8_dib4:
        callr   dg00_xlate
        swap    SADDR,DADDR
        swap    SPTCH,DPTCH
        callr   swiz4
        swap    SADDR,DADDR
        swap    SPTCH,DPTCH
        jruc    dg00_exit
dg00_dd8_dib8:
        callr   dg00_noxlate
        jruc    dg00_exit
dg00_dd8_dib24:
        callr   dg00_xlate24
dg00_exit:
        mmfm    SP,B7
;------------------------------------------------------------------------;
;  Calculate size of get into _DIBOutCnt                                 ;
;------------------------------------------------------------------------;
        getst   B13
        setf    32,0,1
        move    DYDX,B11
        srl     16,B11
        move    DPTCH,B12
        abs     B12
        mpyu    B12,B11
        srl     3,B11
        move    B11,@_DIBOutCnt,1
        putst   B13
        rets    0

dg00_xlate:
        mmtm    SP,SADDR,DADDR,DYDX,B8
        move    DYDX,B8
        srl     16,B8                   ;total lines
        sll     16,DYDX
        srl     16,DYDX                 
dgxlatevloop:
        move    SADDR,B12    
        move    DADDR,B13    
        move    DYDX,B14                
dgxlatehloop:
        move    *B12+,B11,1             ;get DD Pixel        
        sll     3,B11                   ;translate it
        add     B10,B11
        move    *B11+,*B13+,0           ;put DIB pixel
        dsjs    B14,dgxlatehloop
        add     SPTCH,SADDR
        add     DPTCH,DADDR
        dsjs    B8,dgxlatevloop
        mmfm    SP,SADDR,DADDR,DYDX,B8
        rets    0

dg00_xlate24:
        mmtm    SP,SADDR,DADDR,DYDX,B8
        move    DYDX,B8
        srl     16,B8                   ;total lines
        sll     16,DYDX
        srl     16,DYDX
dgxlate24vloop:
        move    SADDR,B12    
        move    DADDR,B13    
        move    DYDX,B14                
dgxlate24hloop:
        move    *B12+,B11,1             ;get DD Pixel        
        sll     5,B11                   ;translate it
        add     B10,B11
        move    *B11+,*B13+,0           ;put DIB pixel
        dsjs    B14,dgxlate24hloop
        add     SPTCH,SADDR
        add     DPTCH,DADDR
        dsjs    B8,dgxlate24vloop
        mmfm    SP,SADDR,DADDR,DYDX,B8
        rets    0


dg00_noxlate:
        mmtm    SP,SADDR,DADDR,DYDX,B8
        move    DYDX,B8
        srl     16,B8                   ;total lines
        sll     16,DYDX
        srl     16,DYDX
dgnoxlatevloop:
        move    SADDR,B12    
        move    DADDR,B13    
        move    DYDX,B14                
dgnoxlatehloop:
        move    *B12+,B11,1             ;get DD Pixel        
        move    B11,*B13+,0             ;put DIB pixel
        dsjs    B14,dgnoxlatehloop
        add     SPTCH,SADDR
        add     DPTCH,DADDR
        dsjs    B8,dgnoxlatevloop
        mmfm    SP,SADDR,DADDR,DYDX,B8
        rets    0

;------------------------------------------------------------------------;
; swiz1() - Swizzle 1BPP bitmap                                          ;
;                                                                        ;
;           SADDR = Linear bitmap address                                ;
;           SPTCH = Bitmap pitch                                         ;
;            DYDX = [DY,DX]                                              ;
;                                                                        ;
; FS 0,1 must be preserved, along with all registers                     ;
;------------------------------------------------------------------------;
swiz1:
        mmtm    SP,SADDR,DADDR,DYDX,B10,B11,B12,B13,B14
        getst   B10                     ;save status
        setf    16,0,0
        move    DYDX,B12
        srl     16,B12                  ;q: is there a DY?
        jrnz    swiz1yextok             ;y: use it...
        movk    1,B12                   ;n: do 1 line
swiz1yextok:
        move    SADDR,B11
        andi    7,B11
        add     B11,DYDX
        andni   7,SADDR
        zext    DYDX,0
        addk    7,DYDX
        srl     3,DYDX
        setf    8,0,0
        movi    _swiz1tbl,B13
swiz1vloop:     
        move    SADDR,DADDR
        move    DYDX,B14
swiz1hloop:
        move    *DADDR,B11,0            ;read 8 bits of DIB
        jrz     swiz1skip
        sll     3,B11
        add     B13,B11
        move    *B11,*DADDR,0
swiz1skip:
        addk    8,DADDR
        dsjs    B14,swiz1hloop
        add     SPTCH,SADDR
        dsjs    B12,swiz1vloop
        putst   B10
        mmfm    SP,SADDR,DADDR,DYDX,B10,B11,B12,B13,B14
        rets    0


;------------------------------------------------------------------------;
; swiz4() - Swizzle 4BPP bitmap                                          ;
;                                                                        ;
;           SADDR = Linear bitmap address                                ;
;           SPTCH = Bitmap pitch                                         ;
;            DYDX = [DY,DX]                                              ;
;                                                                        ;
; FS 0,1 must be preserved, along with all registers                     ;
;------------------------------------------------------------------------;
swiz4:
        mmtm    SP,SADDR,DADDR,DYDX,B10,B11,B12,B13,B14
        getst   B10                     ;save status
        setf    16,0,0
        move    DYDX,B12                
        srl     16,B12                  ;q: is there a DY?
        jrnz    swiz4yextok             ;y: use it...
        movk    1,B12                   ;n: do 1 line
swiz4yextok:
        andni   7,SADDR
        zext    DYDX,0                  ;isolate DX
        addk    1,DYDX                  ;and make it-
        srl     1,DYDX                  ;a byte count
        setf    8,0,0
swiz4vloop:
        move    DYDX,B14                ;set line byte count
        move    SADDR,DADDR             ;set line start address
swiz4hloop:
        move    *DADDR,B11,0            ;read 2 nibbles of DIB
        jrz     swiz4skip               ;if zero, skip swizzle
        move    B11,B13                 ;B11,B13=000000HL
        srl     4,B13                   ;B13=0000000H
        sll     4,B11                   ;B11=00000HL0
        or      B13,B11                 ;B11=00000HLH
        move    B11,*DADDR,0            ;save result
swiz4skip:
        addk    8,DADDR                 ;inc address
        dsjs    B14,swiz4hloop
        add     SPTCH,SADDR
        dsjs    B12,swiz4vloop
        putst   B10                     ;restore status
        mmfm    SP,SADDR,DADDR,DYDX,B10,B11,B12,B13,B14
        rets    0

