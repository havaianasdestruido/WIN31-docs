; /*  int
;  * lstrcmp (first, last)
;  *
;  * ARGUMENTS
;  *  two strings to compare lexically
;  * DESCRIPTION
;  *  compare the strings and return results.
;  * SIDE EFFECTS
;  *  none
;  * RETURNS
;  *  0 if strings equal, negative int if first<last, positive if first>last
;  */
;
;  int
; lstrcmp (first, last)
;	char *first, *last;
;	{
;	while (*first && *first == *last)
;		{
;		first++;
;		last++;
;		}
;	return(*first - *last);
;	}
;
;*********************
; lstrcmp (first, last)
;
; compare strings and return 0 if equal, -1 if first<last, +1 if first>last
; lexically
;
; written by randy nevin, microsoft, 10/26/83
; copyright (c) microsoft corporation, 1984

	title	fstr

	include	version.inc
	.xlist
	include	cmacros.inc
	.list

sBegin	code

	assumes	cs,code
	assumes	ds,data

cProc   lstrcmp,<PUBLIC>,<>

	parmdp	first
	parmdp	last

cBegin
	push	di
	push	si

if sizeD
	push	ds		; save ds
	lds	si,first	; si=pointer to first (ds=segment part)
	les	di,last		; di=pointer to last (es=segment part)
else
	mov	si,first	; si=pointer to first
	mov	di,last		; di=pointer to last
	push	ds		; fix es for small/middle model
	pop	es
endif

	mov	bx,di		; save last pointer
	xor	ax,ax		; clear ax
	mov	cx,-1
repne	scasb			; find null & count bytes
	inc	cx		; cx=-strlen-1
	neg	cx		; cx=strlen+1
	mov	di,bx		; restore last pointer
repe	cmpsb			; cmp while equal
	mov	al,[si-1]
	xor	cx,cx

if sizeD
	cmp	al,es:[di-1]	; first-last
else
	cmp	al,[di-1]	; first-last
endif

	jb	lastbig

	je	toend

firstbig:			; first string is bigger
	dec	cx		; make FFFE so 'not' will make 0001
	dec	cx

lastbig:			; last string is bigger
	not	cx		; return -1

toend:
	mov	ax,cx		; return value

if sizeD
	pop	ds		; restore ds
endif

	pop	si
	pop	di
cEnd


; /*  char *
;  * lstrcpy (dest, source)
;  *
;  * ARGUMENTS
;  *  space to receive a string, and string to copy into it
;  * DESCRIPTION
;  *  copy a string to the destination; assume enough room.
;  * SIDE EFFECTS
;  *  fills destination string
;  * RETURNS
;  *  pointer to destination string
;  */
;
;  char *
; lstrcpy (dest, source)
;	char *dest, *source;
;	{
;	char *start = dest;
;
;	while (*dest++ = *source++)
;		;
;	return(start);
;	}
;
;**********************
; lstrcpy (dest, source)
;
; copy the source string to the dest string
;
; written by randy nevin, microsoft, 10/25/83
; copyright (c) microsoft corporation, 1984


cProc   lstrcpy,<PUBLIC>,<>

	parmdp	dest
	parmdp	sorc

cBegin
	push	di
	push	si

if sizeD
	push	ds		; save ds
	les	di,sorc		; di=pointer to source (es=segment part)
	push	es		; ds points there too
	pop	ds
else
	push	ds		; fix es for small/middle model
	pop	es
	mov	di,sorc		; di=pointer to source
endif

	mov	si,di		; si saves source pointer
	xor	ax,ax		; clear ax
	mov	cx,-1		; count bytes negatively
repne	scasb			; find null & count bytes
	inc	cx		; cx=-strlen-1
	neg	cx		; cx=strlen+1

if  sizeD
	les	di,dest		; di=dest pointer (es=segment part)
else
	mov	di,dest		; di=dest pointer
endif

	mov	dx,di		; dx saves dest address
rep	movsb			; copy the string
	mov	ax,dx		; return value: dest addr

if sizeD
	mov	dx,es		; segment part of dest addr
	pop	ds		; restore ds
endif

	pop	si
	pop	di
cEnd

; /*  int
;  * strlen (string)
;  *
;  * ARGUMENT
;  *  string to find length of
;  * DESCRIPTION
;  *  compute length of the string (non-null chars).
;  * SIDE EFFECTS
;  *  none
;  * RETURNS
;  *  length of string not counting terminating null
;  */
;
;  int
; lstrlen (string)
;	char *string;
;	{
;	int length = 0;
;
;	while (*string++)
;		length++;
;	return(length);
;	}
;
;****************
; lstrlen (string)
;
; return the length of the string (not including the null)
;
; written by randy nevin, microsoft, 10/25/83
; copyright (c) microsoft corporation, 1984


cProc   lstrlen,<PUBLIC>,<>

	parmdp	string

cBegin
	push	di

if sizeD
	les	di,string	; di=pointer to string (es=segment part)
else
	push	ds		; fix es for small/middle model
	pop	es
	mov	di,string	; di=pointer to string
endif

	xor	ax,ax		; null byte
	mov	cx,-1
repne	scasb			; find null & gather byte count
	mov	ax,cx		; ax=-count of bytes including null + (-1)
	inc	ax
	inc	ax		; ax=-count of non-null bytes
	neg	ax		; ax=+count of non-null bytes
				; return value: byte count
	pop	di
cEnd

;/*
; * lstrcat.asm:
; *
; * Copyright (C) Microsoft Corporation 1988.
; * All Rights reserved.
; */
; /*  char *
;  * lstrcat (front, back)
;  *
;  * ARGUMENTS
;  *  string to receive concatenated part; string to supply that part
;  * DESCRIPTION
;  *  attach the back to the front. assume enough room in front string.
;  * SIDE EFFECTS
;  *  changes front string
;  * RETURNS
;  *  pointer to front string
;  */
;
;  char *
; lstrcat (front, back)
;	char *front, *back;
;	{
;	char *start = front;
;
;	while (*front++)
;		;
;	front--;
;	while (*front++ = *back++)
;		;
;	return(start);
;	}
;
;*********************
; lstrcat (front, back)
;
; concatenate back (source) onto front (dest); return front's address
;
; written by randy nevin, microsoft 10/25/83
; copyright (c) microsoft corporation, 1984

cProc   lstrcat,<PUBLIC>,<di,si>

	parmdp	front
	parmdp	back

cBegin

if sizeD
	push	ds		; save ds
	les	di,front	; di=dest addr, es=segment part
else
	push	ds		; fix es for small/middle model
	pop	es
	mov	di,front	; di=dest addr
endif

	mov	dx,di		; dx=dest addr (save for return value)
	xor	ax,ax		; search value (null)
	mov	cx,-1		; so it won't stop scan
repne	scasb			; find null byte
	dec	di		; di points to dest null terminator
	mov	si,di		; si   "    "   "    "       "

if sizeD
	push	es		; save dest segment part
	les	di,back		; source addr (es=segment part)
else
	mov	di,back		; source addr
endif

	mov	bx,di		; bx saves back pointer
	mov	cx,-1		; count the bytes negatively
repne	scasb			; find null byte & get source length
	inc	cx		; cx=-count of bytes in source string
				;    (including null)
	neg	cx		; cx=+count
	mov	di,si		; di points to dest null terminator
	mov	si,bx		; si points to source

if sizeD
	push	es		; make ds point to back
	pop	ds
	pop	es		; restore dest pointer
endif

rep	movsb			; concatenate the strings
	mov	ax,dx		; return value: dest addr

if sizeD
	mov	dx,es		; segment part of addr
	pop	ds		; restore ds
endif

cEnd

sEnd
	end
