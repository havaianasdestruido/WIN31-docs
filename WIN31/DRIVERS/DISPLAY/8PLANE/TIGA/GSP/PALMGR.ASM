;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  This module contains routines associated with Device Independent      ;
;  bitmaps (DIBs). The following routines are defined here:              ;
;                                                                        ;
;  InitPalmgr() - Init palette manager                                   ;
;  SwapRB()     - Swap RB elements in logical palette                    ;
;  SetPalette() - Set Palette colors                                     ;
;  SetXlate()   - Set translate/inverse translate tables                 ;
;                                                                        ;
;------------------------------------------------------------------------;
;  04/17/90   Original Version Written                    J.G.Littleton  ;
;  11/08/90   Initialized translate flags to false        JGL            ;
;  03/01/91   Translate Reenabled                         Mike Asal      ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _set_palet
        .globl  _clipflag, _reset_wend
        .globl  _logpal, _winpsize, _get_palet, _xlate, _ixlate
        .globl  _winxlate
                
;  Global Definitions
        .globl  _SetPalette, _SetXlate
        .globl  _InitPalmgr                          
                 
;  Register Usage
Rarg    .set    A0
Rptr    .set    A1
Rstart  .set    A2
Rtotal  .set    A3

;------------------------------------------------------------------------;
;  Arguments for SetPalette                                              ;
;------------------------------------------------------------------------;
aSP     .struct
pal     .field 32               ;ptr to logical palette data
total   .field 16               ;total entries to program
start   .field 16               ;start entry
        .endstruct

;------------------------------------------------------------------------;
;  Arguments for SetTranslateTable                                       ;
;------------------------------------------------------------------------;
aST     .struct
xlate   .field 32               ;ptr to translate table     
total   .field 16               ;total entries to program
start   .field 16               ;start entry
        .endstruct

;------------------------------------------------------------------------;
;  InitPalmgr() - Init stuff associated with palette manager             ;
;------------------------------------------------------------------------;
_InitPalmgr:
        mmtm    SP,A0    
        setf    16,0,0    
;  
        clr     A8
        move    A8,@_winxlate,0
;
        Push    STK
        movi    _logpal,A8
        Pushc   A8
        move    @_winpsize,A8,0
        movk    1,A0
        sll     A8,A0
        Pushc   A0
        calla   _get_palet              ;get_palet( (1<<psize), logpal)
        mmfm    SP,A0
        rets    0

;------------------------------------------------------------------------;
;  SwapRB() - Swap R and B elements in the logical palette array. This   ;
;  routine takes two arguments, an integer, specifying the number of     ;
;  entries to swap, and the address of the palette array, which is an    ;
;  array of RGBQuad entries.                                             ;
;------------------------------------------------------------------------;
_SwapRB:;(total, start, ptr)
        mmtm    SP,A0,A1,A2
        mmtm    SP,B0,B1,B2,B3,B7,B8,B9,B10,B11,B12,B13,B14
        setf    16,0,0
        Popc    A8                      ;Pop total entries
        move    A8,DYDX
        sll     16,DYDX
        Popc    A8                      ;Pop start
        move    A8,B10
        sll     5,B10
        Popc    A8                      ;Pop address of palette
        move    A8,B9
        add     B10,B9
        move    @CONTROL,A0,0           ;save control
        move    @PSIZE,A1,0             ;save PSIZE
        movk    1,A8
        move    A8,@PSIZE,0             ;set PSIZE to 1BPP
        movi    0Ah<<5,A8                                   
        setf    10,0,0                  
        move    A8,@CONTROL+5,0         ;set xor & trans off
        setf    16,0,0                          
        movk    32,SPTCH
        movk    32,DPTCH
        movk    8,B8
        movx    B8,DYDX                 ;[ entries:8 ]
        move    B9,B8
        addk    16,B9
        move    B8,SADDR                ;saddr points to bit0
        move    B9,DADDR                ;daddr points to bit16
        pixblt  L,L
        move    B8,DADDR
        move    B9,SADDR
        pixblt  L,L
        move    B8,SADDR
        move    B9,DADDR
        pixblt  L,L
        move    A0,@CONTROL,0           ;rstr control
        move    A1,@PSIZE,0             ;rstr PSIZE
        mmfm    SP,B0,B1,B2,B3,B7,B8,B9,B10,B11,B12,B13,B14
        mmfm    SP,A0,A1,A2
        rets    2

;------------------------------------------------------------------------;
;  SetPalette() -                                                        ;
;------------------------------------------------------------------------;
_SetPalette:
        mmtm    SP,A0,A1,A2,A3
        setf    16,0,0
        Popc    Rarg
        move    *Rarg(aSP.pal),Rptr,1     ;get ptr to palette
        move    *Rarg(aSP.total),Rtotal,0 ;get total entries to program
        move    *Rarg(aSP.start),Rstart,0 ;get starting entry
;  Program the physical palette
;        Push    STK
;        Pushc   Rptr
;        Pushc   Rstart
;        Pushc   Rtotal
;        calla   _set_palet                ;(size,offset,array)
;  Copy colors to our logical palette (used for DIB get operations)
        setf    16,0,0
        sll     5,Rstart
        addi    _logpal,Rstart
copylogpal:
        move    *Rptr+,*Rstart+,1
        dsjs    Rtotal,copylogpal
exitSetPalette:
        mmfm    SP,A0,A1,A2,A3
        rets    2

;------------------------------------------------------------------------;
;  SetXlate() -                                                          ;
;------------------------------------------------------------------------;
_SetXlate:
        mmtm    SP,A0,A1,A2,A3
        setf    16,0,0
        Popc    Rarg                        
        move    *Rarg(aST.xlate),Rptr,1   ;get ptr to xlate table
        jrz     noxlatetable
;------------------------------------------------------------------------;
;                                                                        ;
;------------------------------------------------------------------------;
        setf    8,0,0
        movi    _xlate,Rstart
        movi    256,Rtotal
copyxlate:
        move    *Rptr+,*Rstart+,0
        dsjs    Rtotal,copyxlate
        movi    256,Rtotal
        movi    _ixlate,Rstart
copyixlate:
        move    *Rptr+,*Rstart+,0
        dsjs    Rtotal,copyixlate
        setf    16,0,0
        movk    1,A8
        move    A8,@_winxlate,0           ;set translate == TRUE 
        jruc    ExitSetXlate
noxlatetable:
        clr     A8
        move    A8,@_winxlate,0
ExitSetXlate:
        mmfm    SP,A0,A1,A2,A3
        rets    2

