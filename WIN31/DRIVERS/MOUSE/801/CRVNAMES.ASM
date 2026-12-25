       page    ,132
;-----------------------------Module-Header-----------------------------;
; Module Name:	CRVNAMES.ASM
;
; Contains international curve names for the default curves.
;  This is in a separate module to avoid problems with editors that
;  strip the high bit (like VI), which would corrupt the curve names
;  each time the file that they are in is written out.
;
; Copyright (c) 1987, 1988, 1989  Microsoft Corporation
;
; Exported Functions:
;
; Public Functions:
;
; Public Data:
;
; General Description:
;
;-----------------------------------------------------------------------;

	title	Mouse - SPAG Function Module

	.xlist
	include cmacros.inc
	include mouse.inc
	.list

sBegin	Code
assumes cs,Code

	PUBLIC	InternationalCurveNames

; This is the array of the international curve names for the default curves.
;	It must be in the same order that the language values are defined in.
;

InternationalCurveNames LABEL	BYTE	;Start of array.

	db	"Slow            "	; English
	db	"Moderate        "
	db	"Fast            "
	db	"Unaccelerated   "

.ERRNZ	($-InternationalCurveNames) NE (LG_ENGLISH+1)*SIZE_CURVE_NAMES

	db	"Faible          "	; French
	db	"Moyenne         "
	db	"Maximale        "
	db	"Nulle           "

.ERRNZ	($-InternationalCurveNames) NE (LG_FRENCH+1)*SIZE_CURVE_NAMES

	db	"Laag            "	; Dutch (Netherlands)
	db	"Gemiddeld       "
	db	"Hoog            "
	db	"Zonder          "

.ERRNZ	($-InternationalCurveNames) NE (LG_DUTCH+1)*SIZE_CURVE_NAMES

	db	"Niedrige        "	; German (Deutch)
	db	"Mittlere        "
	db	"Hohe            "
	db	"Ohne            "

.ERRNZ	($-InternationalCurveNames) NE (LG_GERMAN+1)*SIZE_CURVE_NAMES

	db	"L†ngsam         "	; Swedish
	db	"Normal          "
	db	"Snabb           "
	db	"Oaccelererad    "

.ERRNZ	($-InternationalCurveNames) NE (LG_SWEDISH+1)*SIZE_CURVE_NAMES

	db	"Hidas           "	; Finnish
	db	"Kohtuullinen    "
	db	"Nopea           "
	db	"Kiihdytt„m„t”n  "

.ERRNZ	($-InternationalCurveNames) NE (LG_FINNISH+1)*SIZE_CURVE_NAMES

	db	"Lento           "	; Spanish (Espanol)
	db	"Moderado        "
	db	"R pido          "
	db	"No Acelerado    "

.ERRNZ	($-InternationalCurveNames) NE (LG_SPANISH+1)*SIZE_CURVE_NAMES

	db	"Devagar         "	; Portuguese
	db	"Moderado        "
	db	"R pido          "
	db	"Desacelerado    "

.ERRNZ	($-InternationalCurveNames) NE (LG_PORTUGUESE+1)*SIZE_CURVE_NAMES

	db	"Lento           "	; Italian
	db	"Medio           "
	db	"Veloce          "
	db	"Non accelerato  "

.ERRNZ	($-InternationalCurveNames) NE (LG_ITALIAN+1)*SIZE_CURVE_NAMES

.ERRNZ	($-InternationalCurveNames) NE (LG_MAXIMUM+1)*SIZE_CURVE_NAMES

sEnd	Code

end
