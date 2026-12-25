;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  Block Move                                                            ;
;                                                                        ;
;------------------------------------------------------------------------;
;  09/26/88   Original Version Written                     J.G.Littleton ;
;  11/21/88   Bit offset no longer passed in Flags         JGL           ;
;  01/04/89   Both SPTCH and DPTCH now specified for L,L   JGL           ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
;TMP CODE        .globl  _shrinkblt
        
;  Global Definitions
        .globl  _BlockMove   

;  Register Usage
Rsave   .set    A0              ;used to save CONTROL 
Rconvdp .set    A1              ;used to save CONVDP
Rarg    .set    A2              ;pointer to arguments
Rflags  .set    A3

a       .struct
;  Parameter Definition
SrcxOrg .field 16
SrcyOrg .field 16
DstxOrg .field 16
DstyOrg .field 16
xExt    .field 16
yExt    .field 16
Rop     .field 16
FgClr   .field 16
BgClr   .field 16
;  bits (0&1) - (0 = noexpand, 1=expand, 2=shrink)
;  bits (2&3) - (0 = XY to XY, 1=L to XY, 2=XY to L 3) L to L
;  bit   4    - Src bitmap color format (0=mono 1=oem)
;  bit   5    - Dst bitmap color format (0=mono 1=oem)
Flags   .field 16
Spitch  .field 16               ;pitch of linear src bitmap (if exists)        
Dpitch  .field 16               ;pitch of linear dst bitmap (if exists)
        .endstruct
;  Constants
PBV     .set    0200h
PBH     .set    0100h

;------------------------------------------------------------------------;
;   Block Move (Bitblt in disguise)                                      ;
;------------------------------------------------------------------------;
_BlockMove:
        mmtm    SP,A0,A1,A2,A3        
        mmtm    SP,B3,B8,B9
        setf    16,0,0
        move    @CONTROL,Rsave,0        ;save CONTROL
        move    @CONVDP,Rconvdp,0       ;save CONVDP
        Popc    Rarg                    ;pop pointer to args
;------------------------------------------------------------------------;
;  Get and set Raster Operation                                          ;
;------------------------------------------------------------------------;
        move    *Rarg(a.Rop),A8,0         
        setf    5,0,0
        move    A8,@CONTROL+10,0
        setf    16,0,0
;------------------------------------------------------------------------;
;  Decode BLMOVE type and jump to appropriate service                    ;
;------------------------------------------------------------------------;
        move    *Rarg(a.Flags),Rflags,0
        move    Rflags,B10
        sll     32-4,B10
        srl     32-2,B10                 ;isolate SRC/DST bitmap info
        jrz     xy_to_xy
        subk    1,B10
        jrz     linear_to_xy
        subk    1,B10
        jrz     xy_to_linear
        subk    1,B10
        jrz     linear_to_linear
        jruc    exit_BlockMove             ;this can't happen
;------------------------------------------------------------------------;
;  XY to XY block move                                                   ;
;------------------------------------------------------------------------;
xy_to_xy:
        move    @CONVDP,@CONVSP,0
        move    Rarg,B10
        move    DPTCH,SPTCH
        move    *B10(a.SrcxOrg),SADDR,1
        move    *B10(a.DstxOrg),DADDR,1
        move    *B10(a.xExt),DYDX,1            
;  Determine if bitmaps Src and Dst overlap, and adjust pixblt
;  direction accordingly.
        move    @CONTROL,A8,0
        andni   (PBV | PBH),A8          ;kill direction
        cmpxy   SADDR,DADDR
        jryn    vdir_set
        ori     PBV,A8
vdir_set:
        cmpxy   SADDR,DADDR
        jrxn    hdir_set
        ori     PBH,A8
hdir_set:
        move    A8,@CONTROL,0
        move    *A8,A8,0                ;allow piped write to complete
        pixblt  XY,XY
        jruc    exit_BlockMove
;------------------------------------------------------------------------;
;  Linear to XY block move                                               ;
;------------------------------------------------------------------------;
linear_to_xy:
        move    Rarg,B10
        move    *B10(a.DstxOrg),DADDR,1   ;[DstY:DstX]        
        cvxyl   DADDR,DADDR
        move    *B10(a.SrcxOrg),SADDR,1   ;Linear address
        move    *B10(a.Spitch),SPTCH,0    ;Linear pitch
        move    *B10(a.xExt),DYDX,1            
;  Determine bitmap conversion and take appropriate action.
        move    Rflags,A8
        sll     32-2,A8
        srl     32-2,A8
        jrz     ltoxy_same
        subk    1,A8
        jrz     ltoxy_expand
;  We should never fall through, because there's no LtoXY shrink
        jruc    exit_BlockMove          
;------------------------------------------------------------------------;
;  Linear to XY: Copy (Src and Dst bitmaps are same psize)               ;
;------------------------------------------------------------------------;
ltoxy_same:
        pixblt  L,L
        jruc    exit_BlockMove                        
;------------------------------------------------------------------------;
;  Linear to XY: Expand (Src: mono,  Dst: Native (mono or color)         ;
;------------------------------------------------------------------------;
ltoxy_expand:
        move    Rarg,B10
        move    *B10(a.FgClr),COLOR1,0
        move    *B10(a.BgClr),COLOR0,0
        RepC    
        pixblt  B,L
        jruc    exit_BlockMove
ltoxy_shrink:  
        jruc    exit_BlockMove
;------------------------------------------------------------------------;
;  XY to linear block move                                               ;
;------------------------------------------------------------------------;
xy_to_linear:
        move    Rarg,B10
        move    *B10(a.SrcxOrg),SADDR,1   ;[SrcY:SrcX]
        cvxyl   SADDR,SADDR
        move    DPTCH,SPTCH
        move    *B10(a.DstxOrg),DADDR,1   ;Linear destination
        move    *B10(a.Dpitch),DPTCH,0    ;Linear pitch
        move    *B10(a.xExt),DYDX,1            
;  Determine bitmap conversion and take appropriate action.
        move    Rflags,A8
        sll     32-2,A8
        srl     32-2,A8
        jrz     xytol_same
        subk    1,A8
        jrz     xytol_expand
        subk    1,A8
        jrz     xytol_shrink
;------------------------------------------------------------------------;
;  XY to linear: Copy (Src and Dst bitmaps are same psize)               ;
;------------------------------------------------------------------------;
xytol_same:
        pixblt  L,L
        jruc    exit_BlockMove                        
;------------------------------------------------------------------------;
;  XY to linear: Expand. (This shouldn't happen)                         ;
;------------------------------------------------------------------------;
xytol_expand:
        pixblt  B,L
        jruc    exit_BlockMove
xytol_shrink:  
;------------------------------------------------------------------------;
;  XY to linear: (Shrink)                                                ;
;------------------------------------------------------------------------;
;TMP CODE       callr   _shrinkblt
        jruc    exit_BlockMove
;------------------------------------------------------------------------;
;  Linear to linear block move                                           ;
;------------------------------------------------------------------------;
linear_to_linear:
        move    Rarg,B10
        move    *B10(a.SrcxOrg),SADDR,1   ;Linear Src address
        move    *B10(a.Spitch),SPTCH,0    ;Linear pitch
        move    *B10(a.DstxOrg),DADDR,1   ;Linear Dst address
        move    *B10(a.Dpitch),DPTCH,0
        move    *B10(a.xExt),DYDX,1            
;  Determine bitmap conversion and take appropriate action.
        move    Rflags,A8
        sll     32-2,A8
        srl     32-2,A8
        jrz     ltol_same
        subk    1,A8
        jrz     ltol_expand
        subk    1,A8
        jrz     ltol_shrink
;------------------------------------------------------------------------;
;  Linear to Linear: Copy (Src and Dst bitmaps are same psize)           ;
;------------------------------------------------------------------------;
ltol_same:
        btst    5,Rflags
        jrnz    ltol_notmono
        move    @PSIZE,A8,0
        movk    1,B10
        move    B10,@PSIZE,0
        move    *B10,B10,0
        pixblt  L,L
        move    A8,@PSIZE,0
        jruc    exit_BlockMove
ltol_notmono:
        pixblt  L,L
        jruc    exit_BlockMove                        
;------------------------------------------------------------------------;
;  Linear to Linear: Expand (Src: mono, Dst: color)                      ;
;------------------------------------------------------------------------;
ltol_expand:
        move    Rarg,B10
        move    *B10(a.FgClr),COLOR1,0
        move    *B10(a.BgClr),COLOR0,0
        RepC
        pixblt  B,L
        jruc    exit_BlockMove
;------------------------------------------------------------------------;
;  Linear to Linear: Shrink (Src: color, Dst: mono)                      ;
;------------------------------------------------------------------------;
ltol_shrink:  
;TMP CODE        callr   _shrinkblt        
exit_BlockMove:
        move    Rconvdp,@CONVDP,0       ;restore CONVDP
        move    Rsave,@CONTROL,0        ;restore CONTROL
        mmfm    SP,B3,B8,B9
        mmfm    SP,A0,A1,A2,A3        
        rets    2
