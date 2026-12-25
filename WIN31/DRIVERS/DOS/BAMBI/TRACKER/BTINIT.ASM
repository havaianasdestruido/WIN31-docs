	page	,132

;	This is the code (stolen from Bambi) which hooks the
;	  block device drivers.

include devsym.inc	; get device driver structure definitions
include dpb.inc

extrn	real_dd_headers			:dword
extrn	real_cache_units		:byte
extrn	driver_hooks			:byte

extrn	our_strat			:near
extrn	our_int				:near

public	hook_device_drivers

zseg	segment	public para 'code'

	assume	cs:zseg

hook_device_drivers:
	cld
	push	cs
	pop	ds
	assume	ds:zseg
	call	init_drive_info
	jmp 	hook_drives

;
;INPUT
;	dl = drive number
;OUTPUT
;	no carry
;	  ds:bx -> DPB for this drive
;	carry
;	  drive not found
;
;USED
;	ax
get_DPB proc near
	push	ax
	push	cx
	push	es
	mov	ah,52h
	int	21h
	;;;	es:bx->DPB chain
	push	es
	pop	ds
	lds	bx,ds:[bx]
	xor	ch,ch
	mov	cl,dl
	dec	cl
	jz	found_DPB	
next_DPB:
	cmp	WORD PTR ds:[bx].dpb_next_dpb,-1	
	je	error_drive_not_found
	lds	bx,ds:[bx].dpb_next_dpb
	loop	next_DPB
found_DPB:
	pop	es
	pop	cx
	pop	ax
	clc
	ret
error_drive_not_found:
	pop	es
	pop	cx
	pop	ax
	stc
	ret	
get_DPB endp

;
;INPUT
;	cx = drive letter to cache (one based)
;	ah = C0h if no cacheing is done, 0h if caching is done
;OUTPUT
;	none
info_drive proc near
	push	es
	push	ds
	push	bp
	push	bx
	push	dx

	mov	dl,cl
	call	get_DPB
	jc	info_drive_done

	mov	bp,cx
	dec	bp

	;;; save off the unit codes (byte fields)

	mov	al,byte ptr ds:[bx].1	; get unit code for this logical drive
	or	al,ah			; set high bits (C0h) if no cacheing
	mov	byte ptr cs:real_cache_units[bp],al
	mov	dx,bp
	mov	byte ptr ds:[bx].1,dl
	
	shl	bp,1
	shl	bp,1	

	mov	ax,ds:[bx].13h			; get original driver address
	mov	word ptr cs:real_dd_headers[bp],ax	; and save it
	mov	ax,ds:[bx].15h
	mov	word ptr cs:real_dd_headers[bp+2],ax
	
info_drive_done:
	pop	dx
	pop	bx
	pop	bp
	pop	ds
	pop	es
	ret
info_drive endp

init_drive_info proc near
	mov	cx,26

init_this_drive:
	mov	ah,0C0h  ; initalize all drives to no-cacheing
	call	info_drive
	loop	init_this_drive
	ret
init_drive_info endp


hook_drives proc near

	push	ds
	push	es


	push	ds
	push	es
	push	bp
	push	si
	push	di

	mov	ah,52h
	int	21h
	add	bx,34
	;;;	es:bx->device header chain
	push	es
	pop	ds
	mov	bp,bx
	;;;	ds:bp->device header chain

	xor	di,di			; di is index into new header table
next_chain:
	les	bx,es:[bx]
	cmp	bx,-1
	je	done_walking_device_chain
	test	word ptr es:[bx].sdevatt,8000h		;block device?
	jnz	next_chain
	;;;	copy device header into our table

	mov	ax,es:[bx].sdevatt
	mov	cs:driver_hooks[di].sdevatt,ax


	mov	ax,word ptr es:[bx].sdevname[0]
	mov	word ptr cs:driver_hooks[di].sdevname[0],ax
	mov	ax,word ptr es:[bx].sdevname[2]
	mov	word ptr cs:driver_hooks[di].sdevname[2],ax
	mov	ax,word ptr es:[bx].sdevname[4]
	mov	word ptr cs:driver_hooks[di].sdevname[4],ax
	mov	ax,word ptr es:[bx].sdevname[6]
	mov	word ptr cs:driver_hooks[di].sdevname[6],ax

	;;;	point new header to our entry points

	mov	ax,offset cs:our_int
	mov	cs:driver_hooks[di].sdevint,ax
	mov	ax,offset cs:our_strat
	mov	cs:driver_hooks[di].sdevstrat,ax

	
	;;;	hook into front of device chain

	cli     ; better safe than sorry..
	mov	si,word ptr ds:[bp]
	mov	dx,word ptr ds:[bp+2]
	mov	ax,offset cs:driver_hooks
	add	ax,di
	mov	word ptr ds:[bp],ax
	mov	word ptr ds:[bp+2],cs
	mov	word ptr cs:driver_hooks[di].sdevnext[0],si
	mov	word ptr cs:driver_hooks[di].sdevnext[2],dx
	sti

	push	cs
	pop	ds
	mov	bp,ax


	;;;	update any DPB that points to the replaced driver header
	;;;	to point to the new driver header
	;;;	right now, es:bx points to old driver,
	;;;	ds:bp points new new header
	;;;
	call	update_dpbs

	add	di,size sysdev

	jmp	next_chain
done_walking_device_chain:
	
	pop	di
	pop	si
	pop	bp
	pop	es
	pop	ds


	pop	es
	pop	ds
	clc
	ret

already_hooked:
	pop	es
	pop	ds
	stc
	ret

hook_drives endp

;;;	right now, es:bx points to old driver,
;;;	ds:bp points new new header
;;;
update_dpbs proc near
	push	cx
	push	ds
	push	es
	push	bx
	push	si
	push	di
	push	dx
	push	bp

	mov	di,ds
	mov	si,bp

	mov	bp,bx
	mov	cx,es
	;;;	now cx:bp points to old driver, di:si points to new
	mov	dl,1

loop_dpb:
	call	get_DPB
	jc	done_dpb_update
	cmp	word ptr ds:[bx].dpb_driver_addr[0],bp
	jne	do_next_dpb
	cmp	word ptr ds:[bx].dpb_driver_addr[2],cx
	jne	do_next_dpb
	;;;	update dbp to point to new driver
	mov	word ptr ds:[bx].dpb_driver_addr[0],si
	mov	word ptr ds:[bx].dpb_driver_addr[2],di	

do_next_dpb:
	inc	dl
	jmp	short loop_dpb
done_dpb_update:
	pop	bp
	pop	dx
	pop	di	
	pop	si
	pop	bx
	pop	es
	pop	ds	
	pop	cx		

	ret
update_dpbs endp

zseg	ends
	end
