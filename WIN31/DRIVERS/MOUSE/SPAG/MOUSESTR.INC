code	segment byte public 'CODE'

;
; Message & Language externals (in MOUSESTR.ASM)
;

	extrn	LanguageTable:word

IF	IBM
	extrn	OffErrDOS:abs, OffErrIntern:abs, OffErrNotFnd:abs
	extrn	OffEndMsg:abs, OffErrInstalled:abs, OffStartMsg:abs
ELSE	; NOT IBM
	extrn	OffErrParm:abs, OffErrIntern:abs, OffErrNotFnd:abs
	extrn	OffErrIntrptMiss:abs, OffErrIntrptMult:abs
	extrn	OffEndMsxMsg:abs, OffEndMsg:abs, OffSwtMsg:abs
	extrn	OffMsgEnabled:abs, OffMsgRemoved:abs, OffMsgDisabled:abs
	extrn	OffErrRemoved:abs, OffErrChgPort:abs, OffErrInstalled:abs
	extrn	OffMsgCntlNoDsbl:abs, OffMsgMenuNoDsbl:abs, OffStartMsg:abs

ifdef	V820
	extrn	OffMsgNotSupported:abs, OffErrInDosBox:abs
endif	; V820
ENDIF	; NOT IBM

code	ends
