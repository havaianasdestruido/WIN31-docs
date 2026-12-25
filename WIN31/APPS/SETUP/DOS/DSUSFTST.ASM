;***************************************************************************
;*                                                                         *
;*	SOFTTEST.ASM  : All software detection code is in this module.     *
;*                      This includes Running Arena                        *
;*                                                                         *
;***************************************************************************



memM = 1        ;Medium Model
?WIN = 0        ;No windows prolog / epilog code (std epilog / prolog).
?PLM = 0        ;CPROC calling convention. NOT pascal




	include	cmacros.inc	;* must be version 2.09 or higher

   	include arena.inc  	; DOS 5.10 include files
   	include pdb.inc
	include	syscall.inc


; Now define the needed equates.


TRUE	        equ 	1
FALSE	        equ 	0



WINDOWS_AWARE_BROADCAST equ 160bH
APPEND_BROADCAST        equ 0B700h
ASSIGN_BROADCAST        equ 0600h

DOSVERMIN	equ	0400H	; Minimal version of DOS using arenas names


GET_UMB_STATE	equ	2	; Function codes for DOS 4.0 alloc function
SET_UMB_STATE	equ	3




ARENAINFO       STRUC		; Descriptor of one arena

pArenaSegAddr   dw      ?	; Segment address
wArenaFlags	dw	?  	; Flag indicators
szArenaName	db 	10 dup(?) ; Name of running process


ARENAINFO       ENDS

ARENAINFOSZ     EQU     14	; Length of one descriptor 


; Following are arenas type code for result information
; this value will be present in flags field of array entry


ARENA_SYS	EQU	1	; Arena belongs to the DOS
ARENA_PROG	EQU	2	; Running process
ARENA_ENV	EQU	3	; Environment block of running process
ARENA_DATA	EQU	4	; Allocated data block

ARENA_BAD	EQU	1
ARENA_INSTANCED EQU     2
ARENA_WIN_AWARE EQU     4




TABLE_ENTRY_LENGTH EQU  15	; Length of one name in the list




My_Hook_Struc	STRUC		; Structure of one node in the linked list
				; of TSRs which are Win 3.x aware.
My_Hook_Next_Ptr_Off dw ?	; They connect themselves into this list
My_Hook_Next_Ptr_Seg dw ?	; in response to int 2f broadcast message.
My_Hook_Area_Seg     dw ?

My_Hook_Struc   ENDS




sBegin DATA

;
; Attn: All pointers represent segment addresses
;


globalW	FirstArena,0		; Pointer to the first arena
globalW	ThisArena,0		; Current arena pointer
globalW	PDBAddr,0		; Address of PSP for process arena
globalW DOSVersion,0		; DOS version code
globalW iCurrent,0		; Current filling count for resulting array

globalW	ArrayAddr,0		; Near address for resulting array

globalW First_Good_Seg,0	; Segment address of linked list head
globalW First_Good_Off,0	; Offset of head of list of good TSRs

AllocState db 0			; State of UMB linking before starting

LookAddress dw 0                ; Address which determines arena type
BadListAdr  dw 0
DanListAdr  dw 0 


SYSDEV	       STRUC
SDEVNEXT       DD    ?		    ;POINTER TO NEXT DEVICE HEADER
SDEVATT        DW    ?		    ;ATTRIBUTES OF THE DEVICE
SDEVSTRAT      DW    ?		    ;STRATEGY ENTRY POINT
SDEVINT        DW    ?		    ;INTERRUPT ENTRY POINT
SDEVNAME       DB    '        '	    ;NAME OF DEVICE (ONLY FIRST BYTE USED FOR BLOCK)
SYSDEV	       ENDS


sEnd    DATA


sBegin  CODE
        assumes CS,CODE
        assumes DS,DATA
        assumes SS,DATA
   	assumes es,nothing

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
;   EXIT:   
;          Result information is placed in the first parameter - array.
;	   Each entry  consists of:
;              - Word - Arena start address;
;              - Word - Arena flags:
;
;                 1st byte : X X X X X X X X
; 				       | | |
;				       | | |
;				       | | \---> Name was found in bad list
; 				       | |
;				       | \--> Name was found in danger list
;				       |
;				       |
;				       \--> Owner responded to INT 2f 160bH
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
cProc   fnGetArenas <FAR,PUBLIC>,<ES,DS,SI,DI,BX,CX>

   	parmW	ArenaInfoList
	parmW	BadNamesList
	parmW	DangerNamesList

cBegin

        pushf

	mov	ax,[BadNamesList]
	mov	[BadListAdr],ax
	mov	ax,[DangerNamesList]
	mov	[DanListAdr],ax

;
; Initialize output array by zeroes in first entry
;

        mov	bx,[ArenaInfoList]	; Take near address of parameter
	mov	ArrayAddr,bx		; We work in medium model - so parameter
	xor	ax,ax	 		; is adressed through DS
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

	xor	ax,ax
	mov	es,ax
	mov	di,ax
	mov	ax,WINDOWS_AWARE_BROADCAST
	int	2fh
	mov	ax,es			    ; After return we have in es:di
	mov	word ptr First_Good_Seg,ax  ; adress of node structure for
	mov	ax,di			    ; last responded TSR - i.e head
	mov	word ptr First_Good_Off,ax  ; of the linked list.


;
; Get and save current UMB linking state and set new state - link UMBs
;

	mov	ah, AllocOper		; Function code from syscall.inc
	mov	bx,0		 	; Flags are not used
	mov	al,GET_UMB_STATE	; Get current linking state
	int	21H
	mov	byte ptr AllocState, al	; Save it
	mov	ah,AllocOper
	mov	bx,1			; New state is UMBs are linked
	mov	al,SET_UMB_STATE	; Set it
	int	21H
	
;
; Get address of the first arena through DOS magic call
;

	mov 	ah,52h
	int	21H
	mov	ax, word ptr ES:[bx-2]
	mov	[FirstArena], ax	; Save it as the first arena

;
; Analyze the first arena to detect whether skip it or not
;
	mov	es,FirstArena
	cmp	es:[arena_owner],0
	jz	short NoSkip		; Odd, first arena is free!!!!!
	cmp	es:[arena_signature],arena_signature_end
	jz	short NoSkip		; Odd, first arena is last!!!!!
	cmp	es:[arena_signature],arena_signature_normal
	jz	ArenaOK 		; Arena list is trashed.
	jmp	ProcA50

ArenaOK:
	cmp	word ptr es:[arena_owner],10
	ja	short NoSkip		; Not sysinit arena
	mov	ax,es
	inc	ax			; If sysinit arena - increment
	add	ax,es:[arena_size]	; pointer to the next arena
	mov	FirstArena,ax		; and make next the first
NoSkip:
	
	mov	ax,FirstArena		; Make the first arena current
	mov	ThisArena,ax

;
; Walk arenas and for allocated arenas take their adresses and names
;

ProcALoop:
	mov	es,ThisArena		; Set pointer to current arena
				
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
	jz 	ProcA30			;   Y: If so - skip it

	cmp	es:[arena_owner],10
	jna	ProcA30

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
	jb	NameNotAvailable  	;    N: No - perform other analysis

					;     Y; Move name into array entry

	mov	ax,es			; Restore original arena address in es
	dec	ax			; because owner field points to PDB
	mov	es,ax			; which begins in the next paragraph

	mov	si,offset arena_name	;    
        cCall	MoveName		; Move name directly from arena in
					; hope that it was not corrupted
	jmp	short ProcA25

NameNotAvailable:
     
	cmp	es:[PDB_Exit_Call],20CDH ; Q: is it running process ?
	jnz	short ProcA25           ;  N: No way - skip name
	
TryStripPDB:

        cCall	ProcessPDB,<es,di>      ;  Y: try to strip name from environment.

  ;
  ; Calculate offset for next entry in resulting array
  ;

ProcA25:

	xor	dx,dx
        cCall   CreateFlags,<dx>	; Form flags word to show arena type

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
	jz	ProcA40
        jmp 	ProcALoop

ProcA40:
	xor	ax,ax

;
; Restore original UMB linking state
;


ProcA50:
    	
	mov	bl,byte ptr AllocState
	mov	bh,0
	mov	ah,AllocOper
	mov	al,SET_UMB_STATE
	int	21H

        popf

cEnd fnGetArenas


;***********************************************************;
;							    ;
; Procedure tries to find name of the running process from  ;
; ist environment block if it is possible.		    ;
;							    ;
;***********************************************************;


cProc	ProcessPDB,<PUBLIC,NEAR>,<si,di,es,ds>

	parmW   Current			; Address of PDB to be processed
	parmW	Destination		; Address of name buffer to put in
cBegin

        pushf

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
	mov	ax,es:[arena_owner]
	cmp	ax,PDBAddr
	jnz	short NoEnv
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
	mov	ax,0
	repne	scasb
	std
	mov	al,'\'
	repne   scasb	

        cld

	inc	di
	inc	di 		; in di - offset of the name
	mov	si,[Destination]

	mov	cx,8
	mov	al,0

ExtractNameLoop:

	cmp 	byte ptr es:[di],'.'
	je	EndOfName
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

        popf

cEnd

;***************************************************************
;
; Procedure creates and returns word which contains flags
; describing current arena. This word is passed as a parameter
; Flags are created based on information in arena's owner PDB !!
;
;***************************************************************


cProc   CreateFlags,<PUBLIC,NEAR>,<bx,ds,cx,si,di,es>
	parmW   Flags
cBegin

;
; Calculate type of arena 
;

	mov	dx,[Flags]
	mov	ax,ThisArena	
	mov	es,ax
	mov	bx,es:[arena_owner]	; Save address of owner PDB

	inc	ax			; Calculate next paragraph address

	cmp	ax,bx			; Compare it with owner address
	jnz	NoPdb			; Not equal - this guy is not PDB

	mov	es,ax
	cmp	es:[PDB_Exit_Call],20CDh ; Additional checking
	jnz	NoPdb
	mov 	dl,ARENA_PROG
	mov	cx,es
	jmp	short PerformlookUp

NoPdb:
	mov	dl,ARENA_DATA		; By default that is data arena

	mov	es,bx			; In bx we saved seg address of owner											
	cmp     es:[PDB_environ],ax	; If it points to us - we are environment
	jnz	NoEnvSegment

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

	mov	ax,word ptr First_Good_Off ; Set es:di to head of the list
	mov	di,ax

	mov	ax,word ptr First_Good_Seg
	mov	es,ax

	mov	dh,0			  ; Set initial value of flags as non-set

LookUpLoop:
	
	mov	ax,es			   ; Check if the list is finished
	cmp	ax,0			   ; Q : segment part of address == 0
	je	EndOfList		   ;  Y : go out 

	cmp	cx,es:My_Hook_Area_Seg[di] ; Q : is it address whick we are looking
	jnz	NoMatch			   ;  N : no, skip it
	or	dh,ARENA_WIN_AWARE	   ;  Y : Set appropriate flag in dh
	jmp 	short EndOfList

NoMatch:
	mov	ax,es:My_Hook_Next_Ptr_Seg[di]	; Set address of next element in the list
	mov	bx,es:My_Hook_Next_Ptr_Off[di]
	mov	es,ax
	mov	di,bx
	jmp	LookUpLoop
			
EndofList:

	mov	[Flags],dx		   ; Save current value of flags word	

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
	jne	NameExist
	jmp	short CFReturn		   ;   N : Have to return .

NameExist:
	
        push	ds			   ; 
	pop	es
	mov	di,[BadListAdr]		   ; Prepare parameters for
	mov	ah,byte ptr [di]	   ; name table search routine
	cmp	ah,0			   ; At first we are looking into
	jz	LookOtherTable		   ; first table - bad TSRs

	call    TableSearch

	jnc	LookOtherTable		   ; Q : Was it found there
	or	dh,ARENA_BAD			   ;  Y : Set appropriate bit

;;;	jmp	CFReturn	

LookOtherTable:

	mov	di,[DanListAdr]
	mov	ah,byte ptr [di]
	cmp	ah,0
	jz	CFReturn

	call    TableSearch

	jnc     CFReturn
	or	dh,ARENA_INSTANCED


CFReturn:

	mov	[Flags],dx

cEnd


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
	jz	TSReturn

	push	di
	push	si

NameLoop:

	mov	bh,byte ptr [di]
	cCall   asmtoupper,<[di]>
	mov	bh,al

	mov	bl,byte ptr [si]
	cCall   asmtoupper,<[si]>
	mov	bl,al

	cmp 	bh,bl

	jnz	CompareNameEnd

TSCharsEqual:
	cmp	bh,0
	jz      TSStringEqual
	cmp     bh,'.'
	jz	TSStringEqual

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
      	jnz	TSReturn

TSNextEntry:

	add	di,TABLE_ENTRY_LENGTH
	jmp	TableSearchLoop

TSReturn:

	clc
	cmp	cl,0
        jz      TS10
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


cProc	MoveName,<PUBLIC,NEAR>,<cx,si,di>

cBegin
        mov   	cx,8
	push 	ds			; Move arena's name from arena
	push	es  			; to returned array
	pop	ds
	pop	es
	rep 	movsb
	push 	ds
	push	es
	pop	ds
	pop	es

	mov	byte ptr ds:[di],0

cEnd



;**********************************************************************;
;
;Convert character to upper-case
;
;*********************************************************************


cProc   asmtoupper,<NEAR,PUBLIC>,<DI,SI>
	parmB	ch1
cBegin
	mov	al,ch1
	test	al,80h
	jnz	case_extended
	cmp	al,'a'
	jl	@F
	cmp	al,'z'
	jg	@F
	and	al, 01011111B
@F:
	jmp	short case_done

case_extended:

case_done:

cEnd


;* BOOL Append(void);
;*
;* Returns BOOL value as to weather or not append is installed.
;*
cProc IsAppendPresent <PUBLIC,FAR>, <>
cBegin  Append

        mov  ax,APPEND_BROADCAST
        int  2fh
        cmp  al,0ffh
        je   done_append
        xor  ax,ax

done_append:

cEnd

;* BOOL Assign(void);
;*
;* Returns BOOL value as to weather or not assign is installed.
;*
cProc IsAssignPresent <PUBLIC,FAR>, <>
cBegin  Assign

        mov  ax,ASSIGN_BROADCAST  
        int  2fh
        cmp  al,0ffh
        je   done_assign
        xor  ax,ax

done_assign:

cEnd

;**	IsSquished	- determine if this is a squished or stacked drive
;
;   ENTRY:
;	drvnum == 0 based drive number
;
;   EXIT:
;	AX nonzero IFF squished drive
;
;   USES:
;	Standard C
;
;   NOTE:
;	Stolen from Swampfile which stole it from Bimbo.
;

cProc	IsSquished, <FAR, PUBLIC>, <si, di, ds>

    parmW   drvnum

cBegin

    mov     ax, 3200h				; Get DPB
    mov     dx, drvnum
    inc     dx					; 1 based drive number
    int     21h
    cmp     al, 0
    jnz     IsSq_exit

    les     bx, dword ptr ds:[bx+19]

    xor     ax, ax

    cmp     word ptr es:[bx].sdevname[1], 'QS'
    jnz     IsSq_stac
    cmp     word ptr es:[bx].sdevname[3], 'IU'
    jnz     IsSq_stac
    cmp     word ptr es:[bx].sdevname[5], 'HS'
    jnz     IsSq_stac
    cmp     byte ptr es:[bx].sdevname[7], '+'
    jnz     IsSq_stac

    inc     ax
    jmp     IsSq_exit2

IsSq_Stac:
    cmp     word ptr es:[bx].sdevname[1], 'TS'
    jnz     IsSq_exit2
    cmp     word ptr es:[bx].sdevname[3], 'CA'
    jnz     IsSq_exit2
    cmp     word ptr es:[bx].sdevname[5], 'C-'
    jnz     IsSq_exit2
    cmp     byte ptr es:[bx].sdevname[7], 'D'
    jnz     IsSq_exit2

    inc     ax

IsSq_exit2:

IsSq_exit:

cEnd

sEnd     CODE
	 end



