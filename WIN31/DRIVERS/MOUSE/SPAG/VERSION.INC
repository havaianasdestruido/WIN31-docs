;***************************************************************************
; VERSION.INC -- This include file defines the version number for the
; retail mouse driver, MOUSE.XXX, and for the Control Panel CPANEL.COM
;***************************************************************************

;
; E Q U A T E S
;

false		equ	0
true		equ	(not false)
CR		equ	13		; Carriage return
LF		equ	10		; Line feed

ifdef	V820
VMMouse		equ	true		; TRUE to add VM cursor support for
					;  Win 3.1
else	; NOT V820
VMMouse		equ	false		; TRUE to add VM cursor support for
					;  Win 3.1
endif	; NOT V820


;***************************************************************************
; Determine whether to create a .COM or .SYS version of the mouse.
;***************************************************************************

ifdef	COMFILE
comdrv		equ	true		; comdrv = true if T&SR program(.com)
else	; NOT COMFILE
comdrv		equ	false		; comdrv = true if T&SR program(.com)
endif	; NOT COMFILE

sysdrv		equ	not comdrv	; True if dos 2.0 device driver (.sys)


;***************************************************************************
; Determine whether any special drivers are to be built.
;***************************************************************************

ifdef	IBMDRIVER
IBM		equ	true		; True if IBM driver
else	; NOT IBMDRIVER
IBM		equ	false		; True if IBM driver
endif	; NOT IBMDRIVER

ifdef	HPDRIVER
HP		equ	true		; True if HP driver
else	; NOT HPDRIVER
HP		equ	false		; True if HP driver
endif	; NOT HPDRIVER


;***************************************************************************
; The following flags rarely change.
;***************************************************************************

AMSTRAD		equ	false		; Amstrad mouse support
Intl		equ     true		; Contains all languages

;***************************************************************************
;
; Error Checking
;
;***************************************************************************

if	IBM
.err	Currently no .COM, HiMem or EMM support for IBM version
endif	; IBM


;***************************************************************************
;
; Global assembly flags
;
;***************************************************************************

if1	; Pass 1 of the assembler	

ifdef 	DEBUG				; TELL world building DEBUG version
%out BUILDING DEBUG VERSION
endif	; DEBUG

ifdef	HISTORICAL			; Tell world Historical code added
%out Including Historical Support
endif	; HISTORICAL

if 	comdrv				; Tell world TSR version being built
%out Building TSR Version
else ;	sysdrv				; Tell world SYS version being built
%out Building Device Driver Version
endif;	sysdrv

if	IBM				; Tell world IBM PS/2 code added
%out Building IBM Version
endif;	IBM

if	HP				; Tell world HP code added
%out Building HP Version
endif;	HP

if	AMSTRAD				; Tell world Amstrad version
%out Building Amstrad version
endif	; AMSTRAD

if	Intl				; Tell world building international
%out Building International Version
endif	; Intl

endif	; Pass 1 of the assembler


;***************************************************************************
; Note: The actual Major, Minor, and Beta version number values have been
; moved to the include file versnums.inc, so that they can be included
; in both assembly files and C files.
;***************************************************************************

MajVerCharTens	equ	<(MajVersion / 10) + "0">
MajVerCharOnes	equ	<(MajVersion MOD 10) + "0">
MinVerCharTens	equ	<(MinVersion / 16) + "0">
MinVerCharOnes	equ	<(MinVersion MOD 16) + "0">

ifdef	BetaVersion
BetaVerCharTens	equ	<(BetaVersion / 10) + "0">
BetaVerCharOnes	equ	<(BetaVersion MOD 10) + "0">
endif	; BetaVersion


;
; M A C R O move to macros.inc later
;

DoVersion	macro			; Define version number

if	MajVerCharTens - "0"
		db	MajVerCharTens
endif	; MajVerCharTens - "0"

		db	MajVerCharOnes
		db	"."
		db	MinVerCharTens, MinVerCharOnes

IFDEF BetaVersion
		db	"."
		db	BetaVerCharTens, BetaVerCharOnes, " Beta"
ENDIF	; BetaVersion

;IF	Intl
;		db	"Z"
;ENDIF	; Intl

		db	CR, LF

		endm
