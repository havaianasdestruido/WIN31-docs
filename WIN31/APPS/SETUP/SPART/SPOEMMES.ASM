	TITLE	Message texts for OEM part of SPART

PAGE	58,132

CONST	SEGMENT WORD PUBLIC 'DATA'
CONST	ENDS

_BSS	SEGMENT WORD PUBLIC 'DATA'
_BSS	ENDS

_DATA	SEGMENT WORD PUBLIC 'DATA'
_DATA	ENDS

DGROUP	    GROUP   CONST, _BSS, _DATA

ASSUME	DS:DGROUP

_DATA	 SEGMENT
	public	_SECONDPART
	public	_UNUSEDPART

_SECONDPART	DB	"A second DOS partition exists on Fixed Disk drive %c: Do you want to change "
		DB	"this to the Swap Partition (NOTE: if using ENHDISK.SYS on COMPAQ answer N)"
		DB	"(Y/N)? ",0

_UNUSEDPART	DB	"Allocating unused space on Fixed Disk drive %c: to the swap partition.",0

_DATA	 ENDS
	END
