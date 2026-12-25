;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  This module contains routines associated with Device Independent      ;
;  bitmaps (DIBs). The following routines are defined here:              ;
;                                                                        ;
;  DIBstart()    - Start DIB action                                      ;
;  DIBcont()     - Cont DIB action                                       ;
;  DIBBytesOut() - Return Bytes output by last DIB call                  ;
;                                                                        ;
;  The following routines are static to this module:                     ;
;                                                                        ;
;  DIBset()      - Start DIB to DDB conversion                           ;
;  DIBsetcont()  - Continue DIB to DDB conversion                        ;
;  DIBget()      - Start DDB to DIB conversion                           ;
;  DIBgetcont()  - Continue DDB to DIB conversion                        ;
;                                                                        ;
;------------------------------------------------------------------------;
;  04/17/90   Original Version Written                           JGL     ;
;  11/25/90   Mods to DIBGET 8->N color table logic              JGL     ;
;  05/01/91   save/rstr B10 (didn't work so cleared)             MAD     ;
;  08/09/91   save/rstr B10 save before Rsrv (RLE8 corrupts it)  MAD     ;
;  12/10/91   start/cont flag passed via B13 to services  JGL            ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _clipflag, _reset_wend
        .globl  _RGB2phys, _DIBsetsrv, _DIBgetsrv
        .globl  _DIBOutCnt              ;(unsigned long)
        .globl  _logpal, _winerror
                
;  Global Definitions
        .globl  _DIBstart, _DIBcont, _DIBbytesout
        .globl  DIBset, DIBsetcont, DIBget, DIBgetcont 
        .globl  _mdecodeRLE4, _mdecodeRLE8
        .globl  _encodeRLE4, _encodeRLE8

;  Register Usage
Rarg     .set    A0     ;ptr to arguments
Rhdr     .set    A1     ;ptr to DIB header/color information
Rext     .set    A2     ;Extent of DIB being processed
Rtmp     .set    A3     ;temp storage (must be odd register #)
Rsrv     .set    A4     ;DIB scanline service routine
Rscrn    .set    A5     ;screen is dest flag
Rsave    .set    A6    
;
;------------------------------------------------------------------------;
;  Constants                                                             ;
;------------------------------------------------------------------------;
; Values for low byte of biCompression 
BI_RGB          .set    00h
BI_RLE8         .set    01h
BI_RLE4         .set    02h

BITMAP_SELECTED .set    01h
BITMAP_64K      .set	01h
                                        
;------------------------------------------------------------------------;
;   Define DIBstart arguments                                            ;
;------------------------------------------------------------------------;
a          .struct
Xorg       .field 16                 
Yorg       .field 16                  
Xext       .field 16                  
Yext       .field 16                        
Flags      .field 16            ;(short) set=0,get=1
startscan  .field 16            ;(short) starting scan in DIB
totalscan  .field 16            ;(short) total number of scans in DIB
inscans    .field 16            ;(short) scans uploaded
ddpsiz     .field 16            ;(short) device dependent psize
pHdr       .field 32            ;(void *)ptr to DIB header/color info
pSrc       .field 32            ;(void *)ptr to source buffer
pDst       .field 32            ;(void *)ptr to destination buffer
           .endstruct

;------------------------------------------------------------------------;
;   Define DIBcont arguments                                             ;
;------------------------------------------------------------------------;
aincnt     .set   0     ;if RLE, bytes, else scanlines

;------------------------------------------------------------------------;
;  DIB data structures                                                   ;
;------------------------------------------------------------------------;
;
;  BitmapInfoHeader structure
;
biSize 	        .set    0       ;(ulong)
biWidth 	.set	20h     ;(ulong)
biHeight 	.set	40h     ;(ulong)
biPlanes 	.set	60h     ;(ushort)
biBitCount 	.set	70h     ;(ushort)

biCompression   .set    80h     ;(ulong)
biSizeImage     .set    0A0h    ;(ulong)
biXPelsPerMeter .set	0C0h    ;(ulong)
biYPelsPerMeter .set	0E0h    ;(ulong)
biClrUsed	    .set	100h    ;(ulong)
biClrImportant  .set	120h    ;(ulong)
biEnd           .set    140h    ;end of structure
;
;  RGBQUAD structure
;
rgbBlue     .set    0           ;(uchar)
rgbGreen    .set    08h         ;(uchar)
rgbRed      .set    10h         ;(uchar)
rgbReserved .set    18h         ;(uchar)

;------------------------------------------------------------------------;
;  Static variables                                                      ;
;------------------------------------------------------------------------;
        .bss    sGetSet,16,16           ;Continue flag (1=Get,0=Set)
        .bss    sDIBxlate,256*8,16
        .bss    sSaddr,32,16
        .bss    sDaddr,32,16
        .bss    sRext,32,16
        .bss    sRsrv,32,16
        .bss    sSptch,32,16
        .bss    sDptch,32,16
        .bss    sStatus,32,16
        .bss    sScrn,16,16
        .bss    sDIBxlatePtr,32,16

;------------------------------------------------------------------------;
;  DIBstart() -                                                          ;
;------------------------------------------------------------------------;
_DIBstart:
        Push    A0
        setf    16,0,0
        Popc    Rarg                    ;pop ptr to arguments
        move    *Rarg(a.Flags),A8,0     ;q: set or get?
        move    A8,@sGetSet,0           ;save in case we continue
        jrnz    opisDIBget              ;get: exit for now
        calla   DIBset
        jruc    exitDIBstart
opisDIBget:
        calla   DIBget
        jruc    exitDIBstart
exitDIBstart:
        Pop     A0
        rets    2

;------------------------------------------------------------------------;
;  DIBcont() -                                                           ;
;------------------------------------------------------------------------;
_DIBcont:
        Push    Rarg
        setf    16,0,0
        Popc    Rarg
        move    @sGetSet,A8,0           ;q: continue of get or set?
        jrnz    ContinueGet
        calla   DIBsetcont
        jruc    ExitDIBcont
ContinueGet:
        calla   DIBgetcont
ExitDIBcont:
        Pop     Rarg
        rets    2

;------------------------------------------------------------------------;
;  DIBbytesout() -                                                       ;
;------------------------------------------------------------------------;
_DIBbytesout:
        Popc    A8
        move    @_DIBOutCnt,A8,1
        rets    2

;------------------------------------------------------------------------;
;  DIBset() -                                                            ;
;                                                                        ;
;------------------------------------------------------------------------;        
DIBset:
        mmtm    SP,A1,A2,A3,A4,A5,A6
        mmtm    SP,B3,B7,B13
        move    @PSIZE,Rsave,0
        clr     A8
        move    A8,@sScrn,0
        move    *Rarg(a.pHdr),Rhdr,1    ;get ptr to header info
        move    *Rarg(a.Xext),Rext,1    ;get Y:X extent to process
        move    *Rarg(a.inscans),A8,0   ;num scans in input buffer
        move    Rext,DYDX
        move    A8,B11
        sll     16,B11
        movy    B11,DYDX
        move    Rarg,B10
        move    *B10(a.pSrc),SADDR,1    ;get ptr to src buffer
        move    *B10(a.pDst),DADDR,1    ;get ptr to dst buffer
;------------------------------------------------------------------------;
;  Calculate DIB source pitch into SPTCH                                 ;
;  ((biBitCount*biWidth)+31) & ~0x1F                                     ;
;------------------------------------------------------------------------;
        move    Rhdr,B10
        move    *B10(biWidth),SPTCH,0
        move    SPTCH,DPTCH
        move    *B10(biBitCount),B11,0  ;get DIB bits per pixel
        setf    16,0,1
        mpyu    B11,SPTCH
        setf    32,0,1
        movk    31,B11
        add     B11,SPTCH
        andn    B11,SPTCH
;------------------------------------------------------------------------;
;  Calculate DD destination pitch into DPTCH                             ;
;  ((biWidth*addpsiz)+15) & ~0xF                                         ;
;------------------------------------------------------------------------;
        move    Rarg,B10
        move    *B10(a.ddpsiz),B11,0
        mpyl    B11,DPTCH
        movk    15,B11
        add     B11,DPTCH
        andn    B11,DPTCH
;------------------------------------------------------------------------;
;  The DIB must be flipped during processing, so adjust DADDR to the     ;
;  bottom of the dest bitmap, and negate DPTCH so we will work upwards.  ;
;------------------------------------------------------------------------;
        move    DYDX,B11
        srl     16,B11
        subk    1,B11
        mpyu    DPTCH,B11
        add     B11,DADDR
        neg     DPTCH
;------------------------------------------------------------------------;
;  For 1, 4, and 8 BPP DIBS, build a log->phys translate color table     ;
;------------------------------------------------------------------------;
        move    *Rhdr(biBitCount),A8,0  ;get DIB bits per pixel
        cmpi    24,A8
        jrz     dsTrueColor
;
        movk    1,Rtmp
        sll     A8,Rtmp                 ;2, 16, or 256
        move    *Rhdr(biClrUsed),A8,1   ;q: are all colors used?
        jrz     dsFullColorTable        ;y: build full color table
        move    A8,Rtmp                 ;n: just build biClrUsed entries
dsFullColorTable:
        Push    STK
        Pushc   Rtmp                    ;Push number of entries
        movi    sDIBxlate,Rtmp
        Pushc   Rtmp                    ;Push addr of phys table (output)
        move    Rhdr,Rtmp
        addi    biEnd,Rtmp
        Pushc   Rtmp                    ;Push addr of log table (input)
        calla   _RGB2phys               ;Make the translate table
        setf    16,0,0
dsTrueColor:
;------------------------------------------------------------------------;
;  Determine which DIB service routine will be used to convert bands of  ;
;  DIB to DDB format.                                                    ;
;------------------------------------------------------------------------;        
        clr     Rsrv
        sll     5,Rsrv
        addi    _DIBsetsrv,Rsrv
        move    *Rsrv,Rsrv,1            ;service routine
        move    *Rhdr(biCompression),A8,1
        sll     30,A8
        srl     30,A8                   ;isolate 2 LSBs
        jrz     dsSrvSet
        movi    _mdecodeRLE8,Rsrv
        subk    1,A8
        jrz     dsSrvSet
        movi    _mdecodeRLE4,Rsrv
dsSrvSet:
;------------------------------------------------------------------------;
;  Convert band of DIB to DDB                                            ;
;------------------------------------------------------------------------;
        move    *Rarg(a.ddpsiz),Rtmp,0  ;get Physical PSIZE
        move    Rtmp,@PSIZE,0
        exgf    Rtmp,1                  ;FS1->DDB pixel size
        move    *Rhdr(biBitCount),A8,0  
        exgf    A8,0                    ;FS0->DIB pixel size
        movi    sDIBxlate,B10
        clr     B13                     ;indicate start
        call    Rsrv
dsRendered:
        getst   A8
        setf    32,0,1
        setf    16,0,0                
;------------------------------------------------------------------------;
;  If the conversion is not complete, then setup parameters for the      ;
;  DIB continue call.                                                    ;
;------------------------------------------------------------------------;
        move    DYDX,Rtmp
        srl     16,Rtmp
        sll     16,Rtmp
        subxy   Rtmp,Rext
        jryle   ExitDIBset              ;y: just exit
;  n: setup for DIB continue
        move    A8,@sStatus,1           ;save status (FS0,FS1)
        move    SPTCH,@sSptch,1         ;save src pitch
        move    DPTCH,@sDptch,1         ;save dst pitch
        move    Rsrv,@sRsrv,1           ;save service routine
        move    Rext,@sRext,1           ;save remaining extent
        move    *Rarg(a.pSrc),A8,1       
        move    A8,@sSaddr,1            ;save ptr to src buffer 
        move    *Rarg(a.pDst),A8,1        
        move    A8,@sDaddr,1            ;save ptr to dst buffer 
ExitDIBset:
        srl     16,DYDX                 ;get scans done
        move    DYDX,A8
        abs     DPTCH
        mpyu    DPTCH,DYDX
        srl     3,DYDX
        move    DYDX,@_DIBOutCnt,1
        move    Rsave,@PSIZE,0
        mmfm    SP,B3,B7,B13
        mmfm    SP,A1,A2,A3,A4,A5,A6
        rets    0

;------------------------------------------------------------------------;
;  DIBsetcont() -                                                        ;
;------------------------------------------------------------------------;
DIBsetcont:
        mmtm    SP,A1,A2,A3,A4,A5,A6
        mmtm    SP,B3,B7,B13
        setf    16,0,0
        move    @PSIZE,Rsave,0
        move    *Rarg,A8,0              ;get number of scans
;------------------------------------------------------------------------;
;  Restore parameters from previous call                                 ;
;------------------------------------------------------------------------;
        move    @sRext,Rext,1           ;restore Extent
        move    Rext,DYDX               
        move    A8,B11
        sll     16,B11
        movy    B11,DYDX
        move    @sSaddr,SADDR,1         ;restore src ptr
        move    @sDaddr,DADDR,1         ;restore dst ptr
        move    @sSptch,SPTCH,1
        move    @sDptch,DPTCH,1
        move    @sRsrv,Rsrv,1           ;restore DIB service routine
;------------------------------------------------------------------------;
;  Adjust DADDR to bottom scanline                                       ;
;------------------------------------------------------------------------;
        move    DYDX,B11                
        srl     16,B11                  
        subk    1,B11                   
        neg     DPTCH
        mpyu    DPTCH,B11
        add     B11,DADDR
        add     DPTCH,B11
        neg     DPTCH
        srl     3,B11
        move    B11,@_DIBOutCnt,1
;
        movi    sDIBxlate,B10
        move    @sStatus,A8,1           ;restore status
        putst   A8
        movk    16,A8
        exgf    A8,1
        move    A8,@PSIZE,1
        exgf    A8,1
        movk    1,B13                   ;indicate continue
        call    Rsrv
        setf    32,0,1
        setf    16,0,0   
;
        move    DYDX,A8
        srl     16,A8                   ;kill x extent
        sll     16,A8                   
        subxy   A8,Rext
        jryle   ExitDIBsetcont
;  n: save remaining scans for next time
        move    Rext,@sRext,1           ;save adjusted extent
ExitDIBsetcont:
        move    DYDX,A8
        srl     16,A8
        move    Rsave,@PSIZE,0
        mmfm    SP,B3,B7,B13
        mmfm    SP,A1,A2,A3,A4,A5,A6
        rets    0

;------------------------------------------------------------------------;
;  DIBget() -   Convert DD (device dependent) into DIB format.           ;
;------------------------------------------------------------------------;        
DIBget:
        mmtm    SP,A1,A2,A3,A4,A5,A6
        mmtm    SP,B3,B7
        move    @PSIZE,Rsave,0
        clr     A8
        move    A8,@sScrn,0
        move    *Rarg(a.pHdr),Rhdr,1    ;get ptr to header info
        move    *Rarg(a.Xext),Rext,1    ;get Y:X extent to process
        move    *Rarg(a.inscans),A8,0   ;num scans in input buffer
        move    Rext,DYDX
        move    A8,B11
        sll     16,B11
        movy    B11,DYDX
        move    Rarg,B10
        move    *B10(a.pSrc),SADDR,1    ;get ptr to src buffer
        move    *B10(a.pDst),DADDR,1    ;get ptr to dst buffer
;------------------------------------------------------------------------;
;  Calculate DIB pitch into DPTCH                                        ;
;  ((biBitCount*biWidth)+31) & ~0x1F                                     ;
;------------------------------------------------------------------------;
        move    Rhdr,B10
        move    *B10(biWidth),DPTCH,0
        move    DPTCH,SPTCH
        move    *B10(biBitCount),B11,0
        setf    16,0,1
        mpyu    B11,DPTCH
        setf    32,0,1
        movk    31,B11
        add     B11,DPTCH
        andn    B11,DPTCH
;------------------------------------------------------------------------;
;  Calculate DD pitch into SPTCH                                         ;
;  ((biWidth*addpsiz)+15) & ~0xF                                         ;
;------------------------------------------------------------------------;
        move    Rarg,B10
        move    *B10(a.ddpsiz),B11,0
        Mpyl    B11,SPTCH
        movk    15,B11
        add     B11,SPTCH
        andn    B11,SPTCH
;------------------------------------------------------------------------;
;  The DIB must be flipped during processing, so adjust SADDR to the     ;
;  bottom of the src bitmap, and negate sptch so we will work upwards.   ;
;------------------------------------------------------------------------;
        move    DYDX,B11
        srl     16,B11
        subk    1,B11
        mpyu    SPTCH,B11
        add     B11,SADDR
        neg     SPTCH
;------------------------------------------------------------------------;
;  Output logical color information in DIB header.                       ;
;                                                                        ;
;                                                                        ;
;                                                                        ;
;------------------------------------------------------------------------;
        move    *Rarg(a.ddpsiz),Rtmp,0   ;get DDB psize
        cmpi    8,Rtmp
        jrnz    dgNoPalManager
;------------------------------------------------------------------------;
;  Palette manager active.                                               ;
;------------------------------------------------------------------------;
        clr     B10
        move    *Rhdr(biBitCount),A8,0
        cmpi    8,A8
        jrz     dgColorsDone

        move    Rhdr,B10
        addi    biEnd,B10
;  No logical color header present (TMP CODE)
;       movk    1,B11
;       move    Rtmp,B12
;       sll     B12,B11
;       sll     5,B11                   ;mult by logical color size
;       add     B11,B10
        jruc    dgColorsDone
;------------------------------------------------------------------------;
;  No Palette manager active.                                            ;
;------------------------------------------------------------------------;
dgNoPalManager:
        move    *Rhdr(biBitCount),A8,0   ;get DIB psize
        cmp     Rtmp,A8
        jrlt    dgGotMinColors
        move    Rtmp,A8
dgGotMinColors:        
        movk    1,Rtmp
        sll     A8,Rtmp
        move    Rtmp,*Rhdr(biClrUsed),1  ;save colors used
        movi    _logpal,B10
        move    *Rhdr(biBitCount),A8,0   ;get DIB bits per pixel
        cmpi    24,A8
        jrz     dgColorsDone
dgBuildLogical:
        movi    _logpal,B11  
        move    Rhdr,B12  
        addi    biEnd,B12  
        cmpi    2,Rtmp          
        jrnz    dgNotMono       
        clr     B11             
        move    B11,*B12+,1     
        movi    00FFFFFFh,B11   
        move    B11,*B12+,1     
        clr     B10             
        jruc    dgColorsDone    
dgNotMono:
        setf    8,0,0
dgCopyColors:
        move    *B11+,B10,0     ;R   (read 0BGR)
        move    *B11+,B13,0     ;G
        move    *B11+,B14,0     ;B
;
        move    B14,*B12+,0     ;B   (write 0RGB)
        move    B13,*B12+,0     ;G
        move    B10,*B12+,0     ;R
;
        move    *B11+,*B12+,0   ;I   (transfer i)
        dsjs    Rtmp,dgCopyColors
        setf    16,0,0
        clr     B10
dgColorsDone:
;------------------------------------------------------------------------;
;  Determine which service routine will be used to convert bands of      ;
;  DDB to DIB format.                                                    ;
;------------------------------------------------------------------------;        
        move    B10,@sDIBxlatePtr,1     ;save DIB xlate table ptr
        clr     Rsrv
        sll     5,Rsrv
        addi    _DIBgetsrv,Rsrv
        move    *Rsrv,Rsrv,1            ;get service routine
        move    *Rhdr(biCompression),A8,1
        sll     30,A8
        srl     30,A8                   ;isolate 2 LSBs
        jrz     dgSrvSet
        movi    _encodeRLE8,Rsrv
        subk    1,A8
        jrz     dgSrvSet
        movi    _encodeRLE4,Rsrv
dgSrvSet:
;------------------------------------------------------------------------;
;  DIB get conversion loop                                               ;
;------------------------------------------------------------------------;
        move    *Rarg(a.ddpsiz),Rtmp,0  ;get DD PSIZE
        exgf    Rtmp,1                  ;FS1->DD Pixel Size
        move    *Rhdr(biBitCount),A8,0  
        move    A8,@PSIZE,0
        exgf    A8,0                    ;FS0->DIB Pixel Size
        call    Rsrv
        getst   A8
        setf    32,0,1
        setf    16,0,0                
;------------------------------------------------------------------------;
;  If the conversion is not complete, then setup parameters for the      ;
;  DIB continue call.                                                    ;
;------------------------------------------------------------------------;
        move    DYDX,Rtmp
        srl     16,Rtmp
        sll     16,Rtmp
        subxy   Rtmp,Rext
        jryle   ExitDIBget              ;y: just exit
;  n: setup for DIB continue
        move    A8,@sStatus,1           ;save status (FS0,FS1)
        move    SPTCH,@sSptch,1         ;save src pitch
        move    DPTCH,@sDptch,1         ;save dst pitch
        move    Rsrv,@sRsrv,1           ;save DIB service routine
        move    Rext,@sRext,1           ;save adjusted extent
        move    *Rarg(a.pSrc),A8,1       
        move    A8,@sSaddr,1            ;save ptr to src buffer 
        move    *Rarg(a.pDst),A8,1        
        move    A8,@sDaddr,1            ;save ptr to dst buffer 
ExitDIBget:
        move    DYDX,A8
        srl     16,A8
        move    Rsave,@PSIZE,0
        mmfm    SP,B3,B7
        mmfm    SP,A1,A2,A3,A4,A5,A6
        rets    0

;------------------------------------------------------------------------;
;  DIBgetcont() -                                                        ;
;------------------------------------------------------------------------;
DIBgetcont:
        mmtm    SP,A1,A2,A3,A4,A5,A6
        mmtm    SP,B3,B7
        setf    16,0,0
        move    @PSIZE,Rsave,0
        move    *Rarg,A8,0              ;get number of scans
;------------------------------------------------------------------------;
;  Restore parameters from previous call                                 ;
;------------------------------------------------------------------------;
        move    @sRext,Rext,1           ;restore Extent
        move    Rext,DYDX
        move    A8,B11
        sll     16,B11
        movy    B11,DYDX
        move    @sSaddr,SADDR,1          ;restore src ptr
        move    @sSptch,SPTCH,1
        move    @sDaddr,DADDR,1          ;restore dst ptr
        move    @sDptch,DPTCH,1
        move    @sRsrv,Rsrv,1           ;restore DIB service routine
        move    @sScrn,A8,0
        jrnz    dgcContScreen
;------------------------------------------------------------------------;
;  Adjust SADDR to bottom scanline                                       ;
;------------------------------------------------------------------------;
        move    DYDX,B11
        srl     16,B11
        subk    1,B11
        neg     SPTCH
        mpyu    SPTCH,B11
        neg     SPTCH
        add     B11,SADDR
dgcContScreen:
        move    @sDIBxlatePtr,B10,1     ;restore DIB xlate table ptr
        move    @sStatus,A8,1           ;get status
        putst   A8                      ;restore it
        movk    16,A8
        exgf    A8,0
        move    A8,@PSIZE,0             ;set PSIZE to DIB PSIZE
        exgf    A8,0
        call    Rsrv
;
        setf    32,0,1
        setf    16,0,0                
        move    DYDX,A8
        srl     16,A8
        sll     16,A8
        subxy   A8,Rext                 ;q: did we do them all?
        jryle   ExitDIBgetcont          ;y: exit
;  n: save remaining scans for next time
        move    Rext,@sRext,1           ;save adjusted extent
ExitDIBgetcont:
        move    DYDX,A8
        srl     16,A8                   ;return scans done
        move    Rsave,@PSIZE,0
        mmfm    SP,B3,B7
        mmfm    SP,A1,A2,A3,A4,A5,A6
        rets    0
