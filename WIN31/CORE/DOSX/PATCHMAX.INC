COMMENT|

*********************************** QUALITAS ***********************************
********************************* CONFIDENTIAL *********************************
********************** (C) Copyright 1991 Qualitas, Inc. ***********************

	PATCHMAX is an sample .COM program that will
	determine if Qualitas 386MAX.SYS or BlueMAX.SYS is installed.
	If QMAX.SYS is found to be installed on the machine, it's version
	will be checked against those that support Windows 3.x, but less
	than 6.00.  If the correct version is found, QMAX.SYS will be patched
	to allow the Standard mode Windows startup to proceed even though
	the machine is in V86 mode.

	For any communication regarding this program, please contact:

		Bill Lewis
		Qualitas, Inc.
		301-907-7456	direct
		301-907-6700	operator

	Adapted from stand-alone program as received from Qualitas to
	subroutine to be called by startup code in Standard Mode DOS
	Extender.  Earle Horton, Microsoft, 10-03-91

|

COMMENT|

	Description of Qualitas memory manager variables

|

INFO_STR struc			; IOCTL info returned by 386MAX.SYS
				; Note this is a stub for the real thing
INFO_SIGN db	 '      '       ; 00-05:  Signature = '386MAX'
INFO_VER  db	 ?		; 06:	  QMAX version # (filled in by QMAX)
	  db	 '.'            ; 07:
	  db	 ?		; 08:
	  db	 ?		; 09:
INFO_QMAX dw	 ?		; 0A-0B:   1 = Segment of QMAX (non-relocatable)
	  db	 (0Fh-0Ch+1) dup (?) ; 0C-0F: Reserved
INFO_GLB  dw	 0		; 10-11:   4 = GLB_FLAG (Global program flags)
	  db	 (23h-12h+1) dup (?) ; 12-23: Reserved
INFO_P67  dw	 ?		; 24-25:  14 = PORT67
	  db	 (3Fh-26h+1) dup (?) ; 26-3F: Reserved
INFO_CM3  dw	 0		; 40-41:  26 = CM3_FLAG
	  db	 (59h-42h+1) dup (?) ; 42-59: Reserved

; N.B. Versions of 386MAX prior to 6.00 do not properly respect the length
;      passed to the 4402h IOCTL call.  This structure must extend through
;      byte 59h to avoid clobbering what follows.

INFO_STR ends			; End INFO_STR structure

@INFOSIZE equ	 size INFO_STR	; Size of INFO_STR structure

INFO_EXT	equ	18h	; Offset of "EXT=" setting [ERH]
