;	File: HPBios.INC
;
;	- procedures added:
;	HP_mse_search		look for HP mouse
;	map_HP_mse_parent	map us as parent driver of HP mouse PGID
; 	HPexBios		look for HP extended bios vector, do int XX
;
; HP_mse_search determines if an HP mouse is present using the F_INQUIRE_ALL
; function of the HP V_SINPUT driver (HP Vectra Tech. Ref. Vol 2 pg. 124) 
; and searching the device the ID table it returns.
;
; If the HP mouse is found, it's ID # is saved in HP_mse_ID, and it's
; device number (position in the device mapping table) is saved in
; HP_mse_dev_num.  Otherwise these are set to zero.
;

;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include mousevar.inc

if	HP
code	segment	byte public 'CODE'

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

;
; P U B L I C S
;

	public	HP_mse_search, map_HP_mse_parent, HPexBios, Patch

;
; C O D E
;

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

HP_mse_search	proc	near

	push	bp			; Save frame pointer
	mov	bp,2aH			; driver: V_SINPUT in HP Bios
	mov	ah,8			; function: F_INQUIRE_ALL 
	mov	si,cs
	mov	es,si			; set ES:SI to point to table
	assume	es:MOUSE
	mov	si,offset MOUSE:HP_devtab	
	call	HPexBios		; sets the flags and calls 
                                        ; the service interrupt
                                        ; on return ah = return status code
	assume	ds:nothing, es:nothing
	mov	cx,cs			; force data segment to overlap code
	mov	ds,cx			;   segment so can search table 
	assume	ds:MOUSE
	mov	cx,7			; up to 7 devices in word table

look:
	lodsw
	cmp	ah,6bH			; Highest mouse ID (magic numbers?)
	ja	@F
	cmp	ah,68H			; Lowest mouse ID
	jb	@F
	and	al,01H			; Device present bit
	jnz	found_mse

@@:
	loop	look
	mov	[HP_mse_ID],cl		; 0 if not present
	mov	[HP_mse_dev_num],cl
	pop	bp			; Restore frame pointer
	ret

found_mse:
	mov	[HP_mse_ID],ah		; ID 68h - 6bh
	mov	al,8
	sub	al,cl			; Device # range 1-7		
	mov	[HP_mse_dev_num],al
	pop	bp			; Restore frame pointer
	ret

HP_mse_search	endp

;
; map_HP_mse_parent installs us as the parent driver of the mouse PGID driver
; using the HP V_SINPUT functions SF_GET_LINKS and SF_SET_LINKS (HP Vectra 
; Tech. Ref. Vol 2 pg. 122)
;
; On Input:	if dl=0, restore old parent
;		if dl!=0, map us as new parent
; 

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

map_HP_mse_parent	proc	near

	push	bp			; Save frame pointer
	mov	bp,002Ah		; V_SINPUT driver
	mov	ax,(04h shl 8) OR 02h	; F_IO_CONTROL main function (AH)
					; SF_GET_LINKS sub function (AL)
	mov	si,cs
	mov	es,si			; ES:SI points to 7 word table
	assume	es:MOUSE
	mov	si,offset MOUSE:HP_devtab ; To be filled in with
					; current mappings
	call	HPexBios
	assume	ds:nothing, es:nothing
	mov	bx,cs			; reset the data segment to overlap
	mov	ds,bx			; the code segment
	assume	ds:MOUSE
	xor	bx,bx
	mov	bl,[HP_mse_dev_num]	; Device # 1-7
	dec	bx			; Table offset 0-6
	shl	bl,1			; Make word offset
	mov	[fParent],dl		; Remember what we did
	or	dl,dl
	mov	si,offset MOUSE:HP_devtab
	jz	@F
	mov	al,mouse:[si][bx][1]	; Parent in AL
	mov	cl,0cch / 6
	cmp	al,cl			; Already mapped?
	je	map_HP_mse_out
	mov	[HP_old_mse_parent],al	; Save old parent vector
	mov	mouse:[si][bx][1],cl	; V_LHPMOUSE vector NUMBER
	jmp	short do_map

@@:
	mov	al,[HP_old_mse_parent]
	mov	mouse:[si][bx][1],al

do_map:
	mov	cx,mouse:[si][bx]	; Parent in CH, child in CL
	mov	bp,002Ah		; V_SINPUT driver
	mov	ax,(04h shl 8) OR 04h	; F_IO_CONTROL main function (AH)
					; SF_SET_LINKS sub function (AL)
	call	HPexBios
	assume	ds:nothing, es:nothing
	mov	si,cs			; restore ds (trashed by SF_SET_LINKS)
	mov	ds,si
	assume	ds:MOUSE

map_HP_mse_out:
	pop	bp			; Restore frame pointer
	ret

map_HP_mse_parent	endp

;
; FUNCTION: HPexBios
; The interrupt patch is done at run time in function FindHPexBios (Init.Inc)
;
; FindHPexBios looks for their extended bios interrupt vector in the range
; 60h to 7fh and issues the int XXh instruction when it is found.
; All int 6fh instructions are to be replaced with: call HPexBios
;
; This routine uses self modifying code and was written by HP, and
; faithfully typed in by the world's slowest typist.
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

HPexBios	proc	near

	inc	[fInMouseCode]		; Indicate we're leaving
	db	0cdh			; Opcode for INT XX
Patch	db	?			; Patch actual XX for INT XX here
	assume	ds:nothing, es:nothing	; May want to check spec on this
	dec	[fInMouseCode]		; Indicate we're executing
	ret

HPexBios	endp

code	ends

endif	; HP

	end
