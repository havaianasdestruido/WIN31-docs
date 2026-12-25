	page	60,132
	assume	ds:data
data	segment	byte	public	'DATA'


; Generic Terminal (TTY)


; Terminal Emulation Functions
;
;            0   1   2   3   4   5   6   7   8   9   a   b   c   d   e   f
	db  00h,00h,00h,00h,00h,00h,00h,3Fh,3Eh,00h,3Dh,00h,00h,3Ch,00h,00h ;0
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h ;1
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h ;2
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h ;3
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h ;4
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h ;5
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h ;6
	db  00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h,00h ;7


; Key Pad Sequences
;
IDPGUP                  db	00h, 00h, 00h, 00h, 00h
IDPGDN                  db	00h, 00h, 00h, 00h, 00h
IDEND                   db	00h, 00h, 00h, 00h, 00h
IDHOME                  db	00h, 00h, 00h, 00h, 00h
IDLEFT                  db	00h, 00h, 00h, 00h, 00h
IDUP                    db	00h, 00h, 00h, 00h, 00h
IDRIGHT                 db	00h, 00h, 00h, 00h, 00h
IDDOWN                  db	00h, 00h, 00h, 00h, 00h
IDINSERT                db	00h, 00h, 00h, 00h, 00h
IDDELETE                db	7Fh, 00h, 00h, 00h, 00h

IDNUMERIC0              db	'0', 00h, 00h, 00h, 00h
IDNUMERIC1              db	'1', 00h, 00h, 00h, 00h
IDNUMERIC2              db	'2', 00h, 00h, 00h, 00h
IDNUMERIC3              db	'3', 00h, 00h, 00h, 00h
IDNUMERIC4              db	'4', 00h, 00h, 00h, 00h
IDNUMERIC5              db	'5', 00h, 00h, 00h, 00h
IDNUMERIC6              db	'6', 00h, 00h, 00h, 00h
IDNUMERIC7              db	'7', 00h, 00h, 00h, 00h
IDNUMERIC8              db	'8', 00h, 00h, 00h, 00h
IDNUMERIC9              db	'9', 00h, 00h, 00h, 00h
IDNUMERICSTAR           db	'*', 00h, 00h, 00h, 00h
IDNUMERICPLUS           db	'+', 00h, 00h, 00h, 00h
IDNUMERICCOMMA          db	',', 00h, 00h, 00h, 00h
IDNUMERICMINUS          db	'-', 00h, 00h, 00h, 00h
IDNUMERICDOT            db	'.', 00h, 00h, 00h, 00h
IDNUMERICDIVIDE         db	'/', 00h, 00h, 00h, 00h

IDF1                    db	00h, 00h, 00h, 00h, 00h
IDF2                    db	00h, 00h, 00h, 00h, 00h
IDF3                    db	00h, 00h, 00h, 00h, 00h
IDF4                    db	00h, 00h, 00h, 00h, 00h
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


; graphics character translation data (40H - 7FH)               ; mbbx 1.10...
;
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
        db      '_', 0

        db      '`', 0                  ; 60H
        db      'a', 0
        db      'b', 0
        db      'c', 0
        db      'd', 0
        db      'e', 0
        db      'f', 0
        db      'g', 0
        db      'h', 0
        db      'i', 0
        db      'j', 0
        db      'k', 0
        db      'l', 0
        db      'm', 0
        db      'n', 0
        db      'o', 0

        db      'p', 0                  ; 70H
        db      'q', 0
        db      'r', 0
        db      's', 0
        db      't', 0
        db      'u', 0
        db      'v', 0
        db      'w', 0
        db      'x', 0
        db      'y', 0
        db      'z', 0
        db      '{', 0
        db      '|', 0
        db      '}', 0
        db      '~', 0
        db      7FH, 0


data	ends
	end

