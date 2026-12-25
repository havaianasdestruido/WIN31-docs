;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  wDrawOval( dydx, daddr)                                               ;
;                                                                        ;
;                                                                        ;
;------------------------------------------------------------------------;
;  10/03/86   Original Version Written                    Jerry Van Aken ;
;  11/21/88   Modified for use with Windows                J.G.Littleton ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  External References

;  Global Definitions
        .globl  _wDrawOval

_wDrawOval:
        mmtm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11,A12,A13
        mmtm    SP,B0,B1,B2,B7,B8,B10,B11,B12,B13,B14
        setf    16,0,0
        Popc    A0                      ;pop dydx
        Popc    A2                      ;pop daddr
        move    A0,A1
        move    A2,A3
        zext    A0,0              ;Wide
        jrz     no_wide_adj
        subk    1,A0
no_wide_adj:
        srl     16,A1             ;tall
        jrz     no_tall_adj
        subk    1,A1
no_tall_adj:

        zext    A2,0              ;X1
        srl     16,A3             ;Y1
* Convert x and y to screen coordinates.
        sll     16,A3             ;
        movy    A3,A2             ;concatenate x and y
* Determine whether ellipse is higher than it is wide, or vice versa.
        movk    1,A8              ;set (dxh,dyh) = (1,0)
        movk    1,A6              ;
        sll     16,A6             ;set (dxv,dyv) = (0,1)
        cmp     A0,A1             ;compare width w and height h
        jrnn    d_higher1         ;jump if w <= h
* Case w > h:  Exploit symmetry by swapping w and h, and x and y.
        rl      16,A2             ;swap x and y
        move    A0,A3             ;
        move    A1,A0             ;
        move    A3,A1             ;swap w and h
        rl      16,A8             ;change (dxh,dyh) to (0,1)
        rl      16,A6             ;change (dxv,dyv) to (1,0)
* Four-way symmetry will be used to draw 4 points of the ellipse
* simultaneously.  Initial positions of 4 points (x1,y1), (x1,y2),
* (x2,y2) and (x2,y1) are x1=x+w-w/2, y1=y+h, x2=x1+w/2 and y2=y.
d_higher1:
        move    A0,A4             ;
        srl     1,A4              ;calculate w/2
        move    A1,A5             ;copy h
        sll     16,A5             ;shift h into 16 MSBs
        move    A0,A3             ;copy w
        subxy   A4,A3             ;calculate w-w/2
        addxy   A2,A3             ;(x1,y2) = (x+w-w/2,y)
        addxy   A2,A4             ;(x2,y2) = (x+w/2,y)
        addxy   A2,A5             ;
        movx    A4,A5             ;(x2,y1) = (x+w/2,y+h)
        movx    A3,A2             ;
        movy    A5,A2             ;(x1,y1) = (x+w-w/2,y+h)
* If w > h, need to swap x and y halves of (x1,y1), (x1,y2), and etc.
        btst    0,A8              ;if dxh = 0, then w > h
        jrnz    d_higher2         ;jump if dxh = 1 (and w <= h)
        rl      16,A2             ;swap x1 and y1
        rl      16,A3             ;swap x1 and y2
        rl      16,A4             ;swap x2 and y2
        rl      16,A5             ;swap x2 and y1
d_higher2:
* Set up increments for horizontal, vertical and diagonal movements.
        move    A6,A7             ;
        addxy   A8,A7             ;A7:  dx = +1, dy = +1
        move    A8,A9             ;
        subxy   A6,A9             ;A9:  dx = +1, dy = -1
        clr     A10               ;
        subxy   A6,A10            ;A10:  dx =  0, dy = -1
        move    A10,A11           ;
        subxy   A8,A11            ;A11:  dx = -1, dy = -1
        clr     A12               ;
        subxy   A8,A12            ;A12:  dx = -1, dy =  0
        move    A12,A13           ;
        addxy   A6,A13            ;A13:  dx = -1, dy = +1
* Calculate w*w, k3 = 8*w*w, h*h and k4 = 8*h*h.
        move    A0,B0             ;copy w to B file
        move    A1,B2             ;copy h to B file
        setf    16,1,1            ;set up for 16-bit multiplies
        move    B0,B1             ;
        mpyu    B1,B1             ;calculate w*w
        move    B1,B8             ;save copy of w*w
        sll     3,B8              ;calculate k3 = 8*w*w
        move    B2,B7             ;
        mpyu    B7,B7             ;calculate h*h
        move    B7,B14            ;save copy of h*h
        sll     3,B14             ;calculate k4 = 8*h*h
        setf    32,0,1            ;restore field size to 32
* Calculate 4*w*w*h and 16*w*h*h to 64 bits as a precaution against
* possible arithmetic overflow.
        move    B2,B10            ;copy h
        sll     2,B10             ;calculate 4*h
        mpyu    B1,B10            ;calculate 4*w*w*h
        move    B0,B12            ;copy w
        sll     4,B12             ;calculate 16*w
        mpyu    B7,B12            ;calculate 16*w*h*h
* Will quantity 16*w*h*h overflow 32-bit register?
        lmo     B12,B12           ;measure amount of overflow
        jrz     d_okay            ;jump if no overflow
* Need to ensure big ellipse cannot cause arithmetic overflow.
* Prescale all loop constants and variables by the same amount.
        sll     B12,B10           ;prescale 4*w*w*h
        srl     B12,B11           ;
        or      B10,B11           ;
        srl     B12,B1            ;prescale w*w
        srl     B12,B8            ;prescale 8*w*w
        srl     B12,B7            ;prescale h*h
        srl     B12,B14           ;prescale 8*h*h
* Calculate initial values of loop constants k1, k2, k3 and k4.
d_okay:
        move    B8,B12            ;copy k3 = 8*w*w
        srl     1,B12             ;calculate k1 = 4*w*w
        move    B14,B13           ;copy k4 = 8*h*h
        srl     1,B13             ;calculate k2 = 4*h*h
* Calculate initial values of loop variables v1, v2, v3 and d2.
* Assume for the moment that w is odd.  If not, adjust values later.
        move    B12,B2            ;copy 4*w*w
        sub     B11,B2            ;v3 = 4*w*w-4*w*w*h
        move    B12,B10           ;copy 4*w*w
        add     B13,B10           ;add 4*h*h
        sub     B11,B10           ;d2 = 4*w*w+4*h*h-4*w*w*h
        move    B12,B0            ;add 4*w*w
        sub     B1,B0             ;subtract w*w
        sub     B13,B0            ;subtract 4*h*h
        sub     B7,B0             ;subtract h*h
        srl     1,B11             ;2*w*w*h
        sub     B11,B0            ;v1 = 3*w*w-2*w*w*h-5*h*h
        move    B13,B1            ;v2 = 4*h*h
* The calculations above assumed w is odd.  Is w really even?
        btst    0,A0              ;examine LSB of w
        jrnz    d_loop            ;jump if w is odd after all
* Since w is in fact even, need to adjust values calculated above.
        add     B7,B0             ;add h*h
        add     B7,B0             ;v1 = 3*w*w-2*w*w*h+3*h*h
        clr     B1                ;v2 = 0
        sub     B13,B10           ;subtract 4*h*h
        add     B7,B10            ;d2 = 4*w*w+h*h-4*w*w*h
* Case:  w is even.  Draw initial pixels of very skinny ellipse.
        jrlt    d_endwhile        ;jump if d2 < 0
d_back:
        drav    A10,A2            ;draw (x1,y1), step vertical
        drav    A6,A4             ;draw (x2,y2), step vertical
        addxy   A10,A5            ;update (x2,y1), step vert.
        addxy   A6,A3             ;update (x1,y2), step vert.
        subk    2,A1              ;count -= 2
        jrle    d_lastdot         ;jump if count <= 0
        add     B12,B0            ;v1 += k1
        add     B8,B2             ;v3 += k3
        add     B2,B10            ;d2 += v3
        jrgt    d_back            ;jump while d2 > 0
d_endwhile:
* Case:  w is even.  Draw two pixels at top and bottom of ellipse.
        drav    A8,A2             ;draw (x1,y1), step horizontl
        addxy   A8,A3             ;(x1,y2) step horizontal
        drav    A12,A4            ;draw (x2,y2), step horizontl
        addxy   A12,A5            ;(x2,y1) step horizontal
        cmp     B0,B10            ;is d2 >= v1 ?
        jrlt    d_notdiag         ;jump if d2 < v1
        addxy   A10,A2            ;(x1,y1) step vertical
        addxy   A6,A3             ;(x1,y2) step vertical
        addxy   A6,A4             ;(x2,y2) step vertical
        addxy   A10,A5            ;(x2,y1) step vertical
        subk    2,A1              ;count -= 2
        jrle    d_last2dots       ;jump if count <= 0
        add     B12,B0            ;v1 += k1
        add     B8,B2             ;v3 += k3
        add     B2,B10            ;d2 += v3
d_notdiag:
        sub     B13,B0            ;v1 -= k2
        add     B14,B1            ;v2 += k4
        add     B1,B10            ;d2 += v2

* Main Loop:  Draws remainder of ellipse for all cases.
d_loop:
        cmp     B0,B10            ;is d2 < v1 ?
        jrge    d_nothoriz        ;jump if d2 >= v1
d_horiz:
        drav    A8,A2             ;draw (x1,y1), step horizontl
        drav    A8,A3             ;draw (x1,y2), step horizontl
        drav    A12,A4            ;draw (x2,y2), step horizontl
        drav    A12,A5            ;draw (x2,y1), step horizontl
        sub     B13,B0            ;v1 -= k2
        add     B14,B1            ;v2 += k4
        add     B1,B10            ;d2 += v2
        cmp     B0,B10            ;is d2 < v1 ?
        jrlt    d_horiz           ;jump if d2 < v1
d_nothoriz:
        move    B10,B10           ;is d2 < 0 ?
        jrge    d_vert            ;jump if d2 >= 0
d_diag:
        drav    A9,A2             ;draw (x1,y1), step diagonal
        drav    A7,A3             ;draw (x1,y2), step diagonal
        drav    A13,A4            ;draw (x2,y2), step diagonal
        drav    A11,A5            ;draw (x2,y1), step diagonal
        subk    2,A1              ;count -= 2
        jrle    d_last2dots       ;jump if count <= 0
        add     B12,B0            ;
        sub     B13,B0            ;v1 += k1 - k2
        add     B14,B1            ;v2 += k4
        add     B8,B2             ;v3 += k3
        add     B1,B10            ;
        add     B2,B10            ;d2 += v2 + v3
        cmp     B0,B10            ;is d2 >= v1 ?
        jrlt    d_horiz           ;jump if d2 < v1
        move    B10,B10           ;is d2 >= 0 ?
        jrlt    d_diag            ;jump if d2 < 0
d_vert:
        drav    A10,A2            ;draw (x1,y1), step vertical
        drav    A6,A3             ;draw (x1,y2), step vertical
        drav    A6,A4             ;draw (x2,y2), step vertical
        drav    A10,A5            ;draw (x2,y1), step vertical
        subk    2,A1              ;count -= 2
        jrle    d_last2dots       ;jump if count <= 0
        add     B12,B0            ;v1 += k1
        add     B8,B2             ;v3 += k3
        add     B2,B10            ;d2 += v3
        jrlt    d_diag            ;jump if d2 < 0
        jruc    d_vert            ;

* Draw final pixel of ellipse of height and zero width.
d_lastdot:
        jrnz    d_done            ;jump if h is odd
        drav    A10,A2            ;draw pixel at (x1,y1)
        jruc    d_done            ;
* Draw two final pixels of ellipse of even height.
d_last2dots:
        jrnz    d_done            ;jump if h is odd
        drav    A10,A2            ;draw pixel at (x1,y1)
        drav    A6,A4             ;draw pixel at (x2,y2)
d_done:
        mmfm    SP,B0,B1,B2,B7,B8,B10,B11,B12,B13,B14
        mmfm    SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11,A12,A13
        rets    2
