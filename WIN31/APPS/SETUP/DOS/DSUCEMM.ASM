;*****************************************************************************
;
; MEMM/CEMM enable code. This code is present so that setup can assure that
; either of the above mentioned LIM drivers is enabled before we exec
; windows to finish the second half of the setup procedure.
;
;*****************************************************************************

memM = 1       ; Medium Model
?WIN = 0       ; No windows prolog / epilog code (std epilog / prolog).
?PLM = 0       ; CPROC calling convention.  NOT Pascal

INCLUDE cmacros.inc     ;* must be version 2.09 or higher

BeginProc macro name
name	proc	near
	endm

EndProc macro	name
name	endp
	endm

;*****************************************************************************
;
emm_hdr 	STRUC
;
	DW		?			;Null segment address
	DW		?			;Null offset address
	DW		?			;Attribute - Char
	DW		?			;Strategy routine entry
	DW		?			;Interrupt routine entry
	DB		'EMMXXXX0'		;Character device name
;
; GENERAL FUNCTIONS ENTRY POINT
; ELIM_Entry is a entry point for executing general MEMM
; functions. (e.g. ON, OFF function).
;
ELIM_Entry_off	dw	?		; general entry point

;
;	       MEMM signature
;
emmsig db	?			; MEMM signature

emm_hdr 	ENDS
;
;*****************************************************************************

sBegin  DATA

MEMMsig         db      'MICROSOFT EXPANDED MEMORY MANAGER 386'
MEMMsiglen      equ     $ - MEMMsig

CEMMsig         db      'COMPAQ EXPANDED MEMORY MANAGER 386'
CEMMsiglen      equ     $ - CEMMsig

EMMDevNameRM    DB      "EMMXXXX0"      ;Character device name

; -------------------------------------------------------
;           DATA SEGMENT DEFINITIONS
; -------------------------------------------------------

StaticD     MEMM_Call,      0		; far call address into EMM driver

sEnd   DATA

sBegin CODE

assumes CS, CODE
assumes DS, DATA

;******************************************************************************
;
; void fnEnableCEMM_MEMM(void);
;
; Function will assure that either MEMM or CEMM is enabled, if either of
; of these are present.
;
; ENTRY: None
;
; EXIT: None.
;
; USES: All except DS,ES,SI,DI
;
;******************************************************************************
cProc   fnEnableCEMM_MEMM <PUBLIC,FAR>, <ES, DS, SI, DI>
cBegin  fnEnableCEMM_MEMM
        
        ; Assure ES == DS.
        ;
        push  ds
        pop   es
        ;
        call  Check_For_EMM_Driver      ; First see if we have EMS ?
        jc    No_MEMM_Present           ; If no, no reason to continue.
        call  MEMM_Inst_chk             ; Now see if we have MEMM/CEMM ?
        jc    No_MEMM_Present           ; If no, no reason to continue.

	mov   ax,0100h			; AX=0100h == turn MEMM/CEMM ON.
	call  [MEMM_Call]

No_MEMM_Present:

cEnd    fnEnableCEMM_MEMM

;******************************************************************************
;
;   Check_For_EMM_Driver
;
;       See if an EMM driver is around
;
;       ENTRY:
;           None
;
;       EXIT:
;           Carry Set
;               No EMM driver around
;           Carry Clear
;               EMM driver is around
;
;	USES: AX,CX,SI,DI,FLAGS
;
;******************************************************************************

	assume	ds:NOTHING,es:NOTHING

BeginProc Check_For_EMM_Driver

	push	ds
	push	es

; Note, DS:SI & ES:DI used to be swapped, but on at least one system where
; Int 67h pointed to F000 and there was not ram or rom at F000:000A (rom
; started at F0000:8000), bus noise made the compare work when it shouldn't
; have.  Swapping ES:DI / DS:SI corrected this.

        xor     ax,ax
	mov	es,ax
	mov	ax,word ptr es:[(67h * 4)+2]	; get segment pointed to by int 67
	mov	es,ax
	mov	di,000Ah			; Offset of device name
	mov	si,dataOFFSET EMMDevNameRM
        mov     cx,8
        cld
        repe    cmpsb
        jne     short NoEMM_Seen
        clc

EMMTstDone:
	pop	es
	pop	ds
        ret

NoEMM_Seen:
        stc
        jmp     short EMMTstDone

EndProc Check_For_EMM_Driver

;******************************************************************************
;
;       MEMM_Inst_chk - Check to see if MEMM/CEMM is already installed
;
;       ENTRY:
;           Know there is an EMM driver so INT 67 vector points to something
;
;       EXIT:
;           Carry set
;             No MEMM/CEMM driver
;           Carry Clear
;               [entry_seg] = segment of driver header
;               [entry_off] = offset of status routine in MEMM
;
;	USES: AX,CX,SI,DI,FLAGS
;
;******************************************************************************

	assume	ds:NOTHING
        assumes es,DATA

BeginProc MEMM_Inst_chk

	push	ds
	push	es

        xor     ax,ax
        mov     ds,ax
        mov     ax,word ptr ds:[(67h * 4)+2]   ; get segment pointed to by int 67
        mov     ds,ax
        mov     si,emmsig
        cld                             ; strings foward
        mov     di,dataOFFSET MEMMsig
        mov     cx,MEMMsiglen
        cld
        repe    cmpsb                   ; q: is the MEMM signature out there?
        je      short found_sig         ; y: return one
        mov     si,emmsig
        mov     di,dataOFFSET CEMMsig
        mov     cx,CEMMsiglen
        cld
        repe    cmpsb                   ; q: is the CEMM signature out there?
        jne     short Not_Found         ; n: done, not found

found_sig:
	xor	si,si
	mov	word ptr [MEMM_Call+2],ds	; save segment for far call
	mov	cx,ds:[si.ELIM_Entry_off]
	mov	word ptr [MEMM_Call],cx	        ; Offset for far call

        clc

MEMM_Inst_Done:
	pop	es
	pop	ds
        ret

Not_Found:
        stc
        jmp     short MEMM_Inst_Done

EndProc MEMM_Inst_chk

sEnd     CODE

end 
