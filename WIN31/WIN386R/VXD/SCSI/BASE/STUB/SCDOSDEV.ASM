PAGE 58,132
;******************************************************************************
TITLE fddosdev.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	scdosdev.asm - SCSI MANAGER DOS Device Driver portion
;
;   Version:	1.00
;
;   Date:	24-Nov-1989
;
;   Author:	RJW
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   11-May-1989 RAL Original -- Skeleton taken from MSDOS encyclopedia,
;		    Ray Duncan's device driver template
;
;   24-Nov-1989 RJW Modified for trapping SCSI BIOS Allocations.
;==============================================================================

	.286

	INCLUDE Int2FAPI.Inc


_TEXT   segment byte public 'CODE'

        assume  cs:_TEXT,ds:_TEXT,es:NOTHING

        org     0

cr	equ	0dh			; ASCII carriage return
lf	equ	0ah			; ASCII linefeed
eom	equ	'$'			; end-of-message signal


Header: 				; device driver header
	dd	-1			; link to next device driver
	dw	8000h			; device attribute word (character device)
	dw	Strat			; "Strategy" routine entry point
	dw	Intr			; "Interrupt" routine entry point
	db	'RJW_SCSI'		; logical device name


RHPtr	dd	?			; pointer to request header, passed
					; by MS-DOS kernel to Strategy routine


Strat	proc	far
					; called by MS-DOS kernel with
					; ES:BX = address of request header

					; save pointer to request header

        mov     word ptr cs:[RHPtr],bx
        mov     word ptr cs:[RHPtr+2],es

	ret				; back to MS-DOS kernel

Strat	endp


Intr	proc   far			; device driver Interrupt routine,
					; called by MS-DOS kernel immediately
					; after call to Strategy routine
	int 1
	push	ax			; save general registers
        push    ds
        push    es
        push    di

	push	cs			; make local data addressable
	pop	ds			; by setting DS = CS

	les	di,[RHPtr]		; let ES:DI = request header

	cmp	byte ptr es:[di+2], 0	; Q: Is this the init command?
	jne	Error			;    N: Error
	call	Init
	jmp	short Intr2

Error:	mov	ax,8003h		; error bit + "Unknown Command" code

Intr2:	or	ax,0100h		; merge Done bit into status
	mov	es:[di+3],ax		; store status into request header

	pop	di			; restore general registers
        pop     es
        pop     ds
        pop     ax
	ret				; return to MS-DOS kernel

;******************************************************************************


SCSIMGR_SIS	    Win386_Startup_Info_Struc<>

DevNameStr	db	64 dup (?)
Orig2FVector	dd	?
Orig4BVector	dd	?
Max_Devices	EQU	32

AllocCur	dw	0
AllocKeys	dw	Max_Devices DUP (0)
AllocDevs	dw	Max_Devices DUP (0)

;------------------------------------------------------------------------------

Int4BHook proc near

; This code assumes that all SCSI device drivers will pretty much allocate
; their devices and never deallocate them. If this is not the case, then this
; routine will have to be rewritten to monitor Allocations and Deallocations
; more carefully

	cmp	ah, 80H 			; Q: Is this a SCSI request?
	jne	I4BH_Chain			;    N: chain to next handler
	cmp	al, 2H				;    Y: Is this an alloc?
	jne	I4BH_Chain			;	N: chain to next handler

	push	bx				;	Y: Save device type
	mov	bx, cs:[AllocCur]
	mov	cs:AllocDevs[bx], dx
	pop	bx
	pushf
	call	cs:[Orig4BVector]		; Call the original 4B Handler (BIOS)
	jc	I4BH_Return
	push	bx				; Save the device key
	mov	bx, cs:[AllocCur]
	mov	cs:AllocKeys[bx], dx
	add	bx, 2
	mov	cs:[AllocCur], bx
	pop	bx

I4BH_Return:

	iret

I4BH_Chain:

	jmp	cs:[Orig4BVector]

Int4BHook endp


;------------------------------------------------------------------------------

Int2FHook proc near

	pushf
	cmp	ax,1605h			; Q: Win386 initialization?
	je	W386Install			;    Y: Load us
	popf
	jmp	cs:[Orig2FVector]		;   N: Reflect to next handler

W386Install:
	call	cs:[Orig2FVector]
	mov	word ptr cs:[SCSIMGR_SIS.SIS_Next_Ptr],bx
	mov	word ptr cs:[SCSIMGR_SIS.SIS_Next_Ptr+2],es
	push	cs
	pop	es
	mov	bx, offset SCSIMGR_SIS
I2FBogusChain:
	iret

Int2FHook endp

;------------------------------------------------------------------------------

; Command-code routines are called by the Interrupt routine
; via the dispatch table with ES:DI pointing to the request
; header. Each routine should return AX = 00H if function was
; completed successfully or AX = 8000H + error code if
; function failed.

Init	proc	near				; function 0 = initialize driver

;
;   Assume that this will work -- Set the size of memory to save
;
	mov	word ptr es:[di+0Eh],offset Init
	mov	word ptr es:[di+10h],cs


	push	bx
	push	cx
	push	dx
	push	si

;******************************************************************************
;******************************************************************************

	mov	dx, offset Warning
	mov	ah, 9
	int	21h

	mov	ah, 1
	int	21h
	and	al, NOT ("y"-"Y")
	cmp	al, "Y"
	je	StupidPerson

	jmp	Fail

StupidPerson:

;******************************************************************************
;******************************************************************************

;
;   Make sure this is being run on a 386 machine
;
	call	_cpu_type			; Q: 80386?
	jnz	ProcessorOK			;    Y: User is not totally
	mov	dx, offset Not386Str		;    N: STUPID!
	mov	ah, 9
	int	21h
	jmp	Fail


;
;   Check for DOS Version 3.00 or later
;
ProcessorOK:
	mov	ax, 3000h
	int	21h
	cmp	al, 3
	jae	DOSVerOK

	mov	dx, offset BadDOSStr
	mov	ah, 9
	int	21h
	jmp	Fail

;
;   Get the original Int 4Bh vector
;
DOSVerOK:
	push	es
	mov	ax, 354Bh
	int	21h				; Get int vector for Int 13h in es:bx
	mov	word ptr [Orig4BVector], bx
	mov	word ptr [Orig4BVector+2], es
	mov	ax, es
	pop	es

;
;   Make sure device= line is OK
;
	push	di
	push	ds
	push	es
	lds	si, dword ptr es:[di+12h]
	push	cs
	pop	es
	mov	di, offset DevNameStr
	cld
SkipWhiteSpace:
	lodsb
	cmp	al, " "
	jbe	SkipWhiteSpace
	and	al, not ("a"-"A")
	cmp	al, "A"
	jb	BadPath
	cmp	al, "Z"
	ja	BadPath
	stosb
	lodsb
	cmp	al, ":"
	jne	BadPath
	stosb
	lodsb
	cmp	al, "\"
	jne	BadPath
	stosb
	jmp	CopyLoop

BadPath:
	pop	es
	pop	ds
	pop	di

	mov	dx, offset BadPathStr
	mov	ah, 9
	int	21h

	jmp	Fail

CopyLoop:
	lodsb
	cmp	al, " "
	jbe	CopyDone
	stosb
	jmp	CopyLoop

CopyDone:
	xor	al, al
	stosb

	pop	es
	pop	ds
	pop	di

;
;   WE CAN LOAD!  EVERYTHING IS OK!
;
;   Get the original Int 2Fh interrupt vector.	If it is zero then set
;   the "Orig2FVector" to point to an iret.
;
Load_OK:
	push	es
	mov	ax, 352Fh
	int	21h
	mov	ax, es
	or	ax, bx
	jnz	SaveI2FChain
	push	cs
	pop	es
	mov	bx, offset I2FBogusChain
SaveI2FChain:
	mov	word ptr [Orig2FVector], bx
	mov	word ptr [Orig2FVector+2], es
	pop	es

;
;   Hook the Int 4Bh and Int 2Fh chains.
;
	mov	dx, offset Int4BHook
	mov	ax, 254Bh
	int	21h

	mov	dx, offset Int2FHook
	mov	ax, 252Fh
	int	21h

;
;   Fill in the SCSIMGR Startup Information Structure for Windows/386
;
	mov	word ptr [SCSIMGR_SIS.SIS_Virt_Dev_File_Ptr],offset DevNameStr
	mov	word ptr [SCSIMGR_SIS.SIS_Virt_Dev_File_Ptr+2],ds
	mov	word ptr [SCSIMGR_SIS.SIS_Reference_Data],offset AllocCur
	mov	word ptr [SCSIMGR_SIS.SIS_Reference_Data+2],ds

	mov	dx, offset SuccessStr
	mov	ah, 9
	int	21h

	jmp	InitDone

; Set ending to CS:0 and set # units to 0 if fail and reset bit 15 of attr word
Fail:
	mov	dx, offset FailureStr
	mov	ah, 9
	int	21h
	mov	word ptr es:[di+0Eh],0
	mov	byte ptr es:[di+0Dh],0
	and	word ptr [Header+4], NOT 8000h

InitDone:
	pop	si
	pop	dx
	pop	cx
	pop	bx

	xor	ax,ax				; return status
        ret

Init    endp


;******************************************************************************
;   _cpu_type - return type of processor (386 vs. 8088/86/286).
;	This routine relies on Intel-approved code that takes advantage
;	of the documented behavior of the high nibble of the flag word
;	in the REAL MODE of the various processors.  The MSB (bit 15)
;	is always a one on the 8086 and 8088 and a zero on the 286 and
;	386.  Bit 14 (NT flag) and bits 13/12 (IOPL bit field) are
;	always zero on the 286, but can be set on the 386.
;
;	For future compatibility of this test, it is strongly recommended
;	that this specific instruction sequence be used.  The exit codes
;	can of course be changed to fit a particular need.
;
;	CALLABLE FROM REAL MODE ONLY - near ROUTINE
;
;	this routine was stolen from EMM/386 source code
;
;   ENTRY:  (none)
;   EXIT:   NZ = 386
;	    ZR = 8088/86/286
;   USED:   ax
;   STACK:  6 bytes
;------------------------------------------------------------------------------
_cpu_type	proc	near
	pushf					; save entry flags
;
	xor	ax, ax				; 0000 into AX
	push	ax
	popf					; try to put that in the flags
	pushf
	pop	ax				; look at what really went into flags
	test	ax, 08000h			;Q: was high bit set ?
	jnz	short IsNot386_exit		;  Y: 8086/8088
	mov	ax, 07000h			;  N: try to set the NT/IOPL bits
	push	ax
	popf					;      ... in the flags
	sti					; (for VDMM/IOPL0)
	pushf
	pop	ax				; look at actual flags
	popf					; restore flags
	test	ax, 07000h			; Q: any high bits set ?
						;   Y: 80386  (NZ)
	ret					;   N: 80286  (ZR)

IsNot386_exit:
	popf					; restore flags
	xor	ax, ax				; ax <-- 0, so set ZR
	ret

_cpu_type	endp



;------------------------------------------------------------------------------

Warning 	db  '                    Microsoft SCSI Manager for WINDOWS/386.', cr, lf, lf
		db  'This is a prototype version of the WIN386 SCSI Manager', cr, lf
		db  'device for IBM MCA SCSI Adapters. FOR INTERNAL DEVELOPMENT USE ONLY.', cr, lf
		db  'Type "Y" to load the SCSI Manager, any other key to abort: $'


FailureStr	db  cr,lf
		db  'Microsoft SCSI Manager for Windows/386 not installed.', cr,lf, lf, eom

Not386Str	db  cr,lf
		db  "The SCSI Manager requires an 80386 or 80486 based machine.", cr, lf, lf, eom

BadDOSStr	db  cr,lf
		db  "The SCSI Manager requires DOS version 3.00 or greater.", cr, lf, lf, eom

BadPathStr	db  cr,lf
		db  'The SCSI Manager requires a complete pathname to SCSI.386', cr, lf
		db  'in your config.sys file.  For example:', cr,lf
		db  '    DEVICE=C:\DEVS\SCSI.386  is valid', cr,lf
		db  '    DEVICE=\SCSI.386         invalid -- no drive letter', cr,lf
		db  '    DEVICE=C:SCSI.386        invalid -- no path', cr, lf, lf, eom

SuccessStr	db  cr,lf
		db  'Microsoft SCSI Manager for Windows/386 installed.', cr,lf,lf,eom

Intr    endp


_TEXT   ends

	end
