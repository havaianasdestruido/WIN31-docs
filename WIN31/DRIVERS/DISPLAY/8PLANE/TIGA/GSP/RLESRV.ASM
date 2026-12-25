;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  DIB RLE decode service routines                                       ;
;                                                                        ;
;  This module contains subroutines for processing RLE bands.            ;
;  They are designed to be called from assembly language with            ;
;  the registers setup similar to a pixblt instruction.                  ;
;                                                                        ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  sdecodeRLE4() -  decode RLE4 DIB to 1,2,4,8 DDB screen                ;
;  sdecodeRLE8() -  decode RLE8 DIB to 1,2,4,8 DDB screen                ;
;  mdecodeRLE4() -  decode RLE4 DIB to 1,2,4,8 DDB memory                ;
;  mdecodeRLE8() -  decode RLE8 DIB to 1,2,4,8 DDB memory                ;
;                                                                        ;
;------------------------------------------------------------------------;
;  05/02/90   Original Version Written                    J.G.Littleton  ;
;  04/05/91   Replaced fill xy with fill l in mdecoderle8,               ;
;             removed color1 rotation in rle8 cases, and                 ;
;             changed scan loop dec/jrz/jruc's to dsj's   mda            ;  
;  06/24/91   Delta adjust bug fixes                      JGL            ;
;  09/16/91   Modifications to work with 6.0 tools        JGL            ;
;  11/13/91   Fix RLE decode negative X-Start case        MAD            ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _swiz1tbl,_get_nearest_color
        .globl  _logpal

;  Global Definitions
        .globl   swiz1, swiz4, 
        .globl  _sdecodeRLE4, _sdecodeRLE8
        .globl  _mdecodeRLE4, _mdecodeRLE8

Rstatus .set    A0      ;used to save status 
Rddpsiz .set    A1      ;device dependent pixel size
Rddlogm .set    A2      ;device dependent pixel size logical multiplier
Rdaddr  .set    A3
Rscans  .set    A4

rep2c1	$MACRO
        exgf    B13,1                   ;get psize from FS1
        move    B13,B12                 ;save it
        exgf    B13,1                   ;restore FS0
        sll     1,B12                   ;double psize
	lmo	B12,B13                 
	subk	26,B13                  ;calc shift count
rep1loop?
	move	COLOR1,B14
	sll	B12,COLOR1
	or	B14,COLOR1
	sll	1,B12
	dsjs	B13,rep1loop?
	$ENDM


rep1c1	$MACRO
        exgf    B13,1                   ;get psize from FS1
        move    B13,B12                 ;save it
        exgf    B13,1                   ;restore FS0
	lmo	B12,B13                 
	subk	26,B13                  ;calc shift count
rep2loop?
	move	COLOR1,B14
	sll	B12,COLOR1
	or	B14,COLOR1
	sll	1,B12
	dsjs	B13,rep2loop?
	$ENDM


;------------------------------------------------------------------------;
;  sdecodeRLE4() -                                                       ;
;                                                                        ;
;  SADDR = RLE4 DIB src address                                          ;
;  SPTCH = decoded RLE pitch                                             ;
;  DADDR = screen y:x                                                    ;
;  DPTCH = screen pitch                                                  ;
;   DYDX = [DY,DX]                                                       ;
; WSTART = screen clip rectangle                                         ;
;   WEND = screen clip rectangle                                         ;
;    B10 = Xlate table address                                           ;
;   FS 0 = DIB src Psize                                                 ;
;   FS 1 = DDB dst Psize                                                 ;
;                                                                        ;
; Notes: DYDX, SPTCH, DPTCH, FS0/1 must be preserved                     ;
;------------------------------------------------------------------------;
_sdecodeRLE4:
        mmtm    SP,A0,A1,A2,A3,A4
        mmtm    SP,B3,B7,B8,B9
        move    DYDX,Rscans
        srl     16,Rscans
        move    B10,COLOR0
        neg     DPTCH
        getst   A0
        exgf    A8,1                    ;get DD pixel size
        move    A8,Rddpsiz              ;save it
        exgf    A8,1                    ;restore FS0
;  Make a logical multplier of the pixel size
        lmo    Rddpsiz,Rddlogm
        subk   31,Rddlogm
        neg    Rddlogm
        setf    8,0,0                   
        move    DADDR,Rdaddr
sdr4nextline:
        move    Rdaddr,DADDR
sdr4getop:
        move    *SADDR+,B11,0           ;get byte of RLE data
        jrz     sdr4escape
;------------------------------------------------------------------------;
;  Repeating run of pixel data                                           ;
;------------------------------------------------------------------------;
        move    B11,DYDX
        addxy   DADDR,B11
        move    B11,A8
        move    *SADDR+,B11,0           ;get two pixels of data
        move    B11,B12
        sll     28,B11          
        srl     28-3,B11                ;isolate MSPix, index into Xlate
        srl     4,B12
        sll     3,B12                   ;isolate LSpix, index into Xlate
        add     COLOR0,B11        
        add     COLOR0,B12
        move    *B11,COLOR1,1           ;xlated MS pixel
        move    *B12,B12,1              ;xlated LS pixel
        move    Rddpsiz,B11
        sll     B11,COLOR1
        or      B12,COLOR1
;  Replicate 2 pixels of data throughout COLOR1
        Rep2C1  
        movk    15,B11
        and     DADDR,B11               ;strip 4 lsbs of DADDR(X)
        move    Rddlogm,B12
        sll     B12,B11
        rl      B11,COLOR1
        ori     [1,0],DYDX
        fill    XY
        move    A8,DADDR
        jruc    sdr4getop
;------------------------------------------------------------------------;
;  Operation is ESCAPE code, there are 4 cases:                          ;
;  Code 0: End of line                                                   ;
;       1: End of bitmap                                                 ;
;       2: Delta origin adjust                                           ;
;       3 or greater: Absolute run of pixels                             ;
;------------------------------------------------------------------------;
sdr4escape:
        move    *SADDR+,B11,0           ;get escape code
        jrz     sdr4EOL
        subk    1,B11
        jrz     sdr4EOB
        subk    1,B11
        jrz     sdr4Delta
        addk    2,B11
;------------------------------------------------------------------------;
;  Absolute run of pixel data                                            ;
;------------------------------------------------------------------------;
sdr4AbsRun:
        move    B11,DYDX
sdr4AbsRunLoop:
        move    *SADDR+,B11,0           ;get 2 pixels
        move    B11,B12
        sll     28,B11          
        srl     28-3,B11                ;isolate MSPix, index into Xlate
        srl     4,B12
        sll     3,B12                   ;isolate LSpix, index into Xlate
        add     COLOR0,B11        
        add     COLOR0,B12
        move    *B12,COLOR1,1           ;get xlated LS pixel
        pixt    COLOR1,*DADDR.xy
        movk    1,COLOR1
        addxy   COLOR1,DADDR
        subk    1,DYDX
        jrz     sdr4AbsRunDone
        move    *B11,COLOR1,1           ;get xlated MS pixel
        pixt    COLOR1,*DADDR.xy
        movk    1,B11
        addxy   B11,DADDR
        dsjs    DYDX,sdr4AbsRunLoop
sdr4AbsRunDone:        
        movk    15,B11
        add     B11,SADDR
        andn    B11,SADDR
        jruc    sdr4getop
;------------------------------------------------------------------------;
;  Delta origin adjust                                                   ;
;------------------------------------------------------------------------;
sdr4Delta:
        move    *SADDR+,B11,0           ;get X delta
        addxy   B11,DADDR
        move    *SADDR+,B11,0           ;get Y delta
        sll     16,B11
        subxy   B11,DADDR
        move    B11,A8
        subxy   A8,Rdaddr
        jruc    sdr4getop
;------------------------------------------------------------------------;
;  EOL encountered                                                       ;
;------------------------------------------------------------------------;
sdr4EOL: 
        movi    [1,0],A8
        subxy   A8,Rdaddr
        dsj     Rscans,sdr4nextline
;------------------------------------------------------------------------;
;  EOB encountered                                                       ;
;------------------------------------------------------------------------;
sdr4EOB: 
sdr4Exit:
        putst   A0
        mmfm    SP,B3,B7,B8,B9
        mmfm    SP,A0,A1,A2,A3,A4
        rets    0


;------------------------------------------------------------------------;
;  sdecodeRLE8() -                                                       ;
;                                                                        ;
;  SADDR = RLE8 DIB src address                                          ;
;  SPTCH = decoded RLE pitch                                             ;
;  DADDR = screen y:x                                                    ;
;  DPTCH = screen pitch                                                  ;
;   DYDX = [DY,DX]                                                       ;
; WSTART = screen clip rectangle                                         ;
;   WEND = screen clip rectangle                                         ;
;    B10 = Xlate table address                                           ;
;   FS 0 = DIB src Psize                                                 ;
;   FS 1 = DDB dst Psize                                                 ;
;                                                                        ;
; Notes: DYDX, SPTCH, DPTCH, FS0/1 must be preserved                     ;
;------------------------------------------------------------------------;
_sdecodeRLE8:
        mmtm    SP,A0,A1,A2,A3,A4
        mmtm    SP,B3,B7,B8,B9
        move    DYDX,Rscans
        srl     16,Rscans
        move    B10,COLOR0
        neg     DPTCH
        getst   A0
        exgf    A8,1                    ;get DD pixel size
        move    A8,Rddpsiz              ;save it
        exgf    A8,1                    ;restore FS0
;  Make a logical multplier of the dd pixel size
        lmo    Rddpsiz,Rddlogm
        subk   31,Rddlogm
        neg    Rddlogm
        setf    8,0,0                   
        move    DADDR,Rdaddr
sdr8nextline:
        move    Rdaddr,DADDR
sdr8getop:
        move    *SADDR+,B11,0           ;get pixel of RLE data
        jrz     sdr8escape
;------------------------------------------------------------------------;
;  Repeating run of pixel data                                           ;
;------------------------------------------------------------------------;
        move    B11,DYDX                ;set count as DX
        addxy   DADDR,B11               ;update DADDR(x) origin
        move    B11,A8                  ;save for later
        move    *SADDR+,B11,0           ;get pixel of data
        sll     3,B11
        add     COLOR0,B11
        move    *B11,COLOR1,1
        Rep1C1  
        ori     [1,0],DYDX
        fill    XY
        move    A8,DADDR
        jruc    sdr8getop
;------------------------------------------------------------------------;
;  Operation is ESCAPE code, there are 4 cases:                          ;
;  Code 0: End of line                                                   ;
;       1: End of bitmap                                                 ;
;       2: Delta origin adjust                                           ;
;       3 or greater: Absolute run of pixels                             ;
;------------------------------------------------------------------------;
sdr8escape:
        move    *SADDR+,B11,0           ;get escape code
        jrz     sdr8EOL
        subk    1,B11
        jrz     sdr8EOB
        subk    1,B11
        jrz     sdr8Delta
        addk    2,B11
;------------------------------------------------------------------------;
;  Absolute run of pixel data                                            ;
;------------------------------------------------------------------------;
sdr8AbsRun:
        move    B11,DYDX
        move    B11,B14
sdr8AbsRunLoop:
        move    *SADDR+,B11,0           ;get pixel
        sll     3,B11
        add     COLOR0,B11
        move    *B11,COLOR1,1
        pixt    COLOR1,*DADDR.xy
        movk    1,B11
        addxy   B11,DADDR
        dsjs    DYDX,sdr8AbsRunLoop
sdr8AbsRunDone:        
        movk    15,B11
        add     B11,SADDR
        andn    B11,SADDR
        jruc    sdr8getop
;------------------------------------------------------------------------;
;  Delta origin adjust                                                   ;
;------------------------------------------------------------------------;
sdr8Delta:
        move    *SADDR+,B11,0           ;get X delta
        addxy   B11,DADDR
        move    *SADDR+,B11,0           ;get Y delta
        sll     16,B11
        subxy   B11,DADDR
        move    B11,A8
        subxy   A8,Rdaddr
        jruc    sdr8getop
;------------------------------------------------------------------------;
;  EOL encountered                                                       ;
;------------------------------------------------------------------------;
sdr8EOL: 
        movi    [1,0],A8
        subxy   A8,Rdaddr
        dsj     Rscans,sdr8nextline
;------------------------------------------------------------------------;
;  EOB encountered                                                       ;
;------------------------------------------------------------------------;
sdr8EOB: 
sdr8Exit:
        putst   A0
        mmfm    SP,B3,B7,B8,B9
        mmfm    SP,A0,A1,A2,A3,A4
        rets    0

;------------------------------------------------------------------------;
;  mdecodeRLE4() -                                                       ;
;                                                                        ;
;  SADDR = RLE4 DIB src address                                          ;
;  SPTCH = decoded RLE pitch                                             ;
;  DADDR = screen y:x                                                    ;
;  DPTCH = screen pitch                                                  ;
;   DYDX = [DY,DX]                                                       ;
; WSTART = screen clip rectangle                                         ;
;   WEND = screen clip rectangle                                         ;
;    B10 = Xlate table address                                           ;
;   FS 1 = DIB src Psize                                                 ;
;   FS 0 = DDB dst Psize                                                 ;
;                                                                        ;
; Notes: DYDX, SPTCH, DPTCH, FS0/1 must be preserved                     ;
;------------------------------------------------------------------------;
_mdecodeRLE4:
        mmtm    SP,A0,A1,A2,A3,A4
        mmtm    SP,B3,B7,B8,B9
        move    DYDX,Rscans
        srl     16,Rscans
        move    B10,COLOR0
        getst   A0
        exgf    A8,1                    ;get DD pixel size
        move    A8,Rddpsiz              ;save it
        exgf    A8,1                    ;restore FS0
;  Make a logical multplier of the pixel size
        lmo    Rddpsiz,Rddlogm
        subk   31,Rddlogm
        neg    Rddlogm
        setf    8,0,0                   
        move    DADDR,Rdaddr
mdr4nextline:
        move    Rdaddr,DADDR
mdr4getop:
        move    *SADDR+,B11,0           ;get byte of RLE data
        jrz     dr4escape
;------------------------------------------------------------------------;
;  Repeating run of pixel data                                           ;
;------------------------------------------------------------------------;
        move    B11,DYDX                ;set count as DX
        move    Rddpsiz,B12
        Mpyl    B12,B11
        add     DADDR,B11               ;update daddr with (count*psize)
        move    B11,A8                  ;save for later
        move    *SADDR+,B11,0           ;get two pixels of data
        move    B11,B12
        sll     28,B11          
        srl     28-3,B11                ;isolate MSPix, index into Xlate
        srl     4,B12
        sll     3,B12                   ;isolate LSpix, index into Xlate
        add     COLOR0,B11        
        add     COLOR0,B12
        move    *B11,COLOR1,1           ;xlated MS pixel
        move    *B12,B12,1              ;xlated LS pixel
        move    Rddpsiz,B11
        sll     B11,COLOR1
        or      B12,COLOR1
;  Replicate 2 pixels of data throughout COLOR1
        Rep2C1  
        movk    15,B11
        and     DADDR,B11               ;strip 4 lsbs of DADDR(X)
        move    Rddlogm,B12
        sll     B12,B11
        rl      B11,COLOR1
        ori     [1,0],DYDX
        fill    L
        move    A8,DADDR
        jruc    mdr4getop
;------------------------------------------------------------------------;
;  Operation is ESCAPE code, there are 4 cases:                          ;
;  Code 0: End of line                                                   ;
;       1: End of bitmap                                                 ;
;       2: Delta origin adjust                                           ;
;       3 or greater: Absolute run of pixels                             ;
;------------------------------------------------------------------------;
dr4escape:
        move    *SADDR+,B11,0           ;get escape code
        jrz     mdr4EOL
        subk    1,B11
        jrz     mdr4EOB
        subk    1,B11
        jrz     mdr4Delta
        addk    2,B11
;------------------------------------------------------------------------;
;  Absolute run of pixel data                                            ;
;------------------------------------------------------------------------;
mdr4AbsRun:
        move    B11,DYDX
mdr4AbsRunLoop:
        move    *SADDR+,B11,0           ;get 2 pixels
        move    B11,B12
        sll     28,B11          
        srl     28-3,B11                ;isolate MSPix, index into Xlate
        srl     4,B12
        sll     3,B12                   ;isolate LSpix, index into Xlate
        add     COLOR0,B11        
        add     COLOR0,B12
        move    *B12,COLOR1,1           ;get xlated LS pixel
        pixt    COLOR1,*DADDR
        move    Rddpsiz,B12
        add     B12,DADDR
        subk    1,DYDX
        jrz     mdr4AbsRunDone
        move    *B11,COLOR1,1           ;get xlated MS pixel
        pixt    COLOR1,*DADDR
        add     B12,DADDR
        dsjs    DYDX,mdr4AbsRunLoop
mdr4AbsRunDone:        
        movk    15,B11
        add     B11,SADDR
        andn    B11,SADDR
        jruc    mdr4getop
;------------------------------------------------------------------------;
;  Delta origin adjust                                                   ;
;------------------------------------------------------------------------;
mdr4Delta:
        move    *SADDR+,B11,0           ;get X delta
        move    Rddpsiz,B12             
        Mpyl    B12,B11
        add     B11,DADDR               ;adjust linear tmp daddr by x
        move    *SADDR+,B11,0           ;get Y delta
        neg     DPTCH                   
        mpyu    DPTCH,B11
        neg     DPTCH
        sub     B11,DADDR               ;adjust linear tmp daddr by y
        move    B11,A8
        sub     A8,Rdaddr               ;adjust y permanent
        jruc    mdr4getop
;------------------------------------------------------------------------;
;  EOL encountered                                                       ;
;------------------------------------------------------------------------;
mdr4EOL: 
        move    DPTCH,A8
        add     A8,Rdaddr
        dsj     Rscans,mdr4nextline
;------------------------------------------------------------------------;
;  EOB encountered                                                       ;
;------------------------------------------------------------------------;
mdr4EOB: 
mdr4Exit:
        putst   A0
        mmfm    SP,B3,B7,B8,B9
        mmfm    SP,A0,A1,A2,A3,A4
        rets    0

;------------------------------------------------------------------------;
;  mdecodeRLE8() -                                                       ;
;                                                                        ;
;  SADDR = RLE8 DIB src address                                          ;
;  SPTCH = decoded RLE pitch                                             ;
;  DADDR = screen y:x                                                    ;
;  DPTCH = screen pitch                                                  ;
;   DYDX = [DY,DX]                                                       ;
; WSTART = screen clip rectangle                                         ;
;   WEND = screen clip rectangle                                         ;
;    B10 = Xlate table address                                           ;
;   FS 1 = DIB src Psize                                                 ;
;   FS 0 = DDB dst Psize                                                 ;
;                                                                        ;
; Notes: DYDX, SPTCH, DPTCH, FS0/1 must be preserved                     ;
;------------------------------------------------------------------------;
_mdecodeRLE8:
        mmtm    SP,A0,A1,A2,A3,A4
        mmtm    SP,B3,B7,B8,B9
        move    DYDX,Rscans
        srl     16,Rscans
        move    B10,COLOR0
        getst   A0
        exgf    A8,1                    ;get DD pixel size
        move    A8,Rddpsiz              ;save it
        exgf    A8,1                    ;restore FS0
;  Make a logical multplier of the dd pixel size
        lmo    Rddpsiz,Rddlogm
        subk   31,Rddlogm
        neg    Rddlogm
        setf    8,0,0                   
        move    DADDR,Rdaddr
mdr8nextline:
        move    Rdaddr,DADDR
mdr8getop:
        move    *SADDR+,B11,0           ;get pixel of RLE data
        jrz     mdr8escape
;------------------------------------------------------------------------;
;  Repeating run of pixel data                                           ;
;------------------------------------------------------------------------;
        move    B11,DYDX                ;set count as DX
        move    Rddpsiz,B12
        Mpyl    B12,B11
        add     DADDR,B11               ;update daddr(x) with (count*psize)
        move    B11,A8                  ;save for alter
        move    *SADDR+,B11,0           ;get pixel of data
        sll     3,B11
        add     COLOR0,B11
        move    *B11,COLOR1,1
        Rep1C1  
        ori     [1,0],DYDX
        fill    L
        move    A8,DADDR
        jruc    mdr8getop
;------------------------------------------------------------------------;
;  Operation is ESCAPE code, there are 4 cases:                          ;
;  Code 0: End of line                                                   ;
;       1: End of bitmap                                                 ;
;       2: Delta origin adjust                                           ;
;       3 or greater: Absolute run of pixels                             ;
;------------------------------------------------------------------------;
mdr8escape:
        move    *SADDR+,B11,0           ;get escape code
        jrz     mdr8EOL
        subk    1,B11
        jrz     mdr8EOB
        subk    1,B11
        jrz     mdr8Delta
        addk    2,B11
;------------------------------------------------------------------------;
;  Absolute run of pixel data                                            ;
;------------------------------------------------------------------------;
mdr8AbsRun:
        move    B11,DYDX
        move    B11,B14
mdr8AbsRunLoop:
        move    *SADDR+,B11,0           ;get pixel
        sll     3,B11
        add     COLOR0,B11
        move    *B11,COLOR1,1
        pixt    COLOR1,*DADDR
        move    Rddpsiz,B11
        add     B11,DADDR
        dsjs    DYDX,mdr8AbsRunLoop
mdr8AbsRunDone:        
        btst    0,B14
        jrz     mdr8AbsNoPad
        move    *SADDR+,B11,0
mdr8AbsNoPad:
        jruc    mdr8getop
;------------------------------------------------------------------------;
;  Delta origin adjust                                                   ;
;------------------------------------------------------------------------;
mdr8Delta:
        move    *SADDR+,B11,0           ;get X delta
        move    Rddpsiz,B12
        Mpyl    B12,B11
        add     B11,DADDR
        move    *SADDR+,B11,0           ;get Y delta
        neg     DPTCH
        mpyu    DPTCH,B11
        neg     DPTCH
        sub     B11,DADDR
        move    B11,A8
        sub     A8,Rdaddr
        jruc    mdr8getop
;------------------------------------------------------------------------;
;  EOL encountered                                                       ;
;------------------------------------------------------------------------;
mdr8EOL: 
        move    DPTCH,A8
        add     A8,Rdaddr
        dsj     Rscans,mdr8nextline
;------------------------------------------------------------------------;
;  EOB encountered                                                       ;
;------------------------------------------------------------------------;
mdr8EOB: 
mdr8Exit:
        putst   A0
        mmfm    SP,B3,B7,B8,B9
        mmfm    SP,A0,A1,A2,A3,A4
        rets    0

