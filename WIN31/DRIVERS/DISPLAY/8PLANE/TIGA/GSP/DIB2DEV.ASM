;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  This module contains routines associated with Device Independent      ;
;  bitmaps (DIBs). The following routines are defined here:              ;
;                                                                        ;
;  DIBToDevStart() - Start DIB to screen action                          ;
;  DIBToDevCont() -  Continue DIB to screen action                       ;
;                                                                        ;
;------------------------------------------------------------------------;
;  04/17/90   Original Version Written                    J.G.Littleton  ;
;  11/13/91   Cliprect adjustment added for RLE           MAD            ;
;  12/09/91   start/cont flag passed via B13 to services  JGL            ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _clipflag, _reset_wend
        .globl  _RGB2phys, _DIBsetsrv, _DIBOutCnt
        .globl  _sdecodeRLE4, _sdecodeRLE8
                
;  Global Definitions
        .globl  _DIBToDevStart, _DIBToDevCont

;  Register Usage
Rarg     .set    A0     ;ptr to arguments
Rhdr     .set    A1     ;ptr to DIB header/color information
Rscans   .set    A2     ;Number of scans to process
Rtmp     .set    A3     ;Tmp storage (must be odd reg#)
Rext     .set    A4     ;Extent of DIB being processed
Rclipadj .set    A5     ;X preclip in bits (must be odd reg#)
Rsrv     .set    A6     ;DIB scanline service routine
Rdstxy   .set    A7
;
;------------------------------------------------------------------------;
;  Constants                                                             ;
;------------------------------------------------------------------------;
; Values for low byte of biCompression 
BI_RGB          .set    00h
BI_RLE8         .set    01h
BI_RLE4         .set    02h

;------------------------------------------------------------------------;
;   Define DIBstart arguments                                            ;
;------------------------------------------------------------------------;
a          .struct
Xorg       .field 16                 
Yorg       .field 16                 
Xext       .field 16                 
Yext       .field 16                 
startscan  .field 16            ;(short) starting scan in DIB
totalscan  .field 16            ;(short) total number of scans in DIB
inscans    .field 16            ;(short) scans in input buffer
Opaque     .field 16            ;(short) opaque flag 1=opaque,0=trans
Rop2       .field 16            ;(short) 
BkgColor   .field 32            ;(long) Physical background color
pHdr       .field 32            ;(void *)ptr to DIB header/color info
pSrc       .field 32            ;(void *)ptr to source buffer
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
biClrUsed	.set	100h    ;(ulong)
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
        .bss    sRext,32,16
        .bss    sRsrv,32,16
        .bss    sRsptch,32,16
        .bss    sRdptch,32,16
        .bss    sStatus,32,16
        .bss    sRdstxy,32,16

;------------------------------------------------------------------------;
;  DIBToDevStart() -                                                     ;
;------------------------------------------------------------------------;
_DIBToDevStart:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6
        mmtm    SP,B3,B7,B13
        setf    16,0,0                  
        Popc    Rarg                    ;pop ptr to arguments
        move    *Rarg(a.pHdr),Rhdr,1    ;get ptr to header info
        move    *Rarg(a.Xext),Rext,1    ;get Y:X extent to process
        move    *Rarg(a.inscans),Rscans,0 ;num scans in input buffer
        move    Rext,DYDX
        move    Rscans,B10
        sll     16,B10
        movy    B10,DYDX
        move    Rarg,B10
        move    *B10(a.pSrc),SADDR,1    ;get ptr to src buffer
        move    *B10(a.Xorg),DADDR,1    ;get Y:X dst address
        move    *B10(a.startscan),B11,0 ;get starting scan
        sll     16,B11
        subxy   B11,DADDR
;------------------------------------------------------------------------;
;  Calculate DIB source pitch into SPTCH                                 ;
;  ((biBitCount*biWidth)+31) & ~0x1F                                     ;
;------------------------------------------------------------------------;
        move    Rhdr,B10
        move    *B10(biWidth),SPTCH,0   
        move    *B10(biBitCount),B11,0  ;get DIB bits per pixel
        move    B11,A8
        setf    16,0,1
        mpyu    B11,SPTCH
        setf    32,0,1
        movk    31,B11
        add     B11,SPTCH
        andn    B11,SPTCH
;------------------------------------------------------------------------;
;  The DIB must be flipped during processing, so adjust DADDR to the     ;
;  bottom of the dest bitmap, and negate DPTCH so we will work upwards.  ;
;------------------------------------------------------------------------;
        move    Rext,B11
        srl     16,B11
        subk    1,B11
        sll     16,B11
        addxy   B11,DADDR
        move    DADDR,Rdstxy
        neg     DPTCH
;------------------------------------------------------------------------;
;  For 1,4, and 8 BPP DIBS, build a log->phys translate color table      ;
;------------------------------------------------------------------------;
        movk    1,Rtmp
        sll     A8,Rtmp                 ;1,16, or 256
        cmpi    24,A8
        jrz     dsTrueColor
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
;  DIB set conversion loop                                               ;
;------------------------------------------------------------------------;
        move    @_clipflag,A8,0         ;TMP Patch
        jrz     notclipped
        movi    [1,1],B10
        subxy   B10,WEND
notclipped:

        move    *Rhdr(biCompression),A8,1
        sll     30,A8
        srl     30,A8                   ;isolate 2 LSBs
        jrz     dsRGB
        subk    1,A8
        jrz     dsRLE8
;------------------------------------------------------------------------;
;  DIB is in RLE4 format.                                                ;
;------------------------------------------------------------------------;
dsRLE4:
        clr     Rclipadj
        move    Rscans,B11
        sll     16,B11
        movy    B11,DYDX
        movi    sDIBxlate,B10
        move    Rdstxy,DADDR
        move    @PSIZE,Rtmp,0           ;get Physical PSIZE
        exgf    Rtmp,1                  ;FS1->Internal Pixel Size
        move    *Rhdr(biBitCount),A8,0
        exgf    A8,0                    ;FS0->External Pixel Size
        movi    _sdecodeRLE4,Rsrv
        jruc    dsCallService
;------------------------------------------------------------------------;
;  DIB is in RLE8 format.                                                ;
;------------------------------------------------------------------------;
dsRLE8:
        clr     Rclipadj
        move    Rscans,B11
        sll     16,B11
        movy    B11,DYDX
        movi    sDIBxlate,B10
        move    Rdstxy,DADDR
        move    @PSIZE,Rtmp,0           ;get Physical PSIZE
        exgf    Rtmp,1                  ;FS1->Internal Pixel Size
        move    *Rhdr(biBitCount),A8,0
        exgf    A8,0                    ;FS0->External Pixel Size
        movi    _sdecodeRLE8,Rsrv
        jruc    dsCallService
;------------------------------------------------------------------------;
;  DIB is in RGB format.                                                 ;
;------------------------------------------------------------------------;
dsRGB:
        movk    1,Rsrv
        sll     5,Rsrv
        addi    _DIBsetsrv,Rsrv
        move    *Rsrv,Rsrv,1            ;get service routine
;
        movy    WSTART,DADDR            ;make Y inside window
        zext    DYDX,0
        move    DYDX,Rtmp
        ori     [1,0],DYDX
        setf    2,0,0
        move    @CONTROL+6,A8,0         ;save Window option
        movk    1,B10
        move    B10,@CONTROL+6,0        ;set Window option #1
        move    *B10,B10                ;complete piped write
        Push    SADDR
        fill    XY                      ;clip to window
        Pop     SADDR
        move    A8,@CONTROL+6,0         ;restore window option
        setf    16,0,0
        move    DYDX,A8
        movx    A8,Rext
;
        move    DADDR,A8                ;get adjusted DX
        subxy   Rdstxy,A8
        move    DADDR,Rtmp
        movx    Rtmp,Rdstxy
        zext    A8,0
        move    A8,Rclipadj
        move    *Rhdr(biBitCount),A8,0  ;get DIB bits per pixel
        mpyu    A8,Rclipadj
        move    Rclipadj,B11
        add     B11,SADDR
        move    Rscans,B11
        sll     16,B11
        movy    B11,DYDX
;
        movi    sDIBxlate,B10
        move    Rdstxy,DADDR
        move    @PSIZE,Rtmp,0           ;get Physical PSIZE
        exgf    Rtmp,1                  ;FS1->Internal Pixel Size
        move    *Rhdr(biBitCount),A8,0
        exgf    A8,0                    ;FS0->External Pixel Size
dsCallService:
        clr     B13                     ;indicate dib2dev start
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
        subxy   Rtmp,Rdstxy
        subxy   Rtmp,Rext
        jryle   ExitDIBset
;  n: setup for DIB continue
        move    A8,@sStatus,1           ;save status
        move    Rext,@sRext,1           ;save adjusted extent
        move    *Rarg(a.pSrc),A8,1       
        add     Rclipadj,A8
        move    A8,@sSaddr,1             ;save ptr to src buffer 
        move    Rdstxy,@sRdstxy,1       ;save ptr to dst (screen)
        move    Rsrv,@sRsrv,1           ;save DIB service routine
        move    SPTCH,@sRsptch,1
        move    DPTCH,@sRdptch,1
        jruc    ExitDIBset2
ExitDIBset:
        move    @_clipflag,A8,0         ;q: is clipping on?
        jrz     ExitDIBset2             ;n: don't reset it...
        clr     A8
        move    A8,@_clipflag,0
        clr     WSTART
        move    @_reset_wend,WEND,1
ExitDIBset2:
        move    Rscans,B11
        mpyu    SPTCH,B11
        addk    7,B11
        srl     3,B11
        move    B11,@_DIBOutCnt,1
        move    Rscans,A8
        mmfm    SP,B3,B7,B13
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6
        rets    2

;------------------------------------------------------------------------;
;  DIBToDevCont() -                                                      ;
;------------------------------------------------------------------------;
_DIBToDevCont:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6
        mmtm    SP,B3,B7,B8,B9,B13
        setf    16,0,0
        Popc    Rarg
        move    *Rarg,Rscans,0          ;get number of scans
;------------------------------------------------------------------------;
;  Restore parameters from previous call                                 ;
;------------------------------------------------------------------------;
        move    @sRext,Rext,1           ;restore Extent
        move    @sSaddr,SADDR,1         ;restore src ptr
        move    @sRdstxy,Rdstxy,1       ;restore dst ptr
        move    Rdstxy,DADDR            ;restore dst ptr
        move    @sRsrv,Rsrv,1           ;restore DIB service routine
        move    @sRsptch,SPTCH,1
        move    @sRdptch,DPTCH,1
        move    @sStatus,A8,1           ;restore status
        move    Rext,DYDX
        move    Rscans,B11
        sll     16,B11
        movy    B11,DYDX
        movi    sDIBxlate,B10
        putst   A8
        movk    1,B13                   ;indicate continue
        call    Rsrv
        setf    32,0,1
        setf    16,0,0                
;
        move    Rscans,A8
        sll     16,A8
        subxy   A8,Rdstxy               ;adjust screen drawing origin
        subxy   A8,Rext                 ;q: did we do them all?
        jryle   ExitDIBsetcont          ;y: exit
;  n: save remaining scans for next time
        move    Rext,@sRext,1           ;save adjusted extent
        move    Rdstxy,@sRdstxy,1
        jruc    ExitDIBsetcont2
ExitDIBsetcont:
        move    @_clipflag,A8,0
        jrz     ExitDIBsetcont2
        clr     A8
        move    A8,@_clipflag,0
        clr     WSTART
        move    @_reset_wend,WEND,1
ExitDIBsetcont2:
        move    Rscans,B11
        mpyu    SPTCH,B11
        addk    7,B11
        srl     3,B11
        move    B11,@_DIBOutCnt,1
        move    Rscans,A8
        mmfm    SP,B3,B7,B8,B9,B13
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6
        rets    2
