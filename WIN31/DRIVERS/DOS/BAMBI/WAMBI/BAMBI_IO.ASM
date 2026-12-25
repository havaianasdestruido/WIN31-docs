;/*
; *                      Microsoft Confidential
; *                      Copyright (C) Microsoft Corporation 1991
; *                      All Rights Reserved.
; */

include ..\bambi.inc

PUBLIC  Get_Bambi_Hits
PUBLIC  Get_Bambi_Misses
PUBLIC 	Get_Bambi_Dirty_Elements
PUBLIC  Commit_Cache
PUBLIC  Cache_A_Drive
PUBLIC	EmulateDiskError

_TEXT	segment	public	para 'CODE'
	assume cs:_TEXT

;
; BUGBUG kill me
EmulateDiskError proc near
	push	si
	push	di
	mov	ax,MULT_BAMBI
	mov	bx,1234h
	int	2fh
	pop	di
	pop	si
	ret
EmulateDiskError endp

;
;INPUT
;	none
;OUTPUT
;	DX:AX = cache hits
;
Get_Bambi_Hits proc near

	push	si
	push	di
	mov	ax,MULT_BAMBI
	mov	bx,BAMBI_GET_STATS
	int	2fh
	cmp	ax,BAMBI_SIGNATURE
	jne	no_bambi
	mov	ax,bx
retout:
	pop	di
	pop	si
	ret
no_bambi:
	mov	dx,-1
	mov	ax,dx
	jmp	short retout
Get_Bambi_Hits endp

;
;INPUT
;	none
;OUTPUT
;	DX:AX = cache hits
;
Get_Bambi_Misses proc near

	push	si
	push	di
	mov	ax,MULT_BAMBI
	mov	bx,BAMBI_GET_STATS
	int	2fh
	cmp	ax,BAMBI_SIGNATURE
	jne	missno_bambi
	mov	dx,di
	mov	ax,si
missretout:
	pop	di
	pop	si
	ret
missno_bambi:
	mov	dx,-1
	mov	ax,dx
	jmp	short missretout
Get_Bambi_Misses endp

;
;INPUT
;	none
;OUTPUT
;	AX = # dirty elements
;
Get_Bambi_Dirty_Elements proc near

	push	si
	push	di
	mov	ax,MULT_BAMBI
	mov	bx,BAMBI_GET_STATS
	int	2fh
	cmp	ax,BAMBI_SIGNATURE
	jne	dirtyno_bambi
	mov	ax,cx
dirtyretout:
	pop	di
	pop	si
	ret
dirtyno_bambi:
	mov	dx,-1
	mov	ax,dx
	jmp	short dirtyretout
Get_Bambi_Dirty_Elements endp

;
;INPUT
;	none
;OUTPUT
;	none
Commit_Cache proc near
	push	ds
	push	es
	push	si
	push	di
	mov	ax,MULT_BAMBI
	mov	bx,BAMBI_COMMIT_ALL
	int	2fh
	pop	di
	pop	si
	pop	es
	pop	ds
	ret
Commit_Cache endp


;
;INPUT
;	unit # (0 based) of drive
;	function # 0 = get, 1 = enable read cacheing, 2 = disable read cacheing
;			    3 = enable write cacheing,4 = disable write cacheing			
;OUTPUT
;	al = drive cache info
;
Cache_A_Drive proc near
	push	bp
	mov	bp,sp
	mov	dx,[bp+6]	;function#
	mov	bp,[bp+4]   	;drive unite
	push	si
	push	di

	mov	ax,MULT_BAMBI
	mov	bx,BAMBI_CACHE_DRIVE
	;xor	dx,dx
	int	2fh
	cmp	ax,BAMBI_SIGNATURE
	jne	cacheno_bambi
	mov	al,dl
	xor	ah,ah
cacheout:
	pop	di
	pop	si
	pop	bp
	ret	4
cacheno_bambi:
	mov	ax,-1
	jmp	short cacheout
Cache_A_Drive endp

_TEXT ends

end
