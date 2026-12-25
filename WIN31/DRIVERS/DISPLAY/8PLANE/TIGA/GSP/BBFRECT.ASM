;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  Draw Bitblt Solid Rectangle                                           ;
;                                                                        ;
;                                                                        ;
;------------------------------------------------------------------------;
; 09/26/88   Original Version Written                      J.G.Littleton ;
; 11/21/88   Modified for linear bitmaps as well           JGL           ;
; 01/15/90   Modified to support 20 block mode             JGL           ;
; 03/20/90   Modified vfill support checks                 WSE           ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _clipflag        
        .globl  _reset_wend
        .globl  _target

;  Global Definitions
        .globl  _BBFillRect 

;  Register Usage
Rsave   .set    A0

;  Parameter Definition
a       .struct
xOrg    .field 16               ;DstXorg (or MSBs of linear addr)
yOrg    .field 16               ;DstYorg (or LSBs of linear addr)
xExt    .field 16               ;xExtent of border
yExt    .field 16               ;yExtent of border
Pitch   .field 16               ;pitch of dst bitmap (0 if screen)
    .if TRUECOLOR
pColor  .long  32               ;PhysColor
    .else
pColor  .field 16               ;PhysColor
    .endif
Rop2    .field 16               ;Raster OP
        .endstruct

;------------------------------------------------------------------------;
;   Draw unbordered solid rectangle without clipping                     ;
;------------------------------------------------------------------------;
_BBFillRect:
        push    A0
        push    DPTCH
        setf    16,0,0
        move    @CONTROL,Rsave,0        ;save CONTROL
        Popc    A8                      ;pop pointer to args
        move    A8,B10
;------------------------------------------------------------------------;
;  Set upper left origin and extent and color                            ;
;------------------------------------------------------------------------;
        move    *B10(a.xOrg),DADDR,1
        move    *B10(a.xExt),DYDX,1       
        move    *B10(a.Pitch),B11,0     ;get pitch
        jrz     bm_screen
        move    B11,DPTCH
        jruc    daddr_set
bm_screen:                
        cvxyl   DADDR,DADDR
daddr_set:
        move    *B10(a.pColor),COLOR1,0
;------------------------------------------------------------------------;
;  Fetch Raster Operation and Set 340 Pixel Processing.  Also, determine ;
;  if 34020 vfill instruction can be used.                               ;
;  NOTES: Transparency is assumed disabled.                              ;
;------------------------------------------------------------------------;
        move    *B10(a.Rop2),B11,0      ;get Raster Operation
        jrnz    defcode                 ;PPOP must be replace for vfill
        move    *B10(a.Pitch),B10,0     ;get pitch
        jrnz    defcode                 ;dest must be screen(pitch=0) for vfill
        move    @_target,B10,0
        btst    HPVRAM,B10
        jrz     defcode                 ;current mode must support vfill
;------------------------------------------------------------------------;
;  20 Block mode code                                                    ;
;------------------------------------------------------------------------;
        RepC1                           ;Replicate color
        vlcol
        vfill   L
        clr     COLOR0
        clr     COLOR1
        not     COLOR1
        jruc    exit_BBFillRect
;------------------------------------------------------------------------;
;  Default code                                                          ;
;------------------------------------------------------------------------;
defcode:
        setf    5,0,0
        move    B11,@CONTROL+10,0       ;set PP option
        setf    16,0,0
        RepC1                           ;Replicate color
        fill    L
exit_BBFillRect:
        move    @_clipflag,A8,0         
        jrz     notclipped
        clr     A8
        move    A8,@_clipflag,0
        clr     WSTART
        move    @_reset_wend,WEND,1
notclipped:
        move    Rsave,@CONTROL,0        ;restore CONTROL
        pop     DPTCH
        pop     A0
        rets    2
