;
; M A C R O S
;

	; Begin block of vars which will be saved when mouse state
	; is saved (Function 22-23)
BgState 	macro	n

StartStBlock&n	 label	 byte

		endm

	; End block of vars which will be saved when mouse state is
	; saved (Function 22-23)
EnState 	macro	n

SizeStBlock&n	 equ	 $ - offset StartStBlock&n

		endm

	; Wait for value to latch into port
IODelay		macro

	call	HandleIODelay		; Have a subroutine do it for us

		endm

;
; It has been found that some systems cannot handle the rapid back-to-back io
; writes that occur when an out dx,ax is executed to an 8-bit device (such as
; the EGA).  Furthermore, Video-7 reports problems running on Olivetti/AT&T
; machines with this opcode due to a "byte reversal problem".  Therefore, it
; has been implemented as a macro expansion.
;

OutWord 	macro

	PUSHF				; Save interrupt status
	cli
	out	dx,al
	IODelay
	inc	dx
	xchg	al,ah
	out	dx,al
	POPF				; Restore interrupt status
	dec	dx
	xchg	al,ah

		endm


;
; Given reg1 and reg2, put min in reg1 and max in reg2
;

GetMin		macro	reg1,reg2
	local	GetMinDone

	cmp	reg1,reg2			; Is reg1 < reg2?
	jl	GetMinDone			; Yes - skip
	xchg	reg1,reg2			; No - Swap regs

GetMinDone:

		endm

CalcTextCursorMax	macro

	mov	dx,bx			; Get cursor x min
	add	dx,word ptr [charx]	; Add in the cursor width
	dec	dx			; Correct for overshoot
	mov	cx,ax			; Get cursor y min
	add	cx,word ptr [chary]	; Add in the cursor height
	dec	cx			; Correct for overshoot

			endm

CalcGraphicsCursorMax	macro

	mov	dx,[curwd]		; Get cursor width
	inc	dx			; ((cursor width + 2) * 8)
	inc	dx			; "
	shl	dx,1			; "
	shl	dx,1			; "
	shl	dx,1			; "
	dec	dx			; Correct for overshoot
	add	dx,bx			; Add in cursor x min
	mov	cx,ax			; Get cursor y min
	add	cx,[MaxBufHeight]	; Add in the cursor height
	dec	cx			; Correct for overshoot

			endm

ifndef	V820
;
; Check to see if enough EMM pages are available for mouse code
;
Enough_EMM_Pages	macro

	mov	ax,[ThrowAwayCode]	; Get offset to end of code
	sub	ax,[IntRoutine]		; Subtract off start of code
	inc	ax
	mov	cl,14			; Convert offset into # of 16K chunks
	shr	ax,cl
	inc	ax
	mov	[MousePages],ax		; Save number of EMM pages needed
	mov	ah,EMM_GetFreePageCount	; EMM Function number
	int	67h			; Get number of avail EMM pages
	cmp	bx,[MousePages]		; Is it enough?

	endm
	

;
; Check to see if enough EMM pages are available for mouse code
;
Get_EMM_PageFrame	macro

	mov	ah,EMM_GetPageSegment	; EMM Function number
	int	67h			; Get page frame segment
	mov	[EMM_PageSegment],bx	; Save page frame segment
	or	ah,ah

	endm
	

;
; Save the current EMM map (used when entering mouse code) and 
; map mouse EMM memory into active memory
;
Swap_Mouse_EMM		macro
	local	pageloop, done

	push	ax			; Save environment
	push	bx
	push	cx
	push	dx
	cmp	[fEMM_swapped_in],0	; Is Mouse EMM swapped in?
	jne	exit			;  Yes - don't swap in again
	mov	ah,EMM_SavePageMap	; EMM Function number
	mov	dx,[EMM_Handle]		; Get Mouse EMM handle
	int	67h			; Save current Page map
	or	ah,ah			; Check for error (ZR => no error)
	jnz	done			; Jif error
	mov	cx,[MousePages]		; Get number of mouse pages
	xor	bx,bx			; Start with page 0
pageloop:
	mov	ah,EMM_MapPage		; EMM Function number
	mov	al,bl			; Map phys. page n to logical page n
	mov	dx,[EMM_Handle]		; Get Mouse EMM handle
	int	67h			; Load EMM containing mouse code
	or	ah,ah			; Check for error (ZR => no error)
	jnz	done			;   Error - skip
	inc	bx			; Next page number
	loop	pageloop		; Do all pages of mouse code
exit:
	inc	[fEMM_swapped_in]	; Increment Mouse EMM swapped flag
	or	ah,ah			; Set int 67 flags again
done:
	pop	dx			; Restore environment
	pop	cx
	pop	bx
	pop	ax

	endm


;
; Restore the last EMM map saved (used when exiting mouse code)
;
Restore_EMM_Map		macro
	local	exit

	dec	[fEMM_swapped_in]	; Decrement Mouse EMM swapped flag
	jnz	exit			; Jif not time to restore Mouse EMM
	push	ax			; Save environment
	push	dx
	mov	ah,EMM_RestorePageMap	; EMM Function number
	mov	dx,[EMM_Handle]		; Get Mouse EMM handle
	int	67h			; Restore Previous Page map 
	or	ah,ah			; Check for error (ZR => no error)
	pop	dx			; Restore environment
	pop	ax
exit:

	endm


;
; Map mouse EMM memory into active memory
;
Load_Mouse_EMM		macro
	local	pageloop, done

	mov	cx,[MousePages]		; Get number of mouse pages
	xor	bx,bx			; Start with page 0
pageloop:
	mov	ah,EMM_MapPage		; EMM Function number
	mov	al,bl			; Map phys. page n to logical page n
	mov	dx,[EMM_Handle]		; Get Mouse EMM handle
	int	67h			; Load EMM containing mouse code
	or	ah,ah			; Check for error (ZR => no error)
	jnz	done			;   Error - skip
	inc	bx			; Next page number
	loop	pageloop		; Do all pages of mouse code
	or	ah,ah			; Set int 67 flags again
done:
	endm


;
; Allocate EMM pages for mouse code (used during initialization)
;
Alloc_Mouse_EMM		macro

	mov	ah,EMM_AllocPage	; EMM Function number
	mov	bx,[MousePages]		; Get number of pages for mouse EMM
	int	67h			; Load EMM containing mouse code
	mov	[EMM_Handle],dx		; Save Mouse EMM handle
	or	ah,ah			; Check for error (ZR => no error)

	endm

;
; Release mouse EMM memory (used when unloading the mouse)
; ES must point to [InstalledDriverSeg]
;
Free_Mouse_EMM		macro

	cmp	es:[fEMM],0		; Using EMM?
	je	@F			; No - skip
	mov	ah,EMM_DeallocPage	; EMM Function number
	mov	dx,es:[EMM_Handle]	; Get Mouse EMM handle
	int	67h			; DeAlloc EMM containing mouse code
	or	ah,ah			; Check for error (ZR => no error)
@@:

	endm

endif	; NOT V820

PushTheWorld	macro
	push	ax			; Save environment = bp+16
	push	bx			; Save environment = bp+14
	push	cx			; Save environment = bp+12
	push	dx			; Save environment = bp+10
	push	di			; Save environment = bp+8
	push	si			; Save environment = bp+6
	push	bp			; Save environment = bp+4
	push	ds			; Save environment = bp+2
	push	es			; Save environment = bp+0
	endm

PopTheWorld	macro
	pop	es			; Restore environment
	pop	ds			; Restore environment
	pop	bp			; Restore environment
	pop	si			; Restore environment
	pop	di			; Restore environment
	pop	dx			; Restore environment
	pop	cx			; Restore environment
	pop	bx			; Restore environment
	pop	ax			; Restore environment
	endm
