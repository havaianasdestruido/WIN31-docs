;***************************************************************************
;*
;* DSUINST.ASM - This module installs Int 23 and Int24 handlers. I need these
;*               so that I can handle ^C, ^Break, and disk errors properly.
;*               (Floppy drive door left open.)
;*
;*  Mike Colee
;*  Copyright (C) Microsoft, 1989
;*  March 15, 1989
;*
;*  Modification History:
;*
;*  3/15/89  MC  Pretty much new. I got peices of this code from the DOS
;*               group so it's had some testing.
;*
;***************************************************************************

;* CMACROS equates for proper memory model, calling convention, ect.

memM = 1
?WIN = 0

?PLM = 0
?TF = 1
?DF = 1
?NODATA = 1

include	cmacros.inc	;* must be version 2.09 or higher

;* Far pointer data structure.

FARVECPTR      STRUC
        off     dw      ?
        sel     dw      ?
FARVECPTR      ENDS

PUBLIC Int24Handler

;* These must appear in setup.h as #defines because these are the error
;* codes that my INT24 handler will return.

ERR_UNKNOWN       EQU 0       ;* Unknown error.
ERR_NOTREADY	  EQU 1       ;* Drive not ready error
ERR_WRITE	  EQU 2       ;* write error on drive ?
ERR_GENERAL       EQU 3       ;* Not a disk error ?

;* The following equates define the constants (error code) return
;* from DOS to our int24 handler.

INT24_WRITE_ERROR     	EQU	10
INT24_NOT_READY 	EQU	2

createSeg _DATA,DATA,WORD,PUBLIC,DATA,DGROUP
createSeg _TEXT,KEYBOARD,BYTE,PUBLIC,CODE

defGrp DGROUP,DATA

externFP <I24HardError>         ; C function name resolved in sudisp.c

sBegin DATA
    assumes DS,DATA

staticB Rows,      0		; Displayed character rows.
staticW	FontPoint, 0		; Heigth of character matrix.

;* Static vars needed to save vectors.

staticB CtlFlag,   0            ; Storage Byte for ^C flag status.

fpInt23   FARVECPTR     <>      ; far pointer for int23 vector stroage.
fpInt24   FARVECPTR     <>      ; far pointer for int24 vector stroage.
fpInt1b   FARVECPTR     <>      ; far pointer for int1b vector stroage.

sEnd   DATA

sBegin KEYBOARD
    assumes CS,KEYBOARD
    assumes SS,DATA
    assumes DS,DATA

;****************************************************************************
;
; fnSetHandlers - set interrupt handlers which are to be trapped by setup
;
; set control-C (int 23H). harderror handlers (int 24H) and ^BREAK (int 1b).
; Also, need to setup the ^C check flag.
;
; ENTRY - NONE
; EXIT	- NOTHING
;
;****************************************************************************

cProc   fnSetHandlers,<FAR, PUBLIC>, <DS,ES,BX>
cBegin	fnSetHandlers

;   First, we need to save all the vectors we are going to change so
;   that when we terminate we can restore them.

    mov  ax,3523h               ; int 21/func 35h al = int number.
    int  21h                    ; call DOS.
    mov  fpInt23.sel,es         ; save the seg.
    mov  fpInt23.off,bx         ; save the offset.

    mov  ax,3524h               ; int 21/func 35h al = int number.
    int  21h                    ; call DOS.
    mov  fpInt24.sel,es         ; save the seg.
    mov  fpInt24.off,bx         ; save the offset.

    mov  ax,351bh               ; int 21/func 35h al = int number.
    int  21h                    ; call DOS.
    mov  fpInt1b.sel,es         ; save the seg.
    mov  fpInt1b.off,bx         ; save the offset.

;   Now, save and set the ^C check flag.

    mov  ax,3300h               ; Int 21h/ func 3300h Get ^C flag status.
    int  21h                    ; Call DOS
    mov  CtlFlag,dl             ; Save flag status.
    mov  ax,3301h               ; Int 21h/ func 3301h Set ^C flag status.
    xor  dl,dl                  ; Set flag to OFF.
    int  21h                    ; Call DOS.
    
;   Now, setup the new handlers.

    push cs	                ; Set DS:DX to the int24 handler
    pop  ds

;   First we do the int 23 ^C handler.
    
    mov  dx,Offset Int23Handler
    mov  ax,2523H	        ; (AH)=DOS function number
			        ; (AL)= interrupt number
    int  21H	                ; Call DOS to update the interrupt vector.

;   Next lets install the int 1b ^Break handler.
    
    mov  dx,Offset Int23Handler
    mov  ax,251bH	        ; (AH)=DOS function number
			        ; (AL)= interrupt number
    int  21H	                ; Call DOS to update the interrupt vector.

;   Finaly lets do the int 24 Hard error handler.
    
    mov  dx,Offset Int24Handler
    mov  ax,2524H	        ; (AH)=DOS function number
			        ; (AL)= interrupt number
    int  21H                    ; Call DOS to update the interrupt vector.

cEnd	fnSetHandlers

;***************************************************************************
;
; fnRestoreHandlers() - This guy restores all the int handlers I took when
;                       setup started. int 23h,24h and 1Bh
;
;***************************************************************************

cProc   fnRestoreHandlers,<FAR, PUBLIC>, <DS,DX,ES>
cBegin	fnRestoreHandlers
        
    push ds
    pop  es
    assumes es,data
    assumes ds,nothing

    lds  dx,es:fpInt23
    mov  ax,2523h               ; Int 21h/ func 25h AL = int number.
    int  21h                    ; Call DOS.

    lds  dx,es:fpInt24          ; Load segment with old vector segment.
    mov  ax,2524h               ; Int 21h/ func 25h AL = int number.
    int  21h                    ; Call DOS.

    lds  dx,es:fpInt1b          ; Load offset with old vector offset.
    mov  ax,251bh               ; Int 21h/ func 25h AL = int number.
    int  21h                    ; Call DOS.

    mov  ax,3301                ; Int 21h/ func 3301h Set ^C flag status.
    mov  dl,es:CtlFlag          ; Reset the flag to it's original value.
    int  21h                    ; Call DOS.

cEnd    fnRestoreHandlers

;***************************************************************************
;
; Int24Handler - This handler receives control when a hardware
;		 fault occurs. I need this guy so I can tell the
;                folks to close the door on their floppy drive.
;                When this happens, a function call is made to
;                I24HardError. This call is resolved in sudisp.c
;
;***************************************************************************

Int24Handler	Proc	far

    sti 		    ; Turn interrupt back on

    push  ds		    ; The int24 must preserve these registers
    push  es
    push  bx
    push  cx
    push  dx
    push  bp
    push  si
    push  di

    mov   bx,DGROUP	            ;Set up DS, ES to our data segment
    mov   ds,bx	                    ;before calling PutError routine
    mov   es,bx

    ; In the following code, we try to set up:
    ;	bx = Error number
    ;	cx = Drive number

    mov     cx,0FFH	             ;Assume invalid logical drive number
    mov     bx,ERR_GENERAL           ;Assume general error
    test    ah,80H	             ;Was this a disk error?
    jnz     DisplayErr	             ;No
    xor     cx,cx
    mov     cl,al	             ;(CX) = logical drive number
    and     di,000FH	             ;Extract last four bits only
    cmp     di,INT24_WRITE_ERROR
    jnz     drv_not_ready
    mov     bx,ERR_WRITE
    jmp     short DisplayErr

drv_not_ready:

    cmp     di,INT24_NOT_READY
    jnz     error_unknown

    mov     ah,59h                ; Prep for dos call get extended err info.
    xor     bx,bx
    int     21h                   ; Get extended error information.
    mov     bx,ax                 ; Put error code in BX for return.
    jmp     short DisplayErr

error_unknown:

    mov     bx,ERR_UNKNOWN

DisplayErr:

    push    bx		    ; error number
    push    cx		    ; drive number
    call    I24HardError    ; Upon return ax= action taken
    add     sp,4	    ; Clear the stack
                            ; AX will contain code for RETRY, or ABORT.
    pop     di
    pop     si
    pop     bp
    pop     dx
    pop     cx
    pop     bx
    pop     es
    pop     ds
    iret

Int24Handler	endp

;
; Int23Handler              This guy is installed so that ^C and ^Break
;                           will not make my pop-up's look stupid.
;

Int23Handler	proc	far

    iret		    ; Do nothing, just return

Int23Handler	endp

;****************************************************************************
;
;fnMyGetc -
;   Here we handle the KBD input via int 16/0 instead of getch runtime
;
;   I need this so that I can properly handle ^C without having a ^C
;   come out on the screen and look ugly.
;
;   Enter - NONE
;   EXIT - (AL) = KEY
;
;****************************************************************************

cProc   fnMyGetc,<FAR, PUBLIC>
cBegin	fnMyGetc

    mov     ah,0            ; func number - char input without echo
    int     16h             ; (AL) = 8-bit input data
    cmp     al,0            ; is key code extended ascii ?
    jz      short extended
    xor     ah,ah           ; not extended, remove scan code.

extended:

cEnd fnMyGetc

;****************************************************************************
;
;fnMyGetc -
;   Here we handle the KBD input via int 16/0 instead of getch runtime
;
;   I need this so that I can properly handle ^C without having a ^C
;   come out on the screen and look ugly.
;
;   Enter - NONE
;   EXIT - (AL) = KEY
;
;****************************************************************************

cProc   fnMyLookc,<FAR, PUBLIC>
cBegin	fnMyLookc

    mov     ah,01           ; func number 1 - keyboard status.
    int     16h             ; (AL) = 8-bit input data
    jz      no_key          ; If no keypress waiting, return.
    call    fnMyGetc        ; else, get the key that was pressed.
    jmp     short mlc_exit

no_key:
    xor     ax,ax            ; Clear AX, i.e. return NULL char

mlc_exit:

cEnd fnMyLookc

;****************************************************************************
;
; void fnFlushKeys(void);
;
; fnFlushKeys -
;   
; Call function to flush and waiting keypresses from the key buffer.
;
;   ENTER - NONE
;   EXIT  - NONE
;
;****************************************************************************

cProc   fnFlushKeys,<FAR, PUBLIC>
cBegin	fnFlushKeys

keep_flushing:
    mov     ah,01                 ; func number 1 - keyboard status.
    int     16h                   ; (AL) = 8-bit input data
    jz      no_key_flush          ; If no keypress waiting, return.
    call    fnMyGetc              ; else, remove the key from the buffer.
    jmp     short keep_flushing   ; otherwise, keep flushing.

no_key_flush:

cEnd fnFlushKeys

sEnd KEYBOARD
END


