;***************************************************************************
;*                                                                         *
;*	DSUSFTST.INC :	All software detection code is in this module.	   *
;*                      This includes Running Arena                        *
;*                                                                         *
;***************************************************************************

;****
; Modified:
;
; 6-Jun-91  FJ	 Make it work for DOSMGR (ie: use VMM.INC, not CMACROS)
;		 Split some defs into DSUSFTST.INC
;****

IFDEF SETUP
memM = 1        ;Medium Model
?WIN = 0        ;No windows prolog / epilog code (std epilog / prolog).
?PLM = 0        ;CPROC calling convention. NOT pascal

	.XLIST
	include	cmacros.inc	;* must be version 2.09 or higher
	.LIST
ELSE
	.386p

	.XLIST
	INCLUDE VMM.Inc
	.LIST
ENDIF

   	include arena.inc  	; DOS 5.10 include files
   	include pdb.inc
	include	syscall.inc

	include dsusftst.inc

; Now define the needed equates.

IFDEF SETUP
TRUE	        equ 	1
FALSE	        equ 	0
ENDIF

WINDOWS_AWARE_BROADCAST equ 160bH


DOSVERMIN	equ	0400H	; Minimal version of DOS using arenas names


GET_UMB_STATE	equ	2	; Function codes for DOS 4.0 alloc function
SET_UMB_STATE	equ	3


; Following are arenas type code for result information
; this value will be present in flags field of array entry

My_Hook_Struc	STRUC		; Structure of one node in the linked list
				; of TSRs which are Win 3.x aware.
My_Hook_Next_Ptr_Off dw ?	; They connect themselves into this list
My_Hook_Next_Ptr_Seg dw ?	; in response to int 2f broadcast message.
My_Hook_Area_Seg     dw ?

My_Hook_Struc   ENDS



IFDEF SETUP

sBegin DATA

ELSE

VxD_REAL_INIT_SEG

ENDIF


;
; Attn: All pointers represent segment addresses
;


FirstArena  dw 0		; Pointer to the first arena
ThisArena   dw 0		; Current arena pointer
PDBAddr     dw 0		; Address of PSP for process arena
DOSVersion  dw 0		; DOS version code
iCurrent    dw 0		; Current filling count for resulting array

ArrayAddr   dw 0		; Near address for resulting array

First_Good_Seg dw 0		; Segment address of linked list head
First_Good_Off dw 0		; Offset of head of list of good TSRs

AllocState db 0			; State of UMB linking before starting

LookAddress dw 0                ; Address which determines arena type
BadListAdr  dw 0
DanListAdr  dw 0
InstListAdr dw 0

IFDEF SETUP

sEnd    DATA

sBegin  CODE
        assumes CS,CODE
        assumes DS,DATA
        assumes SS,DATA
   	assumes es,nothing

ENDIF

	public	TableSearch


;****************************************************************************
;
;   ENTRY: 
;          ArenaInfoList - near address of buffer array which will contain
;	   information about currently used arenas
;
;	   BadNamesList  - near address of array containing 8-bytes long
;	   names of bad TSRs ( which are fully incompatible )
;
;	   DangerNameList - near address of array containing 8-bytes long
;	   names of potentially incompatible TSRs
;
;	   MustInstList - near address of array containing 8-byte long
;	   names of TSR which must be instanced (instancing must be done
;	   by the caller upon return of this function)
;
;   EXIT:   
;          Result information is placed in the first parameter - array.
;	   Each entry  consists of:
;              - Word - Arena start address;
;              - Word - Arena flags:
;
;                 1st byte : X X X X X X X X
;				     | | | |
;				     | | | |
;				     | | | \--> Name was found in bad list
;				     | | |
;				     | | \--> Name was found in danger list
;				     | |
;				     | \--> Owner responded to INT 2f 160bH
;				     |
;				     \--> Name was found in must-instance list
;
;		  2nd byte : Arena type:
;
;                            ARENA_SYS	- arena belongs to system area
;                            ARENA_PROG	- running TSR
;                            ARENA_ENV 	- environment block of running TSR
;                            ARENA_DATA	- unidentified memory area
;                            
;                            
;	       - Zero-terminated <=8-bytes long TSR name;
;
;
;
;   USED:   
;   STACK:  
;----------------------------------------------------------------------------

IFDEF SETUP

cProc   fnGetArenas <FAR,PUBLIC>,<ES,DS,SI,DI,BX,CX>

   	parmW	ArenaInfoList
	parmW	BadNamesList
	parmW	DangerNamesList
	parmW	MustInstList

cBegin

ELSE

BeginProc fnGetArenas, PUBLIC
	push	bp
	mov	bp,sp
	push	bx
	push	cx
	push	si
	push	di
	push	es
	push	ds
ArenaInfoList	EQU WORD PTR [bp+4]
BadNamesList	EQU WORD PTR [bp+6]
DangerNamesList EQU WORD PTR [bp+8]
MustInstList	EQU WORD PTR [bp+0Ah]

ENDIF

	mov	ax,[BadNamesList]
	mov	[BadListAdr],ax
	mov	ax,[DangerNamesList]
	mov	[DanListAdr],ax
	mov	ax,[MustInstList]
	mov	[InstListAdr],ax

;
; Initialize output array by zeroes in first entry
;

        mov	bx,[ArenaInfoList]	; Take near address of parameter
	mov	ArrayAddr,bx		; We work in medium model - so parameter
	xor	ax,ax			; is addressed through DS
	mov	iCurrent,ax	   	; Zero current index
	mov	di,ax
	mov	pArenaSegAddr[bx],0	; Initialize first entry as final
	mov	szArenaName[bx],0	; i.e. put zeroes there

;
; Detect and save DOS version major number
;
 	push	dx
	push	ax
	mov	ax,3000H
	int	21H
	xchg	ah,al
 	mov	[DOSVersion],ax
	pop	ax
	pop	dx

;
; Send broadcast message to TSRs through INT 2F .
; In response to this message well-behaved in Windows sense TSRs
; will connect themselves in linked list. Last one will return head
; of list address to us.
;
	xor	di,di			      ; clear es:di
	mov	es,di
	mov	ax,WINDOWS_AWARE_BROADCAST
	int	2fh
					      ; After return we have in es:di
	mov	word ptr [First_Good_Seg],es  ; adress of node structure for
					      ; last responded TSR - i.e head
	mov	word ptr [First_Good_Off],di  ; of the linked list.


;
; Get and save current UMB linking state and set new state - link UMBs
;

	mov	ah, AllocOper		  ; Function code from syscall.inc
	xor	bx,bx			  ; Flags are not used
	mov	al,GET_UMB_STATE	  ; Get current linking state
	int	21H
	mov	byte ptr [AllocState], al ; Save it
	mov	ah,AllocOper
	mov	bx,1			  ; New state is UMBs are linked
	mov	al,SET_UMB_STATE	  ; Set it
	int	21H
	
;
; Get address of the first arena through DOS magic call
;

	mov 	ah,52h
	int	21H
	mov	ax, word ptr es:[bx-2]
	mov	[FirstArena], ax	; Save it as the first arena

;
; Analyze the first arena to detect whether skip it or not
;
	mov	es,[FirstArena]
	cmp	es:[arena_owner],0
	jz	short NoSkip		; Odd, first arena is free!!!!!
	cmp	es:[arena_signature],arena_signature_end
	jz	short NoSkip		; Odd, first arena is last!!!!!
	cmp	es:[arena_signature],arena_signature_normal
	jz	short ArenaOK
	jmp	ProcA50 		; Arena list is trashed.

ArenaOK:
	cmp	word ptr es:[arena_owner],10
	ja	short NoSkip		; Not sysinit arena
	mov	ax,es
	inc	ax			; If sysinit arena - increment
	add	ax,es:[arena_size]	; pointer to the next arena
	mov	[FirstArena],ax 	  ; and make next the first
NoSkip:
	
	mov	ax,[FirstArena] 	  ; Make the first arena current
	mov	[ThisArena],ax

;
; Walk arenas and for allocated arenas take their adresses and names
;

ProcALoop:
	mov	es,[ThisArena]		  ; Set pointer to current arena
				
 ;
 ; Check if current arena is final and if it is normal
 ;


	cmp	es:[arena_signature],arena_signature_end
	jz	short ProcA10
	cmp	es:[arena_signature],arena_signature_normal
	jz	short ProcA10

ProcABad:
	xor	ax,ax			; Arena was probably corrupted
	dec	ax			; Return immediately
	jmp	ProcA50

ProcA10:
	cmp	es:[arena_owner],0	; Q:Is it free arena
	jz	short ProcA30		;   Y: If so - skip it

	cmp	es:[arena_owner],10
	jna	short ProcA30

ProcA20:

  ;
  ; save arena segment address as next entry in a result array
  ;


        mov	bx,ArrayAddr 		; Set base address
	add	bx,iCurrent		; Get current offset and add it
	mov	di,bx			; Put effective address into DI
	mov	ax,es			; save arena address in array entry
	mov	pArenaSegAddr[di],ax
        
        lea     di,[bx.szArenaName]

	mov	byte ptr [di],0		; Put terminating zero as first byte


	mov	ax,es:[arena_owner]	; we always detect the name from 
	mov	es,ax			; owner arena. For process it means
					; itself because PSP points to itself

  ;
  ; Attempt to detect process name - it depends on DOS version
  ; If DOS is 4.0 or higher - take 8-byte name from arena
  ; Otherwise - parse ARGV[0] from environment segment if present
  ;

	cmp	[DOSVersion], DOSVERMIN ; Q : Is DOS mature enough to have arena name
	jb	short NameNotAvailable	;    N: No - perform other analysis

					;     Y; Move name into array entry

	mov	ax,es			; Restore original arena address in es
	dec	ax			; because owner field points to PDB
	mov	es,ax			; which begins in the next paragraph

	mov	si,arena_name
IFDEF SETUP
        cCall	MoveName		; Move name directly from arena in
ELSE
	call	MoveName
ENDIF
					; hope that it was not corrupted
	jmp	short ProcA25

NameNotAvailable:
     
	cmp	es:[PDB_Exit_Call],20CDH ; Q: is it running process ?
	jnz	short ProcA25           ;  N: No way - skip name
	
IFDEF SETUP
        cCall	ProcessPDB,<es,di>      ;  Y: try to strip name from environment.
ELSE
	push	di
	push	es
	call	ProcessPDB
	add	sp,4
ENDIF

  ;
  ; Calculate offset for next entry in resulting array
  ;

ProcA25:

IFDEF SETUP
	cCall	CreateFlags		; Form flags word to show arena type
ELSE
	call	CreateFlags
ENDIF

        mov	bx,ArrayAddr 		; Set base address of array
	add	bx,iCurrent		; Get current offset and add it
	mov	wArenaFlags[bx],dx

	mov	bx,iCurrent
	add	bx,ARENAINFOSZ		; Add entry length
	mov	iCurrent,bx		; Save new offset
   
  ;
  ; Calculate address for next arena 
  ;
ProcA30:
	mov	ax,ThisArena		; take address of current arena
	mov	es,ax
	inc	ax			; +1 paragraph which arena takes
	add	ax,es:[arena_size]	; add allocated area size
	mov	ThisArena,ax		; Save new address

  ;
  ; If current arena is not final  - go to next one
  ;


ProcA35:
	cmp	es:[arena_signature],arena_signature_end
	jz	short ProcA40
	jmp	ProcALoop

ProcA40:
	xor	ax,ax

;
; Restore original UMB linking state
;


ProcA50:
    	
	mov	bl,byte ptr [AllocState]
	xor	bh,bh
	mov	ah,AllocOper
	mov	al,SET_UMB_STATE
	int	21H


IFDEF SETUP
cEnd fnGetArenas
ELSE
	pop	ds
	pop	es
	pop	di
	pop	si
	pop	cx
	pop	bx
	mov	sp,bp
	pop	bp
	ret
EndProc fnGetArenas

ENDIF

;***********************************************************;
;							    ;
; Procedure tries to find name of the running process from  ;
; ist environment block if it is possible.		    ;
;							    ;
;***********************************************************;

IFDEF SETUP

cProc	ProcessPDB,<PUBLIC,NEAR>,<si,di,es,ds>

	parmW   Current			; Address of PDB to be processed
	parmW	Destination		; Address of name buffer to put in
cBegin

ELSE

BeginProc ProcessPDB, PUBLIC
	push	bp
	mov	bp,sp
	push	si
	push	di
	push	es
	push	ds
Current     EQU WORD PTR [bp+4]
Destination EQU WORD PTR [bp+6]

ENDIF

;
; Get environment pointer
;
	mov	ax,[Current]		;
	mov	es,ax
	mov	PDBAddr, ax		; Save address of PDB
	mov	si,es:[PDB_environ]	; Take environment block address
	or	si,si
	jz	short NoEnv		; If no present - return
;
; Check owner of environment to see if it is actually this guy
;
	mov	ax,si
	dec	ax
	mov	es,ax
	cmp	es:[arena_signature],arena_signature_end
	jz	short ChkOwn
	cmp	es:[arena_signature],arena_signature_normal
	jne	short NoEnv
ChkOwn:
	mov	ax,es:[arena_owner]
	cmp	ax,PDBAddr
	jne	short NoEnv
;
; Find ARGV[0] at end of environment
;
	mov	es,si
	xor	di,di
	xor	ax,ax
	mov	cx,32768
ContScan:
	cld
	repne	scasb
	jne	short NoEnv
	jcxz	short NoEnv
	cmp	byte ptr es:[di],0
	jne	short ContScan
	inc	di
	mov	ax,word ptr es:[di]
	inc	di
	inc	di
	cmp	ax,1
	jne	short NoEnv
;
; Parse ARGV[0] - es:di - pointer to the full path
;

Contpars:

 	cld
	mov	cx,256
	xor	ax,ax
	repne	scasb
	std
%OUT DBCS CODE NEEDED HERE!!!!
	mov	al,'\'
	repne   scasb	
	cld
	inc	di
	inc	di 		; in di - offset of the name
	mov	si,[Destination]

	mov	cx,8
	xor	al,al

ExtractNameLoop:
	cmp 	byte ptr es:[di],'.'
	je	short EndOfName
	mov	ah, byte ptr es:[di]
	mov	byte ptr ds:[si],ah
	inc	di
	inc	si
	loopnz	ExtractNameLoop

EndOfName: 

	mov	byte ptr ds:[si],0

	jmp	short	Return

NoEnv:
Return:

IFDEF SETUP
cEnd
ELSE
	pop	ds
	pop	es
	pop	di
	pop	si
	mov	sp,bp
	pop	bp
	ret
EndProc ProcessPDB

ENDIF


;***************************************************************
;
; Procedure creates and returns word which contains flags
; describing current arena. This word is passed as a parameter
; Flags are created based on information in arena's owner PDB !!
;
;***************************************************************


IFDEF SETUP

cProc   CreateFlags,<PUBLIC,NEAR>,<bx,ds,cx,si,di,es>
;;	parmW	Flags
cBegin

ELSE

BeginProc CreateFlags, PUBLIC
	push	bx
	push	cx
	push	si
	push	di
	push	es
	push	ds

ENDIF

;
; Calculate type of arena 
;

	mov	ax,ThisArena	
	mov	es,ax
	mov	bx,es:[arena_owner]	; Save address of owner PDB

	inc	ax			; Calculate next paragraph address

	cmp	ax,bx			; Compare it with owner address
	jnz	short NoPdb		; Not equal - this guy is not PDB

	mov	es,ax
	cmp	es:[PDB_Exit_Call],20CDh ; Additional checking
	jnz	short NoPdb
	mov 	dl,ARENA_PROG
	mov	cx,es
	jmp	short PerformlookUp

NoPdb:
	mov	dl,ARENA_DATA		; By default that is data arena

	mov	es,bx			; In bx we saved seg address of owner											
	cmp     es:[PDB_environ],ax	; If it points to us - we are environment
	jnz	short NoEnvSegment

	mov	dl,ARENA_ENV		; Set environment descriptor
NoEnvSegment:
	
	mov	cx,bx			; Set search argument in CX

;
; Perform search of current arena owner PDB address in the linked list
; of TSRs which we created by means of int 2f broadcast.
; The head of the list is returned after int 2f and stored.
;


PerformLookUp:

	mov     word ptr [LookAddress],cx

	mov	di,word ptr First_Good_Off ; Set es:di to head of the list

	mov	ax,word ptr First_Good_Seg
	mov	es,ax

	xor	dh,dh			   ; Set initial value of flags as non-set

LookUpLoop:
	
	mov	ax,es			   ; Check if the list is finished
	cmp	ax,0			   ; Q : segment part of address == 0
	je	short EndOfList 	   ;  Y : go out

	cmp	cx,es:My_Hook_Area_Seg[di] ; Q : is it address whick we are looking
	jnz	short NoMatch		   ;  N : no, skip it
	or	dh,ARENA_WIN_AWARE	   ;  Y : Set appropriate flag in dh
	jmp	short EndOfList

NoMatch:
	mov	ax,es:My_Hook_Next_Ptr_Seg[di]	; Set address of next element in the list
	mov	bx,es:My_Hook_Next_Ptr_Off[di]
	mov	es,ax
	mov	di,bx
	jmp	LookUpLoop
			
EndofList:

;;	mov	[Flags],dx		   ; Save current value of flags word

;
; Now we search name of currently analyzed arena in the passed lists
;
;
;
	mov     bx,ArrayAddr
	add	bx,iCurrent
	lea	si,[bx.szArenaName]
        mov     ah,byte ptr [si]	   ; Q : Do we have name ?
	cmp	ah,0
	je	short CFReturn		   ;   N : Have to return .

NameExist:
	
        push	ds			   ; 
	pop	es
	mov	di,[BadListAdr]		   ; Prepare parameters for
	mov	ah,byte ptr [di]	   ; name table search routine
	cmp	ah,0			   ; At first we are looking into
	jz	short LookOtherTable	   ; first table - bad TSRs

	call    TableSearch

	jnc	short LookOtherTable	   ; Q : Was it found there
	or	dh,ARENA_BAD		   ;  Y : Set appropriate bit

LookOtherTable:

	mov	di,[DanListAdr]
	mov	ah,byte ptr [di]
	cmp	ah,0
	jz	short LookThirdTable

	call    TableSearch

	jnc	short LookThirdTable
	or	dh,ARENA_DANGER

LookThirdTable:

	mov	di,[InstListAdr]
	mov	ah,byte ptr [di]
	cmp	ah,0
	jz	short CFReturn

	call	TableSearch

	jnc	short CFReturn
	or	dh,ARENA_MUST_INST

CFReturn:

;;	mov	[Flags],dx

IFDEF SETUP
cEnd
ELSE
	pop	ds
	pop	es
	pop	di
	pop	si
	pop	cx
	pop	bx
	ret
EndProc CreateFlags
ENDIF


;*************************************************************************
;
; Procedure perform search of zero-terminated TSR name ( addressed by si >
; in the table addressed by DI. 
;
; Names are compared up to the zer0 or '.' whichever comes first.
;
; returns CF flag set if name was found, and non set otherwise.
;
;*************************************************************************

TableSearch	proc near

	push	es
	push	cx
	push	dx
	push	bx

TableSearchLoop:

		
; 
; Compare current table entry name and our name
;	

	clc
	xor	cl,cl

	mov	bh,byte ptr [di]
	cmp	bh,0
	jz	short TSReturn

	push	di
	push	si

NameLoop:

	mov	bh,byte ptr [di]
IFDEF SETUP
	cCall	asmtoupper,<[di]>
ELSE
	push	[di]
	call	asmtoupper
	add	sp,2
ENDIF
	mov	bh,al

	mov	bl,byte ptr [si]
IFDEF SETUP
	cCall   asmtoupper,<[si]>
ELSE
	push	[si]
	call	asmtoupper
	add	sp,2
ENDIF
	mov	bl,al

	cmp 	bh,bl

	jnz	short CompareNameEnd

TSCharsEqual:
	cmp	bh,0
	jz	short TSStringEqual
	cmp     bh,'.'
	jz	short TSStringEqual

	jmp	short NextByteCompare

TSStringEqual:

	mov	cl,1
	jmp	short CompareNameEnd

NextByteCompare:	

	inc     si
	inc	di

	jmp	NameLoop		

CompareNameEnd:
	pop	si
	pop	di
	
	cmp 	cl,0
	jnz	short TSReturn

TSNextEntry:

	add	di,TABLE_ENTRY_LENGTH
	jmp	TableSearchLoop

TSReturn:

	clc
	cmp	cl,0
	jz	short TS10
	stc
TS10:	

	pop	bx
	pop	dx
	pop	cx
	pop	es
	ret
	
TableSearch 	endp	

;************************************************
; Move 8-character name from [es:si] to [ds:di]
;************************************************


IFDEF SETUP
cProc	MoveName,<PUBLIC,NEAR>,<cx,si,di>

cBegin

ELSE

BeginProc MoveName
	push	cx
	push	si
	push	di

ENDIF

        mov   	cx,8
	push 	ds			; Move arena's name from arena
	push	es  			; to returned array
	pop	ds
	pop	es
	cld
	rep 	movsb
	push 	ds
	push	es
	pop	ds
	pop	es

	mov	byte ptr ds:[di],0

IFDEF SETUP
cEnd
ELSE
	pop	di
	pop	si
	pop	cx
	ret
EndProc MoveName
ENDIF




;**********************************************************************;
;
;Convert character to upper-case
;
;*********************************************************************


IFDEF SETUP
cProc   asmtoupper,<NEAR,PUBLIC>,<DI,SI>
	parmB	ch1
cBegin

ELSE

BeginProc asmtoupper
	push	bp
	mov	bp,sp
	push	si
	push	di
ch1	EQU BYTE PTR [bp+4]

ENDIF
	mov	al,ch1
	test	al,80h
	jnz	short case_extended
	cmp	al,'a'
	jl	short @F
	cmp	al,'z'
	jg	short @F
	and	al, 01011111B
@F:
	jmp	short case_done

case_extended:

case_done:

IFDEF SETUP
cEnd
ELSE
	pop	di
	pop	si
	mov	sp,bp
	pop	bp
	ret
EndProc asmtoupper
ENDIF

IFDEF SETUP
sEnd	 CODE
ELSE
VXD_REAL_INIT_ENDS
ENDIF

	 end


