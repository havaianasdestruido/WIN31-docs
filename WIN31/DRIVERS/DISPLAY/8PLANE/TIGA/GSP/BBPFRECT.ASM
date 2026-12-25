;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  BBPFillRect - Draw an unbordered patterned rectangle. The drawing     ;
;  mode is always opaque and unclipped. The pattern size is 8x8x1.       ;
;                                                                        ;
;------------------------------------------------------------------------;
;  10/04/88   Original Version Written                     J.G.Littleton ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _musrv, _cusrv

;  Global Definitions
        .globl  _BBPFillRect 

;  Register Usage
Rsave   .set    A0
Rarg    .set    A1

;  Parameter Definition
a       .struct
xOrg    .field 16               ;xOrigin
yOrg    .field 16               ;yOrigin
xExt    .field 16               ;xExtent
yExt    .field 16               ;yExtent
    .if TRUECOLOR
BrushFg .field 32               ;Pattern foreground color
BrushBg .field 32               ;Pattern background color
    .else
BrushFg .field 16               ;Pattern foreground color
BrushBg .field 16               ;Pattern background color
    .endif
Rop     .field 16               ;Raster OP
; Bits 2&3  - Brush flag (0 = nofill, 1=solid, 2=mono patn 3=color patn)
Flags   .field 16               ;flags         
Patn    .field 16               ;8x8x1 pattern data starts here
        .endstruct

;------------------------------------------------------------------------;
;   DRAW AN UNBORDERED PATTERN RECTANGLE WITHOUT CLIPPING                ;
;------------------------------------------------------------------------;
_BBPFillRect:
        mmtm    SP,A0,A1
        setf    16,0,0
        move    @CONTROL,Rsave,0        ;save CONTROL
        Popc    Rarg
        move    Rarg,B10
        move    *B10(a.xOrg),DADDR,1
        move    *B10(a.xExt),DYDX,1
        move    *B10(a.Flags),B11,0
        sll     32-4,B11
        srl     32-2,B11
        subk    3,B11
        jrz     its_color
        move    *B10(a.BrushFg),COLOR1,0
        move    *B10(a.BrushBg),COLOR0,0
        RepC
        move    @_musrv,A8,1
        jruc    service_set
its_color:            
        move    @_cusrv,A8,1
service_set:
;------------------------------------------------------------------------;
;  Fetch Raster Operation and Set 340 Pixel Processing                   ;
;------------------------------------------------------------------------;
        move    Rarg,B10        
        move    *B10(a.Rop),B11,0         ;get Rop
        setf    5,0,0
        move    B11,@CONTROL+10,0       ;set PP option
        setf    16,0,0
        move    Rarg,SADDR
        addi    a.Patn,SADDR
        call    A8
exit_BBFillRect:
        move    Rsave,@CONTROL,0        ;restore CONTROL
        mmfm    SP,A0,A1
        rets    2

