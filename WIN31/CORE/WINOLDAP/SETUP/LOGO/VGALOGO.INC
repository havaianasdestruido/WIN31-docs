;----------------------------------------------------------------------------;
; This file defines the equates that specify the contants for EGA displays   ;
;----------------------------------------------------------------------------;

ScreenSelector	  equ	0A000h		;video memory start
SCREEN_W_BYTES	  equ	50h		;width in bytes of a scan
SCREEN_X	  equ	640		;640 pels wide
SCREEN_Y	  equ	480		;350 scans per screen
NUMBER_PLANES	  equ	4		;4 plane device
VIDEOMODE	  equ	12h		;VGA display mode

palette label	byte

	db	0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,0

if 0

palette label	byte

	db	00h			;Black
	db	0ch			;dark Red
	db	0ah			;dark Green
	db	0eh			;mustard
	db	31h			;dark Blue
	db	15h			;purple 
	db	23h			;turquoise
	db	07h			;gray
	db	0fh			;blend of blue
	db	24h			;Red
	db	12h			;Green
	db	36h			;Yellow
	db	09h			;Blue
	db	2Dh			;Magenta
	db	1Bh			;Cyan
	db	3Fh			;White
	db	0			;Overscan will be black
endif