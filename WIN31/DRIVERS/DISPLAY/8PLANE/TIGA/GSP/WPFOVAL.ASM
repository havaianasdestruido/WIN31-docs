;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1990 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  wPFillOval( dydx, daddr, patn, srv)                                   ;
;                                                                        ;
;                                                                        ;
;                                                                        ;
;------------------------------------------------------------------------;
;  10/03/86   Original Version Written                    Jerry Van Aken ;
;  11/21/88   Modified for use with windows               J.G.Littleton  ;
;------------------------------------------------------------------------;
;  TMS340 register Definitions
        .copy   "gspreg.inc"

;  TMS340 Macro Definitions
        .mlib   "winmac.lib"

;  Global Definitions
        .globl  _wPFillOval

Rsrv    .set    A13

_wPFillOval:
         mmtm     SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11,A12,A13
         mmtm     SP,B0,B1,B2,B7,B10,B11,B12,B13,B14
         Popc     A0              ;pop yext:xext
         Popc     A2              ;pop yorg:xorg
         Popc     A8              ;pop pattern address
         move     A8,B0           ;pattern services need it in B0
         Popc     Rsrv
         move     A0,A1
         move     A2,A3
         zext     A0,0            ;width
         srl      16,A1           ;height
         zext     A2,0            ;xleft
         srl      16,A3           ;ytop
* Calculate starting y value
         move     A1,A4                    ;get h
         addk     1,A4                     ;
         srl      1,A4                     ;
         subk     1,A4                     ;y = ((h + 1) >> 1) - 1
* Calculate starting y1 value
         move     A1,A5                    ;get h
         sub      A4,A5                    ;
         subk     1,A5                     ;y1 = h - y - 1
* Add displacements ytop to y and y1
         add      A3,A4                    ;y += ytop
         add      A3,A5                    ;y1 += ytop
* Concatenate x1=xleft with y and y1 to form XY addresses
         sll      16,A4
         movx     A2,A4                    ;(x1,y)=(xleft,y)
         sll      16,A5
         movx     A2,A5                    ;(x1,y1)=(xleft,y1)
* Calculate loop constants k1 = 8*h*h and k2 = 8*w*w.
         move     A1,A7                    ;copy h
         mpyu     A7,A7                    ;
         move     A7,A6                    ;save copy of h*h
         sll      3,A7                     ;k1 = 8*h*h
         move     A0,A9                    ;copy w
         mpyu     A9,A9                    ;
         move     A9,A8                    ;save copy of w*w
         sll      3,A9                     ;k2 = 8*w*w
* Calculate 16*w*h*h to 64 bits as a precaution against overflow.
         move     A0,A10                   ;copy w
         sll      4,A10                    ;calculate 16*w
         mpyu     A6,A10                   ;calculate 16*w*h*h
* Is ellipse's width or height more likely to cause arithmetic overflow?
         cmp      A0,A1                    ;is w <= h?
         jrlt     FO1                      ;jump if w > h
* w <= h:  Will quantity 16*w*h*h overflow 32-bit register?
         move     A10,A10                  ;overflow?
         jrz      FO3                      ;jump if no overflow
         lmo      A10,A12                  ;measure amount of overflow
         jruc     FO2                      ;jump to prescale code
* w > h:  Will quantity 16*h*w*w overflow 32-bit register?
FO1:
         move     A1,A2                    ;copy h
         sll      4,A2                     ;calculate 16*h
         mpyu     A8,A2                    ;calculate 16*h*w*w
         move     A2,A2                    ;overflow?
         jrz      FO3                      ;jump if no overflow
         lmo      A2,A12                   ;measure amount of overflow
* Prescale all loop constants and variables by the same amount.
FO2:
         sll      A12,A10                  ;prescale 16*w*h*h
         srl      A12,A11                  ;
         or       A10,A11                  ;
         srl      A12,A6                   ;prescale h*h
         srl      A12,A7                   ;prescale k1 = 8*h*h
         srl      A12,A8                   ;prescale w*w
         srl      A12,A9                   ;prescale k2 = 8*w*w
* Calculate initial values of loop variables v1, v2, d1 and d2.
FO3:
         srl      2,A11                    ;calculate 4*w*h*h
         move     A7,A12                   ;set v1 = 8*h*h-4*w*h*h
         sub      A11,A12                  ;
         move     A8,A10                   ;copy w*w
         add      A6,A8                    ;set d1 = h*h+w*w-2*w*h*h
         srl      1,A11                    ;
         sub      A11,A8                   ;
         clr      A11                      ;set v2 = 0
         move     A12,A6                   ;set d2 = d1+v1
         add      A8,A6                    ;
* Initial deltax = w. Load DYDX register with 1::w (initial fill width).
         move     A0,B7                    ;
         ori      [1,0],B7                 ;
* If h is odd, make initial adjustments to v2, d1 and d2.
         btst     0,A1                     ;examine LSB of h
         jrz      HEVEN                    ;jump if h is even
         move     A9,A11                   ;
         srl      1,A11                    ;set v2 = 4*w*w
         sub      A11,A10                  ;
         add      A10,A8                   ;set d1 = 4*w*w-2*w*h*h+h*h
         add      A10,A6                   ;set d2 = 4*w*w-6*w*h*h+9*h*h
* For odd h, fill scan line through center of ellipse
         move     A4,B2                    ;load DADDR (dest'n addr)
         call     Rsrv
* Load increment/decrement XY constants
HEVEN:
         movi     [1,0],A2             ;constant ( 0,+1)
         movi     [1,1],A3             ;constant (+1,+1)
         movi     [-1,1],A1            ;constant (+1,-1)
         movk     2,B1                 ;constant (+2, 0)
*-----------------------------------------------------------------------
* Enter first loop; remain in loop as long as d1 < 0 or d2 < 0
*
         cmpi     0,A8                     ;test sign of d1
         jrnn     LOOP1A                   ;jump if d1>=0
* d1 < 0:  Step vertically upward to next point along ellipse perimeter.
LOOP1:
         addxy    A2,A4                    ;x += 0, y += 1
         subxy    A2,A5                    ;x += 0, y1 -= 1
* Perform horizontal fills at new y and y1 positions.
         move     A4,B2                    ;set DADDR = (x1, y)
         call     Rsrv
         move     A5,B2                    ;set DADDR = (x1, y1)
         call     Rsrv
* Make adjustments to values of v2, d1 and d2.
         add      A9,A11                   ;v2 += k2
         add      A11,A6                   ;d2 += v2
         add      A11,A8                   ;d1 += v2
         jrn      LOOP1                    ;repeat 1st loop if d1<0
* d1 >= 0:  Now check d2.  If d2 >= 0, jump to start of second loop.
LOOP1A:  cmpi     0,A6                     ;test sign of d2
         jrnn     REGN2                    ;if d2>=0, start 2nd loop
* d1 >= 0 and d2 < 0:  Step diagonally to next point at upper left.
LOOP1B:  addxy    A3,A4                    ;x1 += 1, y += 1
         addxy    A1,A5                    ;x1 += 1, y1 -= 1
         subxy    B1,B7                    ;DYDX = (deltax-2, 1)
         subk     2,A0                     ;deltax -= 2
* Perform horizontal fills at new y and y1 positions
         move     A4,B2                    ;set DADDR = (x1, y)
         call     Rsrv
         move     A5,B2                    ;set DADDR = (x1, y1)
         call     Rsrv
* Make adjustments to values of v1, v2, d1 and d2
         add      A7,A12                   ;v1 += k1
         add      A9,A11                   ;v2 += k2
         add      A12,A6                   ;
         add      A11,A6                   ;d2 += v1 + v2
         add      A12,A8                   ;
         add      A11,A8                   ;
         sub      A7,A8                    ;d1 += v1 + v2 - k1
         jrn      LOOP1                    ;if d1<0, step vertically
         cmpi     0,A6                     ;test sign of d2
         jrn      LOOP1B                   ;if d2<0, step diagonally
*-----------------------------------------------------------------------
* Enter second loop; remain in loop as long as deltax > 0.
*
REGN2:
         movk     1,A2                     ;increment = (+1, 0)
         subxy    B1,B7                    ;DYDX = (deltax-2, 1)
         subk     2,A0                     ;deltax -= 2
         jrle     DONE                     ;done when deltax <= 0
LOOP2:
         cmpi     0,A6                     ;check sign of d2
         jrnn     LOOP2A                   ;jump if d2 >= 0
* Step diagonally to next point at upper left
         addxy    A3,A4                    ;x1 += 1, y += 1
         addxy    A1,A5                    ;x1 += 1, y1 -= 1
* Perform horizontal fills at new y and y1 positions
         move     A4,B2                    ;set DADDR = (x1, y)
         call     Rsrv
         move     A5,B2                    ;set DADDR = (x1, y1)
         call     Rsrv
* Make adjustments to values of v1, v2, d2 and deltax
         add      A7,A12                   ;v1 += k1
         add      A9,A11                   ;v2 += k2
         add      A12,A6                   ;
         add      A11,A6                   ;d2 += v1 + v2
         subxy    B1,B7                    ;DYDX = (deltax-2, 1)
         subk     2,A0                     ;deltax -= 2
         jrgt     LOOP2                    ;repeat 2nd loop if deltax>0
         jruc     DONE                     ;otherwise, all done!
* Step horizontally to next pixel at left
LOOP2A:  addxy    A2,A4                    ;x1 += 1, y += 0
         addxy    A2,A5                    ;x1 += 1, y1 += 0
* Make adjustments to values of v1 and d2
         add      A7,A12                   ;v1 += k1
         add      A12,A6                   ;d2 += v1
         subxy    B1,B7                    ;DYDX = (deltax-2, 1)
         subk     2,A0                     ;deltax -= 2
         jrgt     LOOP2                    ;repeat 2nd loop if deltax>0
* Restore I/O registers and A-file registers; then return.
DONE:
         mmfm     SP,B0,B1,B2,B7,B10,B11,B12,B13,B14
         mmfm     SP,A0,A1,A2,A3,A4,A5,A6,A7,A9,A10,A11,A12,A13
         rets     2
