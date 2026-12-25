PAGE 58,132
;******************************************************************************
TITLE attch386.asm - attaches Win386.386 onto Win386.EXE
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988
;
;   Title:	attch386.asm - attaches Win386.386 onto Win386.EXE
;
;   Version:	1.00
;
;   Date:	30-Aug-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   30-Aug-1988 RAP
;
;==============================================================================

; Combine the Win386.386 image file (produced with xlink) into the Win386.EXE
; file in a manner similar to the new EXE format used by Windows.
;
; The offset to the new EXE header at offset 3Ch is set the same as in the
; Windows EXE format, in this case it will always point to one byte past the end
; of the original EXE file.  The header for this combination is then the 4 bytes
; 'W386' followed by the complete contents of the Win386.386 file.
;
;    offset 3Ch   [hhhh] = offset to start of new header
;
;    offset hhhh  ['W386'] the id of the new header
;    offset hhhh+4	   the contents of Win386.386



	DOSSEG
	.MODEL SMALL
	.STACK 10h			    ; just avoid the link warning
					    ; a new stack is actually created
					    ; at run-time

	.CODE

buf_size = 8000h

	ASSUME DS:_TEXT
start:
	mov	ax, cs
	mov	ds, ax
	mov	ss, ax
	mov	sp, OFFSET stk

	mov	ah, 9
	mov	dx, OFFSET banner
	int	21h

	mov	ax, 3D02h		    ; open Win386.EXE readwrite
	mov	dx, OFFSET win386_exe
	int	21h
	jnc	short oEXE
	jmp	err1
oEXE:
	mov	[win386_exe], ax

	mov	ax, 3D00h		    ; open Win386.386 readonly
	mov	dx, OFFSET win386_386
	int	21h
	jnc	short o386
	jmp	err2
o386:
	mov	[win386_386], ax

	mov	ax, 4200h		    ; seek to new header offset
	mov	bx, [win386_exe]
	xor	cx, cx
	mov	dx, 3Ch
	int	21h

	mov	ah, 3Fh
	mov	cx, 4
	mov	dx, OFFSET hdr_ptr
	int	21h

	cmp	word ptr [hdr_ptr], 0
	jnz	already_set
	cmp	word ptr [hdr_ptr+2], 0
	jnz	already_set

	mov	ax, 4202h		    ; find end of file
	mov	bx, [win386_exe]
	xor	cx, cx
	xor	dx, dx
	int	21h
	mov	word ptr [hdr_ptr], ax
	mov	word ptr [hdr_ptr+2], dx

	mov	ah, 40h 		    ; write new header id
	mov	bx, [win386_exe]
	mov	cx, 4
	mov	dx, OFFSET hdr_id
	int	21h

copy_lp:
	mov	ah, 3Fh
	mov	bx, [win386_386]
	mov	cx, buf_size
	mov	dx, OFFSET stk
	int	21h
	or	ax, ax
	jz	short copy_done

	mov	cx, ax
	mov	ah, 40h 		    ; write ptr to new header
	mov	bx, [win386_exe]
	mov	dx, OFFSET stk
	int	21h
	jmp	copy_lp

copy_done:
	mov	ah, 3Eh
	mov	bx, [win386_386]
	int	21h

	mov	ax, 4200h		    ; seek to new header offset
	mov	bx, [win386_exe]
	xor	cx, cx
	mov	dx, 3Ch
	int	21h

	mov	ah, 40h 		    ; write ptr to new header
	mov	cx, 4
	mov	dx, OFFSET hdr_ptr
	int	21h

	mov	ah, 3Eh
	mov	bx, [win386_exe]
	int	21h

	mov	ah, 9
	mov	dx, OFFSET done
	int	21h
	mov	ax, 4C00h
	int	21h

;------------------------------------------------------------------------------
already_set:	; new header already attached
	mov	ah, 3Eh 		    ; close the open EXE file
	mov	bx, [win386_exe]
	int	21h
	mov	ah, 3Eh 		    ; & close the open 386 file
	mov	bx, [win386_386]
	int	21h
	mov	dx, OFFSET attached
	jmp	short error_exit

;------------------------------------------------------------------------------
err1:	;win386.exe not found
	mov	dx, OFFSET no_exe
	jmp	short error_exit

;------------------------------------------------------------------------------
err2:	;win386.386 not found
	mov	ah, 3Eh 		    ; close the open EXE file
	mov	bx, [win386_exe]
	int	21h
	mov	dx, OFFSET no_386


error_exit:
	mov	ah, 9
	int	21h
	mov	ax, 4C01h
	int	21h


;==============================================================================

win386_exe	label word
	db	'Win386.EXE', 0
win386_386	label word
	db	'Win386.386', 0

hdr_ptr dd	0
hdr_id	db	'W386'

banner	db	'Attch386  v1.0  30.Aug.88', 13, 10
	db	'  attaches Win386.386 onto Win386.EXE', 13, 10, '$'

done	db	'Win386.386 attached to Win386.EXE successfully', 13, 10, '$'
attached db	'Win386.386 is already attached to Win386.EXE', 13, 10, '$'
no_exe	db	'Win386.EXE not found in current directory', 13, 10, '$'
no_386	db	'Win386.386 not found in current directory', 13, 10, '$'

	db	100h DUP(?)
stk	label	byte

end start
