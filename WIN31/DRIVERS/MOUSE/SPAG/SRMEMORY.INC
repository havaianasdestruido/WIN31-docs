;-----------------------------------------------------------------------
; SetupMemory - Make sure that the mouse code is swapped into memory if
;		if it is in EMM or HiMem
;
; input: bp must be setup so can restore registers
;
; modifies: none
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

SetupMemory	proc	near

	pushf				; Save interrupt state
	cli

;
; Check if in HiMem
;

	cmp	[fInHiMem],FALSE
	je	SMcheckEMM		; No - check for EMM
	push	ax
	push	bx
	mov	ah,05h			; HiMem not active, local enable A20
	call	[XMScontrol]		; assume success for now

SMdone:
	pop	bx
	pop	ax
	jmp	short SMexit

SMcheckEMM:

;
; Check if in EMM
;

	cmp	[fEMM],FALSE		
	je	SMexit			; if not using EMM

;
; Check if have already swapped in memory to avoid reentrancy problems
;

	cmp	[fSwapped_in],0
	jne	SMexit			; Already swapped in
	push	ax
	push	bx
	push	cx
	push	dx

;
; Swap in EMM
;

	mov	ah,EMM_SavePageMap	; EMM Function number
	mov	dx,[EMM_Handle]		; Get Mouse EMM handle
	int	67h			; Save current Page map
	or	ah,ah			; Check for error (ZR => no error)
	jnz	SMdone2			; Jif error
	mov	cx,[MousePages]		; Get number of mouse pages
	xor	bx,bx			; Start with page 0

SMpageloop:
	mov	ah,EMM_MapPage		; EMM Function number
	mov	al,bl			; Map phys. page n to logical page n
	mov	dx,[EMM_Handle]		; Get Mouse EMM handle
	int	67h			; Load EMM containing mouse code
	or	ah,ah			; Check for error (ZR => no error)
	jnz	SMdone2			;   Error - skip
	inc	bx			; Next page number
	loop	SMpageloop		; Do all pages of mouse code
;	or	ah,ah			; Set int 67 flags again
					; (No error checking for now)

SMdone2:
	pop	dx
	pop	cx
	pop	bx
	pop	ax

SMexit:
	inc	[fSwapped_in]		; increment again
	popf				; Restore interrupt state
	ret

SetupMemory	endp

if2	; Pass 2 of the assembler
.errnz		($ - RestoreMemory) ; Must be below to handle reloc
endif	; Pass 2 of the assembler

;-----------------------------------------------------------------------
; RestoreMemory - Make sure that memory is in the same state that it was
;                 in when entered mouse
;
; input: bp must be setup so can restore registers
;
; modifies: none
;-----------------------------------------------------------------------
	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

RestoreMemory	proc	near

	pushf				; Save interrupt state
	cli

;
; Check if in HiMem
;

	cmp	[fInHiMem],FALSE
	je	RMcheckEMM		; No - check for EMM
	push	ax
	push	bx
	mov	ah,6			; (6 = Local disable)
	call	[XMScontrol]
	pop	bx
	pop	ax
	popf
	ret

RMcheckEMM:

;
; Check if in EMM
;

	cmp	[fEMM],FALSE		
	je	RMexit			; if not in EMM then mem already set

;
; Don't try to swap out unless [fSwapped_in] is zero
;

	dec	[fSwapped_in]
	jnz	RMexit

;
; Restore EMM map
;

	push	ax
	push	dx
	mov	ah,EMM_RestorePageMap	; EMM Function number
	mov	dx,[EMM_Handle]		; Get Mouse EMM handle
	int	67h			; Restore Previous Page map 
;	or	ah,ah			; Check for error (ZR => no error)
;	jnz	HandleError		; (No error checking for now)
	pop	dx
	pop	ax

RMexit:
	popf				; Restore interrupt state
	ret

RestoreMemory	endp

if	comdrv

.errnz		($ - SetupMemory) - OpSRLength

if2	; Pass 2 of the assembler
.errnz		($ - MouseInterruptHandler) ; Must be below to handle reloc
endif	; Pass 2 of the assembler

endif	; comdrv
