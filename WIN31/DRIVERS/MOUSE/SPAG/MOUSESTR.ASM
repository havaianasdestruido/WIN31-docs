	page	58,132
;-----------------------------------------------------------------------------
;
; M I C R O S O F T   M O U S E   D R I V E R   M E S S A G E S
; Copyright (C) Microsoft Corporation 1983-1992
; All Rights Reserved
;
; Message string seperated from main mouse driver by Marc Wilson, May 1986
; ErrIntrptChp1 & ErrIntrptChp2 replace ErrIntrptChip by S. Shaiman, July 1986
; Internationalize Message System by Steve Shaiman, November 1986
; IBM messages by Steve Shaiman, February 1987
; HP messages by Fred Williams/Steve Shaiman, February 1987
; New sign on Copyright message added by Ben Hsu, April, 1987
; Version macros added by Marc Pawliger, June, 1988
; ErrIntrptChp1 renamed ErrIntrptMiss (missing jumper) N. Williams  11/22/88
; ErrIntrptfhp2 renamed ErrIntrptMult (multiple jumpers) N. Williams 11/22/88
; ErrIntrptBus deleted, use ErrIntrptMiss		  N. Williams 11/22/88
;-----------------------------------------------------------------------------

;
; I N C L U D E S
;
	include	versnums.inc		; Actual version numbers
	include	version.inc		; Version macros and conditional
					; assembly flags.

MOUSE	group	entry, data, code

entry	segment byte public 'ENTRY'
entry	ends

data	segment word public 'DATA'
data	ends

code	segment byte public 'CODE'
code	ends


code segment byte public 'CODE'

;
; E Q U A T E S
;

NUM_LANGS	EQU	9		; Number of languages
NUM_CURVES	EQU	4		; Number of ballistic curves
MAX_NAME_LEN	EQU	16		; Length of ballistic curve names
; Code is dependent on MAX_NAME_LEN being 16 in length
.errnz	(MAX_NAME_LEN - 16)

;
; P U B L I C S
;

	public	CurveNames		; Ballistic curve names

IF	IBM

;
; E Q U A T E S
;

; Message Table Offsets

OffStartMsg		equ	0	; Copywrite message
					; Warning!! This MUST be 0
OffErrDOS		equ	2	; DOS 3.0 missing error message
OffErrIntern		equ	4	; Internal error message
OffErrNotFnd		equ	6	; Mouse not attached message
OffEndMsg		equ	8	; Mouse installed message
OffErrInstalled		equ	10	; Mouse already installed message

;
; P U B L I C S
;

	public	LanguageTable, OffErrDOS, OffErrIntern, OffErrNotFnd
	public	OffEndMsg, OffErrInstalled, OffStartMsg

ifdef	Arabic
	public	OffMsgAdos
endif	; Arabic


;
; V A R I A B L E S
;

LanguageTable	dw	offset	MOUSE:MessageTable	; Table of offsets into the

; English Message Table

MessageTable	dw	offset	MOUSE:StartMsg	; Copywrite message
		dw	offset	MOUSE:ErrDOS		; DOS 3.0 missing error msg
		dw	offset	MOUSE:ErrIntern	; Internal error message
		dw	offset	MOUSE:ErrNotFnd	; Mouse not attached message
		dw	offset	MOUSE:EndMsg		; Mouse installed message
		dw	offset	MOUSE:ErrInstalled	; Mouse already installed msg

; Error messages

ErrDOS	 	db  "Mouse driver needs DOS 3.0 or higher", CR, LF, "$"

ErrIntern	db  "Internal Error 1", CR, LF, "$"

ErrNotFnd	db  "Mouse is not attached", CR, LF, "$"

; No errors messages

StartMsg	db  "The IBM Personal System/2 Mouse Program", CR, LF
		db  "(C) Copyright International Business Machines Corp. 1987", CR, LF
		db  "(C) Copyright Microsoft Corp. 1983-1992", CR, LF, "$"
EndMsg		db  "Mouse driver installed successfully", CR, LF, "$"

; Error messages:

ErrInstalled	db  "Mouse driver was previously installed", CR, LF, "$"

ELSE	; NOT IBM

;
; E Q U A T E S
;
; Message Table Offsets
;

OffStartMsg		equ	0	; Copywrite message
					; Warning!! This MUST be 0
OffErrParm		equ	2	; Invalid parameter
OffErrIntern		equ	4	; Internal error message
OffErrNotFnd		equ	6	; Mouse not attached message
OffErrIntrptMiss	equ	8	; Interrupt jumper missing
OffErrIntrptMult	equ	10	; Multiple interrupt jumpers
OffEndMsxMsg		equ	12	; MSX Mouse driver installed
OffEndMsg		equ	14	; Mouse driver installed
OffSwtMsg		equ	16	; Switches passed to driver
OffMsgEnabled		equ	18	; Existing driver enabled
OffMsgRemoved		equ	20	; Driver removed from memory
OffMsgDisabled		equ	22	; Driver disabled
OffErrRemoved		equ	24	; Driver not installed
OffErrChgPort		equ	26	; Cannot change port
OffErrInstalled		equ	28	; Driver already installed
OffMsgCntlNoDsbl	equ	30	; Control Panel is active
OffMsgMenuNoDsbl	equ	32	; Mouse Menu is active

ifdef	V820
OffMsgNotSupported	equ	34	; /E and /U not supported, mouse installed
OffErrInDosBox		equ	36	; Attempting to load in a DOS box
endif	; V820

ifdef	Arabic
OffMsgAdos		equ	38
endif	; Arabic

;
; P U B L I C S
;

	public	LanguageTable, OffErrParm, OffErrIntern, OffErrNotFnd
	public	OffErrIntrptMiss, OffErrIntrptMult
	public	OffEndMsxMsg, OffEndMsg, OffSwtMsg, OffMsgEnabled
	public	OffMsgRemoved, OffMsgDisabled, OffErrRemoved, OffErrChgPort
	public	OffErrInstalled, OffMsgCntlNoDsbl, OffMsgMenuNoDsbl
	public	OffStartMsg

ifdef	V820
	public	OffMsgNotSupported, OffErrInDosBox
endif	; V820

ifdef	Arabic
	public	OffMsgAdos
endif	; Arabic

;
; V A R I A B L E S
;

;	Tables of message offsets for each language

LanguageTable	dw	offset	MOUSE:MessageTable	; English

IF	Intl
		dw	offset	MOUSE:FMessageTable	; French 
		dw	offset	MOUSE:NlMessageTable	; Dutch (Netherlands)
		dw	offset	MOUSE:DMessageTable	; German (Deutch)
		dw	offset	MOUSE:SMessageTable	; Swedish
		dw	offset	MOUSE:SFMessageTable	; Finnish
		dw	offset	MOUSE:EMessageTable	; Spanish (Espanol)
		dw	offset	MOUSE:PMessageTable	; Portugeese
		dw	offset	MOUSE:IMessageTable	; Italian
ENDIF	; Intl

;
; V A R I A B L E S
;

; English Message Table

MessageTable	dw	offset	MOUSE:StartMsg	; Copywrite message
		dw	offset	MOUSE:ErrParm		; Invalid parameter
		dw	offset	MOUSE:ErrIntern	; Internal error 1
		dw	offset	MOUSE:ErrNotFnd	; Mouse not found
		dw	offset	MOUSE:ErrIntrptMiss	; Interrupt jumper missing
		dw	offset	MOUSE:ErrIntrptMult	; Multiple interrupt jumpers
		dw	offset	MOUSE:EndMsxMsg	; MSX Mouse driver installed
		dw	offset	MOUSE:EndMsg		; Mouse driver installed
		dw	offset	MOUSE:SwtMsg		; Switches passed to driver
		dw	offset	MOUSE:MsgEnabled	; Existing driver enabled
		dw	offset	MOUSE:MsgRemoved	; Driver removed from memory
		dw	offset	MOUSE:MsgDisabled	; Driver disabled
		dw	offset	MOUSE:ErrRemoved	; Driver not installed
		dw	offset	MOUSE:ErrChgPort	; Cannot change port
		dw	offset	MOUSE:ErrInstalled	; Driver already installed
		dw	offset	MOUSE:MsgCntlNoDsbl	; Control Panel is active
		dw	offset	MOUSE:MsgMenuNoDsbl	; Mouse Menu is active
ifdef	V820
		dw	offset	MOUSE:MsgNotSupported	; Param not supported, mouse installed
		dw	offset	MOUSE:ErrInDosBox	; Cannot load in a DOS box
endif	; V820
ifdef	Arabic
		dw	offset	MOUSE:MsgAdos
endif	; Arabic

IF	Intl
; French Message Table

FMessageTable	dw	offset	MOUSE:FStartMsg	; Copywrite message
		dw	offset	MOUSE:FErrParm	; Invalid parameter
		dw	offset	MOUSE:FErrIntern	; Internal error 1
		dw	offset	MOUSE:FErrNotFnd	; Mouse not found
		dw	offset	MOUSE:FErrIntrptMiss	; Interrupt jumper missing
		dw	offset	MOUSE:FErrIntrptMult	; Multiple interrupt jumpers
		dw	offset	MOUSE:FEndMsxMsg	; MSX Mouse driver installed
		dw	offset	MOUSE:FEndMsg		; Mouse driver installed
		dw	offset	MOUSE:FSwtMsg		; Switches passed to driver
		dw	offset	MOUSE:FMsgEnabled	; Existing driver enabled
		dw	offset	MOUSE:FMsgRemoved	; Driver removed from memory
		dw	offset	MOUSE:FMsgDisabled	; Driver disabled
		dw	offset	MOUSE:FErrRemoved	; Driver not installed
		dw	offset	MOUSE:FErrChgPort	; Cannot change port
		dw	offset	MOUSE:FErrInstalled	; Driver already installed
		dw	offset	MOUSE:FMsgCntlNoDsbl	; Control Panel is active
		dw	offset	MOUSE:FMsgMenuNoDsbl	; Mouse Menu is active
ifdef	V820
		dw	offset	MOUSE:FMsgNotSupported	; Param not supported, mouse installed
		dw	offset	MOUSE:FErrInDosBox	; Cannot load in a DOS box
endif	; V820
ifdef	Arabic
		dw	offset	MOUSE:FMsgAdos
endif	; Arabic

; Dutch Message Table

NlMessageTable	dw	offset	MOUSE:NlStartMsg	; Copywrite message
		dw	offset	MOUSE:NlErrParm	; Invalid parameter
		dw	offset	MOUSE:NlErrIntern	; Internal error 1
		dw	offset	MOUSE:NlErrNotFnd	; Mouse not found
		dw	offset	MOUSE:NlErrIntrptMiss	; Interrupt jumper missing
		dw	offset	MOUSE:NlErrIntrptMult	; Multiple interrupt jumpers
		dw	offset	MOUSE:NlEndMsxMsg	; MSX Mouse driver installed
		dw	offset	MOUSE:NlEndMsg	; Mouse driver installed
		dw	offset	MOUSE:NlSwtMsg	; Switches passed to driver
		dw	offset	MOUSE:NlMsgEnabled	; Existing driver enabled
		dw	offset	MOUSE:NlMsgRemoved	; Driver removed from memory
		dw	offset	MOUSE:NlMsgDisabled	; Driver disabled
		dw	offset	MOUSE:NlErrRemoved	; Driver not installed
		dw	offset	MOUSE:NlErrChgPort	; Cannot change port
		dw	offset	MOUSE:NlErrInstalled	; Driver already installed
		dw	offset	MOUSE:NlMsgCntlNoDsbl	; Control Panel is active
		dw	offset	MOUSE:NlMsgMenuNoDsbl	; Mouse Menu is active
ifdef	V820
		dw	offset	MOUSE:NlMsgNotSupported	; Param not supported, mouse installed
		dw	offset	MOUSE:NlErrInDosBox	; Cannot load in a DOS box
endif	; V820
ifdef	Arabic
		dw	offset	MOUSE:NlMsgAdos
endif	; Arabic

; German Message Table

DMessageTable	dw	offset	MOUSE:DStartMsg	; Copywrite message
		dw	offset	MOUSE:DErrParm	; Invalid parameter
		dw	offset	MOUSE:DErrIntern	; Internal error 1
		dw	offset	MOUSE:DErrNotFnd	; Mouse not found
		dw	offset	MOUSE:DErrIntrptMiss	; Interrupt jumper missing
		dw	offset	MOUSE:DErrIntrptMult	; Multiple interrupt jumpers
		dw	offset	MOUSE:DEndMsxMsg	; MSX Mouse driver installed
		dw	offset	MOUSE:DEndMsg		; Mouse driver installed
		dw	offset	MOUSE:DSwtMsg		; Switches passed to driver
		dw	offset	MOUSE:DMsgEnabled	; Existing driver enabled
		dw	offset	MOUSE:DMsgRemoved	; Driver removed from memory
		dw	offset	MOUSE:DMsgDisabled	; Driver disabled
		dw	offset	MOUSE:DErrRemoved	; Driver not installed
		dw	offset	MOUSE:DErrChgPort	; Cannot change port
		dw	offset	MOUSE:DErrInstalled	; Driver already installed
		dw	offset	MOUSE:DMsgCntlNoDsbl	; Control Panel is active
		dw	offset	MOUSE:DMsgMenuNoDsbl	; Mouse Menu is active
ifdef	V820
		dw	offset	MOUSE:DMsgNotSupported	; Param not supported, mouse installed
		dw	offset	MOUSE:DErrInDosBox	; Cannot load in a DOS box
endif	; V820
ifdef	Arabic
		dw	offset	MOUSE:DMsgAdos
endif	; Arabic

; Swedish Message Table

SMessageTable	dw	offset	MOUSE:SStartMsg	; Copywrite message
		dw	offset	MOUSE:SErrParm	; Invalid parameter
		dw	offset	MOUSE:SErrIntern	; Internal error 1
		dw	offset	MOUSE:SErrNotFnd	; Mouse not found
		dw	offset	MOUSE:SErrIntrptMiss	; Interrupt jumper missing
		dw	offset	MOUSE:SErrIntrptMult	; Multiple interrupt jumpers
		dw	offset	MOUSE:SEndMsxMsg	; MSX Mouse driver installed
		dw	offset	MOUSE:SEndMsg		; Mouse driver installed
		dw	offset	MOUSE:SSwtMsg		; Switches passed to driver
		dw	offset	MOUSE:SMsgEnabled	; Existing driver enabled
		dw	offset	MOUSE:SMsgRemoved	; Driver removed from memory
		dw	offset	MOUSE:SMsgDisabled	; Driver disabled
		dw	offset	MOUSE:SErrRemoved	; Driver not installed
		dw	offset	MOUSE:SErrChgPort	; Cannot change port
		dw	offset	MOUSE:SErrInstalled	; Driver already installed
		dw	offset	MOUSE:SMsgCntlNoDsbl	; Control Panel is active
		dw	offset	MOUSE:SMsgMenuNoDsbl	; Mouse Menu is active
ifdef	V820
		dw	offset	MOUSE:SMsgNotSupported	; Param not supported, mouse installed
		dw	offset	MOUSE:SErrInDosBox	; Cannot load in a DOS box
endif	; V820
ifdef	Arabic
		dw	offset	MOUSE:SMsgAdos
endif	; Arabic

; Finnish Message Table

SFMessageTable	dw	offset	MOUSE:SFStartMsg	; Copywrite message
		dw	offset	MOUSE:SFErrParm	; Invalid parameter
		dw	offset	MOUSE:SFErrIntern	; Internal error 1
		dw	offset	MOUSE:SFErrNotFnd	; Mouse not found
		dw	offset	MOUSE:SFErrIntrptMiss	; Interrupt jumper missing
		dw	offset	MOUSE:SFErrIntrptMult	; Multiple interrupt jumpers
		dw	offset	MOUSE:SFEndMsxMsg	; MSX Mouse driver installed
		dw	offset	MOUSE:SFEndMsg	; Mouse driver installed
		dw	offset	MOUSE:SFSwtMsg	; Switches passed to driver
		dw	offset	MOUSE:SFMsgEnabled	; Existing driver enabled
		dw	offset	MOUSE:SFMsgRemoved	; Driver removed from memory
		dw	offset	MOUSE:SFMsgDisabled	; Driver disabled
		dw	offset	MOUSE:SFErrRemoved	; Driver not installed
		dw	offset	MOUSE:SFErrChgPort	; Cannot change port
		dw	offset	MOUSE:SFErrInstalled	; Driver already installed
		dw	offset	MOUSE:SFMsgCntlNoDsbl	; Control Panel is active
		dw	offset	MOUSE:SFMsgMenuNoDsbl	; Mouse Menu is active
ifdef	V820
		dw	offset	MOUSE:SFMsgNotSupported	; Param not supported, mouse installed
		dw	offset	MOUSE:SFErrInDosBox	; Cannot load in a DOS box
endif	; V820
ifdef	Arabic
		dw	offset	MOUSE:SFMsgAdos
endif	; Arabic

; Spanish Message Table

EMessageTable	dw	offset	MOUSE:EStartMsg	; Copywrite message
		dw	offset	MOUSE:EErrParm	; Invalid parameter
		dw	offset	MOUSE:EErrIntern	; Internal error 1
		dw	offset	MOUSE:EErrNotFnd	; Mouse not found
		dw	offset	MOUSE:EErrIntrptMiss	; Interrupt jumper missing
		dw	offset	MOUSE:EErrIntrptMult	; Multiple interrupt jumpers
		dw	offset	MOUSE:EEndMsxMsg	; MSX Mouse driver installed
		dw	offset	MOUSE:EEndMsg		; Mouse driver installed
		dw	offset	MOUSE:ESwtMsg		; Switches passed to driver
		dw	offset	MOUSE:EMsgEnabled	; Existing driver enabled
		dw	offset	MOUSE:EMsgRemoved	; Driver removed from memory
		dw	offset	MOUSE:EMsgDisabled	; Driver disabled
		dw	offset	MOUSE:EErrRemoved	; Driver not installed
		dw	offset	MOUSE:EErrChgPort	; Cannot change port
		dw	offset	MOUSE:EErrInstalled	; Driver already installed
		dw	offset	MOUSE:EMsgCntlNoDsbl	; Control Panel is active
		dw	offset	MOUSE:EMsgMenuNoDsbl	; Mouse Menu is active
ifdef	V820
		dw	offset	MOUSE:EMsgNotSupported	; Param not supported, mouse installed
		dw	offset	MOUSE:EErrInDosBox	; Cannot load in a DOS box
endif	; V820
ifdef	Arabic
		dw	offset	MOUSE:EMsgAdos
endif	; Arabic

; Portugeese Message Table

PMessageTable	dw	offset	MOUSE:PStartMsg	; Copywrite message
		dw	offset	MOUSE:PErrParm	; Invalid parameter
		dw	offset	MOUSE:PErrIntern	; Internal error 1
		dw	offset	MOUSE:PErrNotFnd	; Mouse not found
		dw	offset	MOUSE:PErrIntrptMiss	; Interrupt jumper missing
		dw	offset	MOUSE:PErrIntrptMult	; Multiple interrupt jumpers
		dw	offset	MOUSE:PEndMsxMsg	; MSX Mouse driver installed
		dw	offset	MOUSE:PEndMsg		; Mouse driver installed
		dw	offset	MOUSE:PSwtMsg		; Switches passed to driver
		dw	offset	MOUSE:PMsgEnabled	; Existing driver enabled
		dw	offset	MOUSE:PMsgRemoved	; Driver removed from memory
		dw	offset	MOUSE:PMsgDisabled	; Driver disabled
		dw	offset	MOUSE:PErrRemoved	; Driver not installed
		dw	offset	MOUSE:PErrChgPort	; Cannot change port
		dw	offset	MOUSE:PErrInstalled	; Driver already installed
		dw	offset	MOUSE:PMsgCntlNoDsbl	; Control Panel is active
		dw	offset	MOUSE:PMsgMenuNoDsbl	; Mouse Menu is active
ifdef	V820
		dw	offset	MOUSE:PMsgNotSupported	; Param not supported, mouse installed
		dw	offset	MOUSE:PErrInDosBox	; Cannot load in a DOS box
endif	; V820
ifdef	Arabic
		dw	offset	MOUSE:PMsgAdos
endif	; Arabic

; Italian Message Table

IMessageTable	dw	offset	MOUSE:IStartMsg	; Copywrite message
		dw	offset	MOUSE:IErrParm	; Invalid parameter
		dw	offset	MOUSE:IErrIntern	; Internal error 1
		dw	offset	MOUSE:IErrNotFnd	; Mouse not found
		dw	offset	MOUSE:IErrIntrptMiss	; Interrupt jumper missing
		dw	offset	MOUSE:IErrIntrptMult	; Multiple interrupt jumpers
		dw	offset	MOUSE:IEndMsxMsg	; MSX Mouse driver installed
		dw	offset	MOUSE:IEndMsg		; Mouse driver installed
		dw	offset	MOUSE:ISwtMsg		; Switches passed to driver
		dw	offset	MOUSE:IMsgEnabled	; Existing driver enabled
		dw	offset	MOUSE:IMsgRemoved	; Driver removed from memory
		dw	offset	MOUSE:IMsgDisabled	; Driver disabled
		dw	offset	MOUSE:IErrRemoved	; Driver not installed
		dw	offset	MOUSE:IErrChgPort	; Cannot change port
		dw	offset	MOUSE:IErrInstalled	; Driver already installed
		dw	offset	MOUSE:IMsgCntlNoDsbl	; Control Panel is active
		dw	offset	MOUSE:IMsgMenuNoDsbl	; Mouse Menu is active
ifdef	V820
		dw	offset	MOUSE:IMsgNotSupported	; Param not supported, mouse installed
		dw	offset	MOUSE:IErrInDosBox	; Cannot load in a DOS box
endif	; V820
ifdef	Arabic
		dw	offset	MOUSE:IMsgAdos
endif	; Arabic
ENDIF	; Intl

IF	HP

StartMsg	db  "Hewlett-Packard Vectra HP-HIL Graphic Input Device Driver Version "
		DoVersion
		db  "Copyright (C) Hewlett-Packard Co. 1987", CR, LF
		db  "Copyright (C) Microsoft Corp. 1983-1992", CR, LF, "$"

IF	Intl

FStartMsg	db  "Hewlett-Packard Vectra HP-HIL Graphic Input Device Driver Version "
		DoVersion
		db  "Copyright (C) Hewlett-Packard Co. 1987", CR, LF
		db  "Copyright (C) Microsoft Corp. 1983-1992", CR, LF, "$"

NlStartMsg	db  "Hewlett-Packard Vectra HP-HIL Graphic Input Device Driver Version "
		DoVersion
		db  "Copyright (C) Hewlett-Packard Co. 1987", CR, LF
		db  "Copyright (C) Microsoft Corp. 1983-1992", CR, LF, "$"

DStartMsg	db  "Hewlett-Packard Vectra HP-HIL Graphic Input Device Driver Version "
		DoVersion
		db  "Copyright (C) Hewlett-Packard Co. 1987", CR, LF
		db  "Copyright (C) Microsoft Corp. 1983-1992", CR, LF, "$"

SStartMsg	db  "Hewlett-Packard Vectra HP-HIL Graphic Input Device Driver Version "
		DoVersion
		db  "Copyright (C) Hewlett-Packard Co. 1987", CR, LF
		db  "Copyright (C) Microsoft Corp. 1983-1992", CR, LF, "$"

SFStartMsg	db  "Hewlett-Packard Vectra HP-HIL Graphic Input Device Driver Version "
		DoVersion
		db  "Copyright (C) Hewlett-Packard Co. 1987", CR, LF
		db  "Copyright (C) Microsoft Corp. 1983-1992", CR, LF, "$"

EStartMsg	db  "Hewlett-Packard Vectra HP-HIL Graphic Input Device Driver Version "
		DoVersion
		db  "Copyright (C) Hewlett-Packard Co. 1987", CR, LF
		db  "Copyright (C) Microsoft Corp. 1983-1992", CR, LF, "$"

PStartMsg	db  "Hewlett-Packard Vectra HP-HIL Graphic Input Device Driver Version "
		DoVersion
		db  "Copyright (C) Hewlett-Packard Co. 1987", CR, LF
		db  "Copyright (C) Microsoft Corp. 1983-1992", CR, LF, "$"

IStartMsg	db  "Hewlett-Packard Vectra HP-HIL Graphic Input Device Driver Version "
		DoVersion
		db  "Copyright (C) Hewlett-Packard Co. 1987", CR, LF
		db  "Copyright (C) Microsoft Corp. 1983-1992", CR, LF, "$"
ENDIF	; Intl

; Error messages

ErrParm 	db  "Invalid parameter", CR, LF, "$"
FErrParm	db  "Paramätre invalide", CR, LF, "$"
NlErrParm 	db  "Ongeldige parameter", CR, LF, "$"
DErrParm 	db  "UngÅltiger Parameter", CR, LF, "$"
SErrParm 	db  "Ogiltig parameter", CR, LF, "$"
SFErrParm	db  "Virheellinen parametri", CR, LF, "$"
EErrParm 	db  "Par†metro no v†lido", CR, LF, "$"
PErrParm 	db  "ParÉmetro inv†lido", CR, LF, "$"
IErrParm 	db  "Parametro non valido", CR, LF, "$"

ErrIntern	db  "Driver not installed -- Internal Error 1", CR, LF, "$"
FErrIntern	db  "Gestionnaire non installÇ -- erreur interne 1", CR, LF, "$"
NlErrIntern	db  "Besturingsprogramma niet geãnstalleerd -- Interne fout 1", CR, LF, "$"
DErrIntern	db  "Treiber nicht installiert -- Interner Fehler 1", CR, LF, "$"
SErrIntern	db  "Drivrutinen ej installerad -- Internt fel 1", CR, LF, "$"
SFErrIntern	db  "Ohjainta ei ole asennettu -- SisÑinen virhe 1", CR, LF, "$"
EErrIntern	db  "Controlador no instalado -- Error interno 1", CR, LF, "$"
PErrIntern	db  "Controlador nao instalado -- Erro interno 1", CR, LF, "$"
IErrIntern	db  "Driver non installato -- Errore interno 1", CR, LF, "$"

ErrNotFnd	db  "Driver not installed -- Mouse not found", CR, LF, "$"

FErrNotFnd	db  "Gestionnaire non installÇ -- souris introuvable", CR, LF, "$"
NlErrNotFnd	db  "Besturingsprogramma niet geãnstalleerd -- Muis niet gevonden", CR, LF, "$"
DErrNotFnd	db  "Treiber nicht installiert -- Kann Maus nicht finden", CR, LF, "$"
SErrNotFnd	db  "Drivrutinen ej installerad -- Musen kunde ej hittas", CR, LF, "$"
SFErrNotFnd	db  "Ohjainta ei ole asennettu -- HiirtÑ ei lîydy", CR, LF, "$"
EErrNotFnd	db  "Controlador no instalado -- El Mouse no se encuentra", CR, LF, "$"
PErrNotFnd	db  "Controlador nao instalado -- Mouse nao encontrado", CR, LF, "$"
IErrNotFnd	db  "Driver non installato -- Mouse non trovato", CR, LF, "$"

ErrIntrptMiss	db  "Driver not installed -- interrupt jumper missing", CR, LF, "$"
FErrIntrptMiss	db  "Gestionnaire non installÇ -- cavalier", CR, LF
		db  "d'interruption introuvable", CR, LF, "$"
NlErrIntrptMiss	db  "Besturingsprogramma niet geãnstalleerd -- Onderbrekingsspringer niet aanwezig", CR, LF, "$"
DErrIntrptMiss	db  "Treiber nicht installiert -- Interrupt-Jumper nicht gefunden", CR, LF, "$"
SErrIntrptMiss	db  "Drivrutinen ej installerad -- avbrottsbygel finns inte", CR, LF, "$"
SFErrIntrptMiss	db  "Ohjainta ei ole asennettu -- keskeytyksen kytkin puuttuu", CR, LF, "$"
EErrIntrptMiss	db  "Controlador no instalado -- El puente de interrupci¢n no se encuentra ", CR, LF, "$"
PErrIntrptMiss	db  "Controlador nao instalado -- conector de interrupáao nao encontrado", CR, LF, "$"
IErrIntrptMiss	db  "Driver non installato -- ponticello di interrupt mancante", CR, LF, "$"

ErrIntrptMult	db  "Driver not installed -- multiple interrupt jumpers found", CR, LF, "$"
FErrIntrptMult	db  "Gestionnaire non installÇ -- plusieurs cavaliers", CR, LF
		db  "d'interruption prÇsents", CR, LF, "$"
NlErrIntrptMult	db  "Besturingsprogramma niet geãnstalleerd -- Meerdere", CR, LF
		db  "onderbrekingsspringers gevonden", CR, LF, "$"
DErrIntrptMult	db  "Treiber nicht installiert -- Mehrere", CR, LF
		db  "Interrupt-Jumper gefunden", CR, LF, "$"
SErrIntrptMult	db  "Drivrutinen ej installerad -- multipla avbrottsbyglar", CR, LF, "$"
SFErrIntrptMult	db  "Ohjainta ei asennettu -- useita keskeytyssignaaleja lîydetty", CR, LF, "$"
EErrIntrptMult	db  "Controlador no instalado -- Se encontraron varios puentes de interrupci¢n", CR, LF, "$"
PErrIntrptMult	db  "Controlador nao instalado -- m£ltiplos conectores de interrupáao encontrados", CR, LF, "$"
IErrIntrptMult	db  "Driver non installato -- esiste pió di un ponticello di interrupt", CR, LF, "$"

; No errors messages

EndMsxMsg	db  "$"
FEndMsxMsg	db  "$"
NlEndMsxMsg	db  "$"
DEndMsxMsg	db  "$"
SEndMsxMsg	db  "$"
SFEndMsxMsg	db  "$"
EEndMsxMsg	db  "$"
PEndMsxMsg	db  "$"
IEndMsxMsg	db  "$"

EndMsg		db  "Installing Device Driver", CR, LF, "$"
FEndMsg 	db  "Installation du gestionnaire", CR, LF, "$"
NlEndMsg	db  "Besturingsprogramma wordt geãnstalleerd", CR, LF, "$"
DEndMsg 	db  "GerÑtetreiber wird installiert", CR, LF, "$"
SEndmsg 	db  "Drivrutinen installeras", CR, LF, "$"
SFEndMsg	db  "Laiteohjaimen asentaminen", CR, LF, "$"
EEndMsg 	db  "Instalando el controlador del dispositivo", CR, LF, "$"
PEndMsg 	db  "Instalando Controlador de Dispositivo", CR, LF, "$"
IEndMsg 	db  "Installazione del driver in corso ", CR, LF, "$"

SwtMsg		db  "Switch values passed to existing driver", CR, LF, "$"
FSwtMsg 	db  "Paramätres transmis au gestionnaire existant", CR, LF, "$"

NlSwtMsg	db  "Schakelwaarden doorgegeven naar bestaand besturingsprogramma", CR, LF, "$"
DSwtMsg 	db  "Parameterwerte an vorhandenen Treiber weitergeleitet", CR, LF, "$"
SSwtMsg 	db  "ParametervÑrden flyttade till existerande drivrutin", CR, LF, "$"
SFSwtMsg	db  "Parametriarvot siirretty olemassaolevaan ohjaimeen", CR, LF, "$"
ESwtMsg		db  "Par†metros transferidos al controlador en uso", CR, LF, "$"
PSwtMsg		db  "Definiáoes passadas para o controlador existente", CR, LF, "$"
ISwtMsg		db  "Parametri trasferiti al driver esistente", CR, LF, "$"

MsgEnabled	db  "Existing driver enabled", CR, LF, "$"
FMsgEnabled	db  "Le gestionnaire existant est activÇ", CR, LF, "$"
NlMsgEnabled	db  "Bestaand besturingsprogramma geactiveerd", CR, LF, "$"
DMsgEnabled	db  "Vorhandener Treiber aktiviert", CR, LF, "$"
SMsgEnabled	db  "Existerande drivrutin aktiverad", CR, LF, "$"
SFMsgEnabled	db  "Olemassaoleva ohjain tehty toimivaksi", CR, LF, "$"
EMsgEnabled	db  "El controlador en uso est† activado", CR, LF, "$"
PMsgEnabled	db  "Controlador existente ativado", CR, LF, "$"
IMsgEnabled	db  "Driver esistente attivato", CR, LF, "$"

MsgRemoved	db  "Existing driver removed from memory", CR, LF, "$"
FMsgRemoved	db  "Le gestionnaire existant est supprimÇ de la mÇmoire", CR, LF, "$"
NlMsgRemoved	db  "Bestaand besturingsprogramma uit geheugen verwijderd", CR, LF, "$"
DMsgRemoved	db  "Vorhandener Treiber nicht mehr im Speicher", CR, LF, "$"
SMsgRemoved	db  "Existerande drivrutin avlÑgsnad frÜn minnet", CR, LF, "$"
SFMsgRemoved	db  "Olemassaoleva ohjain poistettu muistista", CR, LF, "$"
EMsgRemoved	db  "El controlador en uso fuÇ retirado de la memoria", CR, LF, "$"
PMsgRemoved	db  "Controlador existente retirado da mem¢ria", CR, LF, "$"
IMsgRemoved	db  "Driver esistente rimosso dalla memoria", CR, LF, "$"

ifdef	Arabic
   ifdef   Hebrew
MsgDisabled	db  "The Hebrew Mouse driver cannot be removed from memory",13,10
   else    ; NOT Hebrew
MsgDisabled	db  "The Arabic Mouse driver cannot be removed from memory",13,10
   endif   ; NOT Hebrew
		db  "Existing Mouse driver disabled",13,10,"$"
else	; NOT Arabic
MsgDisabled	db  "Existing driver disabled", CR, LF, "$"
endif	; NOT Arabic

FMsgDisabled	db  "Le gestionnaire existant est dÇsactivÇ", CR, LF, "$"
NlMsgDisabled	db  "Bestaand besturingsprogramma inactief", CR, LF, "$"
DMsgDisabled	db  "Vorhandener Treiber nicht funktionsfÑhig", CR, LF, "$"
SMsgDisabled	db  "Existerande drivrutin inaktiverad", CR, LF, "$"
SFMsgDisabled	db  "Olemassoleva ohjain tehty toimintakyvyttîmÑksi", CR, LF, "$"
EMsgDisabled	db  "El controlador en uso est† desactivado", CR, LF, "$"
PMsgDisabled	db  "Controlador existente desativado", CR, LF, "$"
IMsgDisabled	db  "Driver esistente disattivato", CR, LF, "$"

; Error messages:

ErrRemoved	db  "Driver not installed", CR, LF, "$"
FErrRemoved	db  "Le gestionnaire n'est pas installÇ", CR, LF, "$"
NlErrRemoved	db  "Besturingsprogramma niet geãnstalleerd", CR, LF, "$"
DErrRemoved	db  "Treiber nicht installiert", CR, LF, "$"
SErrRemoved	db  "Drivrutinen ej installerad", CR, LF, "$"
SFErrRemoved	db  "Ohjainta ei ole asennettu", CR, LF, "$"
EErrRemoved	db  "Controlador no instalado", CR, LF, "$"
PErrRemoved	db  "Controlador nao instalado", CR, LF, "$"
IErrRemoved	db  "Driver non installato", CR, LF, "$"

ErrChgPort	db  "Driver installed, cannot change port (/i, /z, /c and /b invalid)", CR, LF, "$"
FErrChgPort	db  "Le gestionnaire est installÇ, impossible de changer de port", CR, LF
		db  "(/i, /z, /c et /b invalides)", CR, LF, "$"
NlErrChgPort	db  "Besturingsprogramma geãnstalleerd, verandering van poort niet mogelijk", CR, LF
		db  "(/i, /z, /c en /b ongeldig)", CR, LF, "$"
DErrChgPort	db  "Treiber installiert, Anschlu· kann nicht gewechselt werden (/i, /z, /c und /b ungÅltig)", CR, LF, "$"
SErrChgPort	db  "Drivrutinen installerad, kan inte byta port (/i, /z, /c och /b ogiltiga)", CR, LF, "$"
SFErrChgPort	db  "Ohjain asennettu, porttia ei voi vaihtaa (virheellinen /i, /z, /c ja /b)", CR, LF, "$"
EErrChgPort	db  "Controlador instalado, no se puede cambiar el puerto (/i, /z, /c y /b no v†lidos)", CR, LF, "$"
PErrChgPort	db  "Controlador instalado, nao Ç poss°vel mudar porta (/i, /z, /c e /b inv†lidos)", CR, LF, "$"
IErrChgPort	db  "Driver installato, impossibile cambiare porta (/i, /z, /c e /b non validi)", CR, LF, "$"

ErrInstalled	db  "Driver already installed", CR, LF, "$"
FErrInstalled	db  "Le gestionnaire est dÇjÖ installÇ", CR, LF, "$"
NlErrInstalled	db  "Besturingsprogramma al geãnstalleerd", CR, LF, "$"
DErrInstalled	db  "Treiber ist schon installiert", CR, LF, "$"
SErrInstalled	db  "Drivrutinen redan installerad", CR, LF, "$"
SFErrInstalled	db  "Ohjain on jo asennettu", CR, LF, "$"
EErrInstalled	db  "Controlador ya instalado", CR, LF, "$"
PErrInstalled	db  "Controlador j† instalado", CR, LF, "$"
IErrInstalled	db  "Driver giÖ installato", CR, LF, "$"

MsgCntlNoDsbl	db  "Unable to disable driver -- Control Panel is active", CR, LF, "$"
FMsgCntlNoDsbl	db  "Impossible de dÇsactiver le gestionnaire -- le Panneau de configuration est actif", CR, LF, "$"
NlMsgCntlNoDsbl	db  "Niet mogelijk om besturingsprogramma uit te schakelen -- Configuratiescherm is geactiveerd", CR, LF, "$"
DMsgCntlNoDsbl	db  "Treiber kann nicht deaktiviert werden -- Steuerungsfeld ist aktiv", CR, LF, "$"
SMsgCntlNoDsbl	db  "Kan inte inaktivera drivrutinen -- Kontrollpanelen Ñr aktiv", CR, LF, "$"
SFMsgCntlNoDsbl db  "Ohjaimen toimintakyvyttîmÑksi tekeminen ei onnistu -- ohjaintaulu on aktiivinen", CR, LF, "$"
EMsgCntlNoDsbl	db  "No se puede desactivar el controlador -- El Panel de control est† activo", CR, LF, "$"
PMsgCntlNoDsbl	db  "Imposs°vel desativar controlador -- painel de controle ativado", CR, LF, "$"
IMsgCntlNoDsbl	db  "Impossibile disattivare il driver -- Pannello di controllo in funzione", CR, LF, "$"

MsgMenuNoDsbl	db  "Unable to disable driver -- Mouse Menu is active", CR, LF, "$"
FMsgMenuNoDsbl	db  "Impossible de dÇsactiver le gestionnaire -- le menu souris est actif", CR, LF, "$"
NlMsgMenuNoDsbl db  "Niet mogelijk besturingsprogramma uit te schakelen -- Muismenu is geactiveerd", CR, LF, "$"
DMsgMenuNoDsbl	db  "Treiber kann nicht deaktiviert werden -- MausmenÅ ist aktiviert", CR, LF, "$"
SMsgMenuNoDsbl	db  "Kan inte inaktivera drivrutinen -- Musmenyn Ñr aktiv", CR, LF, "$"
SFMsgMenuNoDsbl db  "Ohjaimen toimintakyvyttîmÑksi tekeminen ei onnistu -- hiirivalikko on aktiivinen", CR, LF, "$"
EMsgMenuNoDsbl	db  "No se puede desactivar el controlador-- Un Men£ del Mouse est† activo", CR, LF, "$"
PMsgMenuNoDsbl	db  "Imposs°vel desativar controlador -- Menu do Mouse ativado", CR, LF, "$"
IMsgMenuNoDsbl	db  "Impossibile disattivare il driver -- Menu del Mouse in funzione", CR, LF, "$"

ifdef	V820
MsgNotSupported   db  "Mouse driver installed.  Parameters /U, /E, /X no longer supported.", CR, LF, "$"
FMsgNotSupported  db  "Le gestionnaire de la souris est installÇ.", CR, LF, "Les paramätres /U, /E, /X ne sont plus supportÇs.", CR, LF, "$"
NlMsgNotSupported db  "Muis besturingsprogramma geãnstalleerd.", CR, LF, "Parameters /U, /E en /X niet meer ondersteund.", CR, LF, "$"
DMsgNotSupported  db  "Maustreiber installiert. Parameter /U, /E, /X werden nicht mehr unterstÅtzt.", CR, LF, "$"
SMsgNotSupported  db  "Drivrutinen installerad. Parametrar /U, /E, /X kan ej lÑngre anvÑndas.", CR, LF, "$"
SFMsgNotSupported db  "Hiiren ajuri asennettu.  Valitsimet /U, /E, /X ei enÑÑ tuettu.", CR, LF, "$"
EMsgNotSupported  db  "Se ha instalado el controlador de Mouse.", CR, LF, "No se aceptan m†s los par†metros /U, /E, /X.", CR, LF, "$"
PMsgNotSupported  db  "Controlador do Mouse instalado.  Os parÉmetros /U, /E, /X nao sao mais areitos.", CR, LF, "$"
IMsgNotSupported  db  "Driver installato.  Parametri /u, /e, /k non validi.", CR, LF, "$"

ErrInDosBox	db  "Driver cannot be loaded from within Windows.  Exit Windows and try again.", CR, LF, "$"
FErrInDosBox	db  "Le gestionnaire ne peut àtre chargÇ sous Windows.", CR, LF, "Quittez Windows et essayez Ö nouveau.", CR, LF, "$"
NlErrInDosBox	db  "Besturingsprogramma kan niet vanuit Windows geladen worden.", CR, LF, "Beâindig Windows en probeer opnieuw.", CR, LF, "$"
DErrInDosBox	db  "Treiber kann nicht von Windows aus geladen werden.", CR, LF, "Beenden Sie Windows und versuchen Sie es erneut.", CR, LF, "$"
SErrInDosBox	db  "Drivrutinen kan ej laddas frÜn Windows.  Avsluta Windows och fîrsîk igen.", CR, LF, "$"
SFErrInDosBox   db  "Ajuria ei voi ladata Windowsista. Poistu Windowsista ja yritÑ uudelleen.", CR, LF, "$"
EErrInDosBox	db  "No se puede cargar el controlador desde Windows.", CR, LF, "Salga de Windows y vuelva a intentar la operaci¢n.", CR, LF, "$"
PErrInDosBox	db  "O controlador nao pode ser carregado a partir do Windows.", CR, LF, "Saia do Windows e tente novamente.", CR, LF, "$"
IErrInDosBox	db  "Impossibile installare driver in una sessione di Windows.", CR, LF, "Uscire Windows e riprovare.", CR, LF, "$"
endif	; V820
ELSE	; NOT HP

; Error messages

ErrParm 	db  "Invalid parameter", CR, LF, "$"

IF	Intl
FErrParm	db  "Paramätre invalide", CR, LF, "$"
NlErrParm	db  "Ongeldige parameter", CR, LF, "$"
DErrParm	db  "UngÅltiger Parameter", CR, LF, "$"
SErrParm	db  "Ogiltig parameter", CR, LF, "$"
SFErrParm	db  "Virheellinen parametri", CR, LF, "$"
EErrParm	db  "Par†metro no v†lido", CR, LF, "$"
PErrParm	db  "ParÉmetro inv†lido", CR, LF, "$"
IErrParm	db  "Parametro non valido", CR, LF, "$"
ENDIF	; Intl

ErrIntern	db  "Driver not installed -- Internal Error 1", CR, LF, "$"

IF	Intl
FErrIntern	db  "Gestionnaire non installÇ -- erreur interne 1", CR, LF, "$"
NlErrIntern	db  "Besturingsprogramma niet geãnstalleerd -- Interne fout 1", CR, LF, "$"
DErrIntern	db  "Treiber nicht installiert -- Interner Fehler 1", CR, LF, "$"
SErrIntern	db  "Drivrutinen ej installerad -- Internt fel 1", CR, LF, "$"
SFErrIntern	db  "Ohjainta ei ole asennettu -- sisÑinen virhe 1", CR, LF, "$"
EErrIntern	db  "Controlador no instalado -- Error interno 1", CR, LF, "$"
PErrIntern	db  "Controlador nao instalado -- Erro interno 1", CR, LF, "$"
IErrIntern	db  "Driver non installato -- Errore interno 1", CR, LF, "$"
ENDIF	; Intl

ErrNotFnd	db	"Driver not installed -- "

ife	AMSTRAD
		db	"Microsoft "
endif	; NOT AMSTRAD

		db	"Mouse not found", CR, LF, "$"

IF	Intl

FErrNotFnd	db	"Gestionnaire non installÇ -- Microsoft Mouse introuvable", CR, LF, "$"
NlErrNotFnd	db	"Besturingsprogramma niet geãnstalleerd -- Microsoft Muis niet gevonden", CR, LF, "$"
DErrNotFnd	db	"Treiber nicht installiert -- Microsoft Mouse nicht gefunden", CR, LF, "$"
SErrNotFnd	db	"Drivrutinen ej installerad -- Musen kunde ej hittas", CR, LF, "$"
SFErrNotFnd	db	"Ohjainta ei ole asennettu -- hiirtÑ ei lîydy", CR, LF, "$"
EErrNotFnd	db	"Controlador no instalado -- El Mouse no se encuentra", CR, LF, "$"
PErrNotFnd	db	"Controlador nao instalado -- Mouse nao encontrado", CR, LF, "$"
IErrNotFnd	db	"Driver non installato -- Mouse non trovato", CR, LF, "$"
ENDIF	; Intl

ErrIntrptMiss	db  "Driver not installed -- interrupt jumper missing", CR, LF, "$"

IF	Intl
FErrIntrptMiss	db  "Gestionnaire non installÇ -- cavalier", CR, LF
		db  "d'interruption introuvable", CR, LF, "$"
NlErrIntrptMiss db  "Besturingsprogramma niet geãnstalleerd -- Onderbrekingsspringer niet", CR, LF
		db  "aanwezig", CR, LF, "$"
DErrIntrptMiss	db  "Treiber nicht installiert -- Interrupt-Jumper", CR, LF
		db  "nicht gefunden", CR, LF, "$"
SErrIntrptMiss	db  "Drivrutinen ej installerad -- avbrottsbygel finns inte", CR, LF, "$"
SFErrIntrptMiss db  "Ohjainta ei ole asennettu -- keskeytyksen kytkin puuttuu", CR, LF, "$"
EErrIntrptMiss	db  "Controlador no instalado -- El puente de interrupci¢n no se encuentra ", CR, LF, "$"
PErrIntrptMiss	db  "Controlador nao instalado -- conector de interrupáao nao encontrado", CR, LF, "$"
IErrIntrptMiss	db  "Driver non installato -- ponticello di interrupt mancante", CR, LF, "$"
ENDIF	; Intl

ErrIntrptMult	db  "Driver not installed -- multiple interrupt jumpers found", CR, LF, "$"

IF	Intl
FErrIntrptMult	db  "Gestionnaire non installÇ -- plusieurs cavaliers", CR, LF
		db  "d'interruption prÇsents", CR, LF, "$"
NlErrIntrptMult db  "Besturingsprogramma niet geãnstalleerd -- Meerdere", CR, LF
		db  "onderbrekingsspringers gevonden", CR, LF, "$"
DErrIntrptMult	db  "Treiber nicht installiert -- Mehrere Interrupt-Jumper gefunden", CR, LF, "$"
SErrIntrptMult	db  "Drivrutinen ej installerad -- multipla avbrottsbyglar", CR, LF, "$"
SFErrIntrptMult db  "Ohjainta ei ole asennettu -- liian monta keskeytyksen kytkintÑ", CR, LF, "$"
EErrIntrptMult	db  "Controlador no instalado -- Encontrados varios puentes de interrupci¢n", CR, LF, "$"
PErrIntrptMult	db  "Controlador nao instalado -- m£ltiplos conectores de interrupáao encontrados", CR, LF, "$"
IErrIntrptMult	db  "Driver non installato -- esiste pió di un ponticello di interrupt", CR, LF, "$"
ENDIF	; Intl

; No errors messages

EndMsxMsg	db  "MSX Mouse driver installed", CR, LF, "$"

IF	Intl
FEndMsxMsg	db	"Le gestionnaire MSX Mouse est installÇ", CR, LF, "$"
NlEndMsxMsg	db	"Microsoft MSX Mouse besturingsprogramma wordt geãnstalleerd", CR, LF, "$"
DEndMsxMsg	db	"Maustreiber MSX installiert", CR, LF, "$"
SEndMsxMsg	db	"Drivrutinen installeras Microsoft MSX Mouse", CR, LF, "$"
SFEndMsxMsg	db	"Asennetaan Microsoft MSX Mouse laiteohjain", CR, LF, "$"
EEndMsxMsg	db	"Controlador MSX del Mouse instalado", CR, LF, "$"
PEndMsxMsg	db	"Controlador do Microsoft MSX Mouse instalado", CR, LF, "$"
IEndMsxMsg	db	"Driver del MSX Mouse installato", CR, LF, "$"
ENDIF	; Intl

EndMsg		db  "Mouse driver installed", CR, LF, "$"

IF	Intl
FEndMsg 	db	"Gestionnaire de souris installÇ", CR, LF, "$"
NlEndMsg	db	"Microsoft Mouse besturingsprogramma wordt geãnstalleerd", CR, LF, "$"
DEndMsg 	db	"Maustreiber installiert", CR, LF, "$"
SEndmsg 	db	"Installerar drivrutiner fîr Microsoft Mouse", CR, LF, "$"
SFEndMsg	db	"Asennetaan Microsoft Mouse laiteohjain", CR, LF, "$"
EEndMsg 	db	"Controlador del Mouse instalado", CR, LF, "$"
PEndMsg 	db	"Controlador do Microsoft Mouse instalado", CR, LF, "$"
IEndMsg 	db	"Driver del Microsoft Mouse installato", CR, LF, "$"
ENDIF	; Intl

SwtMsg		db  "Switch values passed to existing Mouse driver", CR, LF, "$"

IF	Intl
FSwtMsg 	db  "Paramätres transmis au gestionnaire existant de la souris", CR, LF, "$"
NlSwtMsg	db  "Schakelwaarden doorgegeven naar bestaand besturingsprogramma", CR, LF, "$"
DSwtMsg 	db  "Optionswerte an vorhandenen Maustreiber weitergeleitet", CR, LF, "$"
SSwtMsg 	db  "ParametervÑrden flyttade till existerande drivrutin fîr musen", CR, LF, "$"
SFSwtMsg	db  "Kytkinasetukset siirretty olemassaolevaan ohjaimeen", CR, LF, "$"
ESwtMsg 	db  "Par†metros transferidos al controlador en uso", CR, LF, "$"
PSwtMsg 	db  "Definiáoes passadas para o controlador existente do Mouse", CR, LF, "$"
ISwtMsg 	db  "Parametri trasferiti al driver esistente", CR, LF, "$"
ENDIF	; Intl

MsgEnabled	db  "Existing Mouse driver enabled", CR, LF, "$"

IF	Intl
FMsgEnabled	db  "Le gestionnaire existant de la souris est activÇ", CR, LF, "$"
NlMsgEnabled	db  "Bestaand besturingsprogramma geactiveerd", CR, LF, "$"
DMsgEnabled	db  "Vorhandener Maustreiber aktiviert", CR, LF, "$"
SMsgEnabled	db  "Existerande drivrutin fîr musen aktiverad", CR, LF, "$"
SFMsgEnabled	db  "Olemassaoleva ohjain otetaan kÑyttîîn", CR, LF, "$"
EMsgEnabled	db  "El controlador en uso est† activado", CR, LF, "$"
PMsgEnabled	db  "Controlador existente do Mouse ativado", CR, LF, "$"
IMsgEnabled	db  "Driver esistente attivato", CR, LF, "$"
ENDIF	; Intl

MsgRemoved	db  "Existing Mouse driver removed from memory", CR, LF, "$"

IF	Intl
FMsgRemoved	db  "Le gestionnaire existant de la souris est supprimÇ de la mÇmoire", CR, LF, "$"
NlMsgRemoved	db  "Bestaand besturingsprogramma uit geheugen verwijderd", CR, LF, "$"
DMsgRemoved	db  "Vorhandener Maustreiber ist aus dem Speicher entfernt worden", CR, LF, "$"
SMsgRemoved	db  "Existerande drivrutin avlÑgsnad frÜn minnet", CR, LF, "$"
SFMsgRemoved	db  "Olemassaoleva ohjain poistettu muistista", CR, LF, "$"
EMsgRemoved	db  "El controlador en uso fuÇ retirado de la memoria", CR, LF, "$"
PMsgRemoved	db  "Controlador existente do Mouse retirado da mem¢ria", CR, LF, "$"
IMsgRemoved	db  "Driver esistente rimosso dalla memoria", CR, LF, "$"
ENDIF	; Intl

MsgDisabled	db  "Existing Mouse driver disabled", CR, LF, "$"

IF	Intl
FMsgDisabled	db  "Le gestionnaire existant de la souris est dÇsactivÇ", CR, LF, "$"
NlMsgDisabled	db  "Bestaand besturingsprogramma inactief", CR, LF, "$"
DMsgDisabled	db  "Vorhandener Maustreiber deaktiviert", CR, LF, "$"
SMsgDisabled	db  "Existerande drivrutin inaktiverad", CR, LF, "$"
SFMsgDisabled	db  "Olemassaoleva ohjain poistetaan kÑytîstÑ", CR, LF, "$"
EMsgDisabled	db  "El controlador del Mouse en uso est† desactivado", CR, LF, "$"
PMsgDisabled	db  "Controlador existente do Mouse desativado", CR, LF, "$"
IMsgDisabled	db  "Driver esistente disattivato", CR, LF, "$"
ENDIF	; Intl

; Error messages:

ErrRemoved	db  "Mouse Driver not installed", CR, LF, "$"

IF	Intl
FErrRemoved	db  "Le gestionnaire de la souris n'est pas installÇ", CR, LF, "$"
NlErrRemoved	db  "Besturingsprogramma niet geãnstalleerd", CR, LF, "$"
DErrRemoved	db  "Maustreiber nicht installiert", CR, LF, "$"
SErrRemoved	db  "Drivrutinen ej installerad", CR, LF, "$"
SFErrRemoved	db  "Ohjainta ei ole asennettu", CR, LF, "$"
EErrRemoved	db  "Controlador del Mouse no instalado", CR, LF, "$"
PErrRemoved	db  "Controlador do Mouse nao instalado", CR, LF, "$"
IErrRemoved	db  "Driver non installato", CR, LF, "$"
ENDIF	; Intl

ErrChgPort	db  "Mouse driver installed, cannot change port (/i, /z, /c, and /b invalid)", CR, LF, "$"

IF	Intl
FErrChgPort	db  "Le gestionnaire de la souris est installÇ, impossible de changer de", CR, LF
		db  "port (/i, /z, /c et /b invalides)", CR, LF, "$"
NlErrChgPort	db  "Besturingsprogramma geãnstalleerd, verandering van poort niet mogelijk", CR, LF
		db  "(/i, /z, /c en /b ongeldig)", CR, LF, "$"
DErrChgPort	db  "Maustreiber installiert, Anschlu· kann nicht gewechselt werden", CR, LF
		db  "(/i, /z, /c und /b ungÅltig)", CR, LF, "$"
SErrChgPort	db  "Drivrutinen installerad, kan inte byta port", CR, LF
		db  "(/i, /z, /c och /b ogiltiga)", CR, LF, "$"
SFErrChgPort	db  "Ohjain asennettu, porttia ei voi vaihtaa", CR, LF
		db  "(virheellinen /i, /z, /c ja /b)", CR, LF, "$"
EErrChgPort	db  "Controlador del Mouse instalado,", CR, LF
		db  "no se puede cambiar el puerto (/i, /z, /c y /b no v†lidos)", CR, LF, "$"
PErrChgPort	db  "Controlador do Mouse instalado, nao Ç poss°vel mudar porta", CR, LF
		db  "(/i, /z, /c e /b inv†lidos)", CR, LF, "$"
IErrChgPort	db  "Driver installato, impossibile cambiare porta", CR, LF
		db  "(/i, /z, /c e /b non valide)", CR, LF, "$"
ENDIF	; Intl

ErrInstalled	db  "Mouse driver already installed", CR, LF, "$"

IF	Intl
FErrInstalled	db  "Le gestionnaire de la souris est dÇjÖ installÇ", CR, LF, "$"
NlErrInstalled	db  "Besturingsprogramma al geãnstalleerd", CR, LF, "$"
DErrInstalled	db  "Maustreiber ist schon installiert", CR, LF, "$"
SErrInstalled	db  "Drivrutinen redan installerad", CR, LF, "$"
SFErrInstalled	db  "Ohjain on jo asennettu", CR, LF, "$"
EErrInstalled	db  "Controlador del Mouse ya instalado", CR, LF, "$"
PErrInstalled	db  "Controlador do Mouse j† instalado", CR, LF, "$"
IErrInstalled	db  "Driver giÖ installato", CR, LF, "$"
ENDIF	; Intl

MsgCntlNoDsbl	db  "Unable to disable Mouse driver -- Control Panel is active", CR, LF, "$"

IF	Intl
FMsgCntlNoDsbl	db  "Impossible de dÇsactiver le gestionnaire de la souris -- le Panneau", CR, LF
		db  "de configuration est actif", CR, LF, "$"
NlMsgCntlNoDsbl db  "Niet mogelijk besturingsprogramma uit te schakelen -- Configuratiescherm is", CR, LF
		db  "geactiveerd", CR, LF, "$"
DMsgCntlNoDsbl	db  "Maustreiber kann nicht deaktiviert werden -- Steuerungsfeld ist aktiv", CR, LF, "$"
SMsgCntlNoDsbl	db  "Kan inte inaktivera drivrutinen -- Kontrollpanelen Ñr aktiv", CR, LF, "$"
SFMsgCntlNoDsbl db  "Ohjainta ei voi poistaa kÑytîstÑ -- ohjaintaulu on aktiivinen", CR, LF, "$"
EMsgCntlNoDsbl	db  "No se puede desactivar el controlador -- El Panel de control est† activo", CR, LF, "$"
PMsgCntlNoDsbl	db  "Imposs°vel desativar controlador do Mouse -- painel de controle ativado", CR, LF, "$"
IMsgCntlNoDsbl	db  "Impossibile disattivare il driver -- Pannello di controllo in funzione", CR, LF, "$"
ENDIF	; Intl

MsgMenuNoDsbl	db  "Unable to disable Mouse driver -- Mouse Menu is active", CR, LF, "$"

IF	Intl
FMsgMenuNoDsbl	db  "Impossible de dÇsactiver le gestionnaire de la souris --", CR, LF
		db  "le menu souris est actif", CR, LF, "$"
NlMsgMenuNoDsbl db  "Niet mogelijk besturingsprogramma uit te schakelen -- Muismenu is geactiveerd", CR, LF, "$"
DMsgMenuNoDsbl	db  "Maustreiber kann nicht deaktiviert werden -- MausmenÅ ist aktiv", CR, LF, "$"
SMsgMenuNoDsbl	db  "Kan inte inaktivera drivrutinen -- Musmenyn Ñr aktiv", CR, LF, "$"
SFMsgMenuNoDsbl db  "Ohjainta ei voi poistaa kÑytîstÑ -- hiirivalikko on aktiivinen", CR, LF, "$"
EMsgMenuNoDsbl	db  "No se puede desactivar el controlador del Mouse-- Un Men£ del Mouse est† activo", CR, LF, "$"
PMsgMenuNoDsbl	db  "Imposs°vel desativar controlador do Mouse -- Menu do Mouse ativado", CR, LF, "$"
IMsgMenuNoDsbl	db  "Impossibile disattivare il driver -- Menu del Mouse in funzione", CR, LF, "$"
ENDIF	; Intl

ifdef	V820
MsgNotSupported   db  "Mouse driver installed.  Parameters /U, /E, /X no longer supported.", CR, LF, "$"

IF	Intl
FMsgNotSupported  db  "Le gestionnaire de la souris est installÇ.", CR, LF, "Les paramätres /U, /E, /X ne sont plus supportÇs.", CR, LF, "$"
NlMsgNotSupported db  "Muis besturingsprogramma geãnstalleerd.", CR, LF, "Parameters /U, /E en /X niet meer ondersteund.", CR, LF, "$"
DMsgNotSupported  db  "Maustreiber installiert. Parameter /U, /E, /X werden nicht mehr unterstÅtzt.", CR, LF, "$"
SMsgNotSupported  db  "Drivrutinen installerad. Parametrar /U, /E, /X kan ej lÑngre anvÑndas.", CR, LF, "$"
SFMsgNotSupported db  "Hiiren ajuri asennettu.  Valitsimet /U, /E, /X ei enÑÑ tuettu.", CR, LF, "$"
EMsgNotSupported  db  "Se ha instalado el controlador de Mouse.", CR, LF, "No se aceptan m†s los par†metros /U, /E, /X.", CR, LF, "$"
PMsgNotSupported  db  "Controlador do Mouse instalado.  Os parÉmetros /U, /E, /X nao sao mais areitos.", CR, LF, "$"
IMsgNotSupported  db  "Driver installato.  Parametri /u, /e, /k non validi.", CR, LF, "$"
ENDIF	; Intl

ErrInDosBox	db  "Driver cannot be loaded from within Windows.  Exit Windows and try again.", CR, LF, "$"

if	Intl
FErrInDosBox	db  "Le gestionnaire ne peut àtre chargÇ sous Windows.", CR, LF, "Quittez Windows et essayez Ö nouveau.", CR, LF, "$"
NlErrInDosBox	db  "Besturingsprogramma kan niet vanuit Windows geladen worden.", CR, LF, "Beâindig Windows en probeer opnieuw.", CR, LF, "$"
DErrInDosBox	db  "Treiber kann nicht von Windows aus geladen werden.", CR, LF, "Beenden Sie Windows und versuchen Sie es erneut.", CR, LF, "$"
SErrInDosBox	db  "Drivrutinen kan ej laddas frÜn Windows.  Avsluta Windows och fîrsîk igen.", CR, LF, "$"
SFErrInDosBox   db  "Ajuria ei voi ladata Windowsista. Poistu Windowsista ja yritÑ uudelleen.", CR, LF, "$"
EErrInDosBox	db  "No se puede cargar el controlador desde Windows.", CR, LF, "Salga de Windows y vuelva a intentar la operaci¢n.", CR, LF, "$"
PErrInDosBox	db  "O controlador nao pode ser carregado a partir do Windows.", CR, LF, "Saia do Windows e tente novamente.", CR, LF, "$"
IErrInDosBox	db  "Impossibile installare driver in una sessione di Windows.", CR, LF, "Uscire Windows e riprovare.", CR, LF, "$"
endif	; Intl
endif	; V820

if	AMSTRAD
StartMsg	db  "Amstrad (R) Mouse Driver Version "
		DoVersion
		db  "Copyright (C) Microsoft Corp. 1983-1992.  All rights reserved.", CR, LF, "$"
else	; NOT AMSTRAD
ifdef	Arabic
   ifdef   Hebrew
StartMsg	db  "Microsoft (R) Hebrew Mouse Driver Version "
		DoVersion
		db  "Copyright (C) Microsoft Corp 1983-1992.  All rights reserved.", CR, LF, "$"
   else    ; NOT Hebrew
StartMsg	db  "Microsoft (R) Arabic Mouse Driver Version "
		DoVersion
		db  "Copyright (C) Microsoft Corp 1983-1992.  All rights reserved.", CR, LF, "$"
   endif   ; NOT Hebrew
else	; NOT Arabic
StartMsg	db  "Microsoft (R) Mouse Driver Version "
		DoVersion
		db  "Copyright (C) Microsoft Corp. 1983-1992.  All rights reserved.", CR, LF, "$"
endif	; NOT Arabic
endif	; NOT AMSTRAD

IF	Intl

FStartMsg	db  "Gestionnaire de la souris Microsoft (R) Mouse version "
		DoVersion
		db  "Copyright (C) Microsoft Corp. 1983-1992.  Tous droits rÇservÇs.", CR, LF, "$"

NlStartMsg	db  "Microsoft (R) Mouse Besturingsprogramma Versie "
		DoVersion
		db  "Copyright (C) Microsoft Corp. 1983-1992.  Alle rechten voorbehouden.", CR, LF, "$"

DStartMsg	db  "Microsoft (R) Mouse Treiber-Version "
		DoVersion
		db  "Copyright (C) 1983-1992 Microsoft Corp.  Alle Rechte vorbehalten.", CR, LF, "$"

SStartMsg	db  "Microsoft (R) Mouse drivrutin version "
		DoVersion
		db  "(C) Copyright Microsoft Corporation 1983-1992. Med ensamrÑtt.", CR, LF, "$"

SFStartMsg	db  "Microsoft (R) Mouse ohjainversio "
		DoVersion
		db  "(C) Copyright Microsoft Corporation 1983-1992. Kaikki oikeudet pidÑtetÑÑn.", CR, LF, "$"

EStartMsg	db  "Controlador del Microsoft (R) Mouse Versi¢n "
		DoVersion
		db  "Copyright Microsoft Corporation 1983-1992.  Todos los derechos reservados. ", CR, LF, "$"

PStartMsg	db  "Controlador do Microsoft (R) Mouse Versao "
		DoVersion
		db  "Copyright (C) Microsoft Corp. 1983-1992.  Todos direitos reservados.", CR, LF, "$"

IStartMsg	db  "Driver del Microsoft (R) Mouse Versione "
		DoVersion
		db  "Copyright (C) Microsoft Corp. 1983-1992.  Tutti i diritti sono riservati.", CR, LF, "$"

ENDIF	; Intl

ifdef	Arabic
   ifdef   Hebrew
MsgAdos 	db  "Unable to find Hebrew MS-DOS or invalid version -- Driver not installed", CR, LF, "$"
   else    ; NOT Hebrew
MsgAdos 	db  "Unable to find Arabic MS-DOS or invalid version -- Driver not installed", CR, LF, "$"
   endif   ; NOT Hebrew

   if Intl
     ifdef   Hebrew
FMsgAdos	db  "Hebrew MS-DOS introuvable ou version non valide. Le gestionnaire n'est pas installÇ.", CR, LF, "$"
NlMsgAdos	db  "Kan DOS-Hebreeuws niet vinden of MS DOS versie ongeldig. Besturingsprogramma niet geãnstalleerd.", CR, LF, "$"
DMsgAdos	db  "HebrÑisches MS-DOS nicht gefunden oder falsche Version -- Treiber nicht installiert", CR, LF, "$"
SMsgAdos	db  "Kan ej hitta Hebreiska MS-DOS eller felaktig version -- Drivrutinen ej installerad", CR, LF, "$"
SFMsgAdos       db  "Hebrealainen MS-DOS ei lîydy tai vÑÑrÑ versio -- ei voi asentaa ajuria", CR, LF, "$"
EMsgAdos	db  "No se puede encontrar el MS-DOS hebreo o la versi¢n no es v†lida. -- El controlador no est† instalado.", CR, LF, "$"
PMsgAdos	db  "MS-DOS Hebren nao encontrado ou versao inv†lida. Controlador nao instalado.", CR, LF, "$"
IMsgAdos	db  "MS-DOS Ebraico not trovato o la versione non valida.  Impossibile installare driver.", CR, LF, "$"
     else    ; NOT Hebrew
FMsgAdos	db  "Arabic MS-DOS introuvable ou version non valide. Le gestionnaire n'est pas installÇ.", CR, LF, "$"
NlMsgAdos	db  "Kan DOS-Arabisch  niet vinden of MS DOS versie ongeldig. Besturingsprogramma niet geãnstalleerd.", CR, LF, "$"
DMsgAdos	db  "Arabisches MS-DOS nicht gefunden oder falsche Version -- Treiber nicht installiert", CR, LF, "$"
SMsgAdos	db  "Kan ej hitta Arabiska MS-DOS eller felaktiv version -- Drivrutinen ej installerad", CR, LF, "$"
SFMsgAdos       db  "Arabialainen MS-DOS ei lîydy tai vÑÑrÑ versio -- ei voi asentaa ajuria", CR, LF, "$"
EMsgAdos	db  "No se puede encontrar el MS-DOS ar†bico o la versi¢n no es v†lida. -- El controlador no est† instalado.", CR, LF, "$"
PMsgAdos	db  "MS-DOS µrabe nao encontrado ou versao inv†lida. Controlador nao instalado.", CR, LF, "$"
IMsgAdos	db  "MS-DOS Arabico not trovato o la versione non valida.  Impossibile installare driver.", CR, LF, "$"
     endif   ; NOT Hebrew

   endif  ; Intl

endif	; Arabic
ENDIF	; NOT HP

ENDIF	; NOT IBM


;
; These strings are the acceleration curve names for the default profiles.
; They are not included as part of the MessageTables above, since they are
; not output as normal text strings.  They are copied into the array
; 'DefaultNamesTable' at initialization time.
;

CurveNames	db	"Slow            "	; English
		db	"Moderate        "
		db	"Fast            "
		db	"Unaccelerated   "

FCurveNames	db	"Faible          "	; French
		db	"Moyenne         "
		db	"Maximale        "
		db	"Nulle           "

NlCurveNames	db	"Langzaam        "	; Dutch (Netherlands)
		db	"Gemiddeld       "
		db	"Snel            "
		db	"Onversneld      "

DCurveNames	db	"Niedrige        "	; German (Deutch)
		db	"Mittlere        "
		db	"Hohe            "
		db	"Ohne            "

SCurveNames	db	"LÜngsam         "	; Swedish
		db	"Normal          "
		db	"Snabb           "
		db	"Oaccelererad    "

SFCurveNames	db	"Hidas           "	; Finnish
		db	"Kohtuullinen    "
		db	"Nopea           "
		db	"KiihdyttÑmÑtîn  "

ECurveNames	db	"Lento           "	; Spanish (Espanol)
		db	"Moderado        "
		db	"R†pido          "
		db	"No Acelerado    "

PCurveNames	db	"Devagar         "	; Portugeese
		db	"Moderado        "
		db	"R†pido          "
		db	"Desacelerado    "

ICurveNames	db	"Lento           "	; Italian
		db	"Medio           "
		db	"Veloce          "
		db	"Non accelerato  "

.ERRNZ (($ - CurveNames) - NUM_CURVES * MAX_NAME_LEN * NUM_LANGS)


code	ends

	end
