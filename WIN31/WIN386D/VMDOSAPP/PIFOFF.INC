;
; This include file defines the PIF file offsets of the various PIF
; values we are interested in
;
; SEE ALSO:
;	page 7-18 of TopView programmers manual
;
;    (C) Copyright MICROSOFT Corp. 1986-1990
;
;    ************* MICROSOFT CONFIDENTIAL ******************
;

PTITLELEN	equ	30			; Length of title field
PPATHLEN	equ	63			; Length of program name field
PATHMAX 	equ	64			; Length of Initial directory field
COMMAX		equ	64			; Length of parameter field
PIFEXTSIGSIZE	equ	16			; Length of extension signatures


PIFEXTHEADER	struc
extsig		db	PIFEXTSIGSIZE DUP(?)	; Extension siggnature
extnxthdrfloff	dw	?			; File offset of next header
extfileoffset	dw	?			; File offset of extension data
extsizebytes	dw	?			; size of extension data
PIFEXTHEADER	ends

LASTHEADERPTR	equ	0FFFFh

STDHDRSIG	equ	"MICROSOFT PIFEX",0
W386HDRSIG	equ	"WINDOWS 386 3.0",0

piffile struc
		db	2 DUP(?)		; Reserved
PTITLE		db	PTITLELEN DUP(?)	; Program name (caption)
MAXMEMWORD	dw	?			; Max memory
MINMEMWORD	dw	?			; Min memory
PPATHNAME	db	PPATHLEN DUP(?) 	; Program name (file name)
MSFLAGS 	db	?			; Microsoft behavior bits
		db	?			; Reserved
INITIALDIR	db	PATHMAX DUP(?)		; Initial directory
INITIALCOM	db	COMMAX DUP(?)		; Program parameters
SCREENTYPE	db	?			; We don't use this
SCREENPAGES	db	?			; Number of screen pages
INTVECLOW	db	?			; Low bound of INT vectors
INTVECHIGH	db	?			; high bound of INT vectors
ROWS		db	?			; We don't use this
COLUMNS 	db	?			; We don't use this
ROWOFFS 	db	?			; We don't use this
COLOFFS 	db	?			; We don't use this
SYSTEMMEM	dw	?			; System memory
SHAREDPROG	db	64 DUP(?)		; We don't use this
SHAREDDATA	db	64 DUP(?)		; We don't use this
BEHAVBYTE	db	?			; TopView behavior bits
SYSTEMFLAGS	db	?			; TopView behavior bits
;
; This is the end of the OLD PIF file format
; FOLLOWING STUFF IS NEW 3.00 PIF FILE INFO
;
stdpifext	db	(SIZE PIFEXTHEADER)
piffile ends


PIF386EXT	struc
pfW386maxmem	dw	?
pfW386minmem	dw	?
PfFPriority	dw	?			; Priority of VM when FOCUS
PfBPriority	dw	?			; Priority of VM when NOT focus
PfMaxEMMK	dw	?			; MAX EMM K available to VM
PfMinEMMK	dw	?			; MIN EMM K required for VM
PfMaxXmsK	dw	?			; MAX XMS K available to VM
PfMinXmsK	dw	?			; MIN XMS K required for VM
PfW386Flags	dd	?			; Yet even more behavior bits
PfW386Flags2	dd	?			; Yet even more behavior bits
;
; App specific HOT KEY
;
PfHotKeyScan	dw	?			; Scan code in lower byte
PfHotKeyShVal	dw	?			; Shift state
PfHotKeyShMsk	dw	?			; Mask for shift states interested in
PfHotKeyVal	db	?			; Enhanced flags
PfHotKeyPad	db	9 DUP (?)		; Pad PIF struc to 16 bytes
;
; WIN386 parameters
;
W386INITIALCOM	db	COMMAX DUP(?)		; WIN386 Program parameters
PIF386EXT	ends


INTVECWORD	equ word ptr INTVECLOW

WIN386SIGNATURE equ	"W386"

OLDPIFLEN	equ stdpifext			; length of OLD PIF file
NEWPIFLEN	equ (SIZE piffile)		; Min length of NEW PIF file

;
; Bits of PfW386Flags and PfW386Flags2
;
; See Statusfl.inc
;

;
; NOTE: The IBM TopView defines the length of PPATHNAME as 64, we support
;	one byte less than this, the last byte being MSFLAGS
;
