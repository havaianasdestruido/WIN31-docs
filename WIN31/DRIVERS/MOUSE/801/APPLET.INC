;*******************************************************************
;
; Constants and structures associated with the CplApplet() function.
;
;*******************************************************************

; Messages that CplApplet() must handle

CPL_INIT	EQU	1
CPL_GETCOUNT	EQU	2
CPL_INQUIRE	EQU	3
CPL_SELECT	EQU	4
CPL_DBLCLK	EQU	5
CPL_STOP	EQU	6
CPL_EXIT	EQU	7
CPL_NEWINQUIRE	EQU	8

; Structure used with the CPL_INQUIRE function

CPLINFO		STRUC			; cpli
cpli_idIcon	DW	?		;Icon resource ID.
cpli_idName	DW	?		;Name string resource ID.
cpli_idInfo	DW	?		;Info string resource ID.
cpli_lData	DD	?		;Applet defined data.
CPLINFO		ENDS

; Structure used with the CPL_NEWINQUIRE function

NEWCPLINFO	STRUC
ncpli_dwSize		DD	?		;similar to the commdlg
ncpli_dwFlags		DD	?		;
ncpli_dwHelpContext	DD	?		;help context to use
ncpli_lData		DD	?		;user defined data
ncpli_hIcon		DW	?		;icon to use
						;owned by CPL.EXE (may be del)
ncpli_szName		DB	32 DUP (?)	;short name
ncpli_szInfo		DB	64 DUP (?)	;long name (status line)
ncpli_szHelpFile	DB	128 DUP (?)	;path to help file to use
NEWCPLINFO	ENDS
