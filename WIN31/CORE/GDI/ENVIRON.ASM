	title	Environment Routines
	%out	Environ
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: environ.asm
;
; Environment routines.
; 
; Created:
; Author:    
;
; 9/23/91  amitc  Made SetEnvironment return -1 when an environment is 
;	 	  deleted.
; 6/20/91  amitc  Made SetEnvironment return the number of bytes copied
;	          in the case the environment is actually modified.
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;-----------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include gdimacro.inc
        include gditype.inc
	include environ.inc
	.list



;	Exported Routines Local To GDI

	public	SearchEnv		;Search the environment


;	Other required GDI routines

	extrn	farHowLongIsIt:far	;Length of string es:di



;	Imported Kernel Routines

	ExternFP GDIAddAtom		   ;Add an atom
	ExternFP GDIDeleteAtom		   ;Delete an atom
	ExternFP GDIFindAtom		   ;Find an atom

	ExternFP GlobalFree		;Free memory from global heap
	ExternFP GlobalLock		;Lock down a global object
	ExternFP farGDIGlobalAlloc	;Allocate memory from global heap
					;  and set the owner field

ifdef   DEBUG
        ExternFP DebugFillBuffer
endif;  DEBUG

	ExternFP ANSIPrev		;Find previous character
        ExternFp GlobalSize             ; get size of environmnet

page
sBegin	data

	externw NullPortAtom		;Atom of the Null Port


EnvSize 	equ	20		;# of table entries
Envtable	db	(EnvSize * (SIZE EnvEntry)) DUP (0)

sEnd	data
page

createSeg _DCSTUFF,DCSTUFF,byte,public,CODE
sBegin	DCSTUFF
assumes cs,DCSTUFF
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; SearchEnv
;
; The Environment Table is searched for the given atom.  If the atom
; is zero, then the first free slot will be returned.  If the atom
; isn't found, then an error will be returned.
;
; NOTE:   This routine is one of them there FAR procedures that do
; not set up a FAR frame.  Since no calls are made out of this code,
; and there is no preemption, this is OK.
;
; Entry: AX = Atom to search for.
;
; Returns: ZF = 1 and BX => entry if found.
;	   ZF = 0 if not found.
;
; Error Returns: None.
;
; Registers Destroyed: BX, CX, flags.
;
; Registers Preserved: None.
;
; Calls: None.
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

SearchEnv	proc	far

	mov	bx,dataOFFSET EnvTable	;--> Environment Table
	mov	cx,EnvSize		;Set size of search

SearchEnv1:
	cmp	ax,EnvDOSFile[bx]	;Return this entry if match
	jz	SearchEnv2		;It was a match
	add	bx,SIZE EnvEntry	;--> next entry
	loop	SearchEnv1		;Search all entries
	inc	cx			;Clear 'Z'

SearchEnv2:
	ret

SearchEnv	endp
page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SansColon(LPSTR,short)
; LPSTR lpString;
; short func;
;
; Functions on a string, ignoring trailing colon.
; The passed function is performed on the given string once
; any trailing semicolon has been removed.  The original string
; isn't altered.
; Return: DX:AX = whatever return value.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	SansColon,<FAR,PUBLIC>,<si,di,ds>

	parmd	lpString		;String to use
	parmw	func			;Function index to perform


cBegin	SansColon

	les	di,lpString		;Remove colons on the end of string
	mov	ax,es
	or	ax,di
	jz	SansColon110		;Null was given, do nothing
	call	farHowLongIsIt
	dec	di			;--> null terminator

	farptr	lpNullTerm,es,di	;Find last character
	Save	<cx>			;Save string length
	cCall	ANSIPrev,<lpString,lpNullTerm>
	mov	es,dx
	mov	bx,ax
	cmp	byte ptr es:[bx],":"	;Is the last character a colon?
	jne	SansColon20		;No


;	Copy the device string to the stack, removing the colon

SansColon10:
	inc	cx			;Round to a word
	and	cl,0FEh
	mov	bx,sp			;Save old stack pointer
	sub	sp,cx			;Get the room for the string
	mov	ax,ss			;Set pointer to the string
	mov	es,ax
	mov	di,sp
	mov	dx,ds
	lds	si,lpString
	rep	movsb			;Move the string
	mov	ds,dx
	mov	byte ptr es:-2[di],cl	;Remove colon
	mov	di,sp			;es:di --> the new string
	mov	si,bx			;Save stack pointer
	jmp	short SansColon30

SansColon20:
	les	di,lpString		;Use string as is
	mov	si,sp			;Set old stack pointer

SansColon30:
	farptr	ptr1,es,di		;--> to string to use
	mov	cx,func 		;Get function to perform
	jcxz	SansColon40		;Function is GDIFindAtom

	cCall	GDIAddAtom,<ptr1>	;Convert file name into an atom
	jmp	short SansColon100


SansColon40:
	cCall	GDIFindAtom,<ptr1>


SansColon100:
	mov	sp,si			;Restore stack

SansColon110:

cEnd	SansColon

sEnd	DCSTUFF
page

createSeg _MISC,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetEnvironment(LPSTR,LPSTR,short)
; LPSTR lpDOSPort;
; LPSTR lpStuff;
; short count;
;
; Get environment data.
; If there is data in the Environemnt Table for the given
; port or filename  (i.e. COM1:), it is returned to the caller.
; If the port or filename is the same as the NullPort, then
; base the search on the device name, which is the first string
; in lpStuff.
; Return: AX = number of bytes returned if entry found, else
;	  AX = 0.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IGetEnvironment,<FAR,PUBLIC,LOADDS>,<si,di>

	parmd	lpDOSPort		;--> to device (i.e. com1:) or filename
	parmd	lpStuff 		;--> where to place stuff
	parmw	count			;Maximum bytes to copy
cBegin	GetEnvironment

ifdef   DEBUG
        mov     dx,SEG_lpStuff
        or      dx,OFF_lpStuff          ;if lpStuff=NULL, an inquiry call
        jz      GE_no_fill
        cCall   DebugFillBuffer,<lpStuff,count>
GE_no_fill:
endif;  DEBUG

	xor	ax,ax
	cCall	SansColon,<lpDOSPort,ax>;Search for the atom
	or	ax,ax
	jz	GetEnvironment40	;Show not found


;	If the atom is the NullPortAtom, then throw it out and search
;	based on the device atom, which will be created from the lpStuff
;	(its the first field in lpStuff).

	cmp	ax,[NullPortAtom]	;Is this the Null Port?
	jne	GetEnvironment20	;  No, base search on it

	cCall	GDIFindAtom,<lpStuff>	   ;See if device atom is around
	or	ax,ax			;Is atom present?
	jz	GetEnvironment40	;  No, show not found

GetEnvironment20:
	call	SearchEnv		;Try and find in Env table
	mov	ax,0			;Assume not found
	jnz	GetEnvironment40	;Not found, return zero for error


;	The atom was found in the Environment Table.  Return the
;	requested amount of data to the caller.

	mov	di,hEnvStuff[bx]	;Get handle to the OEM stuff

        cCall   GlobalSize,<di>      ; get size of environmnet
        mov     cx,SEG_lpStuff
        or      cx,OFF_lpStuff          ; if lpStuff is zero, return size
        jz      GetEnvironment40

        cmp     ax,count
        jge     GetEnvironment21        ; move minimum of the buff or size
        mov     count,ax

GetEnvironment21:

	GDIGLOBALLOCK	di		;Lock stuff down
	jcxz	GetEnvironment40	;Error, return 0

;	Note that we are about to trash DS, but since we will be
;	exiting shortly, and the only call out of here is to unlock
;	a global object, there is no need to save DS



	mov	ds,dx			;ds:si --> OEM stuff
	mov	si,ax
	mov	cx,count		;Set count for move
	mov	bx,di			;Save handle to the stuff
	les	di,lpStuff		;--> destination of move
	cld				;Move the bytes
	rep	movsb
	GDIGLOBALUNLOCK bx		;Unlock the stuff
	mov	ax,count		;Return #bytes moved

GetEnvironment40:

cEnd	GetEnvironment

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetEnvironment(LPSTR,LPSTR,short)
; LPSTR lpDOSPort;
; LPSTR lpStuff;
; short count;
;
; The given data is entered into the table for the given port.
; If the port or filename is the same as the NullPort, then
; base the search on the device name, which is the first string
; in lpStuff.
;
; If there is already data in the table, it will be replaced with
; the new data.  If the length of the new data is zero, then the
; previous table entry will be removed.
; Return: AX = 0 if error.
;	  AX = -1 if deleted.
;	  AX = length of data placed if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetEnvironment,<FAR,PUBLIC,LOADDS>,<si,di>

	parmd	lpDOSPort		;--> to name
	parmd	lpStuff 		;--> where to get stuff from
	parmw	count			;Size of the stuff

	localw	hStuff			;Handle where device stuff goes
	localb	IsNull			;Non-zero if port is null port

cBegin	SetEnvironment

	xor	ax,ax
	mov	IsNull,al		;Assume it isn't the null port
	cCall	SansColon,<lpDOSPort,ax>;Turn string into an atom
	or	ax,ax
	jz	SetEnvironment20	;Never atomized, nothing to delete


;	If the atom is the NullPortAtom, then throw it out and search
;	based on the device atom, which will be created from the lpStuff
;	(its the first field in lpStuff).

	cmp	ax,[NullPortAtom]	;Is this the Null Port?
	jne	SetEnvironment10	;  No, base search on it
	mov	IsNull,1		;Show this is the Null port

	cCall	GDIFindAtom,<lpStuff>	;See if device atom is around
	or	ax,ax			;Is atom around?
	jz	SetEnvironment20	;  No, nothing to deleted


SetEnvironment10:
	mov	di,ax			;Save the atom
	call	SearchEnv		;Try and find in Env table
	jnz	SetEnvironment20	;No entry was found

	xor	ax,ax			;Entry was found
	mov	EnvDOSFile[bx],ax	;Remove entry from the table

Stuff	equ	hEnvStuff[bx]		;Handle to the OEM stuff
	defw	Stuff

	cCall	GlobalFree,<Stuff>	;Free the device stuff
	cCall	GDIDeleteAtom,<di>	   ;Delete the atom

SetEnvironment20:
	mov	si,count		;Set length of stuff
	or	si,si			;Was this a delete?
	jnz	SetEnvironment20A	;no.
	mov	ax,-1			;return value for a delete
	jmp	SetEnvironmentExit

SetEnvironment20A:

;	Not a delete.  Need to add the new stuff.

	mov	ax,1			;Will be adding the atom
	les	bx,lpDOSPort		;Assume this isn't the null port
	cmp	IsNull,al		;Is it the null port
	jne	SetEnvironment30	;  No
	les	bx,lpStuff		;  Yes, use device name (in lpStuff)

SetEnvironment30:
	farptr	lpAtomStuff,es,bx
	cCall	SansColon,<lpAtomStuff,ax>;Turn string into an atom
	or	ax,ax
	jz	SetEnvironment80	;Error, abort
	mov	di,ax			;Save the atom

	xor	ax,ax
	farPtr	longword,ax,si
	cCall	farGDIGlobalAlloc,<longword>
	jcxz	SetEnvironment70	;No space for the stuff
	mov	hStuff,ax		;Save handle to stuff

	GDIGLOBALLOCK	ax		;Lock down destination
	jcxz	SetEnvironment60	;Lock failed
	mov	es,dx			;Set segment of destination
	mov	dx,di			;Save atom
	mov	di,ax			;Save offset of destination

	xor	ax,ax			;Find an empty slot in table
	call	SearchEnv
	jnz	SetEnvironment50	;No space, abort

	mov	EnvDOSFile[bx],dx	;Set atom
	mov	cx,si			;Set count for move
	mov	ax,hStuff
	mov	hEnvStuff[bx],ax	;Set handle to the stuff

	push	cx			;save the size being moved
	push	ds
	lds	si,lpStuff		;--> stuff to move
	cld
	rep	movsb			;Move the stuff
	pop	ds
	GDIGLOBALUNLOCK  ax		;Unlock the OEM dependant stuff
	pop	ax			;get back count moved, into ax
	jmp	short SetEnvironmentExit

SetEnvironment40:
	mov	al,1
	jmp	short SetEnvironmentExit


;	No room in the table.  Unlock the stuff

SetEnvironment50:
	mov	di,dx		;Save atom handle for later
	GDIGLOBALUNLOCK hStuff


;	Adding the atom failed.  Return the space allocated for the stuff.

SetEnvironment60:
	cCall	GlobalFree,<hStuff>


;	No space in table.  Delete the atom and return the space
;	allocated for the stuff.

SetEnvironment70:
	cCall	GDIDeleteAtom,<di>


;	Error Exit.  Return zero to show an error.

SetEnvironment80:
	xor	ax,ax			;Show error


SetEnvironmentExit:

cEnd	SetEnvironment

sEnd	nres
end
