
;--------------------------------------------------------------------------
	?PLM = 1
	?WIN = 0
	PMODE = 1

        .xlist
        include cmacros.inc
        .list

;--------------------------------------------------------------------------

LOHI	STRUC
Lo	dw  ?
Hi	dw  ?
LOHI	ENDS

MCI_WAVE_OPEN_PARMS	struc
	dWOPCallback		dd ?
	wWOPDeviceID		dw ?
	wWOPReserved0		dw ?
	lszWOPDeviceType	dd ?
	lszWOPElementName	dd ?
	lszWOPAlias		dd ?
	dWOPBufferSeconds	dd ?
	lpfnWOPIOProc		dd ?	; MMIO Callback function
MCI_WAVE_OPEN_PARMS	ends

DSC_CODE_BIT	equ	08h
DSC_RW_BIT	equ	02h

;--------------------------------------------------------------------------

ifndef SEGNAME
    SEGNAME equ <MCIWAVE_TEXT>
endif

createSeg %SEGNAME, CodeSeg, word, public, CODE

;--------------------------------------------------------------------------

sBegin	CodeSeg
	assumes	cs, CodeSeg
	assumes ds, Data

;--------------------------------------------------------------------------
; @doc INTERNAL
;
; @func BOOL | ValidateIOCallback |
;
;  Ensures that an MMIO callback is valid, which means that the function
;  must be in a valid code segment, and exported.
;
; @parm LPMCI_WAVE_OPEN_PARMS  | lpOpen | Open structure whose callback is
; being validated.
;
; @rdesc Returns TRUE  if the function is a valid callback
;        Returns FALSE if the function is not a valid callback
;
cProc	ValidateIOCallback, <NEAR, PUBLIC, PASCAL> <>
	parmD	lpOpen
cBegin
	mov	ax, lpOpen.hi			; Validate address to structure
	lar	bx, ax
	jnz	ValidateIOCallback_Fail		; Invalid segment
	test	bx, DSC_RW_BIT
	lsl	cx, ax				; Get segment limit
	mov	bx, lpOpen.lo
	add	bx, SIZE MCI_WAVE_OPEN_PARMS
	cmp	bx, cx
	ja	ValidateIOCallback_Fail		; Invalid offset
	mov	ax, lpOpen.lpfnWOPIOProc.hi	; Validate address to IO proc
	lar	bx, ax
	jnz	ValidateIOCallback_Fail		; Invalid segment
	test	bh, DSC_CODE_BIT
	jz	ValidateIOCallback_Fail		; Not executable segment
	lsl	cx, ax				; Get segment limit
	mov	bx, lpOpen.lpfnWOPIOProc.lo
	cmp	bx, cx
	jae	ValidateIOCallback_Fail		; Invalid offset
	mov	es, ax
	mov	bx, es:[bx]+2
	cmp	bx, 0581eH			; push ds, pop ax
	je	ValidateIOCallback_Fail		; Invalid entry point
	cmp	bx, 0d88cH			; mov ax, ds
	jne	ValidateIOCallback_Exit		; Return TRUE
ValidateIOCallback_Fail:
	xor	ax, ax				; Return FALSE
ValidateIOCallback_Exit:
cEnd

sEnd	MCIWAVE_TEXT

END
