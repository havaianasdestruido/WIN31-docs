;/*	GDIOUT.INC

;	Output Style definitions used by GDI support routines

;	circ	equ	01h
;	fill	equ	04h
;	ver1	equ	10h
;	ver2	equ	20h


OS_ARC		equ	3	;		circ
OS_SCANLINES	equ	4	;	 fill
OS_RECTANGLE	equ	6	;	 fill +
OS_ELLIPSE	equ	7	;	 fill + circ
OS_POLYLINE	equ	18	; ver1 + OS_LINE
OS_WINDPOLYGON	equ	20	; ver1 + OS_SCANLINES
OS_ALTPOLYGON	equ	22	; ver1 + OS_RECT
OS_PIE		equ	23	;    etc.
OS_POLYMARKER	equ	24
OS_CHORD	equ	39
OS_CIRCLE	equ	55
OS_ROUNDRECT	equ	72

OS_BEGINNSCAN	equ	80
OS_ENDNSCAN	equ	81


	if	0
*/
/*	Output Style definitions used by GDI support routines written in C */

#define OS_ARC		3
#define OS_SCANLINES	4
#define OS_RECTANGLE	6
#define OS_ELLIPSE	7
#define OS_POLYLINE	18
#define OS_WINDPOLYGON	20
#define OS_ALTPOLYGON	22
#define OS_PIE		23
#define OS_POLYMARKER	24
#define OS_CHORD	39
#define OS_CIRCLE	55
#define OS_ROUNDRECT	72

#define	OS_BEGINNSCAN	80
#define	OS_ENDNSCAN	81
/*
	endif

;*/
