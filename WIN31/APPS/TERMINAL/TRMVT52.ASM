	page	60,132
	assume	ds:data
data	segment	byte	public	'DATA'


; DEC VT-52


; Terminal Emulation Functions
;
;            0   1   2   3   4   5   6   7   8   9   a   b   c   d   e   f
	db  00h,00h,00h,00h,00h,00h,00h,3Fh,3Eh,1Bh,3Dh,00h,00h,3Ch,00h,00h ;0
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h ;1
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h ;2
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,18h,18h,18h,00h ;3
	db  00h,09h,0Ah,0Bh,0Ch,00h,00h,00h,02h,16h,05h,04h,00h,00h,00h,00h ;4
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,01h,14h,00h,30h,00h,00h,00h ;5
        db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h ;6
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h ;7


; Key Pad Sequences
;
IDPGUP                  db	00h, 00h, 00h, 00h, 00h
IDPGDN                  db	00h, 00h, 00h, 00h, 00h
IDEND                   db	00h, 00h, 00h, 00h, 00h
IDHOME                  db	00h, 00h, 00h, 00h, 00h
IDLEFT                  db	1BH, 'D', 00h, 00h, 00h
IDUP                    db	1BH, 'A', 00h, 00h, 00h
IDRIGHT                 db	1BH, 'C', 00h, 00h, 00h
IDDOWN                  db	1BH, 'B', 00h, 00h, 00h
IDINSERT                db	00h, 00h, 00h, 00h, 00h
IDDELETE                db	7Fh, 00h, 00h, 00h, 00h

IDNUMERIC0              db	1BH, '?', 'p', 00h, 00h
IDNUMERIC1              db	1BH, '?', 'q', 00h, 00h
IDNUMERIC2              db	1BH, '?', 'r', 00h, 00h
IDNUMERIC3              db	1BH, '?', 's', 00h, 00h
IDNUMERIC4              db	1BH, '?', 't', 00h, 00h
IDNUMERIC5              db	1BH, '?', 'u', 00h, 00h
IDNUMERIC6              db	1BH, '?', 'v', 00h, 00h
IDNUMERIC7              db	1BH, '?', 'w', 00h, 00h
IDNUMERIC8              db	1BH, '?', 'x', 00h, 00h
IDNUMERIC9              db	1BH, '?', 'y', 00h, 00h
IDNUMERICSTAR           db	1BH, '?', 'l', 00h, 00h
IDNUMERICPLUS           db	1BH, '?', 'M', 00h, 00h
IDNUMERICCOMMA          db	1BH, '?', 'l', 00h, 00h
IDNUMERICMINUS          db	1BH, '?', 'm', 00h, 00h
IDNUMERICDOT            db	1BH, '?', 'n', 00h, 00h
IDNUMERICDIVIDE         db	00h, 00h, 00h, 00h, 00h

IDF1                    db	1BH, 'P', 00h, 00h, 00h
IDF2                    db	1BH, 'Q', 00h, 00h, 00h
IDF3                    db	1BH, 'R', 00h, 00h, 00h
IDF4                    db	1BH, 'S', 00h, 00h, 00h
IDF5                    db	00h, 00h, 00h, 00h, 00h
IDF6                    db	00h, 00h, 00h, 00h, 00h
IDF7                    db	00h, 00h, 00h, 00h, 00h
IDF8                    db	00h, 00h, 00h, 00h, 00h
IDF9                    db	00h, 00h, 00h, 00h, 00h
IDF10                   db	00h, 00h, 00h, 00h, 00h
IDF11                   db	00h, 00h, 00h, 00h, 00h
IDF12                   db	00h, 00h, 00h, 00h, 00h

IDSHIFTF1               db	00h, 00h, 00h, 00h, 00h
IDSHIFTF2               db	00h, 00h, 00h, 00h, 00h
IDSHIFTF3               db	00h, 00h, 00h, 00h, 00h
IDSHIFTF4               db	00h, 00h, 00h, 00h, 00h
IDSHIFTF5               db	00h, 00h, 00h, 00h, 00h
IDSHIFTF6               db	00h, 00h, 00h, 00h, 00h
IDSHIFTF7               db	00h, 00h, 00h, 00h, 00h
IDSHIFTF8               db	00h, 00h, 00h, 00h, 00h
IDSHIFTF9               db	00h, 00h, 00h, 00h, 00h
IDSHIFTF10              db	00h, 00h, 00h, 00h, 00h
IDSHIFTF11              db	00h, 00h, 00h, 00h, 00h
IDSHIFTF12              db	00h, 00h, 00h, 00h, 00h

;IDCNTLNUM0        db	00h, 00h, 00h, 00h, 00h
;IDCNTLNUM1        db	1BH, 'P', 00h, 00h, 00h
;IDCNTLNUM2        db	1BH, 'Q', 00h, 00h, 00h
;IDCNTLNUM3        db	1BH, 'R', 00h, 00h, 00h
;IDCNTLNUM4        db	1BH, 'S', 00h, 00h, 00h
;IDCNTLNUM5        db	00h, 00h, 00h, 00h, 00h
;IDCNTLNUM6        db	00h, 00h, 00h, 00h, 00h
;IDCNTLNUM7        db	00h, 00h, 00h, 00h, 00h
;IDCNTLNUM8        db	00h, 00h, 00h, 00h, 00h
;IDCNTLNUM9        db	00h, 00h, 00h, 00h, 00h
;IDCNTLNUMINUS     db	00h, 00h, 00h, 00h, 00h
;IDCNTLNUMPLUS     db	00h, 00h, 00h, 00h, 00h
;
;IDCNTLSHFTNUM0    db	1BH, '?', 'p', 00h, 00h
;IDCNTLSHFTNUM1    db	1BH, '?', 'q', 00h, 00h
;IDCNTLSHFTNUM2    db	1BH, '?', 'r', 00h, 00h
;IDCNTLSHFTNUM3    db	1BH, '?', 's', 00h, 00h
;IDCNTLSHFTNUM4    db	1BH, '?', 't', 00h, 00h
;IDCNTLSHFTNUM5    db	1BH, '?', 'u', 00h, 00h
;IDCNTLSHFTNUM6    db	1BH, '?', 'v', 00h, 00h
;IDCNTLSHFTNUM7    db	1BH, '?', 'w', 00h, 00h
;IDCNTLSHFTNUM8    db	1BH, '?', 'x', 00h, 00h
;IDCNTLSHFTNUM9    db	1BH, '?', 'y', 00h, 00h
;IDCNTLSHFTNUMINUS db	00h, 00h, 00h, 00h, 00h
;IDCNTLSHFTNUMPLUS db	00h, 00h, 00h, 00h, 00h
;
;IDNUMERIC0        db	1BH, '?', 'p', 00h, 00h
;IDNUMERIC1        db	1BH, '?', 'q', 00h, 00h
;IDNUMERIC2        db	1BH, '?', 'r', 00h, 00h
;IDNUMERIC3        db	1BH, '?', 's', 00h, 00h
;IDNUMERIC4        db	1BH, '?', 't', 00h, 00h
;IDNUMERIC5        db	1BH, '?', 'u', 00h, 00h
;IDNUMERIC6        db	1BH, '?', 'v', 00h, 00h
;IDNUMERIC7        db	1BH, '?', 'w', 00h, 00h
;IDNUMERIC8        db	1BH, '?', 'x', 00h, 00h
;IDNUMERIC9        db	1BH, '?', 'y', 00h, 00h
;IDNUMERICSTAR     db	1BH, '?', 'm', 00h, 00h
;IDNUMERICPLUS     db	1BH, '?', 'M', 00h, 00h
;IDNUMERICCOMMA    db	00h, 00h, 00h, 00h, 00h
;IDNUMERICMINUS    db	1BH, '?', 'l', 00h, 00h
;IDNUMERICDOT      db	1BH, '?', 'n', 00h, 00h
;IDNUMERICDIVIDE   db	00h, 00h, 00h, 00h, 00h
;
;IDLEFT            db	1BH, 'D', 00h, 00h, 00h
;IDUP              db	1BH, 'A', 00h, 00h, 00h
;IDRIGHT           db	1BH, 'C', 00h, 00h, 00h
;IDDOWN            db	1BH, 'B', 00h, 00h, 00h
;
;IDSHIFTFK1        db	1BH, 'S', 00h, 00h, 00h
;IDSHIFTFK2        db	1BH, 'T', 00h, 00h, 00h
;IDSHIFTFK3        db	1BH, 'U', 00h, 00h, 00h
;IDSHIFTFK4        db	1BH, 'V', 00h, 00h, 00h
;IDSHIFTFK5        db	1BH, 'W', 00h, 00h, 00h
;IDSHIFTFK6        db	1BH, 'P', 00h, 00h, 00h
;IDSHIFTFK7        db	1BH, 'Q', 00h, 00h, 00h
;IDSHIFTFK8        db	1BH, 'R', 00h, 00h, 00h


; graphics character translation data (40H - 7FH)               ; mbbx 1.10...
;
VID_DRAW_TOP            equ     01H
VID_DRAW_BOTTOM         equ     02H
VID_DRAW_LEFT           equ     04H
VID_DRAW_RIGHT          equ     08H
VID_DRAW_SCAN1          equ     10H
VID_DRAW_SCAN3          equ     20H
VID_DRAW_SCAN7          equ     40H
VID_DRAW_SCAN9          equ     80H

        db      '@', 0                  ; 40H
        db      'A', 0
        db      'B', 0
        db      'C', 0
        db      'D', 0
        db      'E', 0
        db      'F', 0
        db      'G', 0
        db      'H', 0
        db      'I', 0
        db      'J', 0
        db      'K', 0
        db      'L', 0
        db      'M', 0
        db      'N', 0
        db      'O', 0

        db      'P', 0                  ; 50H
        db      'Q', 0
        db      'R', 0
        db      'S', 0
        db      'T', 0
        db      'U', 0
        db      'V', 0
        db      'W', 0
        db      'X', 0
        db      'Y', 0
        db      'Z', 0
        db      '[', 0
        db      '\', 0
        db      ']', 0
        db      '^', 0
        db      20H, 0                                                  ; '_'

        db      04H, 0                                                  ; '`'
        db     0B0H, 0                                                  ; 'a'
        db      'H', 0                                                  ; 'b'
        db      'F', 0                                                  ; 'c'
        db      'C', 0                                                  ; 'd'
        db      'L', 0                                                  ; 'e'
        db     0F8H, 0                                                  ; 'f'
        db     0F1H, 0                                                  ; 'g'
        db      'N', 0                                                  ; 'h'
        db      'V', 0                                                  ; 'i'
        db      20H, VID_DRAW_LEFT + VID_DRAW_TOP                       ; 'j'
        db      20H, VID_DRAW_LEFT + VID_DRAW_BOTTOM                    ; 'k'
        db      20H, VID_DRAW_RIGHT + VID_DRAW_BOTTOM                   ; 'l'
        db      20H, VID_DRAW_RIGHT + VID_DRAW_TOP                      ; 'm'
        db      20H, VID_DRAW_LEFT + VID_DRAW_RIGHT + VID_DRAW_TOP + VID_DRAW_BOTTOM
        db      20H, VID_DRAW_SCAN1                                     ; 'o'

        db      20H, VID_DRAW_SCAN3                                     ; 'p'
        db      20H, VID_DRAW_LEFT + VID_DRAW_RIGHT                     ; 'q'
        db      20H, VID_DRAW_SCAN7                                     ; 'r'
        db      20H, VID_DRAW_SCAN9                                     ; 's'
        db      20H, VID_DRAW_RIGHT + VID_DRAW_TOP + VID_DRAW_BOTTOM    ; 't'
        db      20H, VID_DRAW_LEFT + VID_DRAW_TOP + VID_DRAW_BOTTOM     ; 'u'
        db      20H, VID_DRAW_LEFT + VID_DRAW_RIGHT + VID_DRAW_TOP      ; 'v'
        db      20H, VID_DRAW_LEFT + VID_DRAW_RIGHT + VID_DRAW_BOTTOM   ; 'w'
        db      20H, VID_DRAW_TOP + VID_DRAW_BOTTOM                     ; 'x'
        db     0F3H, 0                                                  ; 'y'
        db     0F2H, 0                                                  ; 'z'
        db     0E3H, 0                                                  ; '{'
        db      20H, 0                                                  ; '|'
        db     09CH, 0                                                  ; '}'
        db     0FAH, 0                                                  ; '~'
        db      7FH, 0


data	ends
	end

