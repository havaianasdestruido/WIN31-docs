;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Title:    ROMEX.INC Win386 memory manager
;
;   Module:   ROMEX.INC - Equates and structs for ROM RAM search exclusion
;
;   Version:  0.00
;
;   Date:     7/27/88
;
;   Author: ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   07/27/88  0.00
;
;******************************************************************************


;
;
;	ROMs are in the range C000h to EF80h.
;
;	For option ROMs, the layout of each valid ROM is as follows:
;
;	 OFFSET +-----------------------+
;	    0	|	   55h		|
;		+-----------------------+
;	    1	|	   AAh		|
;		+-----------------------+
;	    2	|    ROM size / 512	|
;		+-----------------------+
;	    3	|  Start of init code	|
;			    :
;	   n-1	|			|
;		+-----------------------+
;		(Sum of all bytes MOD 100h is 00h.)
;
;******************************************************************************
;
LAST_RAM		equ	  0DF800H	; Linear addr of last possible RAM addr
NOT_FOUND_RAM_INCR	equ	  0800H 	; Amount to skip if no RAM found
NOT_FOUND_ROM_INCR	equ	  0200H 	; Amount to skip if no ROM found

;
; Structure for ROM header
;
OPTION_ROM	STRUC			; Structure describing above
ROM_RECOGNITION DW	?		; HOLDS 0AA55 WORD IF REAL OPTION ROM
ROM_LEN 	DB	?		; BYTE HOLDING ROM SIZE / 512
ROM_ENTRY	DB	?		; WHERE CODE STARTS IN OPTION ROM
OPTION_ROM	ENDS

;
; These equates control the operation of the EMMINCLUDE and EMMEXCLUDE
;   WIN.INI entrys.
;
MAXRANGEVAL	equ	0FFFFFh 	; Range values must be <= to this
;
; NOTE: GRANULARITY MUST BE A POWER OF 2 MULTIPLE OF 4K
;	Valid values:
;		4K
;		8K
;	       16K
;	       32K
;	       64K
;
RANGEGRANEMM	equ	16 * 1024	; Granularity of EMM ranges starts are
					;  rounded down to a mult of this,
					;  ends are rounded up to a mult
					;  of this - 1.


RANGEGRAN4K	equ	4 * 1024	; Granularity of 4K ranges starts are
					;  rounded down to a mult of this,
					;  ends are rounded up to a mult
					;  of this - 1.
