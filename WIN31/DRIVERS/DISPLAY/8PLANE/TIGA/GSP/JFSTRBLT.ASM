;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  JFStrBlt - Justified String Bitblt                                    ;
;                                                                        ;
;  This is the same as the standard StrBLT except that a DDA algorithm   ;
;  is used to justify the string. The algorithm is as follows:           ;
;                                                                        ;
;  Draw Character                                                        ;
;  Add CharExtra to ending X to get starting X for next character        ;
;  if (Character == BreakChar)                                           ;
;      Add BreakExtra to ending X to get starting X for next char        ;
;      BreakErr -= BreakRem                                              ;
;      if (BreakErr <= 0)                                                ;
;          bump the X coordinate by 1                                    ;
;          BreakErr += BreakCnt                                          ;
;      endif                                                             ;
;  endif                                                                 ;
;                                                                        ;
;------------------------------------------------------------------------;
;  10/10/88   Original Version Written                     J.G.Littleton ;
;  11/22/88   Break char offset from firstchar and misc    JGL           ;
;  03/06/90   Modified to use default char in font         JGL           ;
;  03/08/90   Modified to fill intercharacter gaps         JGL           ;
;  09/12/90   Truecolor support                            JGL           ;
;  03/15/91   Font structure removed, now in include file  JGL           ;
;  04/15/91   Zero width chars no longer use dflt char     JGL           ;
;  12/18/91   20 vfill/vblt optomizations                  JGL           ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _font                   ;array of pointers to fonts
        .globl  _clipflag        
        .globl  _reset_wend
        .globl  _target

;  Global Definitions
        .globl  _JFStrBlt   

;------------------------------------------------------------------------;
;  Static variables                                                      ;
;------------------------------------------------------------------------;
        .bss    sDflt,16,16             ;default character
        .bss    sTmp,32,16              ;temp storage
        .bss    sTrans,16,16            ;Transparent flag

;  Register Usage
Rsave   .set    A0                      ;used to save CONTROL

Rarg    .set    A1
Rltmp   .set    A1                      ;free for use in loops (must be odd)

Rflags  .set    A2                      ;option flags
Rltmp2  .set    A2                      ;free for use in loops

Rowtbl  .set    A3                      ;pointer to font ow table
Rstr    .set    A4                      ;pointer to ASCII string
Rcnt    .set    A5                      ;string character count
Rdaddr  .set    A6                      ;screen Y:X address
Rfirst  .set    A7                      ;last:first defined char
RcExtra .set    A9                      ;char extra
RbExtra .set    A10                     ;break extra
RbErr   .set    A11                     ;break error
RbRem   .set    A12                     ;break remainder
RbCnt   .set    A13                     ;break count
RbChar  .set    A14                     ;break character

;------------------------------------------------------------------------;
;   StrBlt arguments                                                     ;
;------------------------------------------------------------------------;
a       .struct
FontIndex  .field 16            ;(short) Font Index
DstxOrg    .field 16            ;(short)        
DstyOrg    .field 16            ;(short)
FgColor    .field 16            ;(short)
BgColor    .field 16            ;(short)
;  Bit 0  - (0=opaque, 1=transparent)
;  Bit 16 - (0=no opaqueing rect, 1=draw rect)
Flags      .field 16            ;(short)
OpRectDstx .field 16            ;(short)
OpRectDsty .field 16            ;(short)
OpRectxExt .field 16            ;(short)
OpRectyExt .field 16            ;(short)
CharExtra  .field 16            ;(short)
BreakExtra .field 16            ;(short)
BreakErr   .field 16            ;(short)
BreakRem   .field 16            ;(short)
BreakCnt   .field 16            ;(short)
Count      .field 16            ;(short)
String     .field 16            ;String data starts here
        .endstruct

;------------------------------------------------------------------------;
;   JFStrblt -                                                           ;
;------------------------------------------------------------------------;
_JFStrBlt:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11,A12,A13
        setf    16,0,0
        move    @CONTROL,Rsave,0        ;save CONTROL
        Popc    Rarg
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.FgColor),COLOR1,1
        move    *B10(a.BgColor),COLOR0,1
    .else
        move    *B10(a.FgColor),COLOR1,0
        move    *B10(a.BgColor),COLOR0,0
        RepC
    .endif
;------------------------------------------------------------------------;
;   Draw Opaque Rectangle if specified                                   ;
;------------------------------------------------------------------------;
        move    *Rarg(a.Flags),Rflags,0   ;get flags
        btst    8,Rflags                ;test for opaqueing rect
        jrz     no_opaque_rect
        Swap    COLOR1,COLOR0
        move    *B10(a.OpRectDstx),DADDR,1
        move    *B10(a.OpRectxExt),DYDX,1
        move    @_target,A8,0
        btst    HPVRAM,A8
        jrz     skipvfill
        clip
        jrz     no_opaque_rect
        cvdxyl  DADDR
        vlcol                           ;broadcast color
        vfill   L
skipvfill:
        fill    XY
        Swap    COLOR1,COLOR0
no_opaque_rect:
;------------------------------------------------------------------------;
;   Check Transparency flag and take appropriate action. Windows         ;
;   transparency means that the background color is not to be copied.    ;
;                                                                        ;
;   There are two possible cases for the TMS340:                         ;
;                                                                        ;
;   Case 1: Foreground color is not black (zeros). In which case         ;
;           we just clear COLOR0 and set TMS340 transparency.            ;
;   Case 2: Foreground color is black (zeros), in which case we can't    ;
;           use our transparency. In this case we emulate it by          ;
;           setting COLOR0 to all 1's, and using AND as the PPOP.        ;
;------------------------------------------------------------------------;
        btst    0,Rflags
        jrz     trans_set
        move    COLOR1,COLOR1           ;if FgColor black?        
        jrnz    regtrans                ;no, 340 trans will do...
        clr     COLOR0
        not     COLOR0                  ;COLOR0 = 0xFFFFFFFF
        setf    5,0,0                           
        movk    1,A8                                    
        move    A8,@CONTROL+10,0        ;set AND as PPOP
        jruc    trans_set
regtrans:
        clr     COLOR0
        setf    1,0,0
        movk    1,A8
        move    A8,@CONTROL+5,0
trans_set:
        setf    16,0,0        
;------------------------------------------------------------------------;
;   Setup registers with font and string variables common to all         ;
;   cases of StrBlt                                                      ;
;------------------------------------------------------------------------;
        move    *Rarg(a.CharExtra),RcExtra,0
        move    *Rarg(a.BreakExtra),RbExtra,0
        move    *Rarg(a.BreakErr),RbErr,0
        move    *Rarg(a.BreakRem),RbRem,0
        move    *Rarg(a.BreakCnt),RbCnt,0
;                        
        move    *Rarg(a.FontIndex),A8,0   ;get font index
        sll     5,A8                    ;index into array of font ptrs
        addi    _font,A8                ;add array offset
        move    *A8,Rowtbl,1            ;get font address
        move    *Rowtbl(Default),A8,0   ;get default char
        move    A8,@sDflt,0
        move    *Rowtbl(First),Rfirst,0 ;get first defined char
        move    *Rowtbl(Last),A8,0      ;get last defined char
        move    A8,B11                  ;save for later (after Rargs free)
        move    *Rowtbl(Break),RbChar,0 ;get break character
        add     Rfirst,RbChar           ;   and add first char offset
        move    Rowtbl,B10
        move    *B10(Width),DYDX,1      ;[Height:Width] of characters
        move    *B10(Pitch),SPTCH       ;set font pitch
        addi    OwTbl,Rowtbl
        move    Rarg,Rstr
        addi    a.String,Rstr           ;index to string
        move    *Rarg(a.Count),Rcnt,0   ;get count
        move    *Rarg(a.DstxOrg),Rdaddr,1 ;get dst Y:X
        move    B11,Rltmp               ;last character defined
;------------------------------------------------------------------------;
;  Break the strblt cases up where each can use an optomized drawing     ;
;  loop. The cases look like this:                                       ;
;                                                                        ;
;  case YClipped                                                         ;
;     - default: only 1 routine, which handles everything                ;
;  case NotYClipped                                                      ;
;     - Opaque proportional text                                         ;
;     - Transparent proportional text                                    ;
;------------------------------------------------------------------------;
        cpw     Rdaddr,A8               ;if top of string in window
        jrnv    not_clipped             ;   no clip required
        move    @_clipflag,B10,0        ;if clipping off 
        jrz     not_clipped             ;   no clip required
        btst    8,A8                    ;if DstY below WYEND?
        jrnz    exit_StrBlt             ;   then reject entire string
;  Compute the number of Y lines that the draw origin is above the
;  top of WYSTART. If it is less than equal to zero then no clip required
        clr     B10
        movy    WSTART,B10
        move    Rdaddr,B11              
        subxy   B11,B10                 
        jryle   not_clipped                
;  If the number of Y lines to top of WYSTART is less than the height of
;  the font then the entire string is above the window and we reject it.
        cmpxy   DYDX,B10
        jrynn   exit_StrBlt
;
        srl     16,B10
        sll     16,B10                  ;kill X half of register
        subxy   B10,DYDX                ;DY = adjusted char height
        move    B10,A8                  ;get line offset to WYSTART
        addxy   A8,Rdaddr               ;adjust drawing origin
;  
        move    A8,B11
        srl     16,B11
        mpyu    SPTCH,B11
        move    B11,@sTmp,1             ;save SPTCH adjustment value
        jruc    clipped
not_clipped:
;------------------------------------------------------------------------;
;  PROPORTIONAL TEXT DRAWING LOOPS                                       ;
;                                                                        ;
;------------------------------------------------------------------------;
proportional:
        btst    0,Rflags
        jrnz    prop_trans              
;------------------------------------------------------------------------;
;   Proportional Opaque text                                             ;
;------------------------------------------------------------------------;
prop_opaque:
po_loop:
        setf    8,0,0
        move    *Rstr+,A8,0             ;get character code
        move    A8,Rltmp2               ;save for later
        setf    16,0,0
        cmp     Rltmp,A8
        jrgt    po_usedef
        sub     Rfirst,A8               ;sub first char offset
        jrnn    po_chardefined
po_usedef:
        move    @sDflt,A8,0
        move    A8,Rltmp2
        add     Rfirst,Rltmp2
po_chardefined:
        sll     7,A8                    ;index into offset/width tbl
        add     Rowtbl,A8               ;add owtbl origin
        move    A8,B10
        move    *B10,B11,0              ;get width
        move    B11,A8
        movx    B11,DYDX
        move    *B10(owOOFFSET),SADDR,1
        move    Rdaddr,DADDR
        pixblt  B,XY                    ;expand font character
        addxy   A8,Rdaddr     
        move    Rdaddr,B10
        addxy   RcExtra,Rdaddr
        cmp     RbChar,Rltmp2
        jrnz    po_notbreak
        move    RbExtra,RbExtra
        jrz     po_notbreak
;  Char is break character
        addxy   RbExtra,Rdaddr
        sub     RbRem,RbErr
        jrgt    po_notbreak
        movk    1,A8
        addxy   A8,Rdaddr
        add     RbCnt,RbErr
po_notbreak:
        move    Rdaddr,B11
        cmpxy   B10,B11
        jrxle   po_nofillin
        move    B10,DADDR
        subxy   B10,B11
        movx    B11,DYDX
        Swap    COLOR1,COLOR0
        fill    xy
        Swap    COLOR1,COLOR0
po_nofillin:
        dsj     Rcnt,po_loop
        jruc    exit_StrBlt
;------------------------------------------------------------------------;
;   Proportional Transparent                                             ;
;------------------------------------------------------------------------;
prop_trans:
pt_loop:
        setf    8,0,0
        move    *Rstr+,A8,0             ;get character code
        move    A8,Rltmp2
        setf    16,0,0
        cmp     Rltmp,A8
        jrgt    pt_usedef
        sub     Rfirst,A8               ;sub first char offset
        jrnn    pt_chardefined
pt_usedef:
        move    @sDflt,A8,0
        move    A8,Rltmp2
        add     Rfirst,Rltmp2
pt_chardefined:
        sll     7,A8                    ;index into OW tbl
        add     Rowtbl,A8               ;add owtbl origin
        move    A8,B10
        move    *B10,DYDX,1             ;get adjusted height:width
        move    DYDX,A8
        zext    A8,0
        move    DYDX,B11                
        srl     16,B11                  
        jrz     pt_skipchar
        move    *B10(owTOFFSET),SADDR,1
        move    Rdaddr,DADDR
        move    *B10(owYADJ),B10,0
        sll     16,B10
        addxy   B10,DADDR
        pixblt  B,XY                    ;expand font character
pt_skipchar:
        addxy   A8,Rdaddr     
        addxy   RcExtra,Rdaddr
        cmp     RbChar,Rltmp2
        jrnz    pt_notbreak
        move    RbExtra,RbExtra
        jrz     pt_notbreak
;  Char is break character
        addxy   RbExtra,Rdaddr
        sub     RbRem,RbErr
        jrgt    pt_notbreak
        movk    1,A8
        addxy   A8,Rdaddr
        add     RbCnt,RbErr
pt_notbreak:
        dsj     Rcnt,pt_loop
        jruc    exit_StrBlt
;------------------------------------------------------------------------;
;  CLIPPED TEXT DRAWING LOOPS                                            ;
;  Rltmp  = Adjust for SADDR to window start                             ;
;  Rdaddr = Adjusted DstY:X                                              ;
;  DYDX   = DY contains new height                                       ;
;------------------------------------------------------------------------;
clipped:
        sll     32-1,Rflags
        srl     32-1,Rflags
        move    Rflags,@sTrans,0
cl_loop:
        setf    8,0,0
        move    *Rstr+,A8,0             ;get character code
        move    A8,Rltmp2
        setf    16,0,0
        cmp     Rltmp,A8
        jrgt    cl_usedef
        sub     Rfirst,A8               ;sub first char offset
        jrnn    cl_chardefined
cl_usedef:
        move    @sDflt,A8,0
        move    A8,Rltmp2
        add     Rfirst,Rltmp2
cl_chardefined:
        sll     7,A8                    ;index into offset/width tbl
        add     Rowtbl,A8               ;add owtbl origin
        move    A8,B10
        move    *B10,B11,0              ;get width
        move    B11,A8
        movx    B11,DYDX
        move    *B10(owOOFFSET),SADDR,1
        move    @sTmp,B10,1
        add     B10,SADDR 
        move    Rdaddr,DADDR
        pixblt  B,XY                    ;expand font character
        addxy   A8,Rdaddr     
        move    Rdaddr,B10
        addxy   RcExtra,Rdaddr
        cmp     RbChar,Rltmp2
        jrnz    cl_notbreak
        move    RbExtra,RbExtra
        jrz     cl_notbreak
;  Char is break character
        addxy   RbExtra,Rdaddr
        sub     RbRem,RbErr
        jrgt    cl_notbreak
        movk    1,A8
        addxy   A8,Rdaddr
        add     RbCnt,RbErr
cl_notbreak:
        move    @sTrans,B11,0
        jrnz    cl_nofillin             ;no fillin if transparent
        move    Rdaddr,B11
        cmpxy   B10,B11
        jrxle   cl_nofillin
        move    B10,DADDR
        subxy   B10,B11
        movx    B11,DYDX
        Swap    COLOR1,COLOR0
        fill    xy
        Swap    COLOR1,COLOR0
cl_nofillin:
        dsj     Rcnt,cl_loop
exit_StrBlt:
        move    @_clipflag,A8,0
        jrz     notclipped
        clr     A8
        move    A8,@_clipflag,0
        clr     WSTART
        move    @_reset_wend,WEND,1
notclipped:
        move    RbErr,A8                ;return BreakErr
        move    Rsave,@CONTROL,0        ;restore CONTROL
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11,A12,A13
        move    *SP(32),STK,1
        rets    2
