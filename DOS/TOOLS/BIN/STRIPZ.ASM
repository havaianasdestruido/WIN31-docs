
_text 	segment	byte	public	'code'
_text	ends
_data	segment	byte	public	'data'
_data	ends
const 	segment	byte	public	'const'
const	ends
stack 	segment	byte	stack	'stack'
stack	ends





_text	segment
assume	cs:_text, ds:_text, ss:stack


;	int	3
	mov	bx, cs			; set up DS
	mov	ds, bx

	mov	ax, offset stripz_end
	add	ax, 15
	mov	cl, 4
	shr	ax, cl			; para size of code

	mov	bx, cs
	add	ax, bx
	mov	bx, es
	sub	ax, bx			; ax = # of paras to retain
	
	mov	bx, ax
	mov	ah, 4ah			; modify memory allocation
	int	21h
	jnc	open_file
	mov	[msg_flg], MODMEMERR
	jmp	error_exit

open_file:
					; Open MSDOS.SYS
	mov	bx, cs
	mov	ds, bx
	mov	dx, offset filenm	; ds:dx -> MSDOS.SYS
	mov	ax, 3d02h
	int	21h
	jnc	get_size
	mov	[msg_flg], OPENERR
	jmp	error_exit
	

get_size:
					; Determine Size of MSDOS.SYS/
					; IBMDOS.COM and allocate
	mov	hndl, ax
	call	Allocmem
	jnc	seek_begin
	mov	[msg_flg], ALLOCERR
	jmp	error_exit
	

seek_begin:	
					; Seek to beginning of file 
	mov	ax, 4200h		; move file ptr. to beginning
	mov	bx, hndl
	xor	cx, cx
	mov	dx, cx			; offset to fin file size
	int	21h
	jnc	file_read
	mov	[msg_flg], SEEKERR
	jmp	error_exit

file_read:
					; Read in MSDOS.SYS
	mov	cx, [filesize]
	mov	bx, hndl
	mov	ax, [memptr]
	mov	ds, ax
	xor	dx, dx			; ds:dx -> mem area to read into
	mov	ah, 3fh
	int	21h
	mov	ax, ds:0

	mov	bx, cs
	mov	ds, bx
	mov	[numz], ax
	mov	dx, offset new_filenm	; ds:dx -> MSDOS.NEW
	mov	ax, 3c00h
	xor	cx,cx			; normal attributes
	int	21h
	jnc	write_file
	mov	[msg_flg], OPENERR
	jmp	error_exit

write_file:
	push	ds
	mov	bx, ax			; handle of MSDOS.NEW in bx
	mov	dx, [numz]
	mov	cx, [filesize]
	sub	cx, dx			; cx-> # of bytes to write
	mov	ax, [memptr]
	mov	ds, ax			; ds:dx -> buffer to write from
	mov	ax, 04000h
	int	21h
	pop	ds
	jnc	error_exit
	mov	[msg_flg], WRITEERR


error_exit:
	cmp	[msg_flg], -1		; Q: any errors
	je	sz_done			; N: exit to dos

	mov	di, offset msg_tbl
	add	di, [msg_flg]
	mov	dx, [di]
	mov	ah, 09h
	int	21h

sz_done:
	mov	ax, 4c00h
	int 	21h
	ret



;---------------------------------------------------------------------------
;
;	Allocmem	
;
;	Inputs	: hndl= file handle
;
;	Output	: if NC
;		  filesize = size of file
;		  memptr -> mem area to read in file
;	
;		  else CY (if error)
;
;	Regs Mod:  ax, bx, cx, dx
;--------------------------------------------------------------------------


allocmem	proc	near
	mov	ax, 4202h		; move file ptr. to end
	mov	bx, hndl
	xor	cx, cx
	mov	dx, cx			; offset to fin file size
	int	21h
	jnc	alloc_mem
	mov	[msg_flg], SEEKERR
	jmp	short allocmem_done
     
alloc_mem:	
	mov	word ptr filesize, ax	; we know that MSDOS.SYS/IBMDOS.COM is not > 64K

; Allocate memory to read in MSDOS.SYS/IBMDOS.COM
	add	ax, 15			; round to nearest para
	mov	cl, 4			; convert file size in DX:AX into
	shr	ax, cl			; paragraphs


	mov	bx, ax			; # of paragraphs of MSDOS.SYS/IBMDOS.COM
	mov	ah, 48h
	int	21h
	jnc	save_ptr
	mov	[msg_flg], ALLOCERR
	jmp	short allocmem_done
save_ptr:
	mov	memptr, ax

allocmem_done:
	ret

allocmem	endp

	

filenm 		db	'MSDOS.SYS',0

new_filenm	db	'MSDOS.NEW',0



hndl		dw	-1
memptr		dw	-1
filesize	dw	-1
msg_flg		dw	-1
numz		dw	?

msg_tbl		label	word
		dw	offset _text:open_err
		dw	offset _text:modify_mem_err
		dw	offset _text:seek_err
		dw	offset _text:alloc_err
		dw	offset _text:read_err
		dw	offset _text:write_err


open_err	db	"Unable to open DOS system file"
		db	0ah,0dh,'$'
modify_mem_err	db	"Unable to modify memory alloction"
		db	0ah,0dh,'$'
seek_err	db	"Unable to seek within DOS system file"
		db	0ah,0dh
alloc_err	db	"Unable to allocate memory to read in DOS system file"
		db	0ah,0dh,'$'
read_err	db	"Unable to read in DOS system file"
		db	0ah,0dh,'$'
write_err	db	"Error during write"
		db	0ah,0dh,'$'



OPENERR		equ	0
MODMEMERR	equ	2
SEEKERR		equ	4
ALLOCERR	equ	6
READERR		equ	8
WRITEERR	equ	10



stripz_end:

_text	ends
	end 	
