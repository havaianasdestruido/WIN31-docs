;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  CWStrBlt - Character Width String Bitblt                              ;
;                                                                        ;
;  This function is similar to StrBlt except that we are passed a width  ;
;  table with which to do intercharacter spacing. Each entry in the      ;
;  width table is the amount to move over from the beginning of the      ;
;  character just drawn. If an entry is zero or negative, then the       ;
;  character should be drawn on top of the one just drawn.               ;
;                                                                        ;
;------------------------------------------------------------------------;
;  10/09/88   Original Version Written                     J.G.Littleton ;
;  01/29/89   CW table address not padded to word boundary JGL           ;
;  03/06/90   Modified to use default char in font         JGL           ;
;  03/08/90   Modified to fill intercharacter gaps         JGL           ;
;  02/22/91   Fixed intercharacter gap fill cases          Mike Asal     ;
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
        .globl  _font           ;array of pointers to fonts
        .globl  _clipflag        
        .globl  _reset_wend
        .globl  _target

;  Global Definitions
        .globl  _CWStrBlt   

;  Register Usage
Rsave   .set    A0              ;used to save CONTROL

Rarg    .set    A1
Rltmp   .set    A1              ;free for use in loops (must be odd)

Rflags  .set    A2              ;option flags
Rltmp2  .set    A2              ;free for use in loops

Rowtbl  .set    A3              ;pointer to font ow table
Rstr    .set    A4              ;pointer to ASCII string
Rcnt    .set    A5              ;string character count
Rdaddr  .set    A6              ;screen Y:X address
Rfirst  .set    A7              ;first defined char
Rtmp    .set    A8
Rwtbl   .set    A9
Rlast   .set    A10             ;last defined char
Rdflt   .set    A11             ;default character

;------------------------------------------------------------------------;
;   StrBlt arguments                                                     ;
;------------------------------------------------------------------------;
a           .struct
FontIndex   .field 16           ;Font Index
DstxOrg     .field 16                  
DstyOrg     .field 16 
    .if TRUECOLOR
FgColor     .field 32 
BgColor     .field 32 
    .else
FgColor     .field 16 
BgColor     .field 16 
    .endif
;  Bit 0  - (0=opaque, 1=transparent)
;  Bit 16 - (0=no opaqueing rect, 1=draw rect)
Flags       .field 16 
OpRectDstx  .field 16 
OpRectDsty  .field 16 
OpRectxExt  .field 16 
OpRectyExt  .field 16 
Count       .field 16                         
String      .field 16           ;String data starts here
Wcount      .field 16 
Wtable      .field 16           ;width table
            .endstruct

;------------------------------------------------------------------------;
;   CWStrblt -                                                           ;
;------------------------------------------------------------------------;
_CWStrBlt:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11
        setf    16,0,0
        move    @CONTROL,Rsave,0        ;save CONTROL
        Popc    Rarg                    ;pop pointer to args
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
        move    *Rarg(a.Flags),Rflags,0 ;get flags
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
        move    *Rarg(a.FontIndex),A8,0 ;get font index
        sll     5,A8                    ;index into array of font ptrs
        addi    _font,A8                ;add array offset
        move    *A8,Rowtbl,1            ;get font address
        move    *Rowtbl(First),Rfirst,0 ;get first defined char
        move    *Rowtbl(Last),Rlast,0   ;get last defined char
        move    *Rowtbl(Default),Rdflt,0;get default char
        move    Rowtbl,B10
        move    *B10(Width),DYDX,1      ;[Height:Width] of characters
        move    *B10(Pitch),SPTCH       ;set font pitch
        addi    OwTbl,Rowtbl
        move    Rarg,Rstr
        addi    a.String,Rstr           ;index to string
        move    *Rarg(a.Count),Rcnt,0   ;get count
        move    *Rarg(a.DstxOrg),Rdaddr,1 ;get dst Y:X
;  Calculate starting address of width table within argument buffer
;  (Rarg + String) + (Rcnt << 3) + 16
        move    Rstr,Rwtbl
        move    Rcnt,A8
        addk    1,A8
        srl     1,A8
        sll     4,A8
        add     A8,Rwtbl
        addk    16,Rwtbl
;------------------------------------------------------------------------;
;  Break the strblt cases up where each can use an optomized drawing     ;
;  loop. The cases look like this:                                       ;
;                                                                        ;
;  case YClipped                                                         ;
;     - default: only 1 routine, which handles everything                ;
;  case NotYClipped                                                      ;
;     case Proportional                                                  ;
;           - Opaque proportional text                                   ;
;           - Transparent proportional text                              ;
;------------------------------------------------------------------------;
        cpw     Rdaddr,A8               ;if top of string in window
        jrnv    not_clipped             ;   no clip required
        move    @_clipflag,B10,0        ;if clipping off 
        jrz     not_clipped             ;   no clip required
        btst    8,A8                    ;if DstY below WYEND?
        jrnz    exit_CWStrBlt           ;   then reject entire string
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
        jrynn   exit_CWStrBlt
;
        srl     16,B10
        sll     16,B10                  ;kill X half of register
        subxy   B10,DYDX                ;DY = adjusted char height
        move    B10,A8                  ;get line offset to WYSTART
        addxy   A8,Rdaddr               ;adjust drawing origin
;  
        move    SPTCH,Rltmp
        srl     16,A8
        mpyu    A8,Rltmp                ;SPTCH adjustment value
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
        setf    16,0,0
        cmp     Rlast,A8
        jrgt    po_usedef
        sub     Rfirst,A8               ;sub first char offset
        jrnn    po_chardefined
po_usedef:
        move    Rdflt,A8
po_chardefined:
        sll     7,A8                    ;index into offset/width tbl
        add     Rowtbl,A8               ;add owtbl origin
        move    A8,B10
        move    *B10,B11,0              ;get width
        movx    B11,DYDX
        move    *B10(owOOFFSET),SADDR,1
        move    Rdaddr,DADDR
        pixblt  B,XY                    ;expand font character
        move    *Rwtbl+,A8,0            ;get table width
;  If table width > char DX, then fill unused strip with bkgnd color
        move    A8,B10
        move    DYDX,B11
        zext    B11,0
        move    B11,B12
        sub     B11,B10
        jrle    po_nofillin
;  Fillin the strip
        move    Rdaddr,DADDR
        addxy   B12,DADDR
        movx    B10,DYDX
        Swap    COLOR1,COLOR0
        fill    xy
        Swap    COLOR1,COLOR0
po_nofillin:
        addxy   A8,Rdaddr     
        cpw     Rdaddr,A8               
        btst    6,A8                
        jrnz    po_outside              ;next char outside window
        dsj     Rcnt,po_loop
po_outside:
        jruc    exit_CWStrBlt
;------------------------------------------------------------------------;
;   Proportional Transparent                                             ;
;------------------------------------------------------------------------;
prop_trans:
pt_loop:
        setf    8,0,0
        move    *Rstr+,A8,0             ;get character code
        setf    16,0,0
        cmp     Rlast,A8
        jrgt    pt_usedef
        sub     Rfirst,A8               ;sub first char offset
        jrnn    pt_chardefined
pt_usedef:
        move    Rdflt,A8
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
        move    *Rwtbl+,A8,0
        addxy   A8,Rdaddr     
        cpw     Rdaddr,A8               
        btst    6,A8                
        jrnz    pt_outside              ;next char outside window
        dsj     Rcnt,pt_loop
pt_outside:
        jruc    exit_CWStrBlt
;------------------------------------------------------------------------;
;  CLIPPED TEXT DRAWING LOOPS                                            ;
;  Rltmp  = Adjust for SADDR to window start                             ;
;  Rdaddr = Adjusted DstY:X                                              ;
;  DYDX   = DY contains new height                                       ;
;------------------------------------------------------------------------;
clipped:
cl_loop:
        setf    8,0,0
        move    *Rstr+,A8,0             ;get character code
        setf    16,0,0
        cmp     Rlast,A8
        jrgt    cl_usedef
        sub     Rfirst,A8               ;sub first char offset
        jrnn    cl_chardefined
cl_usedef:
        move    Rdflt,A8
cl_chardefined:
        sll     7,A8                    ;index into offset/width tbl
        add     Rowtbl,A8               ;add owtbl origin
        move    A8,B10
        move    *B10,B11,0              ;get width
        movx    B11,DYDX
        move    *B10(owOOFFSET),SADDR,1
        move    Rltmp,B10
        add     B10,SADDR 
        move    Rdaddr,DADDR
        pixblt  B,XY                    ;expand font character
        move    *Rwtbl+,A8,0
        btst    0,Rflags
        jrnz    cl_nofillin              
        move    A8,B10
        move    DYDX,B11
        zext    B11,0
        move    B11,B12
        sub     B11,B10
        jrle    cl_nofillin
;  Fillin the strip
        move    Rdaddr,DADDR
        addxy   B12,DADDR
        movx    B10,DYDX
        Swap    COLOR1,COLOR0
        fill    xy
        Swap    COLOR1,COLOR0
cl_nofillin:
        addxy   A8,Rdaddr     
        cpw     Rdaddr,A8               
        btst    6,A8                
        jrnz    cl_outside              ;next char outside window
        dsj     Rcnt,cl_loop
cl_outside:
exit_CWStrBlt:
        move    @_clipflag,A8,0
        jrz     notclipped
        clr     A8
        move    A8,@_clipflag,0
        clr     WSTART
        move    @_reset_wend,WEND,1
notclipped:
        move    Rsave,@CONTROL,0        ;restore CONTROL
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11
        rets    2
