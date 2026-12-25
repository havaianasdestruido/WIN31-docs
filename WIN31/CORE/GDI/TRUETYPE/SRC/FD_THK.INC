;------------------------------Module-Header--------------------------------;
; Module Name: FD_THK.INC
;
; Thunks generation macro package.
;
; Created: Monday Oct 30, 1989
; Author: Jean-Francois Peyroux [jeanp]
;
; Copyright (c) 1985, 1986, 1987, 1988, 1989 Microsoft Corporation
;
; History:
;
;       Monday Oct 30, 1989 19:23:00    -by-    Jean-Francois Peyroux [jeanp]
; Wrote it.
;
;---------------------------------------------------------------------------;

;---------------------------------------------------------------------------;
; Sample:
;
;include fd_thk.inc
;
;_TEXT   SEGMENT  USE32
;
;        assume  cs: FLAT
;
;	 Thunk32 FdOpenFontContext,<ArgLong,ArgLong>,0	; functions with 2
;	 Thunk32 FdSetFontContext,<ArgLong,ArgPtr>,0	; long+ptr, extrn func
;
;_TEXT   ENDS
;
;RING2CODE SEGMENT  USE16
;
;        assume  cs: RING2CODE
;
;        Thunk16 FdOpenFontContext,<ArgLong,ArgLong>    ; repeat the stuff
;        Thunk16 FdSetFontContext,<ArgLong,ArgPtr>      ; for the 16 bit seg
;
;RING2CODE ENDS
;
; For now 3 types of parameters are reconized, long, short and pointers.
; To add a new type of parameter like a pointer to a structure with pointers
; inside, the only thing to do is to add a new macro "ArgMyParam" and then
; use it in the same way as ArgPtr, ArgLong or ArgShort.
;
;---------------------------------------------------------------------------;


_TEXT32 SEGMENT WORD USE32 PUBLIC 'CODE'
_TEXT32 ENDS

RING2CODE  SEGMENT WORD USE16 PUBLIC 'CODE'
RING2CODE  ENDS

_DATA SEGMENT DWORD USE32 PUBLIC 'DATA'
_DATA ENDS

;--------------------------------- Macro -----------------------------------;
;
; ArgPtr
;
; Stack reconstruction routine for Thunks
;
; This macro take a 16:16 pointer argument in the caller stack and push
; it as a 0:32 into a new stack at the ESP current position
;
; Entry:
;       SS:EBP     Point to the callers pointer param
;       Pos        Position of the arg in the caller Statck Frame
;
; Returns:
;       none
;
; Registers Destroyed:
;       EAX
;
; History:
;       Monday Oct 30, 1989 19:23:00    -by-    Jean-Francois Peyroux [jeanp]
; Wrote it.
;---------------------------------------------------------------------------;

LENGTH_ArgPtr=4

ArgPtr	macro	Pos

        mov     eax, dword ptr [ebp+Pos]    ; get the arg
        ror     eax,16
        shr     ax,3
        rol     eax,16
	push	eax

endm

;--------------------------------- Macro -----------------------------------;
;
; ArgLong
;
; Stack reconstruction routine for Thunks
;
; This macro take a 32 bit argument in the caller stack and push
; it in the new stack at the current ESP position
;
; Entry:
;       SS:EBP     Point to the callers 32 bits param
;       Pos        Position of the arg in the caller Statck Frame
;
; Returns:
;       none
;
; Registers Destroyed:
;       EAX
;
; History:
;       Monday Oct 30, 1989 19:23:00    -by-    Jean-Francois Peyroux [jeanp]
; Wrote it.
;---------------------------------------------------------------------------;

LENGTH_ArgLong=4

ArgLong macro	Pos

        push    dword ptr [ebp+Pos]         ; push the long arg

	endm


;--------------------------------- Macro -----------------------------------;
;
; ArgShort
;
; Stack reconstruction routine for Thunks
;
; This macro take a 16 bit argument in the caller stack and push
; it in the new stack at the current ESP position
;
; Entry:
;       SS:EBP     Point to the callers 32 bits param
;       Pos        Position of the arg in the caller Statck Frame
;
; Returns:
;       none
;
; Registers Destroyed:
;       EAX
;
; History:
;       Fri 03-Oct-1989 15:36:55 -by-   Darren Vengroff [DarrenV]
; Modified ArgLong.
;---------------------------------------------------------------------------;

LENGTH_ArgShort=2

ArgShort macro	Pos

	movzx	eax, word ptr [ebp+Pos]	; make it a dword
	push	eax			; push the short arg

	endm


;--------------------------------- Macro -----------------------------------;
;
; BuildFlatStack
;
; Construction of a new stack for the flat model
;
; A new SS:ESP is compuleted for the flat segmented model using the CRMA
; algo. A new stack frame is prepared for transforming the old stack parameters
; from the 16:16 world into a new stack set of parmaters for the flat model.
; On exit SS:EBP point to the old stack frame.
;
; On the top of the new stack frame is the 16:16 caller ss:esp
;
;
;           ;----------------;
;           ;                ;
;           ;  Caller stack  ;
;           ;     params     ;
;           ;                ;
;           ;----------------;  <-- EBP
;           ;   Ret Address  ;
;           ;----------------;
;           ;   Saved Regs   ;
;           ;================;
;           ; Caller  SS:ESP ;
;           ;----------------;
;           ;                ;
;           ;   New Stack    ;  (Not Filled here)
;           ;     params     ;
;           ;                ;
;           ;----------------;  <-- New ESP
;
; Entry:
;       SS:ESP     16:16 callers Stack
;
; Returns:
;       SS:ESP     0:32 new stack frame
;       SS:EBP     0:32 bottom of the caller stack frame
;
; Registers Destroyed:
;       EAX,EBX,ECX,EDX,ESP,SS
;
; History:
;       Monday Oct 30, 1989 19:23:00    -by-    Jean-Francois Peyroux [jeanp]
; Wrote it.
;---------------------------------------------------------------------------;

BuildFlatStack macro

; Push the regs to save

        mov     edx, esp                    ; Save the caller
        mov     cx, ss                      ; stack frame

; Construct a new stack pointer

        mov     eax,ecx                     ; only ax part relevent
	shr	ax,3
	ror	eax,16
        mov     ax,sp
        mov     ebx,eax
        and     ebx, 2                      ; dword align the stack
        sub     eax, ebx

        push    seg FLAT:_DATA              ; Push special thunk selector
        push    eax

        lss     esp,[esp]                   ;SS:ESP New stack frame

        push    ecx                         ;Save the caller
        push    edx                         ;Push HIWORD(ecx) for alignment

; Set

        mov     ebp, esp                    ; make ebp point to the frame
        add     ebp, ebx                    ; Dword alignment stack
        add     ebp, 16                     ; skip the stack frame
                                            ; Ret+SS+2+ESP+bp+ds
endm


;--------------------------------- Macro -----------------------------------;
;
; Thunk32
;
; 32 bit code part of a thunk
;
; The 32 bit part of the thunk, create a new stack frame then copies the
; parameters from the original caller stack frame to the new stack frame
; making required adjustments on pointer (16:16 -> 0:32) and other.
;
; It then call the 32 bit code part of a thunk.
;
; Cf desgin workbook
;
; Entry:
;       Function   Function to call.
;       ArgsList   List of args for this function
;	loc_def    Set to 1 if the function is defined in the thunk source
;
; Returns:
;       none
;
; Registers Destroyed:
;       none
;
; History:
;       Monday Oct 30, 1989 19:23:00    -by-    Jean-Francois Peyroux [jeanp]
; Wrote it.
;---------------------------------------------------------------------------;

Thunk32 macro Function,ArgsList,loc_def

ife loc_def

EXTRN	&Function&32:near

endif

&Function&_T:

; Get a 0:32 stack

; Compute the caller stack Frame

        BuildFlatStack                      ; [esp] originel ss:esp

        &Function&Frame = 0                 ; Compute the caller stack space

        IRP     NbArgs,<ArgsList>

        &Function&Frame = &Function&Frame+LENGTH_&&NbArgs

        endm

        ArgLen_&Function& = &Function&Frame

; Push the arguments from the caller stack to the new stack


	IRP	ArgPush,<ArgsList>	    ; Push each arg

        &Function&Frame = &Function&Frame-LENGTH_&&ArgPush

        ArgPush  &Function&Frame

	endm

        call    &Function&32

        lss     esp, [esp]                  ; retreive the old stack value

        mov     edx, eax                    ; result EAX -> DX:AX
        rol     edx, 16

        jmp     far ptr RING2CODE:&Function&_R

endm

;--------------------------------- Macro -----------------------------------;
;
; Thunk16
;
; 16 bit code part of a thunk
;
; Cf desgin workbook for more explaination
;
; Entry:
;       Function   Function to call.
;       ArgsList   List of args for this function
;	loc_def    Set to 1 if the function is defined in the thunk source
;
; Returns:
;       none
;
; Registers Destroyed:
;       EAX,EBX,ECX,EDX
;
; History:
;       Monday Oct 30, 1989 19:23:00    -by-    Jean-Francois Peyroux [jeanp]
; Wrote it.
;---------------------------------------------------------------------------;

Thunk16 macro Function,ArgsList,loc_def

        public  Function

Function      proc    far

        push    bp
        push    ds

        mov     ax, seg FLAT:_DATA
        mov     ds, ax
        mov     es, ax

; call the 32 seg thunk part

        jmp     far ptr FLAT:&Function&_T
&Function&_R:

; restore the saved registers

        pop     ds
        pop     bp

	ret	ArgLen_&Function&
Function  endp


endm
