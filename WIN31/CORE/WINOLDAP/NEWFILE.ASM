;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1990. All Rights Reserved.        ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; This file has file handling routine to be used for the windows environment ;
; These routines for OPEN,CLOSE,READ and LSEEK are similar to the undocume-  ;
; -nted file i-o routines but will take care of segment crossing and >64k    ;
; bytes i-o. 						                     ;
;									     ;
; History:	  							     ;
;									     ;
;        Tue June-20-1989.  	-by-  Amit Chatterjee [amitc]		     ;
;        Created. (Added the History legend)				     ;
;----------------------------------------------------------------------------;

	.xlist
	include cmacros.inc
	include macros.mac
	.list


;	The jmpnext macro and associated symbols are used to generate
;	the fall-through chain and generate the labels required for
;	error checking.

??ji	=	0			;;Initial index value

jmpnext macro e
jn %??ji,%(??ji+1),e			;;Set next label
endm

jn macro i,j,e
.sall
??ji&i:
.xall
ifb <e> 				;;If not the end of the chain
	db	03dh			;;mov bx, next two bytes
errn$	??ji&j,+2			;;mext lable must be two bytes away
endif
??ji=j					;;increment counter
endm


sBegin	Data


sEnd 	Data

		public	FarOpnFile
		public	FarDeleteFile
		public	FarReadFile
		public	FarWriteFile
		public	FarCloseFile
		public	FarCreateFile

;----------------------------------------------------------------------------;

_TEXT	segment word public 'CODE'

;----------------------------------------------------------------------------;
; declare all external functions here.					     ;
;----------------------------------------------------------------------------;

;-----------------------------------------------------------------------------;

assumes	cs,_TEXT
assumes ds,Data

;----------------------------------------------------------------------------;
; define a macro for turning a near ret stack frame into a far ret stack     ;
; frame.								     ;
;----------------------------------------------------------------------------;

make_far_ret_stack  macro

	pop	ax			;;pop near return IP
	push	cs			;;FAR ret cs
	push	ax			;;FAR ret IP

	endm

;----------------------------------------------------------------------------;
;	define constants						     ;
;----------------------------------------------------------------------------;

		DEFAULTRING	equ	0f0h	;default ring

;----------------------------------------------------------------------------;
;                  OpenFile (LPSTR,BYTE)			             ;
;----------------------------------------------------------------------------;

cProc	OpnFile,<NEAR,PUBLIC,PASCAL>

;	parmD	FileNameString
;	parmB	AccessMode

cBegin	nogen

	make_far_ret_stack		;adjust stack for far ret

cEnd	nogen				;fall through


cProc	FarOpnFile,<FAR,PUBLIC,PASCAL>
	parmD	FileNameString
	parmB	AccessMode

cBegin
	lds	dx,FileNameString	; load the pointer to the string
	assumes	ds,nothing

	mov	al,AccessMode		; type of i-o desired
	mov	ah,3dh			; OPEN FILE MSDOS code
	int	21h			; do int21
	jnc	open_good		; successful
	mov	ax,-1			; error code
open_good:				; go back to caller

cEnd

;----------------------------------------------------------------------------;
;                  CreateFile (LPSTR,BYTE)			             ;
;----------------------------------------------------------------------------;

cProc	CreateFile,<NEAR,PUBLIC,PASCAL>
;	parmD	FileNameString
;	parmW	Attribute

cBegin	nogen

	make_far_ret_stack		;adjust stack for far ret

cEnd	nogen				;fall through

	;----------------------------------------------;
	; define the function as a FAR function.       ;
	;----------------------------------------------;

cProc	FarCreateFile,<FAR,PUBLIC,PASCAL>

	parmD	FileNameString
	parmW	Attribute

cBegin
	lds	bx,FileNameString	; load the pointer to the string
	assumes	ds,nothing

	mov	dx,bx			; DS:DX points to ASCIIZ name string
	mov	cx,Attribute		; type of i-o desired
	mov	ah,3ch			; OPEN FILE MSDOS code
	int	21h			; open the file
	jnc	create_good		; successful
	mov	ax,-1			; error code
create_good:				; go back to caller

cEnd
;----------------------------------------------------------------------------;
;                  DeleteFile (LPSTR)				             ;
;----------------------------------------------------------------------------;


cProc	DeleteFile,<NEAR,PUBLIC,PASCAL>

;	parmD	FileNameString

cBegin	nogen

	make_far_ret_stack		;adjust stack for far ret

cEnd	nogen				;fall through

	;----------------------------------------------;
	; define the function as a FAR function.       ;
	;----------------------------------------------;

cProc	FarDeleteFile,<FAR,PUBLIC,PASCAL>
	parmD	FileNameString

cBegin

	lds	bx,FileNameString	; load the pointer to the string
	assumes	ds,nothing

	mov	dx,bx			; DS:DX points to ASCIIZ name string
	mov	ah,41h			; delete file code
	int	21h			; open the file
	jnc	delete_good       	; successful
	mov	ax,-1			; error code
delete_good:				; go back to caller

cEnd
;----------------------------------------------------------------------------;
;                  LseekFile (HANDLE,DWORD,BYTE)			     ;
;----------------------------------------------------------------------------;

cProc	LseekFile,<NEAR,PUBLIC,PASCAL>

	parmW	FileHandle
	parmD	Position
	parmB	Origin

cBegin
	
	mov	cx,seg_Position		; get hiword of offset
	mov	dx,off_Position		; get low word of offset
	mov	bx,FileHandle		; the file handle
	mov	al,Origin
	mov	ah,42h			; lseek code in MSDOS
	int	21h
	jnc	seek_good		; successful
	mov	dx,-1
	mov	ax,-1			; error code
seek_good:

cEnd

;----------------------------------------------------------------------------;
;                  ReadFile (HANDLE,LPSTR,DWORD)		             ;
;----------------------------------------------------------------------------;

cProc	ReadFile,<NEAR,PUBLIC,PASCAL>,<ds>

;	parmW	FileHandle
;	parmD	Buffer
;	parmD	Count
;	parmW	ScratchSel

cBegin	nogen


	mov	cl,3fh			; read code
	jmp     short ReadWriteFile	;prepare to merge into FAR proc

cEnd	nogen			   
	
	;--------------------------------------------;
	; near entry point WriteFile.		     ;
	;--------------------------------------------;

cProc	WriteFile,<NEAR,PUBLIC,PASCAL>,<ds>

;	parmW	FileHandle
;	parmD	Buffer
;	parmD	Count
;	parmW	ScratchSel

cBegin	nogen


	mov	cl,40h			;write code
	jmp     short ReadWriteFile	;prepare to merge into the FAR proc

cEnd	nogen			   

cProc	ReadWriteFile,<NEAR,PUBLIC,PASCAL>,<ds>

;	parmW	FileHandle
;	parmD	Buffer
;	parmD	Count
;	parmW	ScratchSel

cBegin	nogen

	make_far_ret_stack		;adjust stack for far ret
	jmp	short FarReadWriteFile	;merge with the FAR proc

cEnd	nogen

	;----------------------------------------------;
	; define the function as a FAR function.       ;
	;----------------------------------------------;


cProc	FarReadFile,<FAR,PUBLIC,PASCAL>,<ds>

;	parmW	FileHandle
;	parmD	Buffer
;	parmD	Count
;	parmW	ScratchSel

cBegin	nogen

	mov	cl,3fh			; read code
	jmpnext

cEnd	nogen

;----------------------------------------------------------------------------;
;                  FarWriteFile (HANDLE,LPSTR,DWORD)		             ;
;----------------------------------------------------------------------------;

cProc	FarWriteFile,<FAR,PUBLIC,PASCAL>,<ds>

;	parmW	FileHandle
;	parmD	Buffer
;	parmD	Count
;	parmW	ScratchSel

cBegin	nogen

	mov	cl,40h			; write code
	jmpnext	stop

cEnd	nogen

;----------------------------------------------------------------------------;
;                  FarReadWriteFile (HANDLE,LPSTR,DWORD)	             ;
;----------------------------------------------------------------------------;

cProc	FarReadWriteFile,<FAR,PUBLIC,PASCAL>,<ds>

	parmW	FileHandle
	parmD	Buffer
	parmD	Count
	parmW	ScratchSel

	localB	rwcode
	localW	EntrySP		

cBegin	

	
	mov	EntrySP,sp		;save in case we hit an error
	mov 	rwcode,cl
	mov	bx,FileHandle
	mov	di,seg_Count
	mov	cx,off_Count		;DI:CX has the count of bytes to read/write
	lds	si,Buffer		;DS:SI points to buffer
	assumes	ds,nothing

; DI:CX has the number of bytes to read/write
; DS:SI points to next position in buffer

; if we are not at the start of a segment, complete the i/o for the segment

	or	si,si			;start of a segment ?
	jz	iterate			;yes.
	mov	ax,0ffffh		;last offset in segment
	sub	ax,si			
	inc	ax			;no of bytes till end of segment
	or	di,di			;how much do we have to read ?
	jnz	special_io		;lots, do a special io
	cmp	ax,cx			;is no to read less than till seg end ?
	jae	last_io			;one i/o will do

special_io:

	push	cx			;save count
	push	di			;save
	push	ax			;save amount of io being done
	mov	dx,si			;ds:si points to buffer
	mov	cx,ax			;amount to read till segment end
	mov	ah,rwcode		;read or write
	int	21h			;do the io
	call	GetOutOnError		;exit in case of error
	cCall	GetNextSegment,<ScratchSel,ds>
	mov	ds,ax			;next segment
	xor	si,si			; DS:SI points to next segment
	pop	ax			;restore amount of io done
	pop	di
	pop	cx			;restore counts
	sub	cx,ax			;update count left
	sbb	di,0			;update high word



iterate:

; test to see if the read/write can be satisfied in the current segment

	or	di,di			;no left >= 64k
	jnz	will_cross_segment	;have to break up in chunks of 65535
	cmp	cx,0fff0h		
	ja	will_cross_segment

last_io:

; the last read/write will complete the job

	mov	dx,si			; DS:DX has buffer
	mov	ah,rwcode		; read/write code
	int	21h	
	call	GetOutOnError		;exit in case of error
	jmp	read_ret		; go back

will_cross_segment:

; read one hunk of 65,535 bytes

	push	di
	push	cx			; save the counts

	mov	dx,si			; DS:DX points to buffer
	mov	cx,0fff0h		; read/write 65535 bytes
	mov	ah,rwcode
	int	21h
	call	GetOutOnError		;exit on error

reduce_count:

;----------------------------------------------------------------------------;
; now we need to go to the next segment. Update the scratch selector.        ;
;----------------------------------------------------------------------------;

	cCall	GetNext64kSegment,<ScratchSel,ds>
	mov	ds,ax
	xor	si,si			; DS:SI points to next segment

; get back counts and reduce no of bytes to read/write

	pop	cx
	pop	di

	sub	cx,0fff0h		;we just read 65,535 bytes
	sbb	di,0			;update high word

; DI:CX has bytes left to read/write
; DS:SI has the pointer to the next byte to read/write

	jmp	iterate			; iterate till all bytes are read/write

GetOutOnError proc near

	jc	ExitWithError		;cannot proceed
	cmp	ax,cx			;was the required amout read or written
	jb	ExitWithError		;no.
	ret				;all is OK

GetOutOnError endp

ExitWithError:

; close the file first

	mov	ah,3eh			;BX has the handle
	int	21h			;closes the file
	stc				;error while read/write
	mov	sp,EntrySp		;clean up stack

read_ret:
cEnd

;----------------------------------------------------------------------------;
;		    CloseFile (HANDLE)	         		             ;
;----------------------------------------------------------------------------;

cProc	CloseFile,<NEAR,PUBLIC,PASCAL>
	
; 	parmW	FileHandle

cBegin	nogen

	make_far_ret_stack		;adjust stack for far ret

cEnd	nogen				;fall through

	;-----------------------------------------------;
	; define the main function as a FAR proc.	;
	;-----------------------------------------------;

cProc	FarCloseFile,<FAR,PUBLIC,PASCAL>
	
 	parmW	FileHandle

cBegin
	
	mov	bx,FileHandle
	mov	ah,3eh			; close code
	int	21h

cEnd
;----------------------------------------------------------------------------;
;		   SetNormalAttributes (LPSTR)				     ;
;----------------------------------------------------------------------------;

cProc	SetNormalAttributes,<NEAR,PUBLIC,PASCAL>,<ds>

;	parmD	lpFileName

cBegin	nogen

	make_far_ret_stack		;adjust stack for far ret
	jmp	short FarSetNormalAttributes;merge with the FAR proc

cEnd	nogen			 

cProc	SetHiddenAttributes,<NEAR,PUBLIC,PASCAL>,<ds>

;	parmD	lpFileName

cBegin	nogen

	make_far_ret_stack		;adjust stack for far ret
	jmp	short FarSetHiddenAttributes;merge with the FAR proc

cEnd	nogen			   


cProc	FarSetNormalAttributes,<FAR,PUBLIC,PASCAL>,<ds>

;	parmD	lpFileName

cBegin	nogen
 
	mov	cl,0			;normal attributes
	jmpnext

cEnd	nogen
;----------------------------------------------------------------------------;
;		   SetHiddenAttributes (LPSTR)				     ;
;----------------------------------------------------------------------------;


cProc	FarSetHiddenAttributes,<FAR,PUBLIC,PASCAL>,<ds>

;	parmD	lpFileName

cBegin	nogen

	mov	cl,3			;hidden and readonly attributes
	jmpnext	stop

cEnd	nogen
;----------------------------------------------------------------------------;
;		SetAttributes (LPSTR)					     ;
;----------------------------------------------------------------------------;

cProc	FarSetAttributes,<FAR,PUBLIC,PASCAL>,<ds>

	parmD	lpFileName

cBegin

	mov	ds,seg_lpFileName	;load the seg of the pointer
	mov	dx,off_lpFileName	;ds:dx points to file name
	mov	ax,4301h		;set file attributes function code
	xor	ch,ch			;cl has bits to set
	int	21h			;file attributes set

cEnd

;----------------------------------------------------------------------------;
;		     GetNext64kSegment(DstSel,SrcSel)			     ;
;									     ;
; makes the DstSel point to an address 64k-10 past the base of the SrcSel    ;
; address and returns the modified selectors value in AX.		     ;
;----------------------------------------------------------------------------;

cProc	GetNext64kSegment,<NEAR,PUBLIC,PASCAL>,<bx>				

	parmW	DstSel		;scratch selector
	parmW	SrcSel		;actual selector

cBegin

ifdef	REALMODE
;----------------------------------------------------------------------------;
; real mode specific code.						     ;
;----------------------------------------------------------------------------;


	mov	ax,SrcSel		;get the source selector
	add	ax,0fffh		;advance by 0fff0h bytes

else
;----------------------------------------------------------------------------;
; protected mode specific code.					 	     ;
;----------------------------------------------------------------------------;

; get the base address of the actual selector.

	mov	bx,SrcSel		;of source selector
	call	GetSelectorBase		;get base address

; take base address past current base by 65535

	add	dx,0fff0h		;add 65,535
	adc	cx,0			;update high word

; now set the base address of the scratchsel to this (limit) will be
; set to 64k

	mov	bx,DstSel		;select the proper selector
	call	SetSelectorBaseLim64	;set base address and them limit to 64k

; now set the slector to be a proper data segment. Ring will be decided
; by SetSelectorAccess to be DEFAULTRING.

	mov	cl,02h			;writable data segment
	mov	bx,DstSel		;select proper selector
	call	SetSelectorAccess	;set the access rights

; return with the selector in AX

	mov	ax,DstSel		;proper selector

endif
;----------------------------------------------------------------------------;

cEnd
;----------------------------------------------------------------------------;
; GetNextSegment:       						     ;
;									     ;
; same as above but actuall goes full 65535 bytes			     ;
;----------------------------------------------------------------------------;

cProc	GetNextSegment,<NEAR,PUBLIC,PASCAL>,<bx>				

	parmW	DstSel		;scratch selector
	parmW	SrcSel		;actual selector

cBegin

ifdef	REALMODE
;----------------------------------------------------------------------------;
; real mode specific code.						     ;
;----------------------------------------------------------------------------;

	mov	ax,SrcSel		;get the source selector
	add	ax,1000h		;point to next 64k real mode segment

else
;----------------------------------------------------------------------------;
; protected mode specific code.						     ;
;----------------------------------------------------------------------------;

; get the base address of the actual selector.

	mov	bx,SrcSel		;of source selector
	call	GetSelectorBase		;get base address

; take base address past current base by 65535

	add	cx,1			;update high word

; now set the base address of the scratchsel to this (limit) will be
; set to 64k

	mov	bx,DstSel		;select the proper selector
	call	SetSelectorBaseLim64	;set base address and them limit to 64k

; now set the slector to be a proper data segment. Setselector decides
;the ring.

	mov	cl,02h			;writable data segment
	mov	bx,DstSel		;select proper selector
	call	SetSelectorAccess	;set the access rights

; return with the selector in AX

	mov	ax,DstSel		;proper selector

endif
;----------------------------------------------------------------------------;

cEnd
;----------------------------------------------------------------------------;
; Now define some of the selector specific INT 31 services.		     ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; GetSelectorBase:							     ;
;									     ;
; Entry:     	BX    --   Selector					     ;
; Return:    CX:DX    --   32 bit base					     ;
; Destroys:     AX							     ;
;----------------------------------------------------------------------------;

GetSelectorBase proc near

ifdef	REALMODE
;----------------------------------------------------------------------------;
; real mode specific code.						     ;
;----------------------------------------------------------------------------;

	mov	dx,bx			;get the segment value
	mov	cl,4			;need to shift by 4
	shl	dx,cl			;low word of base
	xor	ax,ax			;will prepare hiword here
	mov	al,bh			;get the upper byte of seg address
	shr	al,cl			;ax has high word of base
	mov	cx,ax			;now CX:DX has the base

else
;----------------------------------------------------------------------------;
; protected mode specific code.						     ;
;----------------------------------------------------------------------------;

	mov	ax,6			;get base function code
	int	31h			;gets the base into cx:dx

endif
;----------------------------------------------------------------------------;

	ret

GetSelectorBase endp
;----------------------------------------------------------------------------;
; FarGetSelectorBase:							     ;
;									     ;
; Sets up a FAR entrt point for the above routine.			     ;
;----------------------------------------------------------------------------;

FarGetSelectorBase proc far

	call	GetSelectorBase		;calls the near routine
	ret

FarGetSelectorBase endp
;----------------------------------------------------------------------------;
; SetSelectorBaseLim64: 						     ;
;									     ;
; Entry:     	BX    --   Selector					     ;
;            CX:DX    --   base of the selector				     ;
; Return:    selector set to have specified base and limit of 64k and access ;
;            rights of data.						     ;
; Destroys:     AX							     ;
;----------------------------------------------------------------------------;

SetSelectorBaseLim64  proc near

ifdef	REALMODE
;----------------------------------------------------------------------------;
; real mode specific code.					             ;
;----------------------------------------------------------------------------;

	pushem	cx,dx			;save
	mov	ax,cx			;have the high base word
	mov	cl,4			;need shift by 4
	shr	dx,cl			;prepare low thre nibbles
	ror	ax,cl			;get low nibble of AX into hi pos.
	or	dh,ah			;dx has the proper segment value
	mov	bx,dx			;return it in bx
	popem	cx,dx			;restore

else
;----------------------------------------------------------------------------;
; protected mode specific code.						     ;
;----------------------------------------------------------------------------;

; set the base addres first

	mov	ax,07h			;set base function code
	int	31h			;base address set.

; now set the limit to be 64k

	pushem	cx,dx			;save them
	xor	cx,cx			;want to set limit of 64k
	mov	dx,0ffffh		;cx:dx - limit of 64k
	mov	ax,8			;function code to set limit
	int	31h			;set the limit

; now set the access rights data segment. SetSelectorAccess does it.

	mov	cl,02h			;writable data seg
	call	SetSelectorAccess	;set the access rights
	popem	cx,dx			;restore

endif
;----------------------------------------------------------------------------;

	ret

SetSelectorBaseLim64 endp
;----------------------------------------------------------------------------;
; FarSetSelectorBaseLim64:						     ;
;									     ;
; Sets up a FAR entry point to the above routine.			     ;
;----------------------------------------------------------------------------;

FarSetSelectorBaseLim64 proc far

	call	SetSelectorBaseLim64	;calls the near entry point
	ret

FarSetSelectorBaseLim64 endp
;----------------------------------------------------------------------------;
; SetSelectorAccess:  ORs CL with DEFAULTRING to get the access rights       ;
;									     ;
; Entry:     	BX    --   Selector					     ;
;               CL    --   Access rights / type byte		  	     ;
; Return:    sets access rights					             ;
; Destroys:     AX                                                           ;
; 									     ;
;----------------------------------------------------------------------------;
SetSelectorAccess  proc near

ifdef	PROTECTEDMODE
;----------------------------------------------------------------------------;
; protected mode specific code.						     ;
;----------------------------------------------------------------------------;

	or	cl,DEFAULTRING		;to get the correct access rights.
	mov	ax,9h			;set access right code
	int	31h			;set the access rights
endif
;----------------------------------------------------------------------------;

	ret

SetSelectorAccess  endp

_TEXT	ends

end

