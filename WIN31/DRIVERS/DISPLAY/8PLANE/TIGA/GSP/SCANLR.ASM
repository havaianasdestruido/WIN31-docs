;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  ScanLR - Scan left or right from the specified origin searching       ;
;  for a pixel or boundary color.                                        ;
;                                                                        ;
;  If the starting origin is not in display coordinate space, return     ;
;  (0x8000). If no pixel is found satisfying the scan, then return -1.   ;
;  (0xFFFF).                                                             ;
;------------------------------------------------------------------------;
;  10/08/88   Original Version Written                     J.G.Littleton ;
;  09/12/90   Truecolor support                            JGL           ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _clipflag        

;  Global Definitions
        .globl  _ScanLR  

;  Register Usage


;  Parameter Definition
a       .struct
SrcX    .field 16
SrcY    .field 16
   .if TRUECOLOR
Color   .field 32
   .else
Color   .field 16
   .endif
;  Bit 0 - (0=scan for not color, 1=scan for color)
;  Bit 1 - (0=scan right, 1=scan left)
Flags   .field 16        
        .endstruct

;------------------------------------------------------------------------;
;  ScanLR - Return X coordinate if successful, -1 otherwise.             ;
;------------------------------------------------------------------------;
_ScanLR:
        mmtm    SP,B0,B9
        setf    16,0,0
        popc    A8                      ;pop ptr to args
        move    A8,B0
        move    *B0(a.SrcX),B10,1       ;SrcY:SrcX
        cpw     B10,B14
        jrv     invalid_origin
    .if TRUECOLOR
        move    *B0(a.Color),COLOR1,1
    .else
        move    *B0(a.Color),COLOR1,0
    .endif
;  Make a mask and isolate one pixel worth of color 
        clr     B11
        not     B11
        movk    1,B12
        cvxyl   B12,B12
        sub     OFFSET,B12              ;B12 = PSIZE
        srl     B12,B11                 ;B11 = pixel mask
        and     B11,COLOR1              ;isolate 1 pixel
;
        move    *B0(a.Flags),B0,0       ;get flags
        cvxyl   B10,B11
;------------------------------------------------------------------------;
;  Upon entry to scan loops, the following is true:                      ;
;                                                                        ;
;      B0 = Flags                                                        ;
;     B10 = [Y:X]                                                        ;
;     B11 = Linear Y:X                                                   ;
;     B12 = PSIZE                                                        ;
;  COLOR1 = color                                                        ;
;------------------------------------------------------------------------;
        btst    1,B0                    ;right or left?
        jrz     scan_rgt
;------------------------------------------------------------------------;
;  Scan Left                                                             ;
;------------------------------------------------------------------------;
scan_lft:
        btst    0,B0
        jrz     scan_lfnc
;------------------------------------------------------------------------;
;  Scan Left for color                                                   ;
;------------------------------------------------------------------------;
scan_lfc:
        cpw     B10,B13
        jrv     nomatch
        pixt    *B11,B13                ;read a pixel
        xor     COLOR1,B13              ;is it equal to color
        jrz     match                   ;yes...
        sub     B12,B11                 ;adjust linear posn
        subk    1,B10                   ;adjust XY posn
        jruc    scan_lfc
;------------------------------------------------------------------------;
;  Scan Left for not color                                               ;
;------------------------------------------------------------------------;
scan_lfnc:
        cpw     B10,B13
        jrv     nomatch
        pixt    *B11,B13                ;read a pixel
        xor     COLOR1,B13              ;is it equal to color
        jrnz    match                   ;yes...
        sub     B12,B11                 ;adjust linear position
        subk    1,B10                   ;adjust XY position
        jruc    scan_lfnc
;------------------------------------------------------------------------;
;  Scan right                                                            ;
;------------------------------------------------------------------------;
scan_rgt:                        
        btst    0,B0
        jrz     scan_rfnc
;------------------------------------------------------------------------;
;  Scan right for color                                                  ;
;------------------------------------------------------------------------;
scan_rfc:
        cpw     B10,B13
        jrv     nomatch
        pixt    *B11,B13                ;read a pixel
        xor     COLOR1,B13              ;is it equal to color
        jrz     match                   ;  yes...
        add     B12,B11                 ;adjust linear position
        addk    1,B10                   ;adjust XY position
        jruc    scan_rfc
;------------------------------------------------------------------------;
;  Scan right for not color                                              ;
;------------------------------------------------------------------------;
scan_rfnc:
        cpw     B10,B13
        jrv     nomatch
        pixt    *B11,B13                ;read a pixel
        xor     COLOR1,B13              ;is it equal to color
        jrnz    match                   ;yes...
        add     B12,B11                 ;adjust linear position
        addk    1,B10                   ;adjust XY position
        jruc    scan_rfnc
match:
        move    B10,A8
        zext    A8,0
        jruc    exit_ScanLR
nomatch:
        clr     A8
        not     A8                      ;return (-1)
        jruc    exit_ScanLR
invalid_origin:
        movi    08000h,A8
exit_ScanLR:
        mmfm    SP,B0,B9
        rets    2
