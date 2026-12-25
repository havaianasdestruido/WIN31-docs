;;	TITLE	USERPRO - interface to system.INI file
;----------------- include files -----------------------------------

include user.inc

;----------------- define useful macros ----------------------------

incptr	macro	s1,s2
ifdef	DBCS
	push	ax
	push	dx
	push	s1
	push	s2
	call	AnsiNext
	mov	s2,ax
	mov	s1,dx
	pop	dx
	pop	ax
else
	inc	s2
endif
endm

decptr	macro	s1,s2,s3
ifdef	DBCS
	push	ax
	push	dx
	push	s1
	push	s3
	push	s1
	push	s2
	call	AnsiPrev
	mov	s2,ax
	mov	s1,dx
	pop	dx
	pop	ax
else
	dec	s2
endif
endm

smov	macro s1,s2
	push	s2
	pop	s1
endm

W_Error	MACRO	pstring
	lea	ax,pstring
	jmp	prt_err
ENDM

ScanTo	MACRO	StopAt
	mov	al, StopAt
	mov	cx, -1
	repne	scasb
ENDM

ScanBack MACRO	StopAt
	std
	mov	al, StopAt
	mov	cx, di
	inc	cx
	repne	scasb
	inc	di			; Leave pointing to StopAt
	cld
ENDM

;------------------ define variables needed for reading --------------

sysbuffer	dw	0		
HeapSizekb	dw	0		;minimum heap size	
SwapPath1	db	68	dup(0)	;swap path 1
SwapPath2	db	68	dup(0)	;swap path 2
MinUserSp1	dw	0		;min space to be left on disk 1
MinUserSp2	dw	0		;min space to be left on disk 2
Current_Dir	db	64 dup	(0)	;
ffdisk	db	0
frdisk	db	0

;-------------------- routines to read system.ini -----------------------

;---------------------------------------------------------------;
;								;
; Read_From_SysIni:						;
;								;
;---------------------------------------------------------------;

Read_From_SysIni proc near

	mov	dx,cs
	mov	ds,dx
	mov	es,dx			;ensure cs=ds=es
IFDEF	DBCS
	call	GetDBCSLeadByteTable
ENDIF
	lea	bx,sysini		;find system.ini
	sub	bx,systemlen			
	call	find_exe		;find the full name
	jc	PreSysBufferAlloc	;get out.

	lea	di,sysini
	lea	si,exename
	call	strcpy			;copy it.
	
	call	Alloc_Sys_Buffer	;allocate buffer to read system.ini
IFDEF	DEBUG
	jnc	@F
; cannot occur, we have already checked that enough mem is available
; for windows to RUN. This is greater than fa00h
	W_Error Err_Low_On_Mem		;not enough memory to read system.ini
@@:
ENDIF
	lea	dx,sysini		;ds:dx -> name of file
	mov	ax,3d00h		;open file
	int	21h
	jc	PastSysBufferAlloc

	mov	bx,ax			;save handle
	mov	ax,3f00h		;read from file
	mov	ds,sysbuffer		;
	xor	dx,dx			;ds:dx -> allocated buffer
	mov	cx,0fa00h		;read as much as possible
	int	21h	
	jc	PastSysOpen		;close file, get out.
	mov	ds,cs:sysbuffer		
	mov	si,ax
	inc	si
	mov	byte ptr ds:[si],LINEFEED
	inc	si
	mov	byte ptr ds:[si],0	;terminate it with LINEFEED and 0
	clc
PastSysOpen:
	pushf				;save flags.
	mov	ax,3e00h
	int	21h			;close file
	popf
	jc	PastSysBufferAlloc	;error in reading file.
	call	read_var
PastSysBufferAlloc:
	call	Free_Sys_Buffer		;free the buffer 
PreSysBufferAlloc:
	ret
Read_From_SysIni endp


;-----------------------------------------------------------------------;
;
; Alloc_Sys_Buffer
;
;-----------------------------------------------------------------------;

Alloc_Sys_Buffer proc

	mov	ah,48h
	mov	bx,0fa0h
	int	21h
	mov	sysbuffer,ax		;save segment
	ret

Alloc_Sys_Buffer endp

;-----------------------------------------------------------------------;
;
; Free_Sys_Buffer
;
;-----------------------------------------------------------------------;

Free_Sys_Buffer proc near

	mov	ax,sysbuffer
	mov	es,ax
	mov	ah,49h
	int	21h
	ret

Free_Sys_Buffer endp

;-----------------------------------------------------------------------;
;									;
; ShrinkTo64kb								;
;									;
;-----------------------------------------------------------------------;

ShrinkTo64kb proc near

	push	es
	push	cs
	pop	es
	mov	ah,4ah
	mov	bx,1010h		;desired size
	int	21h
	pop	es
	ret

ShrinkTo64kb endp

;-----------------------------------------------------------------------;
;									;
; Read_var								;
;									;	
; reads variables from buffer						;
;-----------------------------------------------------------------------;

read_var proc near

	push	cs
	pop	ds			;ds = cs

;find netheapsize

	cmp	NetBiosPresent,1
	jnz	skipnetheapsize		;skip if no netbios.

	mov	HeapSizekb,0
	lea	si,szStandard
	lea	di,szNetHeapSize
	smov	es,ds			;es = ds
	mov	ax,0			;default zero. 
	call	GetProfileInt
	or	ax,ax			;is it zero ?
	jz	skipnetheapsize		;no need to fix this.
	add	ax,4			;for the switcher.
	mov	HeapSizekb,ax		;this is the size of heapsize

skipnetheapsize:

;find globalheapsize

	lea	si,szsection
	lea	di,szGlobalHeapSiz
	smov	es,ds
	mov	ax,0
	call	GetProfileInt
	add	ax,HeapSizekb
	mov	HeapSizekb,ax

;find swapdisk

	lea	si,szsection
	lea	di,szSwapDisk
	lea	ax,SwapPath1
	smov	es,ds
	call	GetProfileString	;Not interested in results.	
	jc	@F
	call	CheckForAltP		;check for alternate path.

@@:

;find MinUserSpace

	lea	si,szSection
	lea	di,szMinUserSpace
	mov	ax,0
	smov	es,ds
	call	GetProfileInt		
	jnc	@F			;is there MinUserSpace entry
	mov	MinUserSp1,0		;NO 
	mov	MinUserSp2,0		;defaults are 0s.
	ret
@@:
	call	CheckForAltM		;check for alternate minimum value.
	ret

read_var endp

;---------------------------------------------------------------------
;
; CheckForAltP:
;
;	checks for alternate swap path.
;
;	es:di must be a space
;
;---------------------------------------------------------------------

CheckForAltP	proc near

	lea	si,SwapPath2
	call	GetNextChar		;get next char
	or	al,al
	jz	NoAltP
	cmp	al,CARRETURN
	jz	NoAltP

CAP_Loop:

	call	GetNextChar
	or	al,al
	jz	@F
	cmp	al,CARRETURN
	jz	@F
	mov	byte ptr [si],al
	inc	si
	inc	di
	jmp	short CAP_Loop
@@:
	mov	byte ptr [si],0	

NoAltP:

	ret

CheckForAltP	endp

;-----------------------------------------------------------------------;
;
; CheckForAltM:
;
;	Checks for alternate swap path's minimum space value.
;
; return value:
;
;	ax= Minimum user space on drive 1
;
;-----------------------------------------------------------------------;

CheckForAltM	proc	near
	
	mov	MinUserSp1,ax		
	call	GetNextChar
	or	al,al
	jz	NoAltM
	cmp	al,CARRETURN
	jz	NoAltM
	xor	ax,ax
	call	AtoI				; call ATOI
	mov	MinUserSp2,ax
NoAltM:
	ret

CheckForAltM	endp

;-----------------------------------------------------------------------;
;
; GetProfileString
;
;
; Gets the integer value for the keyword field.				;
; 									;
; Entry:								;
;	DS:SI -> Name of section					;
;	ES:DI -> name of keyword				        ;
;	DS:AX -> To save in						;
; Returns:								;
;									;
;-----------------------------------------------------------------------;

GetProfileString proc near

	push	ax			; save default value.

	call	GetString

; ES:DI -> ptr to string.

	pop	si			; get back default value.
	jc	StringDone		; if carry set, get out. 

; Now es:di+1 -> points to correct entry
; Copy it into ds:si

	inc	di
	call	GetNextChar		; get next character on the same line.
GPS_Copy:
	mov	al,byte ptr es:[di]	; get the char
	cmp	al,SPACE
	jz	StringCopied
	cmp	al,TAB
	jz	StringCopied
	cmp	al,CARRETURN
	jz	StringCopied
	or	al,al
	jz	StringCopied		; get out if delimiter
	mov	byte ptr ds:[si],al	; copy it
	inc	si
	inc	di
	jmp	short GPS_Copy		

StringCopied:	
	mov	byte ptr ds:[si],0		; NULL terminate it.	
	clc	

StringDone:

	ret

GetProfileString endp

;-----------------------------------------------------------------------;
; GetProfileInt								;
; 									;
; Gets the integer value for the keyword field.				;
; 									;
; Entry:								;
;	DS:SI -> Name of section					;
;	ES:DI -> name of keyword				        ;
; 									;
; Returns:								;
;	AX = nKeyValue							;
;									;
; Error Returns:							;
; 									;
; Registers Preserved:							;
;	DI,SI,DS							;
;									;
; Registers Destroyed:							;
;	BX,CX,DX,ES							;
;									;
; Calls:								;
; 									;
; History:								;
; 									;
;-----------------------------------------------------------------------;

GetProfileInt proc near

	push	ax			;save default value.
	call	GetString

; ES:DI -> ptr to string.

	pop	ax			; get back default value.
	jc	IntDone			; if carry set, get out. 

	inc	di
	call	GetNextChar

; AtoI function, CX has count of characters, AX is result, DS:SI is string.

	xor	ax,ax
AtoI:	
	mov	dx,10
	mov	bl,es:[di]
	sub	bl,'0'
	jc	AtoIDone
	cmp	bl,10
	jnc	AtoIDone
	inc	di
	mul	dx
	xor	bh,bh
	add	ax,bx
	loop	AtoI
AtoIdone:
	clc
intdone:
	ret

GetProfileInt	endp

;-----------------------------------------------------------------------
;
; bufferInit:
;
;-----------------------------------------------------------------------

bufferInit proc near

	mov	es,sysbuffer
	xor	di,di

	ret
bufferInit endp

;------------------------------------------------------------------------
;
; GetString
;
; Entry:
;	es:di -> name of keyword
;	ds:si -> name of section
;
; returns es:di -> pointing to char after keyword=.
;
;------------------------------------------------------------------------

GetString proc near
	push	ds			;save ds
	push	es
	push	di			;save es:di
	call	bufferInit		;returns es:di -> buffer
	call	FindSection
	pop	si
	pop	ds			;ds:si -> keyword
	jc	StringNotFound		;can't find section.
	call	FindKey			
	jc	StringNotFound		;can't find keyword in section
	clc
StringNotFound:
	pop	ds			;restore ds.
	ret
GetString endp

;------------------------------------------------------------------------
;
; FindSection:
; Entry:
;	es:di	-> buffer terminated by LINEFEED and 0
;	ds:si	-> name of section
;	
; Scan through buffer, looking for section.
;-------------------------------------------------------------------------

FindSection proc near

SS1:
	cmp	byte ptr es:[di],SECT_LEFT ; see if it's a section header
	jne	SS2
	push	si			; save si	
	inc	di
	mov	bl,SECT_RIGHT
	call	strcmpi			; case insensitive compare
	pop	si			; get back si.
	je	SSfound			; terminate on SECT_RIGHT
SS2:
	ScanTo	LINEFEED
	cmp	byte ptr es:[di], 0
	jne	SS1

; If it gets here, there wasn't a match.

	stc				; Fail
	jc	SSdone

SSfound:
	ScanTo	LINEFEED		; read to beginning of first keyline
	clc				; Success

SSdone:
	ret
FindSection endp

;--------------------------------------------------------------------------
;
; FindKey
;
;	es:di -> somewhere in buffer terminated by LINEFEED and 0
;	ds:si -> keyword null terminated.	
;
;--------------------------------------------------------------------------
	
FindKey proc near

FK_Next:
	mov	al,es:[di]
	or	al,al
	jz	FK_NoMatch
	cmp	al,SECT_LEFT
	jz	FK_NoMatch

	push	si
	mov	bl,'='			; term on =.
	call	strcmpi			; case insensitive compare, term on 0
	pop	si
	je	FK_Found		; es:di has result string

	ScanTo	LINEFEED
	jmp	short FK_Next

FK_NoMatch:
	stc
	jc	FK_Done
FK_Found:
	clc
FK_Done:
	ret

FindKey endp


;---------------------------------------------------------------------------
;
; strcmpi
;
; Case insensitive string compare.
;
; es:di and ds:si point to strings.
; ds:si points to an English string.
; es:di should be terminated by the char in bl
; ds:si is null terminated
; 
; Exit:
;	zero flag set -> success es:di -> char in bl or zero.
;	NZ	      -> failure.
;	
; Uses:
;	ax,di,si
;---------------------------------------------------------------------------

strcmpi PROC	NEAR

stci10:
	call	GetNextChar		; get next char from es:di in al
	cmp	al,bl			; are we at the end of the string 
	jnz	stci15			; no.

; yes, set zero if at end of ds:si, else continue.

	mov	al,[si]			; are we at the end of the string
	or	al,al
	jz	stciex			; yes, get out.

stci15:
	call	MyLower
stci30:
	mov	ah,[si]
	xchg	al,ah
	call	MyLower
	xchg	ah,al
stci40:
	inc	si
	inc	di
	cmp	al,ah			; Still matching chars?
	jz	stci10			; Yes, go try the next char.
	ret				; match was not found.

stciex:

; match was found. skip till the delimiter

	mov	al,es:[di]
	or	al,al
	jz	@F
	cmp	al,bl
	jz	@F
	inc	di
	jmp	short stciex
@@:		
	ret

strcmpi ENDP

;-----------------------------------------------------------------------;
;									;
; MyLower								;
;									;
; Converts an uppercase character to lowercase.				;
; lower case stuff will be done only on Single byte English characters. ;
;-----------------------------------------------------------------------;

MyLower	proc near
	cmp	al,'A'
	jb	MyLower_Ret
	cmp	al,'Z'
	ja	MyLower_Ret
	add	al,'a' - 'A'		;convert to lower case.
MyLower_Ret:
	ret
MyLower endp

;----------------------------------------------------------------------
;
; GetNextChar
;	Tab, Space, are single byte characters.
;----------------------------------------------------------------------

GetNextChar proc near

GNC:
	mov	al,es:[di]
	cmp	al,TAB			;is this a tab ?
	jnz	@F
	inc	di
	jmp	short GNC
@@:
	cmp	al,SPACE		;is this a space ?
	jnz	@F
	inc	di
	jmp	short GNC
@@:

	ret
GetNextChar endp


;--------------------------------------------------------------------
;
; FindSwapPath
;
;	looks in SwapPath1 + [AX*80] to find if that is NULL.
;	If not, 
;		it copies the swap path.
;	Else   
;		It searches if c:\tmp exists
;	If it does not, then it decides the default to be 
;	C:\
;
;--------------------------------------------------------------------- 

FindSwapPath	proc	near

	mov	bl,68
	mul	bl			;to get at right swap path
	lea	si,SwapPath1
	add	si,ax			;ds:si -> right swap path
	lea	di,gresSwitchInfo
	lea	di,[di].Swap_Path1
	add	di,ax			;point to correct swap path.

	mov	bl,[si]			;get first char of Swap path
	or	bl,bl			;is it zero ?
	jnz	@F
	call	GetTempDir 		;search in default manner
	ret
@@:
	call	strcpy			;copy the path	
;es:di is ripe for testing.
	mov	al,'\'
ifdef	DBCS
	push	ax
	push	bx
	call	AnsiPrev
	pop	bx
	pop	ax
	cmp	al,es:[di]
	jz	@F			;we have already gone back.
	call	AnsiNext
else	
	cmp	byte ptr es:[di-1],al  	;is this terminated by '\' ?
	jnz	@F			;No, add '\'0
	dec	di			;override it
endif
@@:
	mov	byte ptr es:[di],'\'
	inc	di
	mov	byte ptr es:[di],0	;NULL terminate it.
	ret

FindSwapPath	endp

;---------------------------------------------------------------
;
; Return the drive letter of a good disk to put a temp file on
;	usage:
;		returns x where x is the first fixed disk drive
;		If none, then returns first removable disk drive.
;		
;---------------------------------------------------------------

GetTempDrive	proc	near

	mov	bl,0			

GTD_Search:
@@:
	inc	bl
	cmp	bl,27			;max num drives = 26
	jz	@F			;we have looked at them all.
	mov	ax,4408h		;get drive info in ax
	int	21h
	jnc	localdrive
  ;
  ; 4408 not supported (network drives)
  ;
  	mov	ax,4409h
	int	21h
	jc	@B			; error => no drive
  ;
  ; Drive bl is a network drive 
  ;
  	jnc	SHORT fixed		; is a fixed drive, get out.

localdrive:
	and	ax,1			;test type of medium
	jnz	fixed

	cmp	frdisk,42h		;greater than B
	ja	@B			;have found acceptable removable disk
	add	bl,'A' - 1
	mov	frdisk,bl		;save first removable drive letter
	sub	bl,'A' - 1
	jmp	short GTD_Search
fixed:
	add	bl,'A' - 1
	mov	ffdisk,bl
	
@@:	
	ret

GetTempDrive	endp

;---------------------------------------------------------------
;
; GetTempDir
;	es:di -> directory name
;---------------------------------------------------------------

GetTempDir proc	near

	push	di

	call	GetTempDrive
	mov	al,ffdisk		;check if fixed medium is available
	or	al,al			;if not then look at frdisk
	jnz	@F
	mov	al,frdisk
@@:
	mov	byte ptr es:[di],al
	inc	di
	mov	byte ptr es:[di],':'
	inc	di			;now we have def_drive:ptr
	
;get environment

	push	ds
	mov	bx,ds
	mov	ax,ds:[02ch]		;get ENVIRONment address
	mov	ds,ax
	xor	si,si
	cld
stmp2:
	lodsw
	or	al,al			; no more enviroment
	jz	stmpNo

	cmp	ax,'ET'			; Look for TEMP=
	jne	stmp3
	lodsw
	cmp	ax,'PM'
	jne	stmp3
	lodsb
	cmp	al,'='
	je	stmpYes
stmp3:	lodsb
	or	al,al
	jnz	stmp3
	jmp	stmp2
stmpYes:
	cmp	byte ptr ds:[si+1],':'	; if there is a drive, we have stopped.
	jne	stmpnodrive		
	dec	di			;temp variable specifies a drive
	dec	di			;copy the whole value.
stmpnodrive:
	lodsb				;copy the value of temp.
	or	al,al
	jz	stmpNo
	stosb
	jmp	stmpnodrive
stmpNo:
	mov	ax,'\:'
	cmp	word ptr es:[di-2],ax	; just root of a drive ?
	mov	al,'\'
	jz	stmpRootOfDrive		; yes.
	cmp	byte ptr es:[di-1],':'	; just drive ?
	jnz	stmpNoF			; NO
	mov	byte ptr es:[di],al	; make it root of drive.
	inc	di
stmpRootOfDrive:
	mov	byte ptr es:[di],al	; add extra '\'
	inc	di
stmpNoF:
	cmp	byte ptr es:[di-1],al	; is this \ terminated ?
	jnz	stmpNoBS		; NO
	dec	di			; remove '\'
stmpNoBS:
	mov	cx,di
	mov	byte ptr es:[di],0	; NULL terminate it.
	pop	ds

; Now check if this swap path is valid !!

	pop	di			;es:[di] -> drive
;get current directory
	mov	ah,19h
	int	21h			;get current drive
	inc	al			;Drive A = 0
	mov	dl,al			;has to be in dl
	lea	si,Current_Dir
	add	al,'A' - 1
	mov	byte ptr [si],al
	inc	si
	mov	byte ptr [si],':'
	inc	si			;because 47h does not return drive
	mov	byte ptr [si],'\'
	inc	si
	mov	ah,47h
	int	21h

;set directory to swappath
	
	mov	dx,di			;ds:dx -> name of dest.			
	call	setWDirectory		;set it
	
	jnc	Reset_Dir		;we could set , No problem
	
;Because we could not do this, reset es:di but es=ds 
	mov	al,ffdisk
	or	al,al
	jnz	@F			;fixed drive present.
	mov	al,frdisk		
@@:
	mov	byte ptr ds:[di],al
	inc	di
	mov	byte ptr ds:[di],':'
	inc	di
	mov	byte ptr ds:[di],'\'
	inc	di
	mov	byte ptr ds:[di],0	;null terminate it.
	jmp	short Reset_Dir2	
Reset_Dir:
	mov	si,cx			;get back offfset saved earlier.
	cmp	byte ptr [si-1],'\'	;is there already a '\'
	jz	RDBackSlash
	mov	byte ptr [si],'\'	
	inc	si
RDBackSlash:
	mov	byte ptr [si],0		;NULL terminate swap path

Reset_Dir2:

	lea	dx,Current_Dir
	call	setWDirectory		;reset it to earlier dir.	
	
	ret

GetTempDir	endp

;------------------------------------------------------------------
;
; SetWDirectory:
;
; ds:dx -> name of directory to set it to.
;------------------------------------------------------------------

setWDirectory	proc	near

	mov	ah,3bh
	int	21h	

	ret

SetWDirectory	endp

ifdef	DBCS
DBCSLeadByteTable	dd	0
DBCSPresent		db	0

;-------------------------------------------------------;
;							;
; GetDBCSLeadByteTable					;
;	Entry: None					;
;	Exit:  None					;
;	Uses:	ax,si					;
;-------------------------------------------------------;

GetDBCSLeadByteTable	proc	near
	push	ds
	mov	ax,6300h
	int	21h
	jc	NoTable
	mov	word ptr cs:DBCSLeadByteTable, si
	mov	word ptr cs:DBCSLeadByteTable+2, ds	
	mov	cs:DBCSPresent,1
NoTable:
	pop	ds
	ret
GetDBCSLeadByteTable	endp

;---------------------------------------------------------------;
;								;
; IsDBCSLeadByte						;
;	Entry:	al = char					;
;	Exit:	stc = Not DBCS lead byte			;
;		clc = DBCS lead byte 				;
;	Uses:	bl						;
;---------------------------------------------------------------;
		
IsDBCSLeadByte	proc	near
	push	ax
	push	si
	push	ds
; if DBCS table is not present, we always return saying not a lead byte.
	cmp	cs:[DBCSpresent],0	
	je	NotLeadByte
	lds	si, cs:[DBCSLeadByteTable]
	mov	bl,al
LeadByteLoop:
	lodsw
	or	ax,ax
	jz	NotLeadByte
	cmp	al,bl		;al is first byte
	ja	LeadByteLoop	;bl lies below first byte
	cmp	ah,bl		;ah is second byte
	jb	LeadByteLoop	;bl lies above second byte
	clc
	jmp	short LeadByte
NotLeadByte:
	stc
LeadByte:
	pop	ds
	pop	si
	pop	ax
	ret
IsDBCSLeadByte	endp

;-------------------------------------------------------;
;							;
; AnsiNext:						;
;	Entry: es:di is the pointer			;
;	Exit:  es:di points to next char		;
;	Uses:  al,bx					;
;-------------------------------------------------------;

AnsiNext proc	near
	mov	al,es:[di]
	or	al,al
	jz	AnsiNextDone
	inc	di			;assume	not a DBCS lead byte
	call	IsDBCSLeadByte
	jc	AnsiNextDone		;guess correct.
	inc	di			;DBCS lead byte
AnsiNextDone:
	ret	
AnsiNext endp	

;-------------------------------------------------------;
;							;
; AnsiNextDsSi:						;
;	Entry: ds:si is the pointer			;
;	Exit:  ds:si points to next char		;
;	Uses:  al,bx					;
;-------------------------------------------------------;

AnsiNextDsSi	proc	near
	lodsb
	or	al,al
	jz	AnsiNextDsSiDone
	call	IsDBCSLeadByte
	jc	AnsiNextDsSiDone
	inc	si			;DBCS lead byte
AnsiNextDsSiDone:
	ret
AnsiNextDsSi	endp	

;-------------------------------------------------------;
;							;
; AnsiPrev						;
;	Entry: es:di -> current char			;
;	Exit:  es:di -> previous char			;
;	Uses:  al,bx					;
;-------------------------------------------------------;

AnsiPrev	proc	near
	push	si
	push	dx
	push	ds
	mov	ds, cs:[sysbuffer]
	xor	si,si
AnsiPrevLoop:
	mov	dx, si			;save si
	call	AnsiNextDsSi		;get pointer to next char
	cmp	byte ptr ds:[si],0	;end ?
	jz	AnsiPrevDone
	cmp	si,di			
	jb	AnsiPrevLoop		;continue.
AnsiPrevDone:
	mov	di,dx			;
	pop	ds
	pop	si
	pop	dx
	ret
AnsiPrev	endp

endif
;----------------------------------------------------------------------;
