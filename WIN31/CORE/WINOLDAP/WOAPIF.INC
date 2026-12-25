;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1990. All Rights Reserved.        ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; defines constants realated to the handling of the PIF files.		     ;
;----------------------------------------------------------------------------;


PTITLELEN	equ	30			; Length of title field
PPATHLEN	equ	63			; Length of program name field
PATHMAX 	equ	64			; Length of Initial directory field
COMMAX		equ	64			; Length of parameter field
PIFEXTSIGSIZE	equ	16			; length of extention signatures

PIFEXTHEADER	struc
extsig		db	PIFEXTSIGSIZE DUP(?)	; Extension signature
extnxthdrfloff	dw	?			; File offset of next header
extfileoffset	dw	?			; File offset of extension data
extsizebytes	dw	?			; size of extension data
PIFEXTHEADER	ends

LASTHEADERPTR	equ	0FFFFh

STDHDRSIG	equ	"MICROSOFT PIFEX",0
W386HDRSIG	equ	"WINDOWS 386 3.0",0
W286HDRSIG	equ	"WINDOWS 286 3.0",0
W286HDRSIG31	equ	"WINDOWS 286 3.1",0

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

OLDPIFLEN	equ stdpifext			; length of OLD PIF file
NEWPIFLEN	equ (SIZE piffile)		; Min length of NEW PIF file


;
; Windows/286 PIF file extension
;
;
pif286Ext struc
    PfMaxXmsK	dw	?
    PfMinXmsK	dw	?
    PfW286Flags dw	?
pif286Ext ends

; Bits of PfW286Flags 

fALTTABdis286		equ	00001H
fALTESCdis286		equ	00002H
fALTPRTSCdis286 	equ	00004H
fPRTSCdis286		equ	00008H
fCTRLESCdis286		equ	00010H

fCOM3_286		equ	04000H
fCOM4_286		equ	08000H

INTVECWORD	equ word ptr INTVECLOW
PIFLEN		equ SIZE piffile		; length of a PIF file

;
; flags for pifBehavior combined with pifMsFlags
;
fScreen 	equ	10000000b
fForeground	equ	01000000b
f8087		equ	00100000b
fKeyboard	equ	00010000b
fNoGrab 	equ	00001000b
fNoSwitch	equ	00000100b
fGraphics	equ	00000010b
fResident	equ	00000001b

; define a flag which says grabber will not need to be loaded, based on
; above flags.

fNoGrabber	equ	00001100b	;fNoGrab + fNoSwitch

fCOM1		equ	10000000b
fCOM2		equ	01000000b
fDestroy	equ	00010000b

; flags for pifFlags
;
fParam		equ	01000000b
fSwap		equ	00100000b


; the hot key disabled flags

fNoAltTab	equ	00000001b
fNoAltEsc	equ	00000010b
fNoAltPrtSc	equ	00000100b
fNoPrtSc	equ	00001000b
fNoCtrlEsc	equ	00010000b
fNoAlt		equ	00000111b
fSwitchDisabled equ	00010011b
fNoSaveVid286	equ	00100000b
fCOM3		equ	01000000b
fCOM4		equ	10000000b

; flags for SysIniFlags

ASYNCSWITCHOK	equ	00000001b

