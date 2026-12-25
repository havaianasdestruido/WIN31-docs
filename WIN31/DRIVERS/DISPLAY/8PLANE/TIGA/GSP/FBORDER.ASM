;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FastBorder - Draw a rectangle with a border on the screen using the   ;
;  specified brush. The border is drawn within the boundaries of the     ;
;  given rectangle. Clipping is also valid.                              ;
;                                                                        ;
;------------------------------------------------------------------------;
; 12/14/88   Original Version Written                      J.G.Littleton ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"
        .copy   "wingsp.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References
        .globl  _msrv, _csrv
        .globl  _clipflag, _reset_wend, _ppatnbuf

;  Global Definitions
        .globl  _FastBorder

;  Register Usage
Rsave   .set    A0
Rarg    .set    A1
Rflags  .set    A2
Rsrv    .set    A3
                                
;  Parameter Definition
a       .struct
Rop     .field 16               ;Raster OP
Flags   .field 16               ;option flags
    .if TRUECOLOR
BrushFg .field 32               ;brush foreground color
BrushBg .field 32               ;brush background color            
    .else
BrushFg .field 16               ;brush foreground color
BrushBg .field 16               ;brush background color            
    .endif
Dstx    .field 16               ;Dst screen X
Dsty    .field 16               ;Dst screen Y
xExt    .field 16               ;X extent
yExt    .field 16               ;Y extent
Bwide   .field 16               ;Horz border thickness
Btall   .field 16               ;Vert border thickness
        .endstruct

;------------------------------------------------------------------------;
;   FastBorder                                                           ;
;------------------------------------------------------------------------;
_FastBorder:
        mmtm    SP,A0,A1,A2,A3
        setf    16,0,0
        move    @CONTROL,Rsave,0        ;save CONTROL
        Popc    Rarg                    ;pop pointer to args
;------------------------------------------------------------------------;
;  Get Raster Operation and Set 340 Pixel Processing                     ;
;------------------------------------------------------------------------;
        move    *Rarg(a.Rop),A8,0
        setf    5,0,0
        move    A8,@CONTROL+10,0
        setf    16,0,0
;
        move    *Rarg(a.Flags),Rflags,0 
;------------------------------------------------------------------------;
;  Check for brush first                                                 ;
;------------------------------------------------------------------------;
        move    Rflags,A8
        sll     32-4,A8
        srl     32-3,A8                 ;isolate brush options
        jrz     solid_brush   
        subk    1,A8
        jrz     brush_complete          ;null brush
        subk    1,A8
        jrz     its_mono
        subk    1,A8
        jrz     its_hatched
;  Dithered brush
        move    @_csrv,Rsrv,1
        jruc    service_set
its_hatched:
        move    @_msrv,Rsrv,1
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.BrushFg),COLOR1,1
        move    *B10(a.BrushBg),COLOR0,1
    .else
        move    *B10(a.BrushFg),COLOR1,0
        move    *B10(a.BrushBg),COLOR0,0
        RepC                    
    .endif
        jruc    service_set
its_mono:
        move    @_msrv,Rsrv,1
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.BrushFg),COLOR0,1
        move    *B10(a.BrushBg),COLOR1,1
    .else
        move    *B10(a.BrushFg),COLOR0,0
        move    *B10(a.BrushBg),COLOR1,0
        RepC                    
    .endif
service_set:
;------------------------------------------------------------------------;
;  Pattern brush                                                         ;
;------------------------------------------------------------------------;     
pattern_brush:
; void pframerect(w, h, x0, y0, deltax, deltay, patn)
        Push    STK
        move    @_ppatnbuf,A8,1
        Pushc   A8
        move    *Rarg(a.Btall),A8,0
        Pushc   A8
        move    *Rarg(a.Bwide),A8,0
        Pushc   A8
        move    *Rarg(a.Dsty),A8,0
        Pushc   A8
        move    *Rarg(a.Dstx),A8,0
        Pushc   A8
        move    *Rarg(a.yExt),A8,0
        Pushc   A8
        move    *Rarg(a.xExt),A8,0
        Pushc   A8
        callr   pframerect
        jruc    brush_complete
;------------------------------------------------------------------------;
;  Solid Brush                                                           ;
;------------------------------------------------------------------------;
solid_brush:
        move    Rarg,B10
    .if TRUECOLOR
        move    *B10(a.BrushFg),COLOR1,1
    .else
        move    *B10(a.BrushFg),COLOR1,0
        RepC1
    .endif
; void framerect(w, h, x0, y0, deltax, deltay)
        Push    STK
        move    *Rarg(a.Btall),A8,0
        Pushc   A8
        move    *Rarg(a.Bwide),A8,0
        Pushc   A8
        move    *Rarg(a.Dsty),A8,0
        Pushc   A8
        move    *Rarg(a.Dstx),A8,0
        Pushc   A8
        move    *Rarg(a.yExt),A8,0
        Pushc   A8
        move    *Rarg(a.xExt),A8,0
        Pushc   A8
        callr   framerect
brush_complete:        
        move    @_clipflag,A8,0
        jrz     exit_FastBorder
        clr     A8
        move    A8,@_clipflag,0
        clr     WSTART
        move    @_reset_wend,WEND,1     
exit_FastBorder:
        move    Rsave,@CONTROL,0        ;restore CONTROL
        mmfm    SP,A0,A1,A2,A3
        rets    2

pframerect:
	MMTM	SP,A0,A2,A4,A5,A6,A7,A9,A10,A11,A12,FP
	MOVE	STK,FP
	ADDK	32,STK
	MOVE	*FP(-32),A9,1
	MOVE	*FP(-64),A10,1
	MOVE	*FP(-96),A11,1
	MOVE	*FP(-128),A12,1
	MOVE	*FP(-160),A0,1
	MOVE	*FP(-192),A2,1
	MOVE	A0,A7
	SLL	1,A7
	MOVE	A9,A4
	SUB	A7,A4
	MOVE	A2,A7
	SLL	1,A7
	MOVE	A10,A6
	SUB	A7,A6
	MOVE	A4,A7
	JRLE	LL3
	MOVE	A6,A7
	JRGT	L1
LL3:
	MOVE	STK,-*SP,1
        Pushc   Rsrv
	MOVE	A12,A7
	SLL	16,A7
	OR	A11,A7
	MOVE	A7,*STK+,1
	MOVE	A10,A7
	SLL	16,A7
	OR	A9,A7
	MOVE	A7,*STK+,1
	callr	wPFillRect
	JR	EPI0_1
L1:
	MOVE	A12,A7
	ADD	A2,A7
	MOVE	A7,*FP,1
	MOVE	STK,-*SP,1
        Pushc   Rsrv
	MOVE	*FP(-224),*STK+,1
	MOVE	A12,A5
	SLL	16,A5
	OR	A11,A5
	MOVE	A5,*STK+,1
	MOVE	A2,A5
	SLL	16,A5
	OR	A9,A5
	MOVE	A5,*STK+,1
	callr	wPFillRect
	MOVE	STK,-*SP,1
        Pushc   Rsrv
	MOVE	*FP(-224),*STK+,1
	MOVE	A12,A5
	ADD	A10,A5
	SUB	A2,A5
	SLL	16,A5
	OR	A11,A5
	MOVE	A5,*STK+,1
	MOVE	A2,A5
	SLL	16,A5
	OR	A9,A5
	MOVE	A5,*STK+,1
	callr	wPFillRect
	MOVE	STK,-*SP,1
        Pushc   Rsrv
	MOVE	*FP(-224),*STK+,1
	SLL	16,A7
	OR	A11,A7
	MOVE	A7,*STK+,1
	MOVE	A6,A7
	SLL	16,A7
	OR	A0,A7
	MOVE	A7,*STK+,1
	callr	wPFillRect
	MOVE	STK,-*SP,1
        Pushc   Rsrv
	MOVE	*FP(-224),*STK+,1
	MOVE	A11,A7
	ADD	A9,A7
	SUB	A0,A7
	MOVE	*FP,A5,1
	SLL	16,A5
	OR	A7,A5
	MOVE	A5,*STK+,1
	MOVE	A6,A7
	SLL	16,A7
	OR	A0,A7
	MOVE	A7,*STK+,1
	callr	wPFillRect
EPI0_1:
	MOVE	*SP(384),STK,1
	MMFM	SP,A0,A2,A4,A5,A6,A7,A9,A10,A11,A12,FP
	RETS	2

framerect:
	MMTM	SP,A0,A2,A4,A5,A6,A7,A9,A10,A11,A12,FP
	MOVE	STK,FP
	ADDK	32,STK
	MOVE	*FP(-32),A9,1
	MOVE	*FP(-64),A10,1
	MOVE	*FP(-96),A11,1
	MOVE	*FP(-128),A12,1
	MOVE	*FP(-160),A0,1
	MOVE	*FP(-192),A2,1
	MOVE	A0,A7
	SLL	1,A7
	MOVE	A9,A4
	SUB	A7,A4
	MOVE	A2,A7
	SLL	1,A7
	MOVE	A10,A6
	SUB	A7,A6
	MOVE	A4,A7
	JRLE	LL6
	MOVE	A6,A7
	JRGT	L2
LL6:
	MOVE	STK,-*SP,1
	MOVE	A12,A7
	SLL	16,A7
	OR	A11,A7
	MOVE	A7,*STK+,1
	MOVE	A10,A7
	SLL	16,A7
	OR	A9,A7
	MOVE	A7,*STK+,1
	callr	wFillRect
	JR	EPI0_2
L2:
	MOVE	A12,A7
	ADD	A2,A7
	MOVE	A7,*FP,1
	MOVE	STK,-*SP,1
	MOVE	A12,A5
	SLL	16,A5
	OR	A11,A5
	MOVE	A5,*STK+,1
	MOVE	A2,A5
	SLL	16,A5
	OR	A9,A5
	MOVE	A5,*STK+,1
	callr	wFillRect
	MOVE	STK,-*SP,1
	MOVE	A12,A5
	ADD	A10,A5
	SUB	A2,A5
	SLL	16,A5
	OR	A11,A5
	MOVE	A5,*STK+,1
	MOVE	A2,A5
	SLL	16,A5
	OR	A9,A5
	MOVE	A5,*STK+,1
	callr	wFillRect
	MOVE	STK,-*SP,1
	SLL	16,A7
	OR	A11,A7
	MOVE	A7,*STK+,1
	MOVE	A6,A7
	SLL	16,A7
	OR	A0,A7
	MOVE	A7,*STK+,1
	callr	wFillRect
	MOVE	STK,-*SP,1
	MOVE	A11,A7
	ADD	A9,A7
	SUB	A0,A7
	MOVE	*FP,A5,1
	SLL	16,A5
	OR	A7,A5
	MOVE	A5,*STK+,1
	MOVE	A6,A7
	SLL	16,A7
	OR	A0,A7
	MOVE	A7,*STK+,1
	callr	wFillRect
EPI0_2:
	MOVE	*SP(384),STK,1
	MMFM	SP,A0,A2,A4,A5,A6,A7,A9,A10,A11,A12,FP
	RETS	2

;------------------------------------------------------------------------;
;  wFillRect( dydx, daddr) - Draw a solid filled rectangle using the     ;
;  current COLOR1.                                                       ;
;------------------------------------------------------------------------;
wFillRect:
        move    STK,B10                 ;copy C stack pointer
        move    *-B10,DYDX,1            ;pop Height:Width
        move    *-B10,DADDR,1           ;pop DstY:DstX
        move    B10,STK                 ;restore C stack
        fill    XY                      ;Fill the rectangle
        rets    2

;------------------------------------------------------------------------;
;  wPFillRect( dydx, daddr, patn, srv) - draw a pattern filled rectangle ;
;------------------------------------------------------------------------;
wPFillRect:
        setf    16,0,0
        move    STK,B10
        move    *-B10,DYDX,1            ;pop HT:WT        
        move    *-B10,DADDR,1           ;pop DY:DX        
        move    *-B10,SADDR,1           ;pop pattern address
        move    B10,STK
        move    *-STK,A8,1              ;pop service routine
        call    A8
        rets    2      
