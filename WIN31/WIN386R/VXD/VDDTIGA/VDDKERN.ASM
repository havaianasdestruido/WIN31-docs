;******************************************************************************
;		VDDKERN.ASM
;
; Save the TIGA kernel into memory.
; The VDD_Set_Kern sets up the parms for saving kernel.
;	This is called from TIGA using the int 2F VDD services.
;
;******************************************************************************
	.386p

	INCLUDE VMM.INC
	INCLUDE VDD.INC
	INCLUDE	PAGESWAP.INC
	INCLUDE DEBUG.INC

PAGETEST	equ	1
RTEST		equ	1

;******************************************************************************
;	EXTRN routines
;
VxD_CODE_SEG
VxD_CODE_ENDS

;******************************************************************************
;	EXTRN data
VxD_DATA_SEG
PUBLIC TIGA_INT
PUBLIC TIGA_PASS
TIGA_INT        DW      07fh       ; tigacd interrupt value
TIGA_PASS       DW      0;

VxD_DATA_ENDS


;******************************************************************************
;	Data Variables

VxD_DATA_SEG
public NeedSave_Fl
NeedSave_Fl	DB	0	; set to 1 if TIGA kernel needs to be saved
KernSaved_Fl	DB	0

KernVM		DD	0	; windows VM

KernLen		DD	40000h		; length of kernel
KernHndl	DD	0		; handle for kernel

TOPAGE	MACRO	len
	shr	len,12			; shift right 12 bits
	ENDM


VxD_DATA_ENDS


;------------------------------------------------------------------------------
;	Equates
;
HSTDATA		equ	0000h
HSTADRH		equ	0F00h
HSTADRL		equ	0E00h
HSTCTRL		equ	0D00h

INCR		equ	01000h
INCW		equ	00800h
CF		equ	04000h
HALT		equ	08000h

KSTART_H	equ	0060h
KSTART_L	equ	0000h

;-------------------------------------
; Local Vars for stack frame
; Setup and dismantle stack frames
;
loc_var1	equ	-4
loc_var2	equ	-8

HEnter		MACRO	len
	push	ebp
	mov	ebp,esp
	sub	esp,len
		ENDM

HLeave		MACRO
	mov	esp,ebp
	pop	ebp
		ENDM



VxD_CODE_SEG

;------------------------------------------------------------------------------
;	API service, called from int 2F
;
; ENTER WITH:	edx = handle to VM (System VM)
;		ebp = ptr to client regs
; EXIT WITH:	eax = error code <=0 if no error>
;
;------------------------------------------------------------------------------
BeginProc	VDD_Set_KSave, PUBLIC
        int     1
        mov	ebx,edx				; ebx = VM

; check for pages already allocated
	mov	eax,KernHndl			; check for kernel allocated
	test	eax,eax
	jz	short set_alloc
	VMMCall	_PageFree, <eax,0>		; free the page

	xor	eax,eax
	mov	KernHndl,eax			; clear kernel handle

set_alloc:

; initialize TIGA for flat mode
;
	mov	eax,KernLen			; length of kernel
	TOPAGE	eax				; change length to # pages
	xor	ecx,ecx
	VMMCall	_PageAllocate,<eax,PG_VM,ebx,ecx,ecx,ecx,ecx,PageContig+PageZeroInit+PageLocked>
	mov	KernVM,ebx
	or	edx,edx
	jz	short set_alloc_fail
	mov	KernHndl,eax

	mov	KernSaved_Fl,0
	mov	NeedSave_Fl,1
	xor	edx,edx
	jmp	short Set_KSave_Exit

set_alloc_fail:
	mov	edx,1				; set erro code

Set_KSave_Exit:
        int     1
        mov	eax,edx				; error code in eax
	ret
EndProc		VDD_Set_KSave


;------------------------------------------------------------------------------
;	Suspend event
;
; EXIT WITH:	eax = error code
;------------------------------------------------------------------------------
BeginProc	VDD_Kern_Suspend, PUBLIC
; check for kernel save
	mov	al,NeedSave_Fl
        int     1
	test	al,al
	jz	short VDD_KSus_Exit	; jump if kernel needs no saving

; is the kernel in memory at this time
	mov	al,KernSaved_Fl
	test	al,al
	jnz	short VDD_KSus_Exit


; save the kernel and mark as saved
	call	VDD_KSave

	mov	KernSaved_Fl,1
VDD_KSus_Exit:
	ret
EndProc		VDD_Kern_Suspend

;------------------------------------------------------------------------------
;	Resume event
; Resume TIGA kernel - 
;	check for need to restore
;------------------------------------------------------------------------------
BeginProc	VDD_Kern_Resume, PUBLIC
; check for kernel resume
	mov	al,NeedSave_Fl
	test	al,al
	jz	short VDD_KRes_Exit	; jump if kernel needs no saving

; is the kernel in memory at this time
	mov	al,KernSaved_Fl
	test	al,al
	jz	short VDD_KRes_Exit

; restore the tiga kernel
	call	VDD_KRestore

	mov	KernSaved_Fl,0
VDD_KRes_Exit:
	ret
EndProc		VDD_Kern_Resume

;------------------------------------------------------------------------------
;	Restore the TIGA kernel
; Restore the TIGA kernel from Host memory.
; Reset 34010 to start running (negate HALT).
;
; EXIT WITH:	EAX = error code
;------------------------------------------------------------------------------
BeginProc	VDD_KRestore, PUBLIC
	HEnter	4
	push	edi
	push	esi
	xor	edx,edx			; edx = error code, no error yet

; lock the memory handle
	mov	eax,KernHndl		; get kernel memory handle
	test	eax,eax
	jz	KRest_Err		; jump if handle does not exist
	mov	ecx,KernLen
	TOPAGE	ecx
If	PAGETEST
	VMMCall	_PageLock,<eax,ecx,0,0>	; lock the pages down
	test	ax,ax
	jz	KRest_Err
Endif
	VMMCall	_PageGetSizeAddr,<KernHndl,0>
	test	edx,edx
	jz	KRest_Err
	mov	esi,edx			; esi = ptr to buffer

; Write out the kernel
	VMMCall	_MapPhysToLinear,<0C7000h,1000h,0>
	mov	edi,eax			; esi = ptr to C7000 segment

; save original control
	mov	ax,word ptr [edi.HSTCTRL]
	mov	ss:[ebp.loc_var1],ax
	or	ax,INCR+INCW+HALT+CF
	mov	word ptr [edi.HSTCTRL],ax

	mov	eax,edi
	call	def_tiga_mode

	mov	word ptr [edi.HSTADRH],KSTART_H
	mov	word ptr [edi.HSTADRL],KSTART_L
	mov	ecx,KernLen
	shr	ecx,1

krest_it:
	lodsw
	mov	word ptr [edi.HSTDATA],ax
	loop	krest_it


; restore original control
	mov	ax,ss:[ebp.loc_var1]
	and	ax,not HALT				; turn on 34010
	mov	word ptr [edi.HSTCTRL],ax

; zero address registers
	xor	eax,eax
	mov	word ptr [edi.HSTADRH],ax		; zero address high
	mov	word ptr [edi.HSTADRL],ax		; zero address low

; unlock the pages
If	PAGETEST
	mov	ecx,KernLen		; total length of pages
	TOPAGE	ecx
	VMMCall	_PageUnLock,<KernHndl,ecx,0,PageMarkPageOut>
Endif
; set exit code
	xor	edx,edx
	jmp	short VDD_KRest_Exit

KRest_Err:
	mov	edx,1
;	jmp	short KRest_Err

VDD_KRest_Exit:
	mov	eax,edx			; return error code
	pop	esi
	pop	edi
	HLeave
	ret
EndProc		VDD_KRestore


;------------------------------------------------------------------------------
;	Save the TIGA kernel
;This routine moves the TIGA kernel into allocated pages.
; 34010 is in HALT state when completed.
;
; EXIT WITH:	EAX = ERROR CODE <=0 for no error>
;------------------------------------------------------------------------------
BeginProc	VDD_KSave, PUBLIC
	HEnter	4
;
	push	edi
	push	esi
	xor	edx,edx			; edx = error code, no error yet

; lock the memory handle
	mov	eax,KernHndl		; get kernel memory handle
	test	eax,eax
	jz	KSave_Err		; jump if handle does not exist

	mov	ecx,KernLen
	TOPAGE	ecx
If	PAGETEST
	VMMCall	_PageLock,<eax,ecx,0,0>	; lock the pages down
Endif
	VMMCall	_PageGetSizeAddr,<KernHndl,0>
	mov	edi,edx			; edi = ptr to buffer

; Write out the kernel
	VMMCall	_MapPhysToLinear,<0C7000h,1000h,0>
	mov	esi,eax			; esi = ptr to C7000 segment

; save original control
	mov	ax,word ptr [esi.HSTCTRL]
	mov	ss:[bp.loc_var1],ax

; INCW and HALT - ready to write in new kernel.
	or	ax,INCR+INCW+HALT
	mov	word ptr [esi.HSTCTRL],ax

; starting location of Kernel
	mov	word ptr [esi.HSTADRH],KSTART_H
	mov	word ptr [esi.HSTADRL],KSTART_L
	mov	ecx,KernLen		; length of kernel
	shr	ecx,1			; get word length
ksave_it:		; loop saves GSP kernel into main memory.
	mov	ax,word ptr [esi.HSTDATA]
	stosw				; store word into memory
	loop	ksave_it

; set address reg to zero
	xor	eax,eax
	mov	word ptr [esi.HSTADRH],ax
	mov	word ptr [esi.HSTADRL],ax	; set HSTADR = 0

; Reset HSTCTRL
	mov	ax,ss:[bp.loc_var1]
	or	ax,HALT				; turn off 34010
	mov	word ptr [esi.HSTCTRL],ax

; unlock the pages
	mov	ecx,KernLen			; total length of pages
	TOPAGE	ecx
;	VMMCall	_PageUnLock,<KernHndl,ecx,0,PageMarkPageOut>

; Exit
	xor	edx,edx
	jmp	short VDD_KSave_Exit

KSave_Err:
	mov	edx,1
;	jmp	short KSave_Err
VDD_KSave_Exit:
	mov	eax,edx			; return error code
	pop	esi
	pop	edi
	HLeave
	ret
EndProc		VDD_KSave


;------------------------------------------------------------------------------
;	Put the GSP into the default tiga mode.
; The Monitor sync parameters are not set (only the clock speed is set)
; so the monitor may appear garbled until tigacd resets the mode.
; In the future we may want to pass the video mode information from tigacd.
;
; ENTER WITH:	eax = ptr to Tiga comm segment
; EXIT WITH:	eax = error code
;------------------------------------------------------------------------------
BeginProc	def_tiga_mode
	push	edi
	mov	edi,eax

	mov	word ptr [edi.HSTADRH],0
	mov	word ptr [edi.HSTADRL],00E0h		; PXL_SYNC_REG
	mov	word ptr [edi.HSTADRH],0600h

	mov	word ptr [edi.HSTDATA],0Fh		; GB1024 sync

	mov	word ptr [edi.HSTADRH],0
	mov	word ptr [edi.HSTADRL],00C0h		; CLK_CMD_REG
	mov	word ptr [edi.HSTADRH],0600h

	mov	word ptr [edi.HSTDATA],04h		; GB1024 clk

	xor	eax,eax			; there is never an error
	pop	edi
	ret
EndProc		def_tiga_mode

VxD_CODE_ENDS
	END


