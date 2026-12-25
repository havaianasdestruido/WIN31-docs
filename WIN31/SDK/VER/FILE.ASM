;*************************************************************************
;*  FILE.ASM
;*
;*	Assembly language routines to handle file I/O to and from large
;*	blocks
;*
;*************************************************************************

;** Set up values for cMacros
?PLM	=	1			;PASCAL-style parameter handling
?WIN	=	0			;No Windows prolog/epilog

	INCLUDE	cMacros.INC		;Include the file

;** Functions

sBegin	CODE
	assumes CS,CODE

;//  int FileOpen(
;//	char FAR *lpstrName,
;//	WORD wMode)
;//
;//	Opens an existing file.  Error codes are returned as negative
;//	numbers, valid file handles as positive numbers.

cProc	FileOpen, <PUBLIC>, <si,di>
	parmD	lpstrName
	parmW	wMode

cBegin
	push	ds			;Save the automatic data segment
	mov	ah,3dh			;Open file with handle
	mov	al,BYTE PTR wMode	;Get the file mode
	lds	dx,lpstrName		;Get a far pointer to the name
	int	21h			;Call DOS
	jnc	FO_End			;File opened OK
	neg	ax			;Return error code as negative
FO_End:	pop	ds			;Restore the proper DS
cEnd


;//  void FileClose(
;//	int fh)
;//
;//	Closes a file.

cProc	FileClose, <PUBLIC>, <si,di>
	parmW	fh

cBegin
	mov	ah,3eh			;Close file function
	mov	bx,fh			;Get the handle
	int	21h			;Close the file
cEnd


;//  short FileRead(
;//	int fh,
;//	void FAR *lpBlock,
;//	WORD wCount)
;//
;//	Reads from a currently opened file into a far buffer.  The
;//	size of the block read must be less than 64K.

cProc	FileRead, <PUBLIC>, <si,di>
	parmW	fh			;File handle
	parmD	lpBlock			;Far pointer to memory block
	parmW	wCount			;Count of bytes to read

cBegin
	mov	ah,3fh			;Read file request
	mov	bx,fh			;Get the file handle
	mov	cx,wCount		;Get the number of bytes to read
	push	ds			;Save the static data segment
	lds	dx,lpBlock		;Load DS:DX with the pointer
	int	21h			;Call DOS
	pop	ds			;Restore the data segment
	jnc	FR_End			;No error, get out
	mov	ax, -1			;Return error number

FR_End:
cEnd


;//  DWORD FileSeek(
;//	int fh,
;//	LONG dwPos,
;//	WORD wType)
;//
;//	Positions the file pointer and returns a pointer to the new position.

cProc	FileSeek, <PUBLIC>, <si,di>
	parmW	fh
	parmD	dwPos
	parmW	wType

cBegin
	mov	ah,42h			;Move file pointer function
	mov	al,BYTE PTR wType	;Get seek type
	mov	bx,fh			;Get file handle
	mov	dx,WORD PTR dwPos	;Get low word
	mov	cx,WORD PTR dwPos + 2	;Get high word
	int	21h			;Call DOS
	jnc	FS_End			;Seek OK
	xor	dx,dx			;Clear high word
	mov	ax,-1			;Return error
FS_End:
cEnd

sEnd
	END

