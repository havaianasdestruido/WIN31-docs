	page	,132
;-----------------------------Module-Header-----------------------------;
; Module Name:	3XSWITCH.ASM
;
;   This module contains the functions:
;
;	dev_to_background
;	dev_to_foreground
;
;   These functions support screen switching in and out of the OS/2
;   compatibility box.
;
; Created: 16-Sep-1987
; Author:  Bob Grudem [bobgru]
;
; Copyright (c) 1984-1987 Microsoft Corporation
;
; Exported Functions:	none
;
; Public Functions:	none
;
; Public Data:		none
;
; General Description:
;
; Restrictions:
;
;-----------------------------------------------------------------------;


	.xlist
	include cmacros.inc
	include macros.mac
	.list

	??_out	3xswitch

	public		dev_to_foreground
	public		dev_to_background
	public		dev_to_save_regs
	public		dev_to_res_regs


	externA		DEB_DRIVER
	externA		DEB_HARDWARE
	externA		PVC_POSMON
	externA		DEB_DRV_AND_HW

sBegin	Data

	externW		devicetype
	externB		forecolor
	externB		backcolor
	externB		enabled_flag

sEnd	Data

sBegin	Code
assumes cs,Code
	page

;---------------------------Public-Routine-----------------------------;
; dev_to_foreground
;
; Performs any action necessary to restore the state of the display
; hardware prior to becoming the active context.
;
; Entry:
;	The mouse cursor drawing code has been disabled by way of the
;	screen_busy semaphore.
; Returns:
;	The mouse cursor drawing code has been restored to its former
;	state by way of the screen_busy semaphore.
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	none
; History:
;	Wed 16-Sep-1987 20:17:08 -by-  Bob Grudem [bobgru]
;	Wrote it.
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;


	assumes ds,Data
	assumes es,nothing


dev_to_foreground	proc	near

;	AT&T code for setting mode 64, and also setting the foreground
;	and background colors if a DEB and DEB driver is installed.
;	(From Bill Hall's version). 
;	15 Sep 87: updated to handle Olivetti PVC.


; set up the display
	
	cmp	[devicetype],DEB_DRV_AND_HW	; both must be present
	jne	dtv_indset		; not found, so set indigenous board
	mov	ax,0042h		; set DEB to 16 color mode
	int	10h
	mov	ax,0b00h		; set foreground/background colors
	mov	bh,0			; set palette position 0
	mov	bl,[forecolor]
	int	10h
	mov	ax,0b00h
	mov	bh,8			; set palette position 8
	mov	bl,[backcolor]
	int	10h
	jmp short dtv_exit

dtv_indset:
	test	[devicetype],PVC_POSMON	; PVC with Positive Monitor?
	jz	dtv_noPVC

	mov	dx,03deh		; enable write to port 3dfh
	mov	al,80h			; bit 7 does the enable
	out	dx,al
	jmp	$+2			; for 286 settling
	inc	dx			; point to 3dfh
	mov	al,1			; bit 0 sets PVC to black background
	out	dx,al
	jmp	$+2
	dec	dx			; now disable write to 3dfh
	mov	al,00h			; bit 7 set to zero disables the port
	out	dx,al

dtv_noPVC:
	mov	ax,0040h		; set up 400 line monochrome
	int	10h
	mov	ax,0b00h		; set palette position 0
	mov	bh,0
	mov	bl,[backcolor]
	int	10h

dtv_exit:

	ret

dev_to_foreground	endp

	page

;---------------------------Public-Routine-----------------------------;
; dev_to_background
;
; Performs any action necessary to save the state of the display
; hardware prior to becoming an inactive context.
;
; Entry:
;	nothing
; Returns:
;	The mouse cursor drawing code has been disabled by way of the
;	screen_busy semaphore.
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	none
; History:
;	Wed 16-Sep-1987 20:17:08 -by-  Bob Grudem [bobgru]
;	Wrote it.
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;


	assumes ds,Data
	assumes es,nothing


dev_to_background	proc	near

	ret

dev_to_background	endp

dev_to_save_regs	proc	near

	ret

dev_to_save_regs	endp

dev_to_res_regs		proc	near

	ret

dev_to_res_regs		endp



sEnd	Code
	end
