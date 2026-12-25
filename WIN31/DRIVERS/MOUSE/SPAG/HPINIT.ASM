;
; I N C L U D E S
;

	include equates.inc
	include structs.inc
	include macros.inc

	include mousevar.inc
	include function.inc
	include egaint10.inc
	include hpbios.inc
	include init.inc
	include mousestr.inc

if	HP

code	segment	byte public 'CODE'

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

;
; P U B L I C S
;

	public	InstallHP

;
; C O D E
;

InstallHP	proc	near

	cmp	MOUSE:[MouseStateVars].SVMouseType,MouseTypeHP
	je	@F			; jif HP mouse is present
	jmp	NoHP_vec_install	; no HP mouse

;
; Use F_INS_BASEHPVT to get original mouse 6 byte vector,
;	and save in [int_HW_vector] and HP_DS_save for disable and/or deinstall
;

@@:	
	call	FindHPexBIOS		; Initialize INT XX for HPexBIOS
	mov	bp,0012h		; HP V_SYSTEM driver
	mov	ax,0400h		; F_INS_BASEHPVT func - get base of HP
	call	HPexBios		; vector table - (pg. 291)	
	assume	ds:nothing, es:nothing
	mov	[HP_global_seg],ds	; DS = HP global data area segment
	mov	ax,es			; ES = HP vector table segment
;	mov	[HP_vectab_seg],ax
	mov	ds,ax			; Source for movsw
	assume	ds:nothing
	mov	si,cs			; ES = Code segment
	mov	es,si			; Two instructions needed
	assume	es:MOUSE
	mov	si,0cch			; V_LHPMOUSE vector address
	mov	di,offset MOUSE:int_HW_vector
	mov	cx,3			; 3 word movs including HP_DS_save
rep	movsw				; Save their vector
	mov	di,cs			; DS = code segment
	mov	ds,di			; Two instructions needed
	assume	ds:MOUSE

;
; Install ourselves in HP exBios vector table...
;

	mov	es,di			; CS in es for install vector func
	assume	es:MOUSE
	mov	di,[IntRoutine]		; IP for vector - saved above
	mov	bp,0012h		; V_SYSTEM call
	mov	bx,00cch		; V_LHPMOUSE vector to install
	mov	ax,0600h		; F_INS_XCHGFIX - install vector
					; - no init
	mov	dx,[HP_DS_Save]		; Avoid int10 chain probs, use their ds
	call	HPexBios
	assume	ds:nothing, es:nothing
	mov	ax,cs			; DS = Code segment
	mov	ds,ax			; Two instructions needed
	assume	ds:MOUSE
	mov	ax,[HP_DS_save]		; Need to modify their driver
					; header for them
	mov	es,ax
	assume	es:nothing
	mov	si,offset MOUSE:HP_driver_header ; New header info
	xor	di,di			; Header at offset 0
	mov	cx,8
rep	movsw				; Change the header

;
; Need to find HP_HIL hardware vector
;

	mov	bp,1eh			; V_S8259 driver
	mov	ax,0414h		; F_IO_CONTROL, SF_GET_IRQ function
	call	HPexBios		; Return irq # in BL, AH = 0 for success
	assume	ds:nothing, es:nothing
	mov	cx,cs			; DS = Code segment
	mov	ds,cx			; Two instructions needed
	assume	ds:MOUSE
	mov	[HP_hw_vector_num],6ch	; Assume default
	or	ah,ah			; 0 is RS_SUCCESSFUL
	jnz	never_mind		; Branch if not successful
	mov	MOUSE:[MouseStateVars].SVMouseIrq,bl
	add	bl,8			; IRQ 0-7 -> INT 8-f
	cmp	bl,0fh			; Check for irq 0-7/int 8-f
	jle	@F			; Branch if irq 0-7/int 8-f
	add	bl,50h			; IRQ 10-17 -> INT 68-6f
	cmp	bl,68h			; Check for IRQ 10-17/INT 68-6f
	jge	@F			; Branch if IRQ 10-17/INT 68-6f
	add	bl,10h			; IRQ 8-f -> int 70-77

@@:
	mov	[HP_hw_vector_num],bl	; Save it

never_mind:				; Replace HP hardware vector
	mov	al,[HP_hw_vector_num]
	mov	ah,35h			; Get vector
	int	21h
	assume	es:nothing
	mov	word ptr [HP_hw_vector],bx ; and save it
	mov	word ptr [HP_hw_vector + 2],es
	mov	dx,[IntRoutine]
	add	dx,OptimizeHP_HDW_SVC_OFFSET ; Hardware entry point
	mov	al,[HP_hw_vector_num]	; ..for cpanel fakeout
	mov	word ptr [Current_HP_int],dx   ; Save offset of new INT vector
	mov	ah,25h			; Stuff it
	int	21h

;
;  Fix to enable mouse operation prior to App calling function 0.
;  This code taken directly from HP specific code in Function 0 
;  ...  May 1989, CEC
;

	call	HP_mse_search		; Set HP Mouse ID and device number
	cmp	[HP_mse_dev_num],0
	je	@F
	mov	dl,true
	call	map_HP_mse_parent	; Install us as parent of PGID driver

@@:
	call	MouseReset		; Reset the mouse
	jne	CheckGenius		; Jif no error, determine video hw
	jmp	Abort			; Reset error

NoHP_vec_install:
	call	MouseReset		; Reset the mouse
	jne	@F			; Jif no error, determine video hw
	jmp	Abort			; Reset error

@@:
	ret

InstallHP	endp


;
; HPexBios looks for their extended bios interrupt vector in the range
; 60h to 7fh and issues the int XXh instruction when it is found.
; All int 6fh instructions are to be replaced with: call HPexBios
;
; This routine uses self modifying code and was written by HP, and
; faithfully typed in by the world's slowest typist.
;
; Self modifying code only done at init time, so should be
;	ok for Win 386 3.0 instance code.
;

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

FindHPexBios	proc	near

	mov	bx,6fh * 4		; Quick search, should get it
					; 99% of times
	call	find_exbios
	jnc	@F
	mov	bx,7fh * 4		; Do full search from 7fh through 60h
	call	find_exbios
;	jc	HPexBios_abort		; If carry set, couldn't find

@@:
	shr	bx,1			; Convert addr to number
	shr	bx,1			; Divide by 4.  Do not use shr bx,2
	mov	[Patch],bl		; Self modifying code!
	ret

;HPexBios_abort:
;	stc
;	mov	ah,2			; RS_UNSUPPORTED
;	ret

FindHPexBios	endp

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

find_exbios	proc	near

while_not_found:
	xor	si,si
	mov	ds,si			; Set ds = 0
	assume	ds:abs0
	mov	ds,abs0:[bx + 2]	; Get segment address of table
	assume	ds:nothing
					; Table:0 is cs:ip of V_SCOPY,
					; +1 is copyright
	lds	si,ds:[0]		; Get cs:ip to ds:si
	assume	ds:nothing
	cmp	byte ptr ds:[si],0cfh	; Check for iret op code
	jne	@F
	cmp	word ptr ds:[si + 1],'PH' ; Check for HP
	je	found_it

@@:
	sub	bx,4			; Check next vector
	cmp	bx,60h * 4		; 60h is last one to check
	jae	while_not_found

found_it:
	mov	si,cs
	mov	ds,si
	assume	ds:MOUSE
	ret

find_exbios	endp

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

MouseReset	proc	near

	sub	sp,AXStackPosition	; Fake function 0 register save
	mov	bp,sp			; BP -> Stack frame of passed registers
	mov	[bp].ax_reg,sp		; Assume not 0
	call	reset_mouse		; Initialize the mouse
	assume	es:nothing
	mov	bp,sp			; BP -> Stack frame of passed registers
	add	sp,AXStackPosition	; Restore stack
	xor	al,al
	cmp	[bp].al_reg,al		; Was there an error in reset?
	jne	@F			; No - skip
	mov	dx,OffErrNotFnd

if	comdrv
	mov	[ExitCode],ErrorNotFound
endif	; comdrv

	ret

@@:
	mov	[fExist],-1		; We have a mouse at this point
	mov	[ThrowAwayCode],offset MOUSE:EgaInt10CodeStart
	ret

MouseReset	endp

code	ends

endif	; HP

	end
