	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

int_33_entry	proc	far

;
; Entry from an int 33h
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

int_33:
	sti				; Get these babies on!
	call	mouse_com		; Handle mouse function call
	retf

int_33_entry	endp

;
; Handle Interpreted Basic mouse function calls
;
; This interface now conforms to the general higher level language interface
;
; Special cases:
;
;	For functions # 12, 20, 24, if segment = 0, use ds
;	Otherwise segment is in M2
;

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

HandleBasic	proc	far

	push	bp			; Save environment
	mov	bp,sp			; BP -> Stack frame of passed arguments
	push	es			; BASIC needs ES preserved
	push	di			; BASIC needs DI preserved
	mov	si,[bp].M1		; DS:SI -> M1 in BASIC
	lodsw				; Get M1 from BASIC
	mov	si,[bp].M2		; DS:SI -> M2 in BASIC
	mov	bx,ds:[si]		; Get M2 from BASIC
	mov	si,[bp].M3		; DS:SI -> M3 in BASIC
	mov	cx,ds:[si]		; Get M3 from BASIC
	mov	si,[bp].M4		; DS:SI -> M4 in BASIC
	mov	dx,ds:[si]		; Get M4 from BASIC
	cmp	al,43			; Is it LoadAccelCurves call?
	je	use_M3			; Yes - skip
	cmp	al,46			; Is it ChangeLoadedParameters call?
	je	use_M3			; Yes - skip
	cmp	al,9			; Is it set graphics cursor call?
	je	use_ds			; Yes - skip
	cmp	al,12			; Is it user defined subroutine?
	je	use_M2			; Yes - skip
	cmp	al,18			; Is it special set graphics
					; cursor call?
	je	use_ds			; Yes - skip
	cmp	al,20			; Is it swap interrupt subroutines call?
	je	use_M2			; Yes - skip
	cmp	al,22			; Is it save mouse driver state?
	je	use_ds			; Yes - skip
	cmp	al,23			; Is it restore mouse driver state?
	je	use_ds			; Yes - skip
	cmp	al,24			; Is it set alternate user defined sub?
	je	use_M2			; Yes - skip
	cmp	al,16			; Is it conditional off call?
	jne	execute_function	; No - skip
	mov	cx,ds:[si].LeftX 	; CX = Left X coordinate
	mov	dx,ds:[si].UpperY	; DX = Upper Y coordinate
	mov	di,ds:[si].LowerY	; DI = Lower Y coordinate
	mov	si,ds:[si].RightX	; SI = Right X coordinate
	jmp	short execute_function	; Go do the mouse function

use_M3:
	mov	si,dx			; SI = M4
					; Is segment 0?
	jcxz	use_ds			; Yes - skip
	mov	es,cx			; ES:DX -> User passed pointer
	assume	es:nothing
	jmp	short execute_function	; Go do the mouse function

use_M2:
	or	bx,bx			; Is segment 0?
	jz	use_ds			; Yes - skip
	mov	es,bx			; ES:DX -> User passed pointer
	assume	es:nothing
	jmp	short execute_function	; Go do the mouse function

use_ds:
	mov	di,ds			; ES = BASIC data segment
	mov	es,di			; Two instructions needed
	assume	es:nothing

execute_function:
	push	ax			; Save command
	PushTheWorld
	mov	ds,OurDS[bp]
	assume	ds:MOUSE
	mov	bp,sp			; Setup the stack frame
	call	mouse_com		; Execute mouse function
	assume	es:nothing
	PopTheWorld
	assume	ds:nothing
	mov	di,[bp].M1		; DS:DI -> M1 in BASIC
	mov	ds:[di],ax		; M1 = AX
	mov	di,[bp].M2		; DS:DI -> M2 in BASIC
	mov	ds:[di],bx		; M2 = BX
	mov	di,[bp].M3		; DS:DI -> M3 in BASIC
	mov	ds:[di],cx		; M3 = CX
	mov	di,[bp].M4		; DS:DI -> M4 in BASIC
	mov	ds:[di],dx		; M4 = DX
	pop	ax			; Pop command into unused register
	cmp	al,44			; Was it ReadAccelCurves call?
	je	ReturnSegmentInM3	; Yes - skip
	cmp	al,45			; Was it SetGetActiveCurveNumber?
	je	ReturnSegmentInM3	; Yes - skip
	cmp	al,31			; Was it disable mouse driver?
	je	disable_mouse_driver	; Yes - skip
	cmp	al,20			; Was it swap interrupt subroutines?
	je	ReturnSegmentInM2	; Yes - skip
	cmp	al,41			; Was it enumerate video mode numbers?
	jne	mouse_done		; No - skip

ReturnSegmentInM2:
	mov	di,[bp].M2		; DS:DI -> M2 in BASIC
	mov	ds:[di],es		; Pass M2 back to BASIC
	jmp	short mouse_done

ReturnSegmentInM3:
	mov	di,[bp].M3		; DS:DI -> M3 in BASIC
	mov	ds:[di],es		; M3 = ES
	mov	di,[bp].M4		; DS:DI -> M4 in BASIC
	mov	ds:[di],si		; M4 = SI
	jmp	short mouse_done

disable_mouse_driver:
	mov	si,[bp].M3		; DS:SI -> M3 in BASIC
	mov	ds:[si],es		; Pass M3 back to BASIC

mouse_done:
	pop	di
	pop	es
	assume	es:nothing
	pop	bp			; Restore environment
	retf

HandleBasic	endp
