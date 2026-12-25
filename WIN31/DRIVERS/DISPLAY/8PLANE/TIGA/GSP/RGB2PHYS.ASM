;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  This module contains routines associated with color independence.     ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  RGB2phys() - Convert logical RGB table to physical color table        ;
;                                                                        ;
;------------------------------------------------------------------------;
;  04/24/90   Original Version Written                    J.G.Littleton  ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _get_nearest_color              
                
;  Global Definitions
        .globl  _RGB2phys                       

;  Register Usage
Rltbl   .set    A0              ;ptr to logical RGB array
Rptbl   .set    A1              ;ptr to physical color array
Rcnt    .set    A2              ;number of entries
Rint    .set    A3              ;intensity
Rred    .set    A4
Rgrn    .set    A5
Rblu    .set    A6
Rdipsiz .set    A7              ;device independent psize
Rddpsiz .set    A9              ;device dependent psize

;------------------------------------------------------------------------;
;  Data structures                                                       ;
;------------------------------------------------------------------------;
;  RGB quad data structure
rgbBlue     .set    0           ;(uchar)
rgbGreen    .set    08h         ;(uchar)
rgbRed      .set    10h         ;(uchar)
rgbReserved .set    18h         ;(uchar)

;------------------------------------------------------------------------;
;  RGB2phys() -                                                          ;
;------------------------------------------------------------------------;
_RGB2phys:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9
        setf    16,0,0
        Popc    Rltbl                   ;pop ptr to logical array
        Popc    Rptbl                   ;pop ptr to physical array
        Popc    Rcnt                    ;pop number of entries
;
        move    @PSIZE,A8,0
        subk    8,A8
        jrnz    LogicalColorTable
;------------------------------------------------------------------------;
;  Two cases. Table contains palette indices, or nothing.                ;
;------------------------------------------------------------------------;
        jruc    IndicesColorTable       ;TMP CODE

        subk    8,Rdipsiz
        jrnz    IndicesColorTable
MakeIdentityTable:
        setf    8,0,0
        clr     A8
        movi    256,Rcnt
MakeIdentityLoop:
        move    A8,*Rptbl+,0
        addk    1,A8
        dsjs    Rcnt,MakeIdentityLoop
        jruc    exitRGB2Phys
;------------------------------------------------------------------------;
;  Table is indices                                                      ;
;------------------------------------------------------------------------;
IndicesColorTable:
        setf    8,0,0
loopindices:
        move    *Rltbl+,*Rptbl+,0
        addk    8,Rltbl
        dsjs    Rcnt,loopindices
        jruc    exitRGB2Phys
;------------------------------------------------------------------------;
;  Color table contains logical RGB values                               ;
;------------------------------------------------------------------------;
LogicalColorTable:
        clr     Rint
        setf    8,0,0
loop:
        move    *Rltbl+,Rblu,0                
        move    *Rltbl+,Rgrn,0                
        move    *Rltbl+,Rred,0                
        addk    8,Rltbl
        Push    STK
        move    Rblu,Rint
        add     Rgrn,Rint
        add     Rred,Rint
        movk    3,A8
        divu    A8,Rint
        Pushc   Rint
        Pushc   Rblu        
        Pushc   Rgrn        
        Pushc   Rred        
        calla   _get_nearest_color
        setf    8,0,0
        move    A8,*Rptbl+,0
        dsjs    Rcnt,loop
exitRGB2Phys:
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9
        rets    2

