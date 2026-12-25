	 title	 PatchMAX -- Patch Standard Mode 1605h Hook in 386MAX
	 page	 78,130
	 name	 PatchMAX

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
	 page

include segdefs.inc
include gendefs.inc

if VCPI
	 .8086

include	patchmax.inc

@STROUT	 equ	 09h		; Print string at DS:DX
@OPENF2  equ	 3Dh		; Open file, ASCIIZ at DS:DX
@CLOSF2  equ	 3Eh		; Close file, handle in BX
@IOCTL2  equ	 44h		; I/O Control for devices, handle in BX
@EXITRC	 equ	 4Ch		; Terminate program w/ errorlevel in AL

@IOCTL_DEV  equ  0080h		; 1=is a device, 0=is a file

@OPCOD_NOP equ	 090h		; Opcode for NOP
@OPCOD_JMPF equ	 0EAh		; Opcode for FAR JMP

DD_STR	struc			; Structure defining device driver header

DD_NEXT  dd	-1		; Pointer to next device drive in chain
DD_ATTR  dw	?		; Attributes
DD_STRA  dw	?		; Offset of strategy routine
DD_INTR  dw	?		; Offset of interrupt routine
DD_NAME  db	'        '      ; Char device name, block device # units

DD_STR	 ends			; End DD_STR structure


DV_STR	 struc			; Structure to access FAR PTR

VOFF	 dw	 ?		; Offset
VSEG	 dw	 ?		; Segment

DV_STR	 ends			; End DV_STR structure

@CTL_XFER	 equ	03h	; Transfer INFO variable

	 page
DXDATA	 segment		; Begin _DATA segment

DEVICE_NAME db '386MAX$$', 0	; IOCTL name for 386MAX device driver

HANDLE	 dw	 ?		; DOS file handle

VERSION	 dw	 ?		; Version # of 386MAX

QMAX_DSHI dw	 ?		; Segment of QMAX.SYS

INFO_CTL db	 ?		; IOCTL type

	PUBLIC	QualitasINFO
QualitasINFO	label	BYTE
INFO	 db	 @INFOSIZE dup (?) ; QMAXINFO structure

@SRCH_LO equ	 720h		; Lowest offset of search
@SRCH_HI equ	 780h		; Highest offset of search

SRCH_MODEL label byte		; Model code for comparison
	 db	 0CFh		;	iret
	 db	 09Dh		;	popf
	 db	 0B0h, 080h	;	mov	al,80h
	 db	 0CFh		;	iret
	 db	 041h		;	inc	cx
	 db	 09Dh		;	popf

@SRCH_LEN equ	 $-SRCH_MODEL	; Length of above model code

extrn	Port67:WORD
extrn	fQualitas:BYTE
extrn	iQualitasVersion:WORD

DXDATA	 ends			; End DXDATA segment

DXCODE	 segment		; Begin DXCODE segment
	 assume	 cs:RGROUP	; Tell the assembler

	 public  PATCHMAX
PATCHMAX proc near		; Main program entry point
	 assume	 ds:DGROUP, es:DGROUP, ss:DGROUP

	 mov	 HANDLE,0	; Clear handle in case of error

; Open 386MAX device driver

	 lea	 dx,DEVICE_NAME ; DS:DX ==> '386MAX$$', 0
	 mov	 ax,(@OPENF2 shl 8) or 02h ; Open file, R/W access
	 int	 21h		; DOS services
	 jnc	 short @F	; Skip JMP to error if if worked

	 jmp	 FQ_XITAX	; Return error if it failed
@@:

	 mov	 HANDLE,ax	; Save file handle for later use
	 mov	 bx,ax		; Copy handle to DOS's favorite register

; Ensure it's a character device driver

	 mov	 ax,(@IOCTL2 shl 8) or 00h  ; Funtion code to get device info
	 int	 21h		; DOS services
	 jnc	 short @F	; Skip JMP to error if it worked

	 jmp	 FQ_XITAX	; Exit with error if it failed
@@:

	 test	 dx,@IOCTL_DEV	; Izit a device?
	 jnz	 short @F	; Skip JMP to error if it worked

	 jmp	 FQ_XITAX	; Exit with error if it failed
@@:

; Get QMAXINFO structure

	 mov	 INFO_CTL,@CTL_XFER ; Mark as INFO transfer

	 mov	 ax,(@IOCTL2 shl 8) or 02h ; Read from device
	 mov	 bx,HANDLE	; Get device handle
	 mov	 cx,@INFOSIZE	; CX = # bytes in INFO structure
	 lea	 dx,INFO_CTL	; DS:DX ==> INFO_CTL

	 int	 21h		; DOS services

	 jnc	 short @F	; Skip error if if worked


	 jmp	 FQ_XITAX	; Exit with error
@@:

; Make sure it really is 386MAX and is of the correct version range

	 cmp	 word ptr INFO.INFO_SIGN[0],'83' ; Our marker?
	 je	 @F
	 jmp	 FQ_XITAX ; Not this time
@@:
	 cmp	 word ptr INFO.INFO_SIGN[2],'M6' ; Our marker?
	 je	 @F
	 jmp	 FQ_XITAX ; Not this time
@@:
	 cmp	 word ptr INFO.INFO_SIGN[4],'XA' ; Our marker?
	 je	 @F
	 jmp	 FQ_XITAX ; Not this time
@@:
; Get the 386MAX.SYS version # into a more convenient form

	 mov	 dx,word ptr INFO.INFO_VER[2] ; Minor version #
	 sub	 dx,('0' shl 8) or '0' ; Remove ASCII digit bases
	 mov	 cl,4		; Shift count
	 shl	 dl,cl		; Shift high-order minor digit to high nibble
	 or	 dl,dh		; AL = minor version #s

	 mov	 dh,INFO.INFO_VER[0] ; Major version digit
	 sub	 dh,'0'         ; Remove ASCII digit base

; DX is the version # in the form DX=0512h is 386MAX 5.12

; We're interested in patching 386MAX 5.10, 5.11, and 5.12

	 mov	 ax,dx		; Copy version number to safer register

	 cmp	 ax,500h	; Izit 386MAX 5.00 or earlier?
	 jbe	 short FQ_XITAX ; Exit if so

; We've found a version of QMAX.SYS that we can work with

	 push	 ax

	 mov	 ax,INFO.INFO_P67
	 mov	 [Port67],ax
	 inc	 [fQualitas]

	 pop	 ax

	 mov	 [iQualitasVersion],ax

	 cmp	 ax,600h	; Izit 386MAX 6.00 or later?
	 jae	 short FQ_XITAX ; Exit if 6.00 or later

; We've found a version of QMAX.SYS that we want to patch

	 push	 es		; Save

	 mov	 es,INFO.INFO_QMAX ; Low DOS segment of 386MAX
	 assume  es:nothing	; Tell the assembler

	 mov	 bx,es:[0].DD_INTR ; Get offset to interrupt routine

; If QMAX.SYS is loaded into high DOS memory,
; ES:BX will be pointing to a FAR JMP into high DOS.

; If NOLOADHI is in effect, ES:BX points to the code in
; low DOS directly so ES is already the segment for DSHI.

	 cmp	 byte ptr es:[bx],@OPCOD_JMPF ; Look like our FAR JMP?
	 jne	 short @F	; No, so NOLOADHI must be in effect

	 mov	 es,es:[bx+1].VSEG ; Get segment of QMAX.SYS in high DOS
	 assume  es:nothing	; Tell the assembler
@@:
	 mov	 QMAX_DSHI,es ; Save for use later

; Search for the Standard mode Windows 1605h code

	 lea	 si,SRCH_MODEL	; DS:SI ==> model code
	 mov	 di,@SRCH_LO ; ES:DI ==> MAX's PGROUP for search
	 mov	 cx,@SRCH_HI-@SRCH_LO ; Limit range of search
@@:
	 inc	 di		; Advance one byte in PGROUP

	 push	 cx		; Save compare count
	 push	 si		; Save pointers
	 push	 di		; ...

	 mov	 cx,@SRCH_LEN	; Length of model code
    repe cmpsb			; Compare model with code in MAX's PGROUP

	 pop	 di		; Restore pointers
	 pop	 si		; ...
	 pop	 cx		; Restore compare count

	 je	 short FQ_FND	; Exit loop if we found it

	 loopne  @B		; Bump one byte in PGROUP and compare again

; We've exhausted the search loop without finding it


	 mov	 al,1		; ERRORLEVEL = 1

	 jmp	 short FQ_FND2	; Rejoin common code

; We've found IZIT_WIN3

FQ_FND:
	 add	 di,@SRCH_LEN-2	; Advance, ES:DI ==> INC CX
	 mov	 byte ptr es:[di],@OPCOD_NOP ; Blast in a NOP

FQ_FND2:
	 pop	 es		; Restore
	 assume  es:nothing	; Tell the assembler

FQ_XITAX:
	 mov	 bx,HANDLE	; File handle (or zero)
	 or	 bx,bx		; Did we open the device?
	 jz	 short @F	; Nope, so don't close it

	 mov	 ah,@CLOSF2	; Function code to close file, handle in BX
	 int	 21h		; DOS services

@@:
	 ret
	 assume	 ds:nothing, es:nothing, ss:nothing

PATCHMAX endp			; End _PATCHMAX procedure

DXCODE	 ends			; End _CODE segment

endif
	end
