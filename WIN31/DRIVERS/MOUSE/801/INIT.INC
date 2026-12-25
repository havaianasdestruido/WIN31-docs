SIZE_PATH_BUFFER EQU	175		;Buffer to build MOUSE.INI path in.
SIZE_INPUT_BUFFER EQU	300		;Buffer to read MOUSE.INI strings.

INIT_BLOCK	STRUC
MouseData	DB	SIZE MOUSE_DATA dup (?)
AccelCurves	DB	SIZE_ACCEL_CURVES dup (?)
CurveNames	DB	SIZE_CURVE_NAMES dup (?)
PathBuffer	DB	SIZE_PATH_BUFFER dup (?)
SysPathBuffer	DB	SIZE_PATH_BUFFER dup (?)
InputBuffer	DB	SIZE_INPUT_BUFFER dup (?)
INIT_BLOCK	ENDS

INI_STRING	EQU	00000001b	;Set to indicate a string entry.
INI_NUMBER	EQU	00000000b	;Clear to indicate a number.
INI_SAVE	EQU	00000010b	;Set to indicate to save value.
INI_WORD	EQU	00000100b	;Set to indicate word sized.
INI_BYTE	EQU	00000000b	;Clear to indicate byte sized.

TAB		EQU	9		;Character code for a TAB.

fIniPhoenixBIOS	EQU	bDeviceType

;-------------------------------------------------------------------------
; IniEntry
;
; This macro will define an entry in the table used to process the
;	MOUSE.INI file, in the proper format required for ParseIniFile.
;	It takes 6 parameters:
;
;	keyword    - the keyword in the MOUSE.INI file described by this
;			entry
;	initype	   - the type of this entry; it must be either NUMBER or
;			STRING; indicates how the entry will be processed
;	func	   - a function that is called when the keyword has been
;			found; for NUMBER, the function will be called
;			with the number read in; for STRING, the function
;			will be called with a pointer to the string read
;			in
;	opts	   - optional options; can be blank, SAVEBYTE, or SAVEWORD;
;			SAVEBYTE and SAVEWORD indicate that the value
;			returned from func will be saved at the offset
;			given by saveoffset
;	saveoffset - offset within buffer to save value returned by
;			func; must be blank unless SAVEBYTE or SAVEWORD
;			is given
;	return	   - bit string to be OR'd into the value that will be
;			returned by ParseIniFile

IniEntry	MACRO	keyword,initype,func,opts,saveoffset,return_mask
	local	stringlen, stringstart, op_byte

IFB	<keyword>
	db	0			;A 0 for length indicates the end.
ELSE	; NOT (IFB <keyword>)
	db	stringlen		;1st byte gives length of string.

stringstart	label	byte
	db	"&keyword",0		;The next n bytes gives the keyword.

stringlen	equ	$-stringstart	;Determine length of string.

	db	op_byte 		;Next byte gives options.

IFB	<func>
GenErr	<Must specify a function to be called!!>
ELSE
	dw	func			;Offset of function to call.
ENDIF

op_byte = 0

IFB	<initype>
GenErr	<Need to specify NUMBER or STRING in second field!!>
ELSEIFIDNI	<initype>,<string>
op_byte = op_byte + INI_STRING
ELSEIFIDNI	<initype>,<number>
op_byte = op_byte + INI_NUMBER
ELSE
GenErr	<Invalid type given!!>
ENDIF

IFNB	<opts>
IFIDNI		<opts>,<savebyte>
op_byte = op_byte + INI_BYTE + INI_SAVE
ELSEIFIDNI	<opts>,<saveword>
op_byte = op_byte + INI_WORD + INI_SAVE
ELSE
GenErr	<Invalid options given!!>
ENDIF
ENDIF	; IFNB <opts>

IFB	<saveoffset>

IF	op_byte AND INI_SAVE
GenErr	<Must specify offset in fifth field if SAVEBYTE or SAVEWORD is given!!>
ELSE
	db	0			;Placeholder for offset.
ENDIF

ELSE	; NOT (IFB <saveoffset>)

IFE	op_byte AND INI_SAVE
GenErr	<Fifth field must be blank unless SAVEBYTE or SAVEWORD is given!!>
ELSE
	db	saveoffset		;Offset to save value at.
ENDIF

ENDIF	; NOT (IFB <saveoffset>)

IFB	<return_mask>
GenErr	<Must specify a bit mask for return value!!>
ELSE
	dw	return_mask		;Value to OR into return value.
ENDIF

ENDIF	; NOT (IFB <keyword>)

	ENDM

;-------------------------------------------------------------------------
; StringEntry
;
; This macro will define an entry in a string table used to parse a string
;	read from an INI file. It takes two parameters:
;
;	keyword    - the string that must be matched
;	entry_val   - the value associated with this string

StringEntry	MACRO	keyword,entry_val
	local	stringlen, stringstart

IFB	<keyword>
	db	0			;Mark end of string table
ELSE	; NOT (IFB <keyword>)
	db	stringlen		;1st byte gives length of string.

stringstart	label	byte
	db	"&keyword"		;The next n bytes gives the keyword.

stringlen	equ	$-stringstart	;Determine length of string.

IFB	<entry_val>
GenErr	<You must give an associated value with each string!!>
ELSE
	db	entry_val		;Next byte gives associated value.
ENDIF

ENDIF	; NOT (IFB <keyword>)

	ENDM







GenErr	MACRO	expression
IF1
%OUT expression
.ERR
ENDIF
	ENDM
