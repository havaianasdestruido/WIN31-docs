;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  SetClipRect - Set Clipping rectangle for subsequent graphics          ;
;  operation.                                                            ;
;                                                                        ;
;------------------------------------------------------------------------;
;  09/26/88   Original Version Written                     J.G.Littleton ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _clipflag, _reset_wend        

;  Global Definitions
        .globl  _SetClipRect   

;  Parameter Definition
a       .struct
Left    .field 16
Top     .field 16
Right   .field 16
Bottom  .field 16        
        .endstruct

;*----------------------------------------------------------------------*;
;*                                                                      *;
;*----------------------------------------------------------------------*;
_SetClipRect:
        setf    16,0,0
        Popc    A8
        move    A8,B10
        move    *B10+,WSTART,1
        move    *B10+,WEND,1            
        jrn     _ResetClipRect
        movk    1,B10
        move    B10,@_clipflag,0
        movk    3,B10
        setf    2,0,0
        move    B10,@CONTROL+6,0        ;set window clip
        rets    2

 .globl _ResetClipRect
_ResetClipRect:
        clr     WSTART
        move    WSTART,@_clipflag,0
        move    @_reset_wend,WEND,1     
        rets    2
