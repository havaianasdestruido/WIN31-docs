	page	,132
;---------------------------Module-Header-------------------------------;
; Module Name: MATH32.ASM
;
; Contains FIXED and FRAC point math routines. This routines works for both
; OS/2 1.2 and 2.0 with a 386 CPU.
;
; Created:  Wed 06-Dec-1989 19:28:30
; Author: Jean-Francois Peyroux [jeanp]
;   Port from the gre math routines
;
; Copyright (c) 1989  Microsoft Corporation
;-----------------------------------------------------------------------;

	.386


ifdef   WINDOWS
  SEG_TEXT_NAME equ _TEXT_T2
  SEG_DATA_NAME equ _DATA_T2
  CLASS_DATA    equ 'FAR_DATA'
else
  SEG_TEXT_NAME equ _TEXT
  SEG_DATA_NAME equ _DATA
  CLASS_DATA    equ 'DATA'
endif

save_regs   = 0
GEN         = 1
NO_GEN      = 0

ifdef	M_I386

_TEXT32 SEGMENT USE32 PUBLIC 'CODE'
_TEXT32 ENDS

Param_0 equ dword ptr [esp + 4 * (0 + 1) + save_regs * 4]
Param_1 equ dword ptr [esp + 4 * (1 + 1) + save_regs * 4]
Param_2 equ dword ptr [esp + 4 * (2 + 1) + save_regs * 4]

Prolog  macro   ProcName,ext,cParams

        public  ProcName

ProcName proc

	endm

Epilog  macro   ProcName,ext,cParams
        ret     (cParams * 4)

ProcName endp

	endm

save    macro   reg
        push    reg
	endm

restore macro   reg
        pop     reg
	endm

else

SEG_TEXT_NAME   SEGMENT USE16 PUBLIC 'CODE'
SEG_TEXT_NAME   ENDS

Prolog  macro   ProcName,ext,cParams

nCurProcParams  = cParams

        public  ProcName&ext

math_proc ProcName&ext
if      cParams
        push    bp
        mov     bp, sp
endif

	endm

Epilog  macro   ProcName,ext,cParams,nogen
if      nogen
	mov	edx, eax
        shr     edx, 16
endif
if      cParams
        pop     bp
endif
if      nogen
        ret     (cParams * 4)
endif

ProcName&ext endp

        endm

save    macro   reg
	endm

restore macro   reg
	endm

endif

ifdef memL

Param_0 equ dword ptr [bp + 6 + 4 * (nCurProcParams - 1)]
Param_1 equ dword ptr [bp + 6 + 4 * (nCurProcParams - 2)]
Param_2 equ dword ptr [bp + 6 + 4 * (nCurProcParams - 3)]

math_proc   macro   ProcName
            ProcName proc far
            endm

else

Param_0 equ dword ptr [bp + 4 + 4 * (nCurProcParams - 1)]
Param_1 equ dword ptr [bp + 4 + 4 * (nCurProcParams - 2)]
Param_2 equ dword ptr [bp + 4 + 4 * (nCurProcParams - 3)]

math_proc   macro   ProcName
            ProcName proc
            endm

endif

;-------------------------------Macro-----------------------------------;
;                                                                       ;
;   r32_to_r16 <reg1>,<reg2>,<exreg3>                                   ;
;                                                                       ;
;   Loads the content of a 32-bit register, exreg3, into two 16-bit     ;
;   registers.                                                          ;
;               exreg3 => reg2:reg3                                     ;
;                                                                       ;
;   reg1,reg2:                                                          ;
;       one of the 16-bit registers--ax,bx,cx,dx,si,di,bp,cs,ds,es,ss   ;
;                                                                       ;
;   exreg3:                                                             ;
;       one of the 32-bit registers--eax,ebx,ecx,edx,esi,edi,esp,ebp    ;
;                                                                       ;
;   Returns:                                                            ;
;       none                                                            ;
;                                                                       ;
;   Error:                                                              ;
;       error logged if invalid register size                           ;
;                                                                       ;
;   Registers destroyed:                                                ;
;       none                                                            ;
;                                                                       ;
;   History:                                                            ;
;    Fri 29-Sep-1989 12:40:07   -by-    Viroon Touranachun [viroont]    ;
;   Wrote it                                                            ;
;                                                                       ;
;-----------------------------------------------------------------------;

r32_to_r16  macro   reg1,reg2,exreg3

        push    exreg3
        pop     reg2
        pop     reg1

	endm

ifdef	M_I386
_TEXT32 SEGMENT USE32 PUBLIC 'CODE'

        assume cs:FLAT

else
SEG_TEXT_NAME SEGMENT USE16 PUBLIC 'CODE'

        assume cs:SEG_TEXT_NAME

endif
        assume ds:nothing

;---------------------------Public-Routine------------------------------;
; FixMul								;
;									;
; Multiplies two 32 bit fixed point numbers.  FIXED is a signed 32 bit	;
; number with 16 bits of integer and 16 bits of fraction.		;
;									;
; Entry:								;
;	FIXED x 							;
;	FIXED y 							;
; Returns:								;
;	EAX = FIXED x*y 						;
; Registers destroyed:							;
;	EDX								;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

save_regs = 2

Prolog  FixMul,32,2

	mov	eax, Param_0
	imul	Param_1     ; edx:eax 32.32 value
        add     eax, 08000h ; Add 0.5 / 0ffffh for rounding
        adc     edx, 0

;       shrd    eax, edx, 16  ; lose the lowest/highest precision bits
        mov     ax, dx
        rol     eax, 16

Epilog  FixMul,32,2,GEN


;---------------------------Public-Routine------------------------------;
; FixMulDiv                                                             ;
;									;
; Multiplies two 32 bit fixed point numbers.  FIXED is a signed 32 bit	;
; number with 16 bits of integer and 16 bits of fraction.		;
;									;
; Entry:								;
;	FIXED x 							;
;	FIXED y 							;
;       FIXED z                                                         ;
; Returns:								;
;	EAX = FIXED x*y 						;
; Registers destroyed:							;
;       EDX,ECX,EBX                                                     ;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

save_regs = 0

Prolog  FixMulDiv,32,3

        mov     ecx, Param_2                ;Param_2
        mov     eax, Param_1                ;Param_1

        imul    Param_0

        save    ebx
        push    esi
        mov     ebx, edx
        sar     ebx, 31                     ;N = N >=0 ? N : -N
        xor     edx, ebx
        xor     eax, ebx
        sub     eax, ebx                    ;EDI == -1 if negative
        sbb     edx, ebx

        mov     esi, ecx                    ;ECX=Denum
        sar     esi, 31                     ;D = D >=0 ? D : -D
        xor     ecx, esi
        sub     ecx, esi                    ;ECX=Denum
        xor     esi, ebx                    ;ESI == -1 if N/D < 0

        div     ecx                         ;result in eax

        xor     eax, esi                    ;Neg the result if necessary
        sub     eax, esi

        pop     esi
        restore ebx

Epilog  FixMulDiv,32,3,GEN

;---------------------------Public-Routine------------------------------;
; FixDiv								;
;									;
; Divides two 32 bit fixed point numbers.  FIXED is a signed 32 bit	;
; number with 16 bits of integer and 16 bits of fraction.		;
;									;
; Entry:								;
;	FIXED x 							;
;	FIXED y 							;
; Returns:								;
;	EAX = FIXED x/y 						;
; Registers destroyed:							;
;       EDX,ECX,EBX                                                     ;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

save_regs = 2

Prolog  FixDiv,32,2

        mov     ecx, Param_1                ;Param_1
        mov     eax, Param_0                ;Param_0

        cdq                                 ;Propate the sign
        shld    edx,eax,16                  ;EDX:EAX==N, ECX==Denum
        shl     eax,16

FixDiv_1 label near
        save    ebx
        push    esi
        mov     ebx, edx
        sar     ebx, 31                     ;N = N >=0 ? N : -N
        xor     edx, ebx
        xor     eax, ebx
        sub     eax, ebx                    ;EDI == -1 if negative
        sbb     edx, ebx

        mov     esi, ecx                    ;ECX=Denum
        sar     esi, 31                     ;D = D >=0 ? D : -D
        xor     ecx, esi
        sub     ecx, esi                    ;ECX=Denum
        xor     esi, ebx                    ;ESI == -1 if N/D < 0

        mov     ebx, ecx                    ;Round the div N/D
        sar     ebx, 1                      ;D/2
        add     eax, ebx                    ;(N + D/2)
        adc     edx, 0
        div     ecx                         ;result in eax

        xor     eax, esi                    ;Neg the result if necessary
        sub     eax, esi

        pop     esi
        restore ebx

Epilog  FixDiv,32,2,GEN

;---------------------------Public-Routine------------------------------;
; FracDiv								;
;									;
; Divides two 32 bit fixed point numbers.  FRAC is a signed 32 bit	;
; number with 2 bits of integer and 30 bits of fraction.		;
;									;
; Entry:								;
;	FRAC x								;
;	FRAC y								;
; Returns:								;
;	EAX = FRAC x/y							;
; Registers destroyed:							;
;       EDX,ECX                                                         ;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

save_regs = 0

Prolog  FracDiv,32,2

        mov     ecx, Param_1                ;Param_1
        mov     eax, Param_0                ;Param_0

        cdq                                 ;Propate the sign
        shld    edx, eax, 30                ;EDX:EAX==N, ECX==Denum
        shl     eax, 30
        jmp     short FixDiv_1              ;Doit

Epilog  FracDiv,32,2,NO_GEN

;---------------------------Public-Routine------------------------------;
; FracMul								;
;									;
; Multiplies two 32 bit frac point numbers.  FRAC is a signed 32 bit	;
; number with 2 bits of integer and 30 bits of fraction.		;
;									;
; Entry:								;
;	FRAC x								;
;	FRAC y								;
; Returns:								;
;	EAX = FRAC x*y							;
; Registers destroyed:							;
;	EDX								;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

save_regs = 0

Prolog  FracMul,32,2                       ;2.30 frac number

	mov	eax, Param_0
        imul    Param_1                     ;2.[30-2].30
        add     eax, 020000000h             ;Add for rounding
        adc     edx, 0

        shrd    eax, edx, 30                ;blank to the right place

Epilog  FracMul,32,2,GEN


ifdef   LONG_26DOT6

;
; This needs to be re-worked along to the Frac stuff, shr, jmp FixDiv_1
;

        .errnz  1

;---------------------------Public-Routine------------------------------;
; Mul26Dot6                                                             ;
;									;
; Multiplies two 32 bit fixed point numbers.  F26Dot6 is a signed 32 bit  ;
; number with 16 bits of integer and 16 bits of fraction.		;
;									;
; Entry:								;
;       F26Dot6 x                                                         ;
;       F26Dot6 y                                                         ;
; Returns:								;
;       EAX = F26Dot6 x*y                                                 ;
; Registers destroyed:							;
;	EDX								;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

save_regs = 0

Prolog  Mul26Dot6,2

	mov	eax, Param_0
        imul    Param_1     ; 2.[26-6].30
        add     eax, 020h   ; Add for rounding
	adc	edx, 0

        shr     eax, 6      ; blank to the right place
        shl     edx, 26
	or	eax, edx

Epilog  Mul26Dot6,2,GEN


;---------------------------Public-Routine------------------------------;
; Div26Dot6                                                            ;
;									;
; Divides two 32 bit fixed point numbers.  F26Dot6 is a signed 32 bit   ;
; number with 16 bits of integer and 16 bits of fraction.		;
;									;
; Entry:								;
;       F26Dot6 x                                                       ;
;       F26Dot6 y                                                       ;
; Returns:								;
;       EAX = F26Dot6 x/y                                               ;
; Registers destroyed:							;
;       EDX,ECX                                                         ;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Wrote it.								;
;-----------------------------------------------------------------------;

save_regs = 2

Prolog  Div26Dot6,2

        save    ebx
        push    esi

        mov     eax, Param_0
        cdq                                 ;N = N >=0 ? N : -N
        xor     eax, edx
        sub     eax, edx                    ;EDX == -1 if negative

        mov     ebx, Param_1                ;
        mov     esi, ebx                    ;EBX=ECX=Param1
        sar     esi, 31                     ;D = D >=0 ? D : -D
        xor     ebx, esi
        sub     ebx, esi                    ;EBCX=Param1
        xor     esi, edx                    ;ESI == -1 if N/D < 0

        mov     edx, eax                    ;Makes it a 32.32
        sar     edx, 26
        shl     eax, 6                      ;EDX:EAX==|N|, EBX==Param1

        mov     ecx, ebx                    ;Round the div N/D
        sar     ecx, 1                      ;D/2
        add     eax, ecx                    ;(N + D/2)
        adc     edx, 0
        div     ebx                         ;result in eax

        xor     eax, esi                    ;Neg the result if necessary
        sub     eax, esi

        pop     esi
        restore ebx
Epilog  Div26Dot6,2,GEN

endif

save_regs = 0

;---------------------------Public-Routine------------------------------;
; ulNormalize_386
;
; Normalizes a ULONG so that the highest order bit is 1.  Returns the
; number of shifts done.  Also returns ZF=1 if the ULONG was zero.
;
; Entry:
;	EAX = ULONG
; Returns:
;	EAX = normalized ULONG
;	CX    = shift count
;	ZF    = 1 if the ULONG is zero, 0 otherwise
; Registers Destroyed:
;	none
; History:
;  Mon 02-Oct-1989 09:40:18  -by-  Viroon Touranachun [viroont]
; Modify the old ulNormalize for 80386 architecture
;  Mon 25-Jan-1988 22:07:03  -by-  Charles Whitmer [chuckwh]
; Wrote it.
;-----------------------------------------------------------------------;

ulNormalize_386 macro

        xor     cx,cx
        or      eax,eax
	jz	short ulNormalize_386_exit
        bsr     ecx,eax                     ; scan for the first 1 bit
        neg     cl
        add     cl,31                       ; offset from the MSB
        shl     eax,cl                      ; shift until the highest bit is 1
        or      eax,eax                     ; set the zero flag properly
ulNormalize_386_exit:

        endm

;---------------------------Public-Routine------------------------------;
; FracSqrt                                                              ;
;									;
; Computes the Frac square root of a Frac using Newton's method.        ;
;									;
; This routine will occasionally give a different result from		;
; the old_square_root routine.	This is caused by a very small lack of	;
; precission.  For instance, the square root of 1.0001h is approximately;
; 1.00007FFh.  This routine calculates it to be 1.0000800.  Hence when	;
; we round it off and put it in a fixed point we get 1.0001 instead	;
; of 1.0000.								;
;									;
; When firewalls are set this routine is called by another routine	;
; which borrows this routine's name.                                    ;
;									;
; Returns:								;
;	EAX = square root of input					;
; Error Returns:							;
;	OF = 1, DX:AX = 0	if input is negative			;
; Registers Destroyed:							;
;       EDX,ECX,EBX                                                     ;
; Calls:								;
;     big_fix_square_root_386						;
; History:								;
;  Wed 06-Dec-1989 -by-  Jean-Francois Peyroux [jeanp]			;
; Change it to fit the t2 rasterizer                                    ;
; History:                                                              ;
;  Mon 02-Oct-1989 08:34:03 -by-  Viroon Touranachun [viroont]          ;
; Modify the old square_root with the 80386's 32-bit operations         ;
;                                                                       ;
;  Tue 02-Aug-1988 12:50:30 -by-  Lee A. Newberg [leen]                 ;
; Wrote it.                                                             ;
;-----------------------------------------------------------------------;

save_regs = 0

Prolog  FracSqrt,32,1

        mov     eax, Param_0            ; makes a Frac a fixed

        save    ebx
	push	esi
	push	edi

        ulNormalize_386
        jz      short square_root_386_exit

	shr	cx,1
	jc	short even_shifts
	dec	cx
	shr	eax,1

even_shifts:
	shr	eax,1

; At this point, 16-bit operations will be more efficient
; Let SI:DI = DX:AX = EAX = the normalized square

	r32_to_r16  si,di,eax	; SI:DI = the input
        mov     dx,si           ; DX:AX = the input,too

; First find the square root of the *integer* DX:AX.
; We will use Newton's method.

; Zeroth guess is 8000

	mov	bx,dx
	add	bh,40h

; SI:DI = the normalized square
; BX = first guess = ((square / zeroth_guess) + zeroth_guess) / 2

; second_guess = ((square / first_guess) + first_guess) / 2

	div	bx
	add	bx,ax
	rcr	bx,1

; SI:DI = the normalized square
; BX = second guess
; third_guess = ((square / second_guess) + second_guess) / 2

	mov	ax,di
	mov	dx,si
	div	bx
	add	bx,ax
	rcr	bx,1

; SI:DI = the normalized square
; BX = third guess.  Now we'll go for some more precision.
; That is, we'll remember that we're working with fixed point
; numbers rather than integers. So we will divide EAX*1000h instead.
; From this point on, we'd better use 32-bit operations

        movzx   edx,si
        mov     ax,di
        shl     eax,16
        movzx   ebx,bx
        div     ebx             ; EAX=Quotient

; Now average BX:0000 and EAX

        shl     ebx,16          ; EBX=BX:0000
        add     eax,ebx
        rcr     eax,1           ; EAX=(EAX+BX:0000)/2

; We have to unnormalize the result.
; In unnormalizing it, we will shift it back by 1 (half the number of bits
; in the integer of a fract.)

        inc     cl
        shr     eax,cl
        adc     eax,0           ; ceiling it

square_root_386_exit:
	pop	edi
        pop     esi
        restore ebx

Epilog  FracSqrt,32,1,GEN

ifdef	M_I386
_TEXT32 ENDS
else
SEG_TEXT_NAME ENDS
endif

	END
