PAGE 58,132
;******************************************************************************
TITLE BHDOSDEV -- DOS Device Driver for BiosHook VxD
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989, 1990
;
;   Title:	BHDOSDEV -- DOS Device Driver for BiosHook VxD
;
;   Version:	1.00
;
;   Date:	14-Aug-1990
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   14-Aug-1990 RAL Original -- Take from FastDisk device driver.  Skeleton
;		    taken from MSDOS encyclopedia, Ray Duncan's device driver
;		    template
;
;==============================================================================

	.386

	INCLUDE Int2FAPI.Inc
	INCLUDE BHREF.INC


_TEXT	segment use16 byte public 'CODE'

        assume  cs:_TEXT,ds:_TEXT,es:NOTHING

        org     0

cr      equ     0dh             ; ASCII carriage return
lf      equ     0ah             ; ASCII linefeed
eom     equ     '$'             ; end-of-message signal


Header:                         ; device driver header
        dd      -1              ; link to next device driver
	dw	8000h		; device attribute word
        dw      Strat           ; "Strategy" routine entry point
        dw      Intr            ; "Interrupt" routine entry point
	db	'RALFLIPE'	; logical device name


RHPtr   dd      ?               ; pointer to request header, passed
                                ; by MS-DOS kernel to Strategy routine


Strat   proc    far             ; device driver Strategy routine,
                                ; called by MS-DOS kernel with
                                ; ES:BX = address of request header

                                ; save pointer to request header
	mov	word ptr cs:[RHPtr],bx
        mov     word ptr cs:[RHPtr+2],es

        ret                     ; back to MS-DOS kernel

Strat   endp

;------------------------------------------------------------------------------

; Command-code routines are called by the Interrupt routine
; via the dispatch table with ES:DI pointing to the request
; header. Each routine should return AX = 00H if function was
; completed successfully or AX = 8000H + error code if
; function failed.

Intr    proc   far              ; device driver Interrupt routine,
                                ; called by MS-DOS kernel immediately
                                ; after call to Strategy routine
	int 1
        push    ax              ; save general registers
        push    ds
        push    es
        push    di

        push    cs              ; make local data addressable
        pop     ds              ; by setting DS = CS

        les     di,[RHPtr]      ; let ES:DI = request header

	cmp	byte ptr es:[di+2], 0	; Q: Is this the init command?
	jne	Error			;    N: Error
	call	Init
	jmp	short Intr2

Error:	mov	ax,8003h	; error bit + "Unknown Command" code

Intr2:	or	ax,0100h	; merge Done bit into status
	mov	es:[di+3],ax	; store status into request header

	pop	di		; restore general registers
        pop     es
        pop     ds
        pop     ax
        ret                     ; return to MS-DOS kernel

Intr ENDP


;******************************************************************************

BiosHook_SIS	Win386_Startup_Info_Struc<>

DevNameStr	db	64 dup (?)
Orig2FVector	dd	?


;------------------------------------------------------------------------------

;******************************************************************************
;
;   Int_2F_Hook
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

Int_2F_Hook PROC NEAR

	cmp	ax,1605h			; Q: Win386 initialization?
	je	W386_Install			;    Y: Load us
	jmp	cs:[Orig2FVector]		;   N: Reflect to next handler

W386_Install:
	pushf
	call	cs:[Orig2FVector]
	mov	word ptr cs:[BiosHook_SIS.SIS_Next_Ptr],bx
	mov	word ptr cs:[BiosHook_SIS.SIS_Next_Ptr+2],es
	push	cs
	pop	es
	mov	bx, offset BiosHook_SIS

;
;   NOTE: This Iret is used if the original Int 2Fh vector was 0 to prevent
;	  jumping to 0.
;
I2F_Bogus_Chain LABEL NEAR
	iret

Int_2F_Hook ENDP


;==============================================================================
;  The resident size of this table can grow or shrink depending upon the
;  configuration, so it must be last.
;==============================================================================

BiosHook_Ref_Data LABEL BYTE
Last_Int_Hook	db	1Ch			; Last int # hooked

	.ERRNZ $-BiosHook_Ref_Data-BH_Int_Hooks
	db	Jmp_Inst , ?, ?, ?, ?		; 00
	db	Jmp_Inst , ?, ?, ?, ?		; 01
	db	Jmp_Inst , ?, ?, ?, ?		; 02
	db	Jmp_Inst , ?, ?, ?, ?		; 03
	db	Jmp_Inst , ?, ?, ?, ?		; 04
	db	Jmp_Inst , ?, ?, ?, ?		; 05
	db	Jmp_Inst , ?, ?, ?, ?		; 06
	db	Jmp_Inst , ?, ?, ?, ?		; 07
	db	Jmp_Inst , ?, ?, ?, ?		; 08
	db	Jmp_Inst , ?, ?, ?, ?		; 09
	db	Jmp_Inst , ?, ?, ?, ?		; 0A
	db	Jmp_Inst , ?, ?, ?, ?		; 0B
	db	Jmp_Inst , ?, ?, ?, ?		; 0C
	db	Jmp_Inst , ?, ?, ?, ?		; 0D
	db	Jmp_Inst , ?, ?, ?, ?		; 0E
	db	Jmp_Inst , ?, ?, ?, ?		; 0F
	db	Jmp_Inst , ?, ?, ?, ?		; 10
	db	Jmp_Inst , ?, ?, ?, ?		; 11
	db	Jmp_Inst , ?, ?, ?, ?		; 12
	db	Jmp_Inst , ?, ?, ?, ?		; 13
	db	Jmp_Inst , ?, ?, ?, ?		; 14
	db	Jmp_Inst , ?, ?, ?, ?		; 15
	db	Jmp_Inst , ?, ?, ?, ?		; 16
	db	Jmp_Inst , ?, ?, ?, ?		; 17
	db	Jmp_Inst , ?, ?, ?, ?		; 18
	db	Jmp_Inst , ?, ?, ?, ?		; 19
	db	Jmp_Inst , ?, ?, ?, ?		; 1A
	db	Jmp_Inst , ?, ?, ?, ?		; 1B
	db	Jmp_Inst , ?, ?, ?, ?		; 1C
	db	DONT_HOOK, ?, ?, ?, ?		; 1D
	db	DONT_HOOK, ?, ?, ?, ?		; 1E
	db	Jmp_Inst , ?, ?, ?, ?		; 1F
	db	Jmp_Inst , ?, ?, ?, ?		; 20
	db	Jmp_Inst , ?, ?, ?, ?		; 21
	db	Jmp_Inst , ?, ?, ?, ?		; 22
	db	Jmp_Inst , ?, ?, ?, ?		; 23
	db	Jmp_Inst , ?, ?, ?, ?		; 24
	db	Jmp_Inst , ?, ?, ?, ?		; 25
	db	Jmp_Inst , ?, ?, ?, ?		; 26
	db	Jmp_Inst , ?, ?, ?, ?		; 27
	db	Jmp_Inst , ?, ?, ?, ?		; 28
	db	Jmp_Inst , ?, ?, ?, ?		; 29
	db	Jmp_Inst , ?, ?, ?, ?		; 2A
	db	Jmp_Inst , ?, ?, ?, ?		; 2B
	db	Jmp_Inst , ?, ?, ?, ?		; 2C
	db	Jmp_Inst , ?, ?, ?, ?		; 2D
	db	Jmp_Inst , ?, ?, ?, ?		; 2E
	db	Jmp_Inst , ?, ?, ?, ?		; 2F
	db	DONT_HOOK, ?, ?, ?, ?		; 30
	db	DONT_HOOK, ?, ?, ?, ?		; 31
	db	Jmp_Inst , ?, ?, ?, ?		; 32
	db	DONT_HOOK, ?, ?, ?, ?		; 33
	db	Jmp_Inst , ?, ?, ?, ?		; 34
	db	Jmp_Inst , ?, ?, ?, ?		; 35
	db	Jmp_Inst , ?, ?, ?, ?		; 36
	db	Jmp_Inst , ?, ?, ?, ?		; 37
	db	Jmp_Inst , ?, ?, ?, ?		; 38
	db	Jmp_Inst , ?, ?, ?, ?		; 39
	db	Jmp_Inst , ?, ?, ?, ?		; 3A
	db	Jmp_Inst , ?, ?, ?, ?		; 3B
	db	Jmp_Inst , ?, ?, ?, ?		; 3C
	db	Jmp_Inst , ?, ?, ?, ?		; 3D
	db	Jmp_Inst , ?, ?, ?, ?		; 3E
	db	Jmp_Inst , ?, ?, ?, ?		; 3F
	db	Jmp_Inst , ?, ?, ?, ?		; 40
	db	DONT_HOOK, ?, ?, ?, ?		; 41
	db	Jmp_Inst , ?, ?, ?, ?		; 42
	db	Jmp_Inst , ?, ?, ?, ?		; 43
	db	Jmp_Inst , ?, ?, ?, ?		; 44
	db	Jmp_Inst , ?, ?, ?, ?		; 45
	db	DONT_HOOK, ?, ?, ?, ?		; 46
	db	Jmp_Inst , ?, ?, ?, ?		; 47
	db	Jmp_Inst , ?, ?, ?, ?		; 48
	db	Jmp_Inst , ?, ?, ?, ?		; 49
	db	Jmp_Inst , ?, ?, ?, ?		; 4A
	db	Jmp_Inst , ?, ?, ?, ?		; 4B
	db	Jmp_Inst , ?, ?, ?, ?		; 4C
	db	Jmp_Inst , ?, ?, ?, ?		; 4D
	db	Jmp_Inst , ?, ?, ?, ?		; 4E
	db	Jmp_Inst , ?, ?, ?, ?		; 4F
	db	Jmp_Inst , ?, ?, ?, ?		; 50
	db	Jmp_Inst , ?, ?, ?, ?		; 51
	db	Jmp_Inst , ?, ?, ?, ?		; 52
	db	Jmp_Inst , ?, ?, ?, ?		; 53
	db	Jmp_Inst , ?, ?, ?, ?		; 54
	db	Jmp_Inst , ?, ?, ?, ?		; 55
	db	Jmp_Inst , ?, ?, ?, ?		; 56
	db	Jmp_Inst , ?, ?, ?, ?		; 57
	db	Jmp_Inst , ?, ?, ?, ?		; 58
	db	Jmp_Inst , ?, ?, ?, ?		; 59
	db	Jmp_Inst , ?, ?, ?, ?		; 5A
	db	Jmp_Inst , ?, ?, ?, ?		; 5B
	db	Jmp_Inst , ?, ?, ?, ?		; 5C
	db	Jmp_Inst , ?, ?, ?, ?		; 5D
	db	Jmp_Inst , ?, ?, ?, ?		; 5E
	db	Jmp_Inst , ?, ?, ?, ?		; 5F
	db	Jmp_Inst , ?, ?, ?, ?		; 60
	db	Jmp_Inst , ?, ?, ?, ?		; 61
	db	Jmp_Inst , ?, ?, ?, ?		; 62
	db	Jmp_Inst , ?, ?, ?, ?		; 63
	db	Jmp_Inst , ?, ?, ?, ?		; 64
	db	Jmp_Inst , ?, ?, ?, ?		; 65
	db	Jmp_Inst , ?, ?, ?, ?		; 66
	db	Jmp_Inst , ?, ?, ?, ?		; 67
	db	Jmp_Inst , ?, ?, ?, ?		; 68
	db	Jmp_Inst , ?, ?, ?, ?		; 69
	db	Jmp_Inst , ?, ?, ?, ?		; 6A
	db	Jmp_Inst , ?, ?, ?, ?		; 6B
	db	Jmp_Inst , ?, ?, ?, ?		; 6C
	db	Jmp_Inst , ?, ?, ?, ?		; 6D
	db	Jmp_Inst , ?, ?, ?, ?		; 6E
	db	Jmp_Inst , ?, ?, ?, ?		; 6F
	db	Jmp_Inst , ?, ?, ?, ?		; 70
	db	Jmp_Inst , ?, ?, ?, ?		; 71
	db	Jmp_Inst , ?, ?, ?, ?		; 72
	db	Jmp_Inst , ?, ?, ?, ?		; 73
	db	Jmp_Inst , ?, ?, ?, ?		; 74
	db	Jmp_Inst , ?, ?, ?, ?		; 75
	db	Jmp_Inst , ?, ?, ?, ?		; 76
	db	Jmp_Inst , ?, ?, ?, ?		; 77
	db	Jmp_Inst , ?, ?, ?, ?		; 78
	db	Jmp_Inst , ?, ?, ?, ?		; 79
	db	Jmp_Inst , ?, ?, ?, ?		; 7A
	db	Jmp_Inst , ?, ?, ?, ?		; 7B
	db	Jmp_Inst , ?, ?, ?, ?		; 7C
	db	Jmp_Inst , ?, ?, ?, ?		; 7D
	db	Jmp_Inst , ?, ?, ?, ?		; 7E
	db	Jmp_Inst , ?, ?, ?, ?		; 7F
	db	Jmp_Inst , ?, ?, ?, ?		; 80
	db	Jmp_Inst , ?, ?, ?, ?		; 81
	db	Jmp_Inst , ?, ?, ?, ?		; 82
	db	Jmp_Inst , ?, ?, ?, ?		; 83
	db	Jmp_Inst , ?, ?, ?, ?		; 84
	db	Jmp_Inst , ?, ?, ?, ?		; 85
	db	Jmp_Inst , ?, ?, ?, ?		; 86
	db	Jmp_Inst , ?, ?, ?, ?		; 87
	db	Jmp_Inst , ?, ?, ?, ?		; 88
	db	Jmp_Inst , ?, ?, ?, ?		; 89
	db	Jmp_Inst , ?, ?, ?, ?		; 8A
	db	Jmp_Inst , ?, ?, ?, ?		; 8B
	db	Jmp_Inst , ?, ?, ?, ?		; 8C
	db	Jmp_Inst , ?, ?, ?, ?		; 8D
	db	Jmp_Inst , ?, ?, ?, ?		; 8E
	db	Jmp_Inst , ?, ?, ?, ?		; 8F
	db	Jmp_Inst , ?, ?, ?, ?		; 90
	db	Jmp_Inst , ?, ?, ?, ?		; 91
	db	Jmp_Inst , ?, ?, ?, ?		; 92
	db	Jmp_Inst , ?, ?, ?, ?		; 93
	db	Jmp_Inst , ?, ?, ?, ?		; 94
	db	Jmp_Inst , ?, ?, ?, ?		; 95
	db	Jmp_Inst , ?, ?, ?, ?		; 96
	db	Jmp_Inst , ?, ?, ?, ?		; 97
	db	Jmp_Inst , ?, ?, ?, ?		; 98
	db	Jmp_Inst , ?, ?, ?, ?		; 99
	db	Jmp_Inst , ?, ?, ?, ?		; 9A
	db	Jmp_Inst , ?, ?, ?, ?		; 9B
	db	Jmp_Inst , ?, ?, ?, ?		; 9C
	db	Jmp_Inst , ?, ?, ?, ?		; 9D
	db	Jmp_Inst , ?, ?, ?, ?		; 9E
	db	Jmp_Inst , ?, ?, ?, ?		; 9F
	db	Jmp_Inst , ?, ?, ?, ?		; A0
	db	Jmp_Inst , ?, ?, ?, ?		; A1
	db	Jmp_Inst , ?, ?, ?, ?		; A2
	db	Jmp_Inst , ?, ?, ?, ?		; A3
	db	Jmp_Inst , ?, ?, ?, ?		; A4
	db	Jmp_Inst , ?, ?, ?, ?		; A5
	db	Jmp_Inst , ?, ?, ?, ?		; A6
	db	Jmp_Inst , ?, ?, ?, ?		; A7
	db	Jmp_Inst , ?, ?, ?, ?		; A8
	db	Jmp_Inst , ?, ?, ?, ?		; A9
	db	Jmp_Inst , ?, ?, ?, ?		; AA
	db	Jmp_Inst , ?, ?, ?, ?		; AB
	db	Jmp_Inst , ?, ?, ?, ?		; AC
	db	Jmp_Inst , ?, ?, ?, ?		; AD
	db	Jmp_Inst , ?, ?, ?, ?		; AE
	db	Jmp_Inst , ?, ?, ?, ?		; AF
	db	Jmp_Inst , ?, ?, ?, ?		; B0
	db	Jmp_Inst , ?, ?, ?, ?		; B1
	db	Jmp_Inst , ?, ?, ?, ?		; B2
	db	Jmp_Inst , ?, ?, ?, ?		; B3
	db	Jmp_Inst , ?, ?, ?, ?		; B4
	db	Jmp_Inst , ?, ?, ?, ?		; B5
	db	Jmp_Inst , ?, ?, ?, ?		; B6
	db	Jmp_Inst , ?, ?, ?, ?		; B7
	db	Jmp_Inst , ?, ?, ?, ?		; B8
	db	Jmp_Inst , ?, ?, ?, ?		; B9
	db	Jmp_Inst , ?, ?, ?, ?		; BA
	db	Jmp_Inst , ?, ?, ?, ?		; BB
	db	Jmp_Inst , ?, ?, ?, ?		; BC
	db	Jmp_Inst , ?, ?, ?, ?		; BD
	db	Jmp_Inst , ?, ?, ?, ?		; BE
	db	Jmp_Inst , ?, ?, ?, ?		; BF
	db	Jmp_Inst , ?, ?, ?, ?		; C0
	db	Jmp_Inst , ?, ?, ?, ?		; C1
	db	Jmp_Inst , ?, ?, ?, ?		; C2
	db	Jmp_Inst , ?, ?, ?, ?		; C3
	db	Jmp_Inst , ?, ?, ?, ?		; C4
	db	Jmp_Inst , ?, ?, ?, ?		; C5
	db	Jmp_Inst , ?, ?, ?, ?		; C6
	db	Jmp_Inst , ?, ?, ?, ?		; C7
	db	Jmp_Inst , ?, ?, ?, ?		; C8
	db	Jmp_Inst , ?, ?, ?, ?		; C9
	db	Jmp_Inst , ?, ?, ?, ?		; CA
	db	Jmp_Inst , ?, ?, ?, ?		; CB
	db	Jmp_Inst , ?, ?, ?, ?		; CC
	db	Jmp_Inst , ?, ?, ?, ?		; CD
	db	Jmp_Inst , ?, ?, ?, ?		; CE
	db	Jmp_Inst , ?, ?, ?, ?		; CF
	db	Jmp_Inst , ?, ?, ?, ?		; D0
	db	Jmp_Inst , ?, ?, ?, ?		; D1
	db	Jmp_Inst , ?, ?, ?, ?		; D2
	db	Jmp_Inst , ?, ?, ?, ?		; D3
	db	Jmp_Inst , ?, ?, ?, ?		; D4
	db	Jmp_Inst , ?, ?, ?, ?		; D5
	db	Jmp_Inst , ?, ?, ?, ?		; D6
	db	Jmp_Inst , ?, ?, ?, ?		; D7
	db	Jmp_Inst , ?, ?, ?, ?		; D8
	db	Jmp_Inst , ?, ?, ?, ?		; D9
	db	Jmp_Inst , ?, ?, ?, ?		; DA
	db	Jmp_Inst , ?, ?, ?, ?		; DB
	db	Jmp_Inst , ?, ?, ?, ?		; DC
	db	Jmp_Inst , ?, ?, ?, ?		; DD
	db	Jmp_Inst , ?, ?, ?, ?		; DE
	db	Jmp_Inst , ?, ?, ?, ?		; DF
	db	Jmp_Inst , ?, ?, ?, ?		; E0
	db	Jmp_Inst , ?, ?, ?, ?		; E1
	db	Jmp_Inst , ?, ?, ?, ?		; E2
	db	Jmp_Inst , ?, ?, ?, ?		; E3
	db	Jmp_Inst , ?, ?, ?, ?		; E4
	db	Jmp_Inst , ?, ?, ?, ?		; E5
	db	Jmp_Inst , ?, ?, ?, ?		; E6
	db	Jmp_Inst , ?, ?, ?, ?		; E7
	db	Jmp_Inst , ?, ?, ?, ?		; E8
	db	Jmp_Inst , ?, ?, ?, ?		; E9
	db	Jmp_Inst , ?, ?, ?, ?		; EA
	db	Jmp_Inst , ?, ?, ?, ?		; EB
	db	Jmp_Inst , ?, ?, ?, ?		; EC
	db	Jmp_Inst , ?, ?, ?, ?		; ED
	db	Jmp_Inst , ?, ?, ?, ?		; EE
	db	Jmp_Inst , ?, ?, ?, ?		; EF
	db	Jmp_Inst , ?, ?, ?, ?		; F0
	db	Jmp_Inst , ?, ?, ?, ?		; F1
	db	Jmp_Inst , ?, ?, ?, ?		; F2
	db	Jmp_Inst , ?, ?, ?, ?		; F3
	db	Jmp_Inst , ?, ?, ?, ?		; F4
	db	Jmp_Inst , ?, ?, ?, ?		; F5
	db	Jmp_Inst , ?, ?, ?, ?		; F6
	db	Jmp_Inst , ?, ?, ?, ?		; F7
	db	Jmp_Inst , ?, ?, ?, ?		; F8
	db	Jmp_Inst , ?, ?, ?, ?		; F9
	db	Jmp_Inst , ?, ?, ?, ?		; FA
	db	Jmp_Inst , ?, ?, ?, ?		; FB
	db	Jmp_Inst , ?, ?, ?, ?		; FC
	db	Jmp_Inst , ?, ?, ?, ?		; FD
	db	Jmp_Inst , ?, ?, ?, ?		; FE
	db	Jmp_Inst , ?, ?, ?, ?		; FF

	.ERRNZ $-BiosHook_Ref_Data-SIZE BiosHook_Ref_Data_Struc

;******************************************************************************
;	     E N D   O F   R E S I D E N T   C O D E   &   D A T A
;******************************************************************************
Last_Resident_Byte LABEL BYTE


Bad_DOS_Str db "Invalid DOS version for BIOSHOOK", cr, lf,eom

Not_386_Str db "BIOSHOOK must be loaded on an 80386 compatible processor", cr, lf, eom

Success_Str db "BIOSHOOK loaded successfully", cr, lf, eom


%OUT Automatically exclude disk parameter tables if they are in the int vectors?


;******************************************************************************
;	    N O N - R E S I D E N T   D A T A	A N D	C O D E
;******************************************************************************



Init    proc    near            ; function 0 = initialize driver

;
;   Assume that this will work -- Set the size of memory to save
;
	mov	word ptr es:[di+0Eh],offset Last_Resident_Byte
	mov	word ptr es:[di+10h],cs


	push	bx
	push	cx
	push	dx
	push	si

;
;   Make sure this is being run on a 386 machine
;
	call	Test_CPU_Type			; Q: 80386?
	jnz	Processor_OK			;    Y: User is not totally
	mov	dx, offset Not_386_Str		;    N: STUPID!
	mov	ah, 9
	int	21h
	jmp	Fail


;
;   Check for DOS Version 3.00 or later
;
Processor_OK:
	mov	ax, 3000h
	int	21h
	cmp	al, 3
	jae	DOS_Ver_OK

	mov	dx, offset Bad_DOS_Str
	mov	ah, 9
	int	21h
	jmp	Fail


DOS_Ver_OK:
;
;   Now determine the file name of the device.
;
	push	di
	push	ds
	push	es

	lds	si, dword ptr es:[di+12h]
	push	cs
	pop	es

	call	Skip_White_Space
      ;~~~  jz	    ERROR

;
;   There are 4 cases we must handle:
;	No drive or path specified
;	No drive specified, but path is specified
;	Drive is specified, but no path
;	Drive and path are specified (fully qualified)
;

	mov	di, offset DevNameStr
	cld

	cmp	byte ptr [si+1], ":"		; Q: Is drive specified?
	jne	SHORT No_Drive_Specified	;    N: Use default drive
	movsw					;    Y: Copy "x:" to buffer
	jmp	SHORT Check_Path		;	check for path name

No_Drive_Specified:
	mov	ah, 19h
	int	21h				; AL = Current drive # (0=A)
	cld
	add	al, "A" 			; Convert to ASCII
	mov	ah, ":" 			; Slap a ":" after drive letter
	stosw					; Stick it in the buffer

Check_Path:
	cmp	byte ptr [si], "\"              ; Q: Path specified?
	je	SHORT Copy_To_Buffer		;    Y: Copy the rest 'o buffer
	mov	al, "\"                         ;    N: Stick a "\" at the head
	stosb

Copy_To_Buffer:
	lodsb
	cmp	al, " "
	jbe	Copied_File_Name
	stosb
	jmp	Copy_to_Buffer

Copied_File_Name:
	xor	al, al
	stosb

;
;   Now copy the interrupt vectors into the hook structure and set
;   the vectors to point to our data structure.
;
	mov	ax, cs
	mov	ds, ax
	xor	cx, cx
	mov	es, cx
	mov	di, cx

	mov	cl, [BiosHook_Ref_Data.BH_Last_Int_Hook]
	inc	cx
	lea	si, [BiosHook_Ref_Data.BH_Int_Hooks]


Hook_Int_Loop:
	cli
	mov	eax, DWORD PTR es:[di]
	mov	DWORD PTR [si+1], eax
	cmp	BYTE PTR [si], DONT_HOOK
	je	Skip_To_Next_Hook
	cmp	BYTE PTR [si], Jmp_Inst
	je	Hook_This_One

	or	eax, eax
	jz	Hook_Iret
	mov	bx, ax
	shr	eax, 16
	push	ds
	mov	ds, ax
	cmp	BYTE PTR [bx], Iret_Inst
	pop	ds
	jne	Hook_This_One

Hook_Iret:
	mov	BYTE PTR [si], Iret_Inst
	jmp	SHORT Skip_To_Next_Hook

Hook_This_One:
	mov	ax, cs
	shl	eax, 16
	mov	ax, si
	mov	DWORD PTR es:[di], eax
Skip_To_Next_Hook:
	sti
	add	di, 4
	add	si, 5
	loop	Hook_Int_Loop


;
;   Hook the Int 2Fh chain.
;
	mov	ax, cs
	shl	eax, 16
	mov	ax, OFFSET Int_2F_Hook
	cli
	xchg	DWORD PTR es:[2Fh*4], eax
	or	eax, eax
	jnz	Save_Int2Fh_Chain
	mov	ax, cs
	shl	eax, 16
	mov	ax, OFFSET I2F_Bogus_Chain
Save_Int2Fh_Chain:
	mov	DWORD PTR [Orig2FVector], eax

	sti

	pop	es
	pop	ds
	pop	di

;
;   Fill in the BiosHook Startup Information Structure for Windows/386
;
	mov	word ptr [BiosHook_SIS.SIS_Virt_Dev_File_Ptr],offset DevNameStr
	mov	word ptr [BiosHook_SIS.SIS_Virt_Dev_File_Ptr+2],ds
	mov	word ptr [BiosHook_SIS.SIS_Reference_Data],offset BiosHook_Ref_Data
	mov	word ptr [BiosHook_SIS.SIS_Reference_Data+2],ds

	mov	dx, offset Success_Str
	mov	ah, 9
	int	21h

	mov	eax, 0FFh
	sub	al, [Last_Int_Hook]
	lea	eax, [eax*4][eax]
	sub	word ptr es:[di+0Eh], ax

	jmp	InitDone

; Set ending to CS:0 and set # units to 0 if fail and reset bit 15 of attr word
Fail:
	mov	word ptr es:[di+0Eh],0
	mov	byte ptr es:[di+0Dh],0
	and	word ptr [Header+4], NOT 8000h

InitDone:
	pop	si
	pop	dx
	pop	cx
	pop	bx

        xor     ax,ax           ; return status
        ret

Init ENDP



;******************************************************************************
;
;   Up_Case_Char
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

Up_Case_Char PROC NEAR

	cmp	al, "a"
	jb	UCC_Exit
	cmp	al, "z"
	ja	UCC_Exit
	sub	al, "a"-"A"
UCC_Exit:
	ret

Up_Case_Char ENDP



;******************************************************************************
;
;   Skip_White_Space
;
;   DESCRIPTION:
;
;   ENTRY:
;	DS:SI -> String to skip white space
;
;   EXIT:
;	DS:SI -> Character past white space
;	AL = Character past white space
;	Zero flag set if AL = 0
;
;   USES:
;
;==============================================================================

Skip_White_Space PROC NEAR

	cld

SWS_Loop:
	lodsb
	or	al, al
	jz	SHORT SWS_Exit
	cmp	al, " "
	jbe	SWS_Loop
SWS_Exit:
	dec	si
	or	al, al				; ZF set if AL=0
	ret

Skip_White_Space ENDP


;******************************************************************************
;
;   Test_CPU_Type - return type of processor (386 vs. 8088/86/286).
;	This routine relies on Intel-approved code that takes advantage
;	of the documented behavior of the high nibble of the flag word
;	in the REAL MODE of the various processors.  The MSB (bit 15)
;	is always a one on the 8086 and 8088 and a zero on the 286 and
;	386.  Bit 14 (NT flag) and bits 13/12 (IOPL bit field) are
;	always zero on the 286, but can be set on the 386.
;
;	For future compatibility of this test, it is strongly recommended
;	that this specific instruction sequence be used.  The exit codes
;	can of course be changed to fit a particular need.
;
;	CALLABLE FROM REAL MODE ONLY - near ROUTINE
;
;	this routine was stolen from EMM/386 source code
;
;   ENTRY:
;	None
;
;   EXIT:   NZ = 386
;	    ZR = 8088/86/286
;   USES:
;	AX, Flags
;------------------------------------------------------------------------------

Test_CPU_Type PROC NEAR

	pushf				; save entry flags

	xor	ax, ax			; 0000 into AX
	push	ax
	popf				; try to put that in the flags
	pushf
	pop	ax			; look at what really went into flags
	test	ax, 08000h		;Q: was high bit set ?
	jnz	short IsNot386_exit	;  Y: 8086/8088
	mov	ax, 07000h		;  N: try to set the NT/IOPL bits
	push	ax
	popf				;      ... in the flags
	sti				; (for VDMM/IOPL0)
	pushf
	pop	ax			; look at actual flags
	popf				; restore flags
	test	ax, 07000h		; Q: any high bits set ?
					;   Y: 80386  (NZ)
	ret				;   N: 80286  (ZR)

IsNot386_exit:
	popf				; restore flags
	xor	ax, ax			; ax <-- 0, so set ZR
	ret

Test_CPU_Type ENDP

_TEXT   ends

	end
