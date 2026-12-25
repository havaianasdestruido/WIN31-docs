;-------------------------------------------------------------------------;
;                                  TiGA                                   ;
;               Copyright (c) 1988, Texas Instruments Inc.                ;
;-------------------------------------------------------------------------;
;   TiGA - Graphics Manager Extension                                     ;
;-------------------------------------------------------------------------;
;                                                                         ;
; draw_line function                                                      ;
;                                                                         ;
;   Draw a straight line from point (xs,ys) to point (xe,ye) using        ;
;   Bresenham's algorithm.  Line is only one pixel in thickness.          ;
;-------------------------------------------------------------------------;
; Usage:  draw_line(xs, ys, xe, ye);                                      ;
;                                                                         ;
; Description of the arguments:                                           ;
;         long xs, ys;       /* coordinates of line starting point */     ;
;         long xe, ye;       /* coordinates of line ending point */       ;
;                                                                         ;
; Returned in register A8:  Void (undefined).                             ;
;                                                                         ;
; Registers altered:  A8                                                  ;
;-------------------------------------------------------------------------;
;   10/15/86...Original version written..................Mike Asal        ;
;    3/18/87...Reduced code size.........................Jerry Van Aken   ;
;   07/12/88...Added TiGA direct mode and dstbm check....Graham Short     ;
;   09/07/88...Access globals thru env struct............W.S.Egr          ;
;   01/12/90...B13 (20 patn register) initialized .......J.G.Littleton    ;
;   02/05/91...End-point non-inclusive changes ..........Mike Asal        ;
;   08/19/91...End-Point fixes for negative directions...JGL              ;
;-------------------------------------------------------------------------;
;
        .title      "draw line"
        .file       "drawline.asm"
;
;     DECLARE GLOBAL FUNCTION NAME
;
         def      _draw_line
;   C-PACKET ENTRY POINT
;
_draw_line:
        MMTM      SP,A0,A1
        MMTM      SP,B2,B7,B10,B11,B12,B13,B14
* Pop four arguments from operand stack.
        MOVE      *-A14,A0,1          ;get xs
        MOVE      *-A14,A1,1          ;get ys
        SLL       16,A1               ;
        MOVY      A1,A0               ;concatenate ys::xs
        MOVE      *-A14,A1,1          ;get xe
        MOVE      *-A14,A8,1          ;get ye
        SLL       16,A8               ;
        MOVY      A8,A1               ;concatenate ye::xe
;
; 2 ENTRY POINTS JOIN UP HERE
;
common_ep:
*----------------------------------------------------------------------
* Test for special case of vertical or horizontal line.
        cmpxy     A0,A1               ;a = xe - xs, b = ye - ys
        jrp       notvorh             ;jump if not horiz or vert
* Confirmed that line is vertical or horizontal.  Now determine whether
* line points in the +x or +y direction, or in the -x or -y direction.
        jrv       negdir              ;jump if -x direction
        jrc       negdir              ;jump if -y direction
* Horizontal or vertical line points in +x or +y direction.
        movk      1,B10
        jrn       posdir
        sll       16,B10
posdir:
        move      A0,B2               ;DADDR = ys::xs
        subxy     A0,A1               ;a = xe - xs, b = ye - ys
        move      A1,B7               ;DYDX = length of line
        jruc      VORHLINE            ;
* Horizontal or vertical line points in -x or -y direction.
negdir:
        movk      1,B10
        jrn       nvline
        sll       16,B10
        move      A1,B2               ;DADDR = ye::xe
        subxy     A1,A0               ;a = xs - xe, b = ys - ye
        move      A0,B7               ;DYDX = length of line
        movk      1,B11
        addxy     B11,B2
        jruc      VORHLINE
nvline:
        move      A1,B2               ;DADDR = ye::xe
        subxy     A1,A0               ;a = xs - xe, b = ys - ye
        move      A0,B7               ;DYDX = length of line
        movi      [1,0],B11
        addxy     B11,B2
* Draw the vertical or horizontal line.
VORHLINE:
        addxy     B10,B7              ;++DX, ++DY
        FILL      XY                  ;draw line
        JRUC      EXIT                ;
*----------------------------------------------------------------------
* Line is neither vertical nor horizontal, but has arbitrary
* orientation.  Initialize parameters for Bresenham line algorithm.
* Begin by calculating differences a = xe - xs, b = ye - ys.
notvorh:
        MOVE      A0,B2               ;copy ys::xs to B file
        MOVE      A1,B0               ;copy ye::xe to B file
        SUBXY     B2,B0               ;calculate b::a
        MOVI      -1,B11              ;default diag incr = -1::-1
        MOVK      1,B10               ;
        CLR       B7                  ;
        SUBXY     B0,B7               ;DYDX contains -b::-a
        JRNC      L1                  ;jump if b < 0
* Deal with case b >= 0;
        SRL       15,B11              ;set diag incr = +1::-1
        MOVY      B0,B7               ;take absolute value of b
L1:
        JRNV      L2                  ;jump if a < 0
* Deal with case a >= 0.
        MOVX      B10,B11             ;change x diag incr to +1
        MOVX      B0,B7               ;take absolute value of a
L2:
* Compare magnitudes of a and b.
        CLR       B12                 ;dx_nondiag = dy_nondiag = 0
        MOVE      B7,B0               ;copy a and b
        SRL       16,B0               ;move b into 16 LSBs
        CMPXY     B0,B7               ;compare a and b
        JRV       L3                  ;jump if a < b
* Case:  a >= b.
        MOVX      B11,B12             ;nonzero x increment
        JRUC      L4                  ;
* Case:  a < b.
L3:
        MOVY      B11,B12             ;nonzero y increment
        MOVX      B7,B0               ;copy b into B0
        RL        16,B7               ;swap a and b values in B7
* Calculate initial values of decision variable d and loop counter.
L4:
        ADD       B0,B0               ;put 2*b in B0
        MOVX      B7,B10              ;put a in B10
        SUB       B10,B0              ;initial d = 2*b-a in B0
;        ADDK      1,B10               ;loop count = a+1 in B10
* Draw line.
        MOVE      B11,B11             ;does line point up or down?
        JRLT      DOWN
        clr       B13
        not       B13
        LINE      0                   ;draw Bresenham line
        JRUC      EXIT                ;
DOWN:
        clr       B13
        not       B13
        LINE      1                   ;draw Bresenham line
* All done.  Restore registers and return.
EXIT:
        MMFM      SP,B2,B7,B10,B11,B12,B13,B14
        MMFM      SP,A0,A1
        RETS      2                   ;return to caller
        .end

