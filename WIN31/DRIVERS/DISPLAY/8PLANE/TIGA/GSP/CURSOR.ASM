;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  This module contains all the functions associated with the cursor.    ;
;  The following routines are defined here:                              ;
;                                                                        ;
;  SetCursorShape()  - Set cursor shape                                  ;
;  EraseCursor()     - Turn off the cursor until next SetCursorShape     ;
;                                                                        ;
;  Local routines                                                        ;
;  --------------                                                        ;
;  CursorIntSrv()    - Cursor interrupt service routine                  ;
;  IntSetup()        - Setup for next DPYINT                             ;
;                                                                        ;
;------------------------------------------------------------------------;
;  09/23/88   Original Version Written                    J.G.Littleton  ;
;  10/24/88   We have hotspot control instead of host               JGL  ;
;  01/30/89   System independent cursor setup time.                 JGL  ;
;  02/28/89   Added interrupt fix		                    JGL  ;
;  03/05/89   Added interlace fix and upped setup time              JGL  ;	 ;
;  05/10/89   Modified to use set_vector call and ISR cstack   Bill Egr  ;	 ;
;  08/12/89   Moved TIGA refs to enable. Cursors up to 64x64        JGL  ;	 ;
;  09/27/89   Fixed cursor wrap when setup time >VEBLNK             JGL  ;	 ;
;  09/12/90   Int could occur at end of erasecur write to intenb    JGL  ;
;  03/25/91   Fixed non-power of 2 cases for the '20 (again)        mda  ;
;  05/08/91   Fixed bug in calling IntSetup from cursorshape        MAD  ;
;  06/21/91   Fixed non-power of 2 arbitrary case for '20 (really)  mda  ;
;  09/12/91   Save area allows for up to 32bpp                      JGL  ;
;------------------------------------------------------------------------;
        .title  "cursor.asm"
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "gsptypes.inc"
        .copy   "gspglobs.inc"
        .copy   "wingsp.inc"
;  TMS340 Macro Definitions
        .mlib   "winmac.lib"
;  External References
        .globl  _reset_wend, _winoffset, _set_vector
        .globl  _winpsize, _winpitch, IsrCStk
        .globl  _pvcount, _pvsblnk, _pveblnk, _pvtotal
;  Global Definitions
        .globl  _SetCursorShape, _EraseCursor, _InitCursor
;  Register Usage
;
Rcontrol   .set A0              
Rpsize     .set A1
Rconvsp    .set A2
Rconvdp    .set A3
Rtmp       .set A8
;
;  SetCursorShape arguments
;
a       .struct
Bitmap  .field 32               ;Address of 2 cursor bitmaps
Hot     .field 32  
Extent  .field 32               ;Extent of cursor (always square)
        .endstruct
;                               
;  Local Cursor Structure as used by ISR
;
Chotx   .set    0               
Choty   .set    010h
Cxext   .set    020h
Cyext   .set    030h
Cpitch  .set    040h
Cbitmap .set    050h              ;1st bitmap starts here
;
;  Cursor environment structure
;
ecSetup   .set    0               ;(short)
ecCursorX .set    010h            ;(short) Validated X coordinate   
ecCursorY .set    020h            ;(short) Validated Y coordinate   
ecDpytop  .set    030h            ;(short) DPYINT for cursor show   
ecDpybot  .set    040h            ;(short) DPYINT for cursor hide   
ecCur0sz  .set    050h            ;(short) sizeof(cursor0) (in bits)
;
;  CONTROL values for the two pixblts which place the cursor on the
;  screen. Bits 5-15 of CONTROL only.
;                                                       
CURSROP1 .set   (04C0h >> 5)    ;and, window option 3
CURSROP2 .set   (28C0h >> 5)    ;xor, window option 3
BKGROP   .set   (00C0h >> 5)    ;replace, window option 3

;------------------------------------------------------------------------;
;  Static variable declarations                                          ;
;------------------------------------------------------------------------;
        .globl  ec,savebuf,cstruct      
        .bss    ec,6*16,16
    .if TRUECOLOR
        .bss    savebuf,(64*64*32),16
   .else
        .bss    savebuf,(64*64*8),16
    .endif
        .bss    cstruct,(5*16)+(64*64*2),16

;------------------------------------------------------------------------;
;  InitCursor() - Initialize variables associated with the cursor        ;
;------------------------------------------------------------------------;
_InitCursor:
        setf    16,0,0
        clr     A8
        move    A8,@ec+ecSetup,0
        move    A8,@ec+ecDpytop,0
        move    A8,@ec+ecDpybot,0
        move    A8,@ec+ecCur0sz,0
        move    @_reset_wend,A8,1
        zext    A8,0
        srl     1,A8
        move    A8,@ec+ecCursorX,0
        move    @_reset_wend,A8,1
        srl     17,A8
        move    A8,@ec+ecCursorY,0
        rets    0

;------------------------------------------------------------------------;
;   SetCursorShape() - Copy the given cursor shape structure for the     ;
;   cursor into the one kept locally by the ISR.                         ;
;------------------------------------------------------------------------;
Rarg    .set    A0
Rtmp1   .set    A0

Rsrc    .set    A1
Rdst    .set    A2

_SetCursorShape:
        dint    
        mmtm    SP,A0,A1,A2
        mmtm    SP,WSTART,WEND
        setf    16,0,0
        Popc    Rarg                    ;pop ptr to args     
;
        move    *Rarg(a.Hot),A8,1       ;get hotspot
        move    A8,@cstruct+Chotx,1     ;set cursor hotspot    
;
        move    *Rarg(a.Extent),A8,0    ;get extent
        move    A8,@cstruct+Cxext,0
        move    A8,@cstruct+Cyext,0
        move    A8,@cstruct+Cpitch,0
;
;   Move both cursor bitmaps into local storage        
;
        move    *Rarg(a.Bitmap),Rsrc,1   ;address of src bitmaps    
        movi    cstruct+Cbitmap,Rdst    ;address of dst
;  Calculate size of cursor bitmaps in words
;  (width*height*2)/16
        move    A8,Rtmp1
        Mpyl    A8,Rtmp1
        move    Rtmp1,@ec+ecCur0sz,0
        sll     1,Rtmp1
        srl     4,Rtmp1
copycursor:
        move    *Rsrc+,*Rdst+,0     
        dsjs    Rtmp1,copycursor
        clr     WSTART
        move    @_reset_wend,WEND,1
        callr   IntSetup            ;setup for cursor ISR        
        move    @ec+ecDpytop,@DPYINT,0
;   Enable DI
        Push    STK                 
        movi    CursorIntSrv,A8
        Pushc   A8
        movk    10,A8
        Pushc   A8
        calla   _set_vector
        move    @INTENB,A8,0
        ori     0400h,A8
        move    A8,@INTENB,0
;  Reset DI pending
        move    @INTPEND,A8,0
        andni   0400h,A8
        move    A8,@INTPEND,0
        eint                                
        jruc    exit_SetCursorShape
disable_cursor:
        dint
exit_SetCursorShape:
        mmfm    SP,WSTART,WEND
        mmfm    SP,A0,A1,A2
        rets    2

;------------------------------------------------------------------------;
;   EraseCursor - Turn off the cursor. It will not be turned back on     ;
;   until the next SetCursorShape call.                                  ;
;------------------------------------------------------------------------;
_EraseCursor:
        Popc    A8
        setf    16,0,0
        move    @INTENB,A8,0
        andni   0400h,A8                ;disable DI
        dint
        move    A8,@INTENB,0
        move    @INTENB,A8,0
        eint
        rets    2

;------------------------------------------------------------------------;
;  IntSetup() - Given the GDI dictated coordinates for the cursor,       ; 
;  compute the actual TMS340 screen coordinates and the DPYINT values    ;
;  to use to interrupt before the cursor top and at the cursor bottom.   ;
;                                                                        ;
;  Note: Only B10-B14 are free for use within this subroutine.           ;
;                                                                        ;
;  This subroutine is designed to be called from SetCursorShape and      ;
;  the cursor ISR only!                                                  ;
;------------------------------------------------------------------------;
IntSetup:
get_valid:
        move    @_envcurs+ENVCURS_Y,B10,0
        move    @_envcurs+ENVCURS_Y,B14,0
        cmp     B10,B14
        jrnz    get_valid
        move    @_envcurs+ENVCURS_X,B10,0
        move    @_envcurs+ENVCURS_X,B13,0
        cmp     B10,B13
        jrnz    get_valid
;------------------------------------------------------------------------;
;  Save cursor (hotspot) coordinates                                     ;
;------------------------------------------------------------------------;
        move    B13,B13
        jrge    inside_left
        clr     B13
        jruc    hotxset
inside_left:        
        move    WEND,B10
        zext    B10,0
        cmp     B13,B10
        jrge    hotxset
        move    B10,B13         ;set cursor to WXEND
hotxset:        
        move    B14,B14
        jrge    inside_top
        clr     B14
        jruc    hotyset
inside_top:        
        move    WEND,B10
        srl     16,B10
        cmp     B14,B10
        jrge    hotyset         
        move    B10,B14         ;set cursor to WYEND
hotyset:        
        move    B13,@ec+ecCursorX,0
        move    B14,@ec+ecCursorY,0
	move	@DPYCTL,B10,0		;get interlace mode
	btst	14,B10			;test for non-interlace
	jrnz	sub_Choty		;jump if non-interlace
	srl	1,B14			;else, divide ecCursorY by 2
sub_Choty:
        move    @cstruct+Choty,B10,0
        sub     B10,B14                 ;subtract off hotspot
;------------------------------------------------------------------------;
;  Determine DPYINT value that we need to interrupt on in order to       ;
;  place the cursor on the screen. This value must be early enough       ;
;  so that we have time to save the background, and draw the 2 cursor    ;
;  masks.                                                                ; 
;------------------------------------------------------------------------;
        move    @_pveblnk,B10,1         ;get ptr to VEBLNK
        move    *B10,B10,0
        add     B10,B14
        move    B14,B13                 ;save for later
        move    @ec+ecSetup,B10,0       ;get cursor setup time
        sub     B10,B14                 ;move up that many scanlines
        jrge    no_topwrap
;  We need to back up more lines than we have at the beginning of the
;  frame. In this case setup to interrupt at VTOTAL-SETUPTIME.
        move    @_pvtotal,B10,1
        move    *B10,B10,0
        add     B10,B14
no_topwrap:
        move    B14,@ec+ecDpytop,0
;------------------------------------------------------------------------;
;  Determine DPYINT value that will be used to interrupt before the      ;
;  BOTTOM of the cursor                                                  ;
;------------------------------------------------------------------------;
        move    @cstruct+Cyext,B10,0
        add     B10,B13
        move    @_pvsblnk,B11,1
        move    *B11,B11,0
        cmp     B13,B11
        jrge    no_botwrap
        move    B11,B13
no_botwrap:
        move    B13,@ec+ecDpybot,0
exit_IntSetup:
        rets    0

;------------------------------------------------------------------------;
;   Cursor Interrupt Service Routine                                     ;
;------------------------------------------------------------------------;
        .align
CursorIntSrv:
        mmtm    SP,A0,A1,A2,A3,A8,STK
        mmtm    SP,B0,B1,B2,B3,B4,B5,B6,B7,B8,B9,B10,B11,B12,B13,B14
;------------------------------------------------------------------------;
;   Reset display parameters as we can't assume any state.               ;
;------------------------------------------------------------------------;
        movi    IsrCStk,STK             ;Use ISR C stack
        move    @CONTROL,Rcontrol,0     ;save CONTROL
        move    @PSIZE,Rpsize,0         ;save PSIZE
        move    @CONVDP,Rconvdp,0       ;save CONVDP
        move    @CONVSP,Rconvsp,0       ;save CONVSP
;
        move    @_winpsize,@PSIZE,0
        move    @_winpitch,SPTCH,0
        move    @_winoffset,OFFSET,1
        clr     WSTART
        move    @_reset_wend,WEND,1
;------------------------------------------------------------------------;
;   Save background where the cursor will be located                     ;
;------------------------------------------------------------------------;
        setf    16-5,0,0
        movi    BKGROP,B10
        move    B10,@CONTROL+5,0
        setf    16,0,0
        move    @cstruct+Cxext,DYDX,1  ;cursor Yext:Xext
        rev     B10
        btst    4,B10
        jrz     itsnota20
        setcsp
        jruc    convspset
itsnota20:
        lmo     SPTCH,B10
;  TMP CODE (NEEDS MOD)
        move    B10,@CONVSP,0
convspset:
        move    @ec+ecCursorX,SADDR,1   ;get cursor y:x
        move    @cstruct+Chotx,B10,1
        subxy   B10,SADDR 
        move    SADDR,A8                ;save for later
        movi    savebuf,DADDR           ;DADDR is bkgnd save area
        move    @cstruct+Cpitch,DPTCH,0 ;cursor pitch
        cvxyl   DPTCH,DPTCH
        sub     OFFSET,DPTCH
        move    SADDR,B10
        sext    B10,0
        jrnn    oktosave
        neg     B10
        addxy   B10,SADDR               ;adjust SADDR to left edge of WSTART
        subxy   B10,DYDX                ;adjust cursor X extent
        cvxyl   B10,B10
        sub     OFFSET,B10
        add     B10,DADDR               ;adjust offset into save area
oktosave:
        pixblt  XY,L       
; Should be able to use pixblt XY,L; if not use following 5 lines
;        move    DPTCH,B10               ;save DPTCH
;        move    SPTCH,DPTCH             ;make DPTCH match SPTCH for conversion
;        cvxyl   SADDR,SADDR             ;convert source address
;        move    B10,DPTCH               ;restore DPTCH
;        pixblt  L,L                     ;save background
;------------------------------------------------------------------------;
;   Place cursor on the screen. This is done with two pixblts. The       ;
;   first ANDs in the black cursor shape, and the second XORS the        ;
;   cursor mask ontop of it.                                             ;
;------------------------------------------------------------------------;
        move    @cstruct+Cxext,DYDX,1  ;reset cursor Yext:Xext
        setf    16-5,0,0
        movi    CURSROP1,B10
        move    B10,@CONTROL+5,0
        setf    16,0,0
        move    A8,DADDR                ;cursor y:x
        move    SPTCH,DPTCH
        rev     B10
        btst    4,B10
        jrz     itsa10
        setcdp
        jruc    convdpset
itsa10:
        lmo     DPTCH,B10
        move    B10,@CONVDP,0
convdpset:
        move    @cstruct+Cpitch,SPTCH,0
        lmo     SPTCH,B10
        move    B10,@CONVSP,0
        movi    cstruct+Cbitmap,SADDR
        clr     COLOR0
        clr     COLOR1
        not     COLOR1
        pixblt  B,XY
;
        movi    cstruct+Cbitmap,SADDR
        move    @ec+ecCur0sz,B10,0
        add     B10,SADDR
        setf    16-5,0,0
        movi    CURSROP2,B10
        move    B10,@CONTROL+5,0
        setf    16,0,0
        move    A8,DADDR
        pixblt  B,XY
;------------------------------------------------------------------------;
;  Dynamically adjust cursor setup time for next frame based on how long ;
;  it took this time.                                                    ;
;------------------------------------------------------------------------;
getvcount:
        move    @_pvcount,B11,1          ;get pointer to VCOUNT
        move    *B11,B10,0                 
        move    *B11,B11,0
        cmp     B10,B11
        jrnz    getvcount
        move    @DPYINT,B11,0
        sub     B11,B10
        jrge    nonneg
        move    @_pvtotal,B11,1          ;get pointer to VTOTAL
        move    *B11,B11,0
        add     B11,B10
nonneg:
        move    B10,@ec+ecSetup,0
;------------------------------------------------------------------------;
;   Cursor is now on the screen. While we are waiting for the scan       ;
;   to reach the bottom of the cursor, setup for the next interrupt.     ;
;------------------------------------------------------------------------;
        Push    A8
        Push    STK
        movi    at_bottom,A8
        Pushc   A8
        movk    10,A8
        Pushc   A8
        calla   _set_vector
        setf    16,0,0
        Pop     A8
        move    @ec+ecDpybot,@DPYINT,0
        move    @INTPEND,B10,0
        andni   0400h,B10
        move    B10,@INTPEND,0
        callr   IntSetup                ;setup for cursor ISR        
;
        eint
        move    @INTENB,B10,0
        ori     0400h,B10
        move    B10,@INTENB,0
spin:   jruc    spin
;------------------------------------------------------------------------;
;   Restore background where the cursor is located                       ;
;------------------------------------------------------------------------;
at_bottom:
        addi    64,SP                   ;fake reti
        setf    16-5,0,0
        movi    BKGROP,B10     
        move    B10,@CONTROL+5,0
        setf    16,0,0
        move    @cstruct+Cpitch,SPTCH,0
        cvxyl   SPTCH,SPTCH
        sub     OFFSET,SPTCH
        lmo     SPTCH,B10
        move    B10,@CONVSP,0
        movi    savebuf,SADDR
        move    A8,DADDR
        pixblt  L,XY
;------------------------------------------------------------------------;
;   Restore display parameters and setup to interrupt at top of cursor   ;
;------------------------------------------------------------------------;
exit_int10srv:
        Push    STK                 
        movi    CursorIntSrv,A8
        Pushc   A8
        movk    10,A8
        Pushc   A8
        calla   _set_vector
        move    @ec+ecDpytop,@DPYINT,0
;
        move    Rcontrol,@CONTROL,0
        move    Rpsize,@PSIZE,0
        move    Rconvsp,@CONVSP,0
        move    Rconvdp,@CONVDP,0
;
        move    @INTPEND,A8,0
        andni   0400h,A8
        move    A8,@INTPEND,0
        mmfm    SP,B0,B1,B2,B3,B4,B5,B6,B7,B8,B9,B10,B11,B12,B13,B14
        mmfm    SP,A0,A1,A2,A3,A8,STK
	IntFix
        reti
