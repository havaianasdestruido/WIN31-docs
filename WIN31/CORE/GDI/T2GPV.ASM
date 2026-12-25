         page    ,132
;---------------------------Module-Header------------------------------------------
; Module Name: T2GPV.ASM
;
; This file declares registers GP fault handlers for important T2 rasterizer
; segments. 
;
; CAUTION: NOTE, THE FAULT HANDLERS ALL START WITH A 'nop' TO ENSURE THAT THE
; OFFSET OF THE START OF THE ACTUAL CODE IN THE HANDLER IS NEVER AT OFFSET 0.
;
; Created:  Mon 04-November-1991
; Author:   Amit Chatterjee [amitc]
;
;         Copyright (c) Microsoft Corporation 1987, 1989, 1990, 1991
;         All Rights Reserved
;----------------------------------------------------------------------------------

	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdimem.inc
	include gdistock.inc
	include gdiobj.inc
	include gditype.inc
	include	gdidc.inc
	include gdibrush.inc
	include gdipen.inc
	include gdibitm.inc
	include gdilfont.inc
	include gdimeta.inc
	include gdipal.inc
	include gdifeng.inc
RC_INVOKED equ 1
        include gdirc.inc
	.list

.286
;-----------------------------------------------------------------------------
_DATA_T2 segment word public 'FAR_DATA'
_DATA_T2 ends
;-----------------------------------------------------------------------------
sBegin Data

SEB_CLOSE	equ	8		;CLOSE button in SysErrorBox
SEB_NULL	equ	0		;NULL  button in SysErrorBox

IFDEF DEBUG
fault_message db 'T2 Rasterizer GP FAULTS .... will fail IFI call and continue.',10,13,0
ENDIF ;DEBUG

extrn	bNoT2Strings:byte		;defined in GDIINIT.ASM
extrn	T2FaultCaption:byte		;loaded in GDIINIT.ASM
extrn	T2FaultMessage:byte		;loaded in GDIINIT.ASM
extrn	lpfnSysErrorBox:dword		;loaded in GDIINIT.ASM
extrn	wRasterizerEnabled:word		;in FONTENG1.ASM

sEnd Data
;-----------------------------------------------------------------------------
gphandler macro lb

;; NOTE: lp is the far label which will handle the GP fault. It is assumed
;; that the handler will start with a 'nop' and the actual handler is installed
;; at 'lb+1'. This is to make sure that the handler address never starts at 
;; 0 (kernel does not treat this as a valid handler offset).

	dw  seg lb, 0, 0ffffh, offset lb+1
endm

_GPFIX    SEGMENT WORD PUBLIC 'CODE'
	
	 gphandler	 Fault_TEXT_T2
	 gphandler	 Fault_SCAN_T2
	 gphandler	 Fault_SCAN_386
	 gphandler	 Fault_SCAN_286
	 gphandler	 Fault_FD_FNT

_GPFIX    ENDS

	extrn	ExitRasterizer:far

IFDEF	DEBUG
	extrn	OutputDebugString:far
ENDIF

;-------------------------------------------------------------------------------
; This macro pops off the fault_ip and fault from the stack and sets 
; DX:AX to -1.
;-------------------------------------------------------------------------------
fault_fix	macro
		local	NoMessageFault

;; CAUTION:CAUTION:CAUTION:  THE FOLLOWING NOP ENSURES THAT THE ACTUAL CODE 
;; FOR THE GPHANDERS WILL NOT START AT OFFSET 0 OF THE SEGMENT (KERNEL DOES
;; NOT TREET OFFSET 0 AS A VALID HANDLER ADDRESS). DO NOT REMOVE THE NOP.
;; ALSO MAKE SURE THAT "fault_fix" IS ALWAYS AT THE START OF THE GP HANDLER.

	nop				;;READ ABOVE COMMENTS.

	mov	ax,DGROUP
	mov	ds,ax			;;load GDI's DS
	assumes	ds,Data

;; if we have already had a fault, do not put up the message box again. If
;; this is the first fault the RASTERIZER_ENABLED bit in [wRasterizerEnabled]
;; would still be set.

	test	wRasterizerEnabled,RASTERIZER_ENABLED
	jz	NoMessageFault		;;it has faulted before too.

;; mark the rasterizer as being disabled.

	and	wRasterizerEnabled, NOT RASTERIZER_ENABLED

;; if the error strings could not be loaded, recover silently

	cmp	bNoT2Strings,0		
	jz	NoMessageFault		;;no strings loaded

IFDEF	DEBUG
        lea     ax,fault_message
	push	ds
        push    ax
	call	OutputDebugString
	int	1			;;let some one look at it
ENDIF	;DEBUG

	lea	si,T2FaultMessage
	lea	di,T2FaultCaption
	push	ds
	push	si			;;ds:si -> error message
	push	ds
	push	di			;;ds:di -> error box caption
	push	SEB_NULL		;;no first button
	push	SEB_CLOSE		;;CLOSE button
	push	SEB_NULL		;;no third button
	call	lpfnSysErrorBox

NoMessageFault:

	mov	ax,_DATA_T2		;;load rasterizer's DS
	mov	ds,ax
        add     sp, 4
	mov	ax,-1
	cwd
endm
;-----------------------------------------------------------------------------
_TEXT_T2  segment word public 'CODE'

            assume cs:_TEXT_T2
	    assume ds:nothing
	    assume es:nothing

	    public  Fault_TEXT_T2

Fault_TEXT_T2	label near
	fault_fix
	jmp	ExitRasterizer

_TEXT_T2  ends
;-----------------------------------------------------------------------------
_SCAN_T2  segment word public 'CODE'

            assume cs:_SCAN_T2
	    assume ds:nothing
	    assume es:nothing

	    public  Fault_SCAN_T2

Fault_SCAN_T2	label near
	fault_fix
	jmp	ExitRasterizer

_SCAN_T2  ends
;-----------------------------------------------------------------------------
_SCAN_386  segment word public 'CODE'

            assume cs:_SCAN_386
	    assume ds:nothing
	    assume es:nothing

	    public  Fault_SCAN_386

Fault_SCAN_386	label near
	fault_fix
	jmp	ExitRasterizer

_SCAN_386  ends
;-----------------------------------------------------------------------------
_SCAN_286  segment word public 'CODE'

            assume cs:_SCAN_286
	    assume ds:nothing
	    assume es:nothing

	    public  Fault_SCAN_286

Fault_SCAN_286	label near
	fault_fix
	jmp	ExitRasterizer

_SCAN_286  ends
;-----------------------------------------------------------------------------
_FD_FNT  segment word public 'CODE'

            assume cs:_FD_FNT
	    assume ds:nothing
	    assume es:nothing

	    public  Fault_FD_FNT

Fault_FD_FNT	label near
	fault_fix
	jmp	ExitRasterizer

_FD_FNT  ends
;-------------------------------------------------------------------------------------
end




