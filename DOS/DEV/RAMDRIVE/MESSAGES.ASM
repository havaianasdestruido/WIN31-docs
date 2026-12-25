;/*
; *                      Microsoft Confidential
; *                      Copyright (C) Microsoft Corporation 1991
; *                      All Rights Reserved.
; */
	TITLE	MESSAGE MODULE FOR RAMDRIVE.ASM
;
;   WRITTEN BY S. P. 3/3/87
;
; 8/31/89 	DBO	Added XMS error msgs NOXMM and ERRXMM.
; 1/4/90  	DBO	Added XMS bad control chain message XMMCHAIN.
; 11/27/90      DB	M001: Added SECT_ADJ message.
;
PAGE	58,132

INCLUDE version.inc

BREAK	MACRO	subtitle
	SUBTTL	subtitle
	PAGE
ENDM

BREAK <messages and common data>

RAMCODE	SEGMENT
ASSUME	CS:RAMCODE,DS:RAMCODE,ES:NOTHING,SS:NOTHING

;**	Message texts and common data
;
;	Init data. This data is disposed of after initialization.
;	it is mostly texts of all of the messages
;
;	COMMON to TYPE 1,2,3 and 4 drivers
;

	PUBLIC	NO_ABOVE,BAD_ABOVE,NO_MEM,ERRMSG1,ERRMSG2
	PUBLIC	NOXMM,ERRXMM,XMMCHAIN
	PUBLIC	ERRMSG2,INIT_IO_ERR,BADVERMES
	PUBLIC	HEADERMES,PATCH2X,DOS_DRV
	PUBLIC	STATMES1,STATMES2,STATMES3,STATMES4,STATMES4,STATMES5
        PUBLIC  SECT_ADJ                ;M001

;
; THIS IS THE START OF DATA SUBJECT TO TRANSLATION
;  Material contained in quotation marks should be translated.


NO_ABOVE db	"RAMDrive: Expanded Memory Manager not present",13,10,"$"
BAD_ABOVE db	"RAMDrive: Expanded Memory Status shows error",13,10,"$"
NO_MEM	db	"RAMDrive: No extended memory available",13,10,"$"
NOXMM	db	"RAMDrive: Extended Memory Manager not present",13,10,"$"
XMMCHAIN db	"RAMDrive: Bad Extended Memory Manager control chain",13,10,"$"
ERRXMM	db	"RAMDrive: Error in extended memory allocation",13,10,"$"
ERRMSG1 db	"RAMDrive: Invalid parameter",13,10,"$"
ERRMSG2 db	"RAMDrive: Insufficient memory",13,10,"$"
INIT_IO_ERR db	"RAMDrive: I/O error accessing drive memory",13,10,"$"
BADVERMES db	"RAMDrive: Incorrect DOS version",13,10,"$"
SECT_ADJ db     "RAMDrive: Incompatible parameters: sector size adjusted",13,10,"$"     ;M001

; end of translatable material, part 1

;
; This is the Ramdrive header message. THE MESSAGE IS DYNAMICALLY
;   PATCHED AT RUNTIME. The DOS drive letter of the RAMDRIVE
;   is patched in at DOS_DRV for DOS versions >= 3.00. For
;   DOS versions < 3.00 the three bytes  13,10,"$" are placed
;   at the label PATCH2X eliminating the drive specifier since
;   this information cannot be determined on 2.X DOS.
;   NO PART OF THIS MESSAGE WHICH MUST BE PRINTED ON ALL VERSIONS
;   OF DOS CAN BE PLACED AFTER THE LABEL PATCH2X. This may cause
;   translation problems for some languages, if this is so
;   the only solution is to eliminate the drive letter part of
;   the message totally for ALL DOS versions:
;
;	HEADERMES db	13,10,"Microsoft RAMDrive version 1.17 "
;	PATCH2X   db	13,10,"$"
;	DOS_DRV   db	"A"
;
;

; beginning of translatable material, part 2

HEADERMES db	13,10,"Microsoft RAMDrive version 3.06"
PATCH2X   db	" virtual disk "
DOS_DRV   db	"A"
	  db	":",13,10,"$"

; end of translatable material, part 2


;
; This is the status message used to display RAMDRIVE configuration
;  it is:
;
;    STATMES1<size in K>STATMES2<Sector size in bytes>STATMES3
;    <sectors per alloc unit>STATMES4<Number of root dir entries>
;    STATMES5
;
; It is up to translator to move the message text around the numbers
; so that the message is printed correctly when translated
;

; beginning of translatable material, part 3


STATMES1  db	"    Disk size: $"
STATMES2  db	"k",13,10,"    Sector size: $"
STATMES3  db	" bytes",13,10,"    Allocation unit: $"
STATMES4  db	" sectors",13,10,"    Directory entries: $"
STATMES5  db	13,10,"$"

; end of translatable material, part 3


RAMCODE ENDS
	END



