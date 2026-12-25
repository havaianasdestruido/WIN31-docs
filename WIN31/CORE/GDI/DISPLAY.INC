        .xlist


;***************************************************************************
;                                                                          *
;   Copyright (C) 1983,1984 by Microsoft Inc.                              *
;                                                                          *
;***************************************************************************



        include cmacros.inc
        include gdidefs.inc

IBMColor        =       1               ;do assemble for IBM PC Color Card
Hercules        =       0               ;Don't assemble for the Hercules card

;       Constants and macro for changing the screen mode of the IBM/PC display

set_mode        EQU 0
read_mode       EQU 15
text_mode       EQU 3
graphics_mode   EQU 6

video_io    macro func,arg
mov ah,func
ifnb <arg>
mov al,arg
endif
int 10h
endm


;       Physical representations of various GDI objects.


;       The brush structure is OEM dependant, and can contain whatever
;       information that is needed to realize the given brush.  For this
;       implementation, this will just be the bits that make up a
;       monochrome 8x8 pattern, followed with the style of the brush.
;
;       The style is used to catch hollow brushes and abort if one is
;       encountered.

SizePattern     equ     8               ; Size of an 8 by 8 pattern in bytes
PatWidth        equ     8               ; Width of a pattern
PatHeight       equ     8               ; Height of a pattern

OEMBrushDef     struc
  OEMBrush      db      SizePattern dup (?)
  OEMBrushStyle dw      0
OEMBrushDef     ends


;       The pen structure is OEM dependant, and can contain whatever
;       information that is needed to realize the given pen.  For this
;       implementation, this will the style of the pen and the color
;       of the pen (black or white).
;
;       The style is used to catch pens of style NO_LINE and exit if
;       encountered.

OEMPenDef       struc
  OEMPen        db      0
  OEMPenStyle   dw      0
OEMPenDef       ends


        .list
