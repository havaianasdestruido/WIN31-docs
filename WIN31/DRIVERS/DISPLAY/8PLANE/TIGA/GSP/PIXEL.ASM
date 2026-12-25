;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;                                                                        ;
;  SetPixel - Set the specified pixel                                    ;
;  GetPixel - Get the specified pixel                                    ;
;                                                                        ;
;------------------------------------------------------------------------;
;  09/27/88   Original Version Written                     J.G.Littleton ;
;  09/12/90   Truecolor support                            JGL           ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  Global Definitions
        .globl  _SetPixel, _GetPixel

;  Arguments for SetPixel
aSP     .struct
Rop     .field 16
    .if TRUECOLOR
Color   .field 32
    .else
Color   .field 16
    .endif
DstX    .field 16
DstY    .field 16       
        .endstruct

;  Arguments for GetPixel
aGP     .struct
SrcX    .field 16
SrcY    .field 16    
        .endstruct

;------------------------------------------------------------------------;
;  SetPixel -                                                            ;
;------------------------------------------------------------------------;
_SetPixel:
        mmtm    SP,A0,A1
        setf    16,0,0
        move    @CONTROL,A1,0           ;save CONTROL
        Popc    A8                      ;pop ptr to args
        move    *A8(aSP.Rop),A0,0       ;get Rop
        setf    5,0,0
        move    A0,@CONTROL+10,0
        setf    16,0,0
    .if TRUECOLOR
        move    *A8(aSP.Color),A0,1     ;get color
    .else
        move    *A8(aSP.Color),A0,0     ;get color
    .endif
        move    *A8(aSP.DstX),A8,1      ;get Y:X
        cvxyl   A8,A8
        pixt    A0,*A8
        move    A1,@CONTROL,0           ;restore CONTROL
        mmfm    SP,A0,A1
        rets    2

;------------------------------------------------------------------------;
;  GetPixel -                                                            ;
;------------------------------------------------------------------------;
_GetPixel:
        Popc    A8                      ;pop ptr to args
        move    *A8,A8,1                ;get Y:X
        cvxyl   A8,A8
        pixt    *A8,A8        
        rets    2
