; [BP-1] no longer is used to hold the state of the A20 line.  In the
; future this space can be feeded up from the stack.  Right now it is
; too messy to clean up.	Ken Robertson   5-2-91


;*************************************************************************
; LOW MEM INTERRUPT ENTRY STUBS
;*************************************************************************

FrameSize	equ	18	; The number of bytes in our stack frame

;========================== Int 33 =======================================

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

int33stub	proc	far

	jmp	short SkipBasic

	dec	[fInMouseCode]		; Indicate we're executing
	dec	[fMouseBusy]		; Indicate we're executing
	push	bp
	mov	bp,sp
	dec	sp			; [bp-1] = A20_State

ifndef	V820
	push	ds
	push	cs
	pop	ds
	assume	ds:MOUSE

CallSetupMemory1	equ	$	; For patching

	call	SetupMemory		; swap in mouse code
	pop	ds
	assume	ds:nothing
endif	; NOT V820

	push	cs

	call	[BasicAddr]		; Handle BASIC request

	add	sp,2

ifndef	V820
	push	ds
	push	cs
	pop	ds
	assume	ds:MOUSE

CallRestoreMemory1	equ	$

	call	RestoreMemory
	pop	ds
	assume	ds:nothing
endif	; NOT V820

	inc	sp
	pop	bp
	inc	[fInMouseCode]		; Indicate we're leaving
	inc	[fMouseBusy]		; Indicate we're leaving
	retf	8			; Must do a call and ret to handle

SkipBasic:
	assume	ds:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	dec	[fMouseBusy]		; Indicate we're executing
	cmp	al,46			; Is it ChangeLoadedParameters function?
	jz	@F			; Yes, skip to do int 33

ifdef	Arabic
	cmp	ah,ARAMOUSE_API		; specific arabic mouse function call ?
	jz	@F			; Yes, jump over
endif	; Arabic

	or	ah,ah			; Is it high byte of function code 0?
	jnz	do_int_33		; No - skip

@@:
	sti				; Get these babies on!
	PushTheWorld
	mov	bp,sp			; Setup the stack frame
	dec	sp			; [bp-1] = A20_State
	push	cs			; set ds
	pop	ds
	assume	ds:MOUSE

ifndef	V820
CallSetupMemory2	equ	$	; For patching

	call	SetupMemory		; swap in mouse code
endif	; NOT V820

	cld				; Increment string operations
	push	bp
	call	[int33handler]
	pop	bp

ifndef	V820
CallRestoreMemory2	equ	$

	call	RestoreMemory
endif	; NOT V820

	inc	sp
	jmp	iretMED

do_int_33:
	assume	ds:nothing
	cmp	word ptr [int_33_vector + 2],0 ; Anybody there?
					; [dos 3.0 also nz]
	je	do_iret			; No - skip

	inc	[fInMouseCode]		; Indicate we're leaving
	inc	[fMouseBusy]		; Indicate we're leaving
	jmp	[int_33_vector]		; Continue down INT 33H chain
					;    without returning to us
do_iret:
	inc	[fInMouseCode]		; Indicate we're leaving
	inc	[fMouseBusy]		; Indicate we're leaving
	iret

int33stub	endp


if	AMSTRAD
;======================== Keyboard Interrupt =============================

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

KeyboardStub	proc	far

	dec	[fInMouseCode]		; Indicate we're executing
	dec	[fMouseBusy]		; Indicate we're executing
	PushTheWorld
	mov	bp,sp			; Setup the stack frame
	sub	sp,4			; Create three local variables
					;    [bp-1] = A20_State
					;    [bp-2] = ISRstatusCode
					;    [bp-4] = Continuation offset
	push	cs			; This CS now = [bp-6]
	mov	ds,[bp-6]		; set ds=cs for local variables
	assume	ds:MOUSE

ifndef	V820
CallSetupMemory5	equ	$	; For patching

	call	SetupMemory
endif	; NOT V820

	cld				; Increment string operations
	mov	byte ptr [bp-2],0	; Assume all done on return
	push	bp
	call	[int09handler]
	pop	bp

ifndef	V820
CallRestoreMemory5	equ	$

	call	RestoreMemory
endif	; NOT V820

	cmp	byte ptr [bp-2],0	; are we done?
	jne	@F
	jmp	iretMAX

;
; Return status 1 = call down interrupt chain then exit
;

@@:
	stc				; Flag restore all regs
	call	SetRegsFromFrame	; restore reg from frame
	assume	ds:nothing
	add	sp,(FrameSize+6)	; restore stack
	inc	[fInMouseCode]		; Indicate we're leaving
	inc	[fMouseBusy]		; Indicate we're leaving
	cli
	jmp	[int_09_vector]		; Continue down INT 09H chain

KeyboardStub	endp

endif	; AMSTRAD


ifdef	LCD
;======================== Timer Interrupt =============================

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

TimerStub	proc	far

	dec	[fInMouseCode]		; Indicate we're executing
	dec	[fMouseBusy]		; Indicate we're executing
	PushTheWorld
	mov	bp,sp			; Setup the stack frame
	sub	sp,2			; Create three local variables
					;    [bp-1] = A20_State
	push	cs			; This CS now = [bp-6]
	mov	ds,[bp-4]		; set ds=cs for local variables
	assume	ds:MOUSE

ifndef	V820
CallSetupMemory12	equ	$	; For patching

	call	SetupMemory
endif	; NOT V820

	cld				; Increment string operations
	push	bp
	call	[int08handler]
	pop	bp

ifndef	V820
CallRestoreMemory12	equ	$

	call	RestoreMemory
endif	; NOT V820

	stc				; Flag restore all regs
	call	SetRegsFromFrame	; restore reg from frame
	assume	ds:nothing

ifndef	V820
	pushf
	call	[int_08_vector]		; Chain down INT 08
	mov	ax,ABS0			; Get system tick count (40H:6CH)
	mov	es,ax
	assume	es:ABS0
	mov	bx,offset ABS0:TIMER_LOW
	mov	dx,es:[bx]
	mov	cx,es:[bx+2]
	mov	bx,dx			; Save copy AX,BX
	mov	ax,cx
	sub	dx,word ptr [SystemTime]; Get difference between this time
					;  and the last time
	sbb	cx,word ptr [SystemTime+2]
	mov	word ptr [SystemTime],bx   ; Save system tick count
	mov	word ptr [SystemTime+2],ax
	cmp	cx,0			; Tick count OK?
	jne	HWReset			;  No - Do hardware reset
	cmp	dx,9			; Tick count OK?  (difference < 1/2 sec?)
	jbe	ExitTimer		;  Yes - done

HWReset:
	call	InDosBox		; In a DOS Box?
	or	ax,ax
	jz	ExitTimer		;  Yes - done
	mov	ax,47			; Do hardware reset
	int	33h

ExitTimer:
	add	sp,4
	jmp	iretMED
else	; NOT V820
	add	sp,(FrameSize+4)	; restore stack
	inc	[fInMouseCode]		; Indicate we're leaving
	inc	[fMouseBusy]		; Indicate we're leaving
	cli
	jmp	[int_08_vector]		; Continue down INT 08H chain
endif	; NOT V820

TimerStub	endp

endif	; LCD


;========================== Int 2F =======================================

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

int2Fstub	proc	far

ifdef	V820
	cmp	ax,530Bh		; Power Management broadcast?
	jne	@F			;  No - Check other INT 2F calls
	cmp	bl,2			; Standby or Suspend request?
	jbe	Chain_To_Next_2F	;  Yes - nothing to do but pass it on
	cmp	bl,5			; Battery Low notification?
	jb	Process_2F		;  Yes - we must reinit hardware
	jmp	short Chain_To_Next_2F	;  No - nothing to do but pass it on

@@:
endif	; V820

	cmp	ah,16h
	jne	Chain_To_Next_2F
	cmp	al,5
	je	Process_2F
	cmp	al,7
	jne	Chain_To_Next_2F

Process_2F:
	dec	[fInMouseCode]		; Indicate we're executing
	dec	[fMouseBusy]		; Indicate we're executing
	PushTheWorld
	mov	bp,sp			; Setup the stack frame
	sub	sp,4			; Create three local variables
					;    [bp-1] = A20_State
					;    [bp-2] = ISRstatusCode
					;    [bp-4] = Continuation offset
	push	cs			; This CS now = [bp-6]
	mov	ds,[bp-6]		; set ds=cs for local variables
	assume	ds:MOUSE

ifndef	V820
CallSetupMemory7	equ	$	; For patching

	call	SetupMemory
endif	; NOT V820

	cld				; Increment string operations
	mov	byte ptr [bp-2],0	; Assume all done on return
	call	[int2Fhandler]

ifndef	V820
CallRestoreMemory7	equ	$

	call	RestoreMemory
endif	; NOT V820

	cmp	byte ptr [bp-2],0 	; are we done?
	je	iretMAX

;
; Return status 1 = jump down interrupt chain without returning to us
;

	cmp	byte ptr [bp-2],1
	jne	@F
	stc				; Flag restore all regs
	call	SetRegsFromFrame	; restore reg from frame
	assume	ds:nothing
	add	sp,(FrameSize+6)	; restore stack
	inc	[fInMouseCode]		; Indicate we're leaving
	inc	[fMouseBusy]		; Indicate we're leaving
	cli

Chain_To_Next_2F:
	cmp	word ptr [int_2F_vector+2],0 ; Skip non-existant 2F vector
	jne	jmp_to_2F		     ;   common with DOS 2.x
	cmp	word ptr [int_2F_vector],0
	je	Int2FDone

jmp_to_2F:
	jmp	[int_2F_vector]		; Continue down INT 2FH chain

;
; Return status 2 = call down interrupt chain then return to mouse for more
;		    processing

@@:
	cmp	word ptr [int_2F_vector+2],0 ; Skip non-existant 2F vector
	jne	call_to_2F		     ;   common with DOS 2.x
	cmp	word ptr [int_2F_vector],0   ;   Probably don't need this
	je	@F			     ;   4 line test, but...

call_to_2F:
	assume	ds:MOUSE
	push	bp
	stc				; Flag restore all regs
	call	SetRegsFromFrame
	assume	ds:nothing
	pushf				; make the call look like an interrupt
	cli
	inc	[fInMouseCode]
	call	[int_2F_vector]		; make the interrupt return to us
	dec	[fInMouseCode]
	pop	bp			; Recover our BP
	call	SetFrameFromRegs
	mov	ds,[bp-6]		; set DS = CS for local variables
	assume	ds:MOUSE

@@:

ifndef	V820
CallSetupMemory8	equ	$	; For patching

	call	SetupMemory		; swap mouse code back in
endif	; NOT V820

	push	[bp-4]			; Set continue vector
	pop	word ptr [ContinueVector] ; Interrupts must be disabled here!!
	call	[ContinueVector]	; continue processing

ifndef	V820
CallRestoreMemory8	equ	$

	call	RestoreMemory		; swap mouse back out
endif	; NOT V820

if2	; Pass 2 of the assembler
.errnz  ($ - iretMAX)
endif	; Pass 2 of the assembler

int2Fstub	endp

;========================= common return ================================

iretMAX:
	add	sp,6

iretMED:
	PopTheWorld
	assume	ds:nothing

iretMIN:
	inc	[fInMouseCode]
	inc	[fMouseBusy]

Int2FDone:
	iret

;========================== Int 10 =======================================

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

int10stub	proc	far

	dec	[fInMouseCode]		; Indicate we're executing
	dec	[fMouseBusy]		; Indicate we're executing

	or	ah,ah			; Is it set mode command?
	jz	HandleInt10		; Yes - skip
	cmp	ah,4			; Light pen call?
	je	HandleInt10		; Yes - skip
	cmp	[fUltraVision],false	; Are we on Personic's UltraVision?
	je	@F			; No - skip
	cmp	ah,0cdh			; Is it special UltraVision call?
	je	HandleInt10		; Yes - skip

@@:
	cmp	ah,11h			; Character generator routine call?
	jne	@F			; No - skip
	cmp	al,30h			; Get information call?
	jne	HandleInt10		; Yes - skip
					; (Treat like a set mode call)

@@:
	cmp	word ptr [Int10vector],0 ; Int10vector present?
	je	@F			;   No - skip
	cmp	ah,EGAShadowStart	; Is it in our special range?
	jb	CheckBIOSCall		;  No - Check mode change
	cmp	ah,EGAShadowEnd
	jbe	HandleInt10		;  Yes - process function

CheckBIOSCall:
	or	ah,ah			; SetMode function?
	jbe	HandleInt10		; Yes - process function
	inc	[fInMouseCode]		; Indicate we're leaving
	inc	[fMouseBusy]		; Indicate we're leaving
	jmp	[Int10vector]		; Continue to next handler (if !EGA.SYS)

@@:
	inc	[fInMouseCode]		; Indicate we're leaving
	inc	[fMouseBusy]		; Indicate we're leaving
	jmp	[Int_10_vector]		; Continue to next handler (if EGA.SYS)

HandleInt10:
	PushTheWorld
	mov	bp,sp			; Setup the stack frame
	sub	sp,10			; Create local variables
					;    [bp-1] = A20_State
					;    [bp-2] = ISRstatusCode1
					;    [bp-3] = ISRstatusCode2
					;    [bp-5] = Continuation offset1
					;    [bp-7] = Continuation offset2
					;    [bp-9] = Video mode
					;    [bp-10] = Swapped in?
	push	cs			; This CS now = [bp-12]
	mov	ds,[bp-12]		; set ds=cs for local variables
	assume	ds:MOUSE
	push	bp			; Our BP is now = [bp-14]

ifndef	V820
CallSetupMemory9	equ	$	; For patching

	call	SetupMemory
	mov	byte ptr [bp-10],1	; let ourselves know memory is ready
endif	; NOT V820

	cld				; Increment string operations
	mov	word ptr [bp-3],0	; Assume all done on return
	call	[int10handler]
	cmp	byte ptr [bp-2],0 	; are we done?
	jne	@F

ifdef	Arabic
	jmp	short int10Exit
else	; NOT Arabic
int10exit:
ifndef	V820
	cmp	byte ptr [bp-10],0
	je	MemoryOK

CallRestoreMemory9	equ	$

	call	RestoreMemory
endif	; NOT V820

MemoryOK:
	add	sp,14			; clear local vars off stack
	jmp	iretMED
endif	; NOT Arabic
	
;
; Are we chaining down to EgaInt10 in our own code
;

@@:
	cmp	word ptr [Int10vector],0 ; Int10vector present?
	je	EgaSysPresent		; Jif no Int10vector
	clc				; Flag don't restore DS or BP
	call	SetRegsFromFrame
	call	[int_10_vector]		; chain to EgaInt10
	cmp	byte ptr [bp-3],0
	jne	@F
	mov	ds,[bp-12]		; set our ds=cs
	assume	ds:MOUSE
	jmp	short continueDamnit	

@@:

ifndef	V820
CallRestoreMemory10	equ	$

	call	RestoreMemory
	dec	byte ptr [bp-10]	; Memory swapped out
endif	; NOT V820

	stc				; Flag restore all regs
	call	SetRegsFromFrame
	assume	ds:nothing
	pushf
	cli
	call	[Int10Vector]		; Chain down to original INT 10
	push	bp
	mov	bp,sp
	add	bp,16			; Restore our BP
	call	SetFrameFromRegs
	pop	ds			; Get returned BP
	mov	bp_reg[bp],ds		; Save returned BP
	mov	ds,[bp-12]		; Set our DS=CS
	assume	ds:MOUSE
	cmp	byte ptr [bp-3],2	; Check for continuation of EGAINT10
	jne	continueDamnit		; Jif no continuation

ifndef	V820
CallSetupMemory10	equ	$	; For patching

	call	SetupMemory	
	inc	byte ptr [bp-10]	; Memory swapped in
endif	; NOT V820

	push	[bp-7]
	pop	word ptr [ContinueVector] ; Interrupts must be disabled here!!
	call	[ContinueVector]

continueDamnit:
	cmp	byte ptr [bp-2],2  	; are we going to go back to mouse?
	jne	int10exit

ifndef	V820
	cmp	byte ptr [bp-10],0
	jne	@F

CallSetupMemory11	equ	$	; For patching

	call	SetupMemory
	inc	byte ptr [bp-10]	; Memory swapped in

@@:
endif	; NOT V820

	push	[bp-5]
	pop	word ptr [ContinueVector] ; Interrupts must be disabled here!!
	call	[ContinueVector]

ifdef	Arabic
	jmp	short int10exit
else	; NOT Arabic
	jmp	int10exit
endif	; NOT Arabic

EgaSysPresent:

ifndef	V820
CallRestoreMemory11	equ	$

	call	RestoreMemory
	dec	byte ptr [bp-10]	; Memory swapped out
endif	; NOT V820

	stc				; Flag restore all regs
	call	SetRegsFromFrame
	assume	ds:nothing
	pushf
	cli
	call	[int_10_vector]		; Chain down to original INT 10
	push	bp
	mov	bp,sp
	add	bp,16			; Restore our BP
	call	SetFrameFromRegs
	pop	ds			; Get returned BP
	mov	bp_reg[bp],ds		; Save returned BP
	mov	ds,[bp-12]		; set our ds=cs
	assume	ds:MOUSE
	jmp	continueDamnit

ifdef	Arabic
int10exit:
	cmp     [ArabicOn],FALSE
	jz      Arabic_exit
	cmp     ah, 0                   ; "set screen mode" ?
	jz      DoArabicVideo           ; ... yes, process int10
	cmp     ah, 5                   ; "set active display" ?
	jz      DoArabicVideo           ; ... yes, process int10
	cmp     ah, 14                  ; above "write TELETYPE char" ?
	jbe     Arabic_exit             ; ... no, done

DoArabicVideo:
	call	[ArabicVideo]

Arabic_exit:
ifndef	V820
	cmp	byte ptr [bp-10],0
	je	MemoryOK

CallRestoreMemory9	equ	$

	call	RestoreMemory
endif	; NOT V820

MemoryOK:
	add	sp,14			; clear local vars off stack
	jmp	iretMED
endif	; Arabic

int10stub	endp

;======================== Hardware Interrupt =============================

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

HWIntStub	proc	far

	jmp	short IBMIntHandler	; Shell of IBM interrupt handler

.errnz	($ - HWIntStub) - 2		; Must keep jmps together

	push	bp
	mov	bp,sp			; Indicates which IBM BIOS call
					; [bp-1] = A20_State
	sub	sp,2			; occured [bp-2]
					; 0 = Shell of IBM interrupt handler
					; 1 = Data processing routine
	mov	byte ptr [bp-2],1	; Hardware reset routine
	jmp	short @F

IBMIntHandler:

if	AMSTRAD
	pushf
	call	[int_HW_vector]		; make the interrupt return to us
endif	; AMSTRAD

	push	bp
	mov	bp,sp			; Indicates which IBM BIOS call
	sub	sp,2			; occured [bp-2]
					; 0 = Shell of IBM interrupt handler
					; 1 = Data processing routine
	mov	byte ptr [bp-2],0	; Shell of IBM interrupt handler
					; or not IBM at all
@@:
	dec	[fInMouseCode]		; Indicate we're executing
	dec	[fMouseBusy]		; Indicate we're executing
	PushTheWorld
	mov	bp,sp			; Setup the stack frame
	sub	sp,4			; Create two local variables
					;    [bp-2] = ISRstatusCode
					;    [bp-4] = Continuation offset

	push	cs			; This CS now = [bp-6]
	mov	ds,[bp-6]		; Set DS = CS = segment of mousevars
	assume	ds:MOUSE

ifdef	HP_KBLock
	in	al,64h			; Get Keyboard Status
	test	al,10h			; Keyboard Locked?
	jnz	@F			;  No - data is OK
	in	al,60h			; Clear input port
	mov	al,020h			; Acknowledge interrupt
	out	0A0h,al
	out	20h,al
	jmp	short iretMAX2		; Exit (ignoring data)

@@:
endif	; HP_KBLock

ifndef	V820
CallSetupMemory3	equ	$	; For patching

	call	SetupMemory
endif	; NOT V820

	cld				; Increment string operations
	mov	byte ptr [bp-2],0	; Assume all done on return
	push	bp
	call	[HWintHandler]
	pop	bp

ifndef	V820
CallRestoreMemory3	equ	$

	call	RestoreMemory
endif	; NOT V820

	cmp	byte ptr [bp-2],0	; are we done?
	je	iretMAX2		; Yes - skip
;
; Return status 2 = call down interrupt chain then return to mouse for more
;		    processing

	push	bp
	stc				; Flag restore all regs
	call	SetRegsFromFrame
	assume	ds:nothing
	pushf				; make the call look like an interrupt
	cli
	inc	[fInMouseCode]
	call	[int_HW_vector]		; make the interrupt return to us
	dec	[fInMouseCode]
	pop	bp
	mov	ds,[bp-6]		; set DS to mousevar segment
	assume	ds:MOUSE

ifndef	V820
CallSetupMemory4	equ	$	; For patching

	call	SetupMemory		; swap mouse code back in
endif	; NOT V820

	push	[bp-4]			; Set continue vector
	pop	word ptr [ContinueVector] ; Interrupts must be disabled here!!
	call	[ContinueVector]	; continue processing

ifndef	V820
CallRestoreMemory4	equ	$

	call	RestoreMemory		; swap mouse back out
endif	; NOT V820


iretMAX2:
	add	sp,6
	PopTheWorld
	assume	ds:nothing
	inc	[fInMouseCode]
	inc	[fMouseBusy]
	cmp	byte ptr [bp-2],0	; Is it interrupt handler?
	jne	IBMDataProcessRoutineRet ; No - skip
	add	sp,2
	pop	bp
	iret

IBMDataProcessRoutineRet:
	add	sp,2
	pop	bp
	retf

HWintStub	endp

;*************************************************************************
; LOW MEM PROCEDURES for INTERRUPT ENTRY STUBS
;*************************************************************************

;-----------------------------------------------------------------------
; SetRegsFromFrame: set register to values in stack frame
;
; input: bp must point to base of stack frame
;	 carry flag = 1 => restore all regs
;	 carry flag = 0 => restore all regs except DS and BP
;
; modifies: all
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

SetRegsFromFrame	proc	near

	mov	ax,ax_reg[bp]
	mov	bx,bx_reg[bp]
	mov	cx,cx_reg[bp]
	mov	dx,dx_reg[bp]
	mov	di,di_reg[bp]
	mov	si,si_reg[bp]
	mov	es,es_reg[bp]
	jnc	@F
	mov	ds,ds_reg[bp]
	mov	bp,bp_reg[bp]

@@:
	ret

SetRegsFromFrame	endp

;-----------------------------------------------------------------------
; SetFrameFromRegs:  save register values to stack frame
;
; input: bp must point to base of stack frame
;
; modifies: all values in stack frame
;-----------------------------------------------------------------------

	assume	cs:MOUSE, ds:nothing, es:nothing, ss:nothing

SetFrameFromRegs	proc	near

	mov	ax_reg[bp],ax
	mov	bx_reg[bp],bx
	mov	cx_reg[bp],cx
	mov	dx_reg[bp],dx
	mov	di_reg[bp],di
	mov	si_reg[bp],si
	mov	ds_reg[bp],ds
	mov	es_reg[bp],es
	ret

SetFrameFromRegs	endp

ifdef	V820
;-----------------------------------------------------------------------;
;									;
; InDosBox:								;
;									;
;       Tests if any instance of windows 3.0 /3.1 is around.		;
; EXIT: ax = 0 if running under ANY version of windows/ mode		;
;	ax = 1 otherwise. (including dos 5.0 task switcher,		;
;	If you want to disallow that also, remove the last check)	;
;-----------------------------------------------------------------------;

InDosBox	proc

;check for win 3.1

	mov     ax,160ah
	int     2fh                     ;check if running under win 3.1.
	or      ax,ax                   
	jz      putupmess		; cx = 3 enhanced, cx = 2 standard

checkfor30Enh:

;check for 3.0 Enhanced mode.

	mov     ax,1600h	          ;check for win386.exe
	int     2fh
	test    al,7fh
	jnz	putupmess

checkforstd30:
;check for 3.0 winoldap

	mov	ax,4680h
	int	2fh
	or	ax,ax			;running under 3.0 derivative ?
	jnz	TAI_OVER		;no.

;rule out DOS 5.0 task switcher. Remove this check for disallowing loading
;inside dos 5.0 task switcher.

;	mov	ax,4b02h		;detect switcher
;	push	bx
;	push	es
;	push	di
;	xor	bx,bx
;	mov	di,bx
;	mov	es,bx
;	int	2fh
;	pop	di
;	pop	es
;	pop	bx
;	or	ax,ax
;	jz	TAI_OVER		;running under DOS 5.0 task switcher
putupmess:
	xor	ax,ax
	jz	SHORT TAI_Exit
TAI_OVER:
	mov	ax,1
TAI_Exit:
	ret
InDosBox	endp

endif	; V820

if	comdrv

SizeOfStubs	equ	$ - Int33Stub

.errnz		(SizeOfStubs - OptimizeSizeOfStubs)
.errnz		SizeOfStubs LT 167	; Make full use of PSP

endif	; comdrv
