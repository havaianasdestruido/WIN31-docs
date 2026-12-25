	 title	 FindQMAX -- Determine 386MAX Windows Virtual Device Pathname
	 page	 78,130
	 name	 FindQMAX

COMMENT|

*********************************** QUALITAS ***********************************
********************************* CONFIDENTIAL *********************************
********************** (C) Copyright 1991 Qualitas, Inc. ***********************

	This procedure is designed to be called from within the
	Windows 3.x SETUP program.

	It should be remembered that this processing is required
	for both Qualitas' 386MAX and BlueMAX products.

	386MAX.SYS and BlueMAX.SYS load their Windows VxDs via the
	INT 2Fh, AX=1605h Windows 3.x startup broadcast.  The pathname
	of the virtual device for 386MAX.SYS is normally
	C:\386MAX\386MAX.VXD.  BlueMAX.SYS uses C:\BLUEMAX\BLUEMAX.VXD.
	Many users choose to override these defaults.
	The purpose of FindQMAX is to determine the path and filename
	386MAX/BlueMAX will use in repsonse to the 1605h startup broadcast.

	FindQMAX is an C-callable assembly language subroutine that will
	determine if 386MAX.SYS or BlueMAX.SYS is running.
	If 386MAX/BlueMAX is found to be running on the machine, it's
	version will be checked against those that support Windows 3.x.
	If 386MAX/BlueMAX is of the proper version, FindQMAX will fill
	in a buffer with the complete drive, path, and filename of the
	Windows 3.x VxD it intends to load via the INT 2Fh, AX=1605h
	startup broadcast.

	FindQMAX will return a word in AX indicating what has been found.

	    AX = 0	Normal return indication.  VxD pathname is filled in.

	    AX > 0	MS-DOS error codes from the OPEN or IOCTL functions,
	    		such as AX = 4, no handles available.
	    		Exceptional conditions make it impossible to
			determine if 386MAX/BlueMAX.SYS is running or not.

	    AX = -1	386MAX/BlueMAX is not running in the machine.

	    AX = -2	386MAX/BlueMAX is running, but is too old to
	    		provide any Windows 3.x support.  Windows can
			not run if this version of 386MAX/BlueMAX is running.

	    AX = -3	386MAX/BlueMAX is running, but is newer than
	    		this program and does not require updating.

	    AX = -4	386MAX/BlueMAX is running, but support for
	    		Windows 3.x is disabled via a profile option.


	As built, FindQMAX assumes it will be called by a Microsoft C
	program compiled in the medium model.  FindQMAX assumes that it
	has been called with an offset within DGROUP as its argument,
	and that DS=SS.

	For any communication regarding this program, please contact:

		Bill Lewis
		Qualitas, Inc.
		301-907-7456	direct
		301-907-6700	operator

|
	 page

	 .8086
	 .MODEL	 MEDIUM

@OPENF2  equ	 3Dh		; Open file, ASCIIZ at DS:DX
@CLOSF2  equ	 3Eh		; Close file, handle in BX
@IOCTL2  equ	 44h		; I/O Control for devices, handle in BX

@IOCTL_DEV  equ  0080h		; 1=is a device, 0=is a file


DD_STR	struc			; Structure defining device driver header

DD_NEXT  dd	-1		; Pointer to next device drive in chain
DD_ATTR  dw	?		; Attributes
DD_STRA  dw	?		; Offset of strategy routine
DD_INTR  dw	?		; Offset of interrupt routine
DD_NAME  db	'        '      ; Char device name, block device # units

DD_STR	 ends			; End DD_STR structure


INFO_STR struc			; IOCTL info returned by 386MAX.SYS
				; Note this is a stub for the real thing
INFO_SIGN db	 '      '       ; 00-05:  Signature = '386MAX'
INFO_VER  db	 ?		; 06:	  QMAX version # (filled in by QMAX)
	  db	 '.'            ; 07:
	  db	 ?		; 08:
	  db	 ?		; 09:
INFO_QMAX dw	 ?		; 0A-0B:   1 = Segment of QMAX (non-relocatable)
	  db	 (3Fh-0Ch+1) dup (?) ; 0C-3F:
INFO_CM3  dw	 0		; 40-41:  26 = CM3_FLAG
	  db	 (59h-42h+1) dup (?) ; 42-59:

INFO_STR ends			; End INFO_STR structure

@INFOSIZE equ	 size INFO_STR	; Size of INFO_STR structure

@CM3_NOWIN3	 equ	0001h	; INFO_CM3.@CM3_NOWIN3 disables Windows support

@CTL_XFER	 equ	03h	; Transfer INFO variable


	 .DATA			; Start DATA segment

QMAX_DEVICE_NAME db '386MAX$$', 0 ; IOCTL name for 386MAX device driver

	 page
	 .CODE			; Start CODE segment

	 public	 _FindQMAX
_FindQMAX proc			; int _FindQMAX(char *)

	 push	 bp		; Prepare to address the stack
	 mov	 bp,sp		; Hello, Mr. Stack

FQARGS_STR	 struc		; Structure to access arguements

	 dw	 ?		; Caller's BP
	 dw	 ?		; ...	   IP
if @CodeSize
	 dw	 ?		; ...	   CS
endif				; IF @CodeSize

if @DataSize
FQA_BUFPTR dd	 ?		; Segment:offset of caller's buffer
else
FQA_BUFPTR dw	 ?		; Offset within DGROUP of caller's buffer
endif				; IF @DataSize

FQARGS_STR	 ends		; End FQARGS_STR structure

	 sub	 sp,@FQLSIZ	; Make room for local variables

FQLOCAL_STR	 struc		; Define local stack useage

FQL_HANDLE dw	 ?		; DOS file handle
FQL_VERSION dw	 ?		; Version # of 386MAX

FQL_INFO_CTL db	 ?		; IOCTL type

FQL_INFO db	 @INFOSIZE dup (?) ; QMAXINFO structure

FQLOCAL_STR	 ends		; End FQLOCAL_STR structure

@FQLSIZ	 equ	 size FQLOCAL_STR ; Size of above structure

	 push	 bx		; Save caller's registers
	 push	 cx		; ...
	 push	 dx		; ...
	 push	 si		; ...
	 push	 di		; ...

	 mov	 [bp-@FQLSIZ].FQL_HANDLE,0 ; Clear handle in case of error

; Open 386MAX device driver

	 mov	 dx,offset DGROUP:QMAX_DEVICE_NAME ; DS:DX ==> '386MAX$$', 0
	 mov	 ax,(@OPENF2 shl 8) or 02h ; Open file, R/W access
	 int	 21h		; DOS services
	 jnc	 short FQ_OPENOK ; Skip error if it worked

; We couldn't open the 386MAX device, examine the error code

	 cmp	 ax,2		; Izit 'File not found'?
;;;;;;	 jne	 FQ_XITAX	; Exit with DOS error in AX if not
	 je	 short @F	; Skip around JMP if so

	 jmp	 FQ_XITAX	; Exit with DOS error in AX if not

@@:
	 jmp	 FQ_NOMAX	; Return AX = -1 indicating QMAX is not running

FQ_OPENOK:
	 mov	 [bp-@FQLSIZ].FQL_HANDLE,ax ; Save file handle for later use
	 mov	 bx,ax		; Copy handle to DOS's favorite register

; Ensure it's a character device driver

	 mov	 ax,(@IOCTL2 shl 8) or 00h  ; Funtion code to get device info
	 int	 21h		; DOS services
;;;;;;	 jc	 short FQ_XITAX	; Exit with DOS error in AX if it failed
	 jnc	 short @F	; Skip jump to error code if it worked

	 jmp	 FQ_XITAX	; Exit with DOS error in AX if it failed

@@:
	 test	 dx,@IOCTL_DEV	; Izit a device?
;;;;;;	 jz	 short FQ_NOMAX	; Return AX = -1 indicating QMAX is not running
	 jnz	 short @F	; Skip jump to error code if it is a device

	 jmp	 short FQ_NOMAX	; Return AX = -1 indicating QMAX is not running
@@:

; Get QMAXINFO structure

	 mov	 [bp-@FQLSIZ].FQL_INFO_CTL,@CTL_XFER ; Mark as INFO transfer

	 mov	 ax,(@IOCTL2 shl 8) or 02h ; Read from device
	 mov	 bx,[bp-@FQLSIZ].FQL_HANDLE ; Get device handle
	 mov	 cx,@INFOSIZE	; CX = # bytes in INFO structure
	 lea	 dx,[bp-@FQLSIZ].FQL_INFO_CTL ; DS:DX ==> INFO_CTL
	 int	 21h		; DOS services
	 jc	 short FQ_XITAX	; Exit with DOS error in AX if it failed

; Make sure it's really 386MAX and is of the correct version range

	 cmp	 word ptr [bp-@FQLSIZ].FQL_INFO.INFO_SIGN[0],'83' ; Our marker?
	 jne	 short FQ_NOMAX	; Not this time

	 cmp	 word ptr [bp-@FQLSIZ].FQL_INFO.INFO_SIGN[2],'M6' ; Our marker?
	 jne	 short FQ_NOMAX ; Not this time

	 cmp	 word ptr [bp-@FQLSIZ].FQL_INFO.INFO_SIGN[4],'XA' ; Our marker?
	 jne	 short FQ_NOMAX ; Not this time

; Get the 386MAX.SYS version # into a more convenient form

	 mov	 dx,word ptr [bp-@FQLSIZ].FQL_INFO.INFO_VER[2] ; Minor version #
	 sub	 dx,('0' shl 8) or '0' ; Remove ASCII digit bases
	 mov	 cl,4		; Shift count
	 shl	 dl,cl		; Shift high-order minor digit to high nibble
	 or	 dl,dh		; AL = minor version #s

	 mov	 dh,[bp-@FQLSIZ].FQL_INFO.INFO_VER[0] ; Major version digit
	 sub	 dh,'0'         ; Remove ASCII digit base

; DX is the version # in the form DX=0512h is 386MAX 5.12

; We're interested in updating 386MAX 5.10, 5.11, and 5.12

	 mov	 ax,-3		; Assume 386MAX is newer than this program

	 cmp	 dx,600h	; Izit 386MAX 6.00 or later?
	 jae	 short FQ_XITAX	; Exit if 6.00 or later

	 mov	 ax,-2		; Assume 386MAX is too old to update

	 cmp	 dx,500h	; Izit 386MAX 5.00 or earlier?
	 jbe	 short FQ_XITAX	; Exit if so

; Ensure that 386MAX is providing Windows 3.x support

	 mov	 ax,-4		; Assume 386MAX isn't supporting Windows

	 test	 [bp-@FQLSIZ].FQL_INFO.INFO_CM3,@CM3_NOWIN3 ; Izit disabled?
	 jnz	 short FQ_XITAX	; Exit if Windows support is disabled

	 mov	 bx,[bp-@FQLSIZ].FQL_INFO.INFO_QMAX ; Low DOS segment of 386MAX

; 386MAX is running, Windows VxD pathname is at BX:007A
; Copy the VxD pathname into the caller's buffer

@VIRT_DEV_DPFE	 equ	007Ah	; Magic offset within 386MAX.SYS

	 push	 ds		; Save segment registers
	 push	 es		; ...

if @DataSize
	 les	 di,[bp].FQA_BUFPTR ; ES:DI ==> caller's buffer
else
	 mov	 di,[bp].FQA_BUFPTR ; DS:DI ==> caller's buffer

	 mov	 ax,ds		; Get addressibility to DGROUP ...
	 mov	 es,ax		; ... via ES
	 assume	 es:DGROUP	; Tell the assembler
endif				; IF @DataSize
	 mov	 ds,bx		; Get addressibility to 386MAX's low DOS portion
	 assume  ds:nothing	; Tell the assembler

	 mov	 si,@VIRT_DEV_DPFE ; Magic offset within 386MAX of VxD pathname

	 mov	 cx,81		; Limit size transfered to 81 bytes
	 			; 81 is size of drive, path, filename, and NUL
@@:
	 lodsb			; Pick up next character of pathname
	 stosb			; Save it in caller's buffer

	 or	 al,al		; Izit the terminating NUL?
	 loopnz	 @B		; Nope, so go get another character

	 pop	 es		; Restore
	 pop	 ds		; ...
	 assume	 ds:DGROUP, es:nothing ; Tell the assembler

	 sub	 ax,ax		; AX = 0 indicates the VxD name is filled in

	 jmp	 short FQ_XITAX	; Rejoin common exit code

; 386MAX isn't running, return with AX = -1

FQ_NOMAX:
	 mov	 ax,-1		; Return AX = -1 indicating 386MAX isn't running

; Return to caller with error code in AX

FQ_XITAX:
	 mov	 bx,[bp-@FQLSIZ].FQL_HANDLE ; File handle or zero
	 or	 bx,bx		; Did we open the device?
	 jz	 short @F	; Nope, so don't close it

	 push	 ax		; Save return code

	 mov	 ah,@CLOSF2	; Function code to close file, handle in BX
	 int	 21h		; DOS services

	 pop	 ax		; Restore return code
@@:
	 pop	 di		; Restore caller's registers
	 pop	 si		; ...
	 pop	 dx		; ...
	 pop	 cx		; ...
	 pop	 bx		; ...

	 mov	 sp,bp		; Strip off local stack frame
	 pop	 bp		; Restore caller's stack frame

	 ret			; Return to caller

_FindQMAX endp			; End _FindQMAX procedure

	 end	 		; End FindQMAX module
