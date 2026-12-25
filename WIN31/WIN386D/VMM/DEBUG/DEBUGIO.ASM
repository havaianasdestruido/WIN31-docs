PAGE 58,132
;******************************************************************************
TITLE DEBUGIO.ASM -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	DEBUGIO.ASM -
;
;   Version:	1.00
;
;   Date:	13-Jun-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   13-Jun-1988 RAL Moved from VMMUTIL.ASM
;   11-Aug-1988 RAP Added decoding of low byte registers in Out_Debug_String
;   12-Oct-1989 RAL Make In_Debug_Char work even if no debugger
;   08-Jun-1990 MHG Added monochrome debug output services
;
;==============================================================================

	.386p


;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************

	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc
	INCLUDE DebugSys.Inc



IFDEF DEBUG	; THIS ENTIRE FILE IS DEBUGGING ONLY CODE

VMM_DATA_SEG

EXTRN	Debug_Installed:BYTE
Mono_Output	db	0	; 0 = no MONO output
				; 1 = do current output to mono screen
				; -1 = do current output to com port

Debug_IO_Port	db	0FFh	; Disable I/O until Debug_IO_Init
;
;   Keep these in order since the init code will subtract 100h from 9 words
;   if the user enters DEBUGCOM=2.
;
UR_DAT	dw	03F8h		; Data port
UR_IEN	dw	03F9h		; Interrupt enable
UR_IER	dw	03FAh		; interrupt ID
UR_LCR	dw	03FBh		; line control registers
UR_MCR	dw	03FCh		; modem control register
UR_LSR	dw	03FDh		; line status register
UR_MSR	dw	03FEh		; modem status regiser
UR_DLL	dw	03F8h		; divisor latch least sig
UR_DLM	dw	03F9h		; divisor latch most sig

VMM_DATA_ENDS


VMM_IDATA_SEG
Debug_Port_String db "DEBUGCOM", 0

; set DEBUGMONO=TRUE, to support debug output to mono screen
Debug_Mono_Supported	db  "DEBUGMONO", 0
VMM_IDATA_ENDS


VMM_ICODE_SEG

;******************************************************************************
;
;   Debug_IO_Init
;
;   DESCRIPTION:
;	This procedure looks for the entry "DEBUGCOM=x" in the system.ini
;	file where "x" is 0, 1, or 2.  If 0 is entered then no debug messages
;	will be displayed if there is not a debugger.  Otherwise, the number
;	specifies the com port number to be used to display debugging messages.
;	Note that if debugging messages are turned off then Out_Chr will
;	generate a short beep.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Debug_IO_Init

	pushad
	mov	eax, 1
	mov	[Debug_IO_Port], al	; default to COM1
	xor	esi, esi
	mov	edi, OFFSET32 Debug_Port_String
	VMMcall Get_Profile_Decimal_Int
	cmp	eax, 2
	ja	SHORT DII_no_com
	jne	SHORT DII_Set_Port_Num
	mov	esi, OFFSET32 UR_DAT
	mov	ecx, 9
DII_Change_Port_Loop:
	sub	WORD PTR [esi], 100h
	loopd	DII_Change_Port_Loop
DII_Set_Port_Num:
	mov	[Debug_IO_Port], al
DII_no_com:

	xor	eax, eax
	xor	esi, esi
	mov	edi, OFFSET32 Debug_Mono_Supported
	VMMCall Get_Profile_Boolean
	mov	[Mono_Output], al

DII_Exit:
	popad
	ret

EndProc Debug_IO_Init

VMM_ICODE_ENDS


VMM_CODE_SEG

BeginDoc
;******************************************************************************
;
;   Out_Debug_String
;
;   DESCRIPTION:
;	The following code is not pretty but it does what it needs to.	It will
;	only be included in DEBUG versions of Win386.  It accepts an ASCIIZ
;	string which it will output to the COM1 serial port.  If the string
;	contains #(Register) (for example #AX) then the value of that register
;	will be output.  It will not work for segment registers.
;
;	If the string contains ?(Register)[:(Register)] (for example ?EAX or
;	?AX:EBX) then the value of the register(s) is passed to the debugger
;	to display the label nearest to the given address.  (It, also, will
;	not work with segment registers.  If ?EAX is given, then the segment is
;	assumed to be the VMM code segment.
;
;   ENTRY:
;	ESI -> ASCIIZ string
;	DS -> 0
;
;   EXIT:
;	All registers and flags trashed
;
;   ASSUMES:
;	This procedure was called by the Trace_Out macro.  It assumes that
;	the stack is a pushad followed by a near call to this procedure.
;
;------------------------------------------------------------------------------
EndDoc

VMM_DATA_SEG
Reg_Offset_Table LABEL WORD			; Order of PUSHAD
	dw	"DI"
	dw	"SI"
	dw	"BP"
	dw	"SP"
	dw	"BX"
	dw	"DX"
	dw	"CX"
	dw	"AX"
VMM_DATA_ENDS


BeginProc Out_Debug_String, ASYNC_SERVICE, NO_LOG

	push	ebp
	mov	ebp, esp			; Assumes EBP+8 = Pushad
	pushfd
	cld
	cli

OSC1_Loop:
	lodsb					; Get the next character
	test	al, al				; Q: End of string?
	jz	short OSC1_Done 		;    Y: Return
	cmp	al, "#" 			;    N: Q: Special register out?
	je	SHORT OSC1_Hex			;	   Y: Find out which one
	cmp	al, "?" 			;	Q: special lable out?
	je	short OSC1_Label		;	   Y: find out which one
OSC1_out:
	movzx	eax, al 			;	   N: Send char to COM
	VMMcall Out_Debug_Chr
	jmp	OSC1_Loop			; Loop until done

OSC1_Hex:
	call	Get_Register
	jnc	short OSC1_not_special

	cmp	bl, 2				; Q: Word output?
	jb	SHORT OSC1_Out_Byte		;    N: display byte
	je	SHORT OSC1_Out_Word		;    Y: Just display AX
						;    N: display dword
	rol	eax, 10h			;	AX = High word
	call	Out_Hex_Word			;	Display it
	rol	eax, 10h			;	AX = Low word
OSC1_Out_Word:
	call	Out_Hex_Word			; Display AX in hex
	jmp	OSC1_Loop			; Output next char

OSC1_Out_Byte:
	xchg	al, ah				; swap bytes to print just
	call	Out_Hex_Byte			; the low one!
	jmp	OSC1_Loop			; Output next char

OSC1_Label:
	call	Get_Register
	jc	short show_label
OSC1_not_special:
	lodsb					; Get special char again
	jmp	OSC1_out			; display it, and continue

show_label:
	mov	ecx, eax			; save first value
	cmp	byte ptr [esi], ':'		;Q: selector separator?
	jne	short flat_offset		;   N:
	lodsb					;   Y: eat the ':'
	push	ecx				; save the seg
	call	Get_Register
	mov	ecx,eax
	pop	eax				; EAX:ECX is addr
	jc	short sel_offset
	xor	ecx,ecx 			; No second reg, zero offset
	jmp	short sel_offset

flat_offset:
	mov	ax, cs				; default selector value
	movzx	eax, ax
sel_offset:
	call	Show_Near_Label
	jmp	OSC1_Loop

OSC1_Done:					; The end
	popfd
	pop	ebp
	ret

EndProc Out_Debug_String

;******************************************************************************
;
;   Get_Register
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:	    Carry set if register value found
;			EAX = register value
;			BL = value size   (1, 2, 4)
;
;   USES:
;
;==============================================================================
BeginProc Get_Register, NO_LOG

	push	esi				; Save string pointer
	xor	eax, eax			; Zero EAX
	mov	bl, 2				; BL = 2 (assume word output)
	call	Load_Up_Char			; Get the next character
	cmp	al, "E" 			; Q: "E" (ie EAX, ESI, etc)?
	jne	SHORT OSC1_2nd_Char		;    N: Must be word reg
	add	bl, bl				;    Y: BL = 4 -- dword output
	call	Load_Up_Char			;	Get 1st char
OSC1_2nd_Char:
	mov	ah, al				; Move 1st char to AH
	call	Load_Up_Char			; Get second char
	cmp	al, 'L' 			; Q: "L" (ie AL, BL, etc)?
	jne	short OSC1_WORD 		;    N: word reg
	mov	al, 'X' 			;    Y: change to X for pos match
	mov	bl, 1				;	BL = 1 -- byte output
OSC1_WORD:
	xor	edi, edi			; EDI = 0
	mov	ecx, 8				; Size of a pushad
OSC1_Special_Loop:
	cmp	ax, Reg_Offset_Table[edi*2]	; Q: Is this the register?
	je	SHORT OSC1_Out_Reg		;    Y: Output it
	inc	edi				;    N: Try the next one
	loopd	OSC1_Special_Loop		;	until CX = 0

OSC1_Ignore_Special:				; OOPS!  backup and ignore special
	pop	esi				; Restore original string ptr
	dec	esi				; back up to special char
	clc
	jmp	short gr_exit

OSC1_Out_Reg:
	mov	eax, SS:[ebp.8][edi*4]		; EAX = Value to output
	add	esp, 4				; Trash pushed ESI
	cmp	bl, 2				;Q: byte or word value?
	ja	short value_fnd 		;   N:
	movzx	eax, ax 			;   Y: clear high word
	je	short value_fnd 		;      jump if word value
	xor	ah, ah				;      clear ah, if byte value
value_fnd:
	stc

gr_exit:
	ret

EndProc Get_Register


;******************************************************************************
;
;   Load_Up_Char
;
;   Moves the character at DS:ESI into AL and converts it to an upper case
;   character.	ESI is incremented.
;
;------------------------------------------------------------------------------

BeginProc Load_Up_Char, NO_LOG

	lodsb
	cmp	al, "Z"
	jb	SHORT LUC_Done
	sub	al, "a" - "A"
LUC_Done:
	ret

EndProc Load_Up_Char


;******************************************************************************
;
;   Out_Hex_Word
;
;   Outputs the value in AX to the COM port in hexadecimal.
;
;------------------------------------------------------------------------------

BeginProc Out_Hex_Word, NO_LOG

	rol	ax, 4
	call	Out_Hex_Char
	rol	ax, 4
	call	Out_Hex_Char
Out_Hex_Byte:
	rol	ax, 4
	call	Out_Hex_Char
	rol	ax, 4
	call	Out_Hex_Char

	ret

EndProc Out_Hex_Word

;******************************************************************************
;
;   Out_Hex_Char
;
;   Outputs the low nibble in AL to the COM port.
;
;------------------------------------------------------------------------------

VMM_DATA_SEG
Hex_Char_Tab LABEL BYTE
	db	"0123456789ABCDEF"
VMM_DATA_ENDS

BeginProc Out_Hex_Char, NO_LOG

	push	eax
	push	ebx
	mov	ebx, eax
	and	ebx, 1111b
	movzx	eax, Hex_Char_Tab[ebx]
	VMMcall Out_Debug_Chr
	pop	ebx
	pop	eax
	ret

EndProc Out_Hex_Char


BeginDoc
;******************************************************************************
;
;   In_Debug_Chr
;
;   DESCRIPTION:  read a char from the debugging device into al
;
;   ENTRY:
;
;   EXIT:
;	AL contains character read
;	ZF is set if AL = CTRL+C or ESC
;
;   USES:
;	eax
;
;==============================================================================
EndDoc

BeginProc In_Debug_Chr, Async_Service, NO_LOG

	cmp	[Debug_Installed], 1	;Q: debugger installed?
	je	SHORT IDC_Call_Debugger
	call	In_Com
	jmp	SHORT IDC_Check_Esc
IDC_Call_Debugger:
	mov	eax, DS_In_Char
	int	Debug_Serv_Int
IDC_Check_Esc:
	cmp	al, 3
	je	short IC_Exit
	cmp	al, 27
IC_Exit:
	ret

EndProc In_Debug_Chr

BeginDoc
;******************************************************************************
;
;   Is_Debug_Chr
;
;   DESCRIPTION:  check for a char from the debugging device into al
;
;   ENTRY:
;
;   EXIT:
;	ZF is set if no character is available
;		AL contains nothing
;	ZF is clear if character is available
;		AL contains the char
;
;   USES:
;	eax,flags
;
;==============================================================================
EndDoc

BeginProc Is_Debug_Chr, Async_Service, NO_LOG

	cmp	[Debug_Installed], 1	;Q: debugger installed?
	je	SHORT IsDC_Call_Debugger
	call	Is_Com
	jmp	SHORT IsDC_Done

IsDC_Call_Debugger:
	mov	eax, DS_Is_Char
	int	Debug_Serv_Int
	or	al,al
	jz	short IsDC_Done 	; Zero set if jump
	xor	ah,ah
	inc	ah			; Reset zero
IsDC_Done:
	ret

EndProc Is_Debug_Chr

;******************************************************************************
;
;   Is_Com
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	ZF is set if no character is available
;		AL contains nothing
;	ZF is clear if character is available
;		AL contains the char which has been read
;
;   USES:
;	eax,flags
;
;==============================================================================

BeginProc Is_Com, NO_LOG

	cmp	[Debug_IO_Port], 0
	jle	SHORT IsC_No_COM_IO

	push	edx
	mov	dx, [UR_LSR]
	in	al, dx
	IO_Delay
	test	al, 1
	jz	short IsC_Done	; ZF set if jump
;
;   read it out!
;
	mov	dx, [UR_DAT]
	in	al, dx
	IO_Delay
	xor	ah,ah
	inc	ah		; Reset ZF
IsC_Done:
	pop	edx
	ret


IsC_No_COM_IO:
	xor	al,al		; Sets ZF
	ret

EndProc Is_Com

;******************************************************************************
;
;   In_Com
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;	AL = Character
;
;   USES:
;
;==============================================================================

BeginProc In_Com, NO_LOG

	cmp	[Debug_IO_Port], 0
	jle	SHORT IC_No_COM_IO

	push	edx

;
;   Initialize the port on EVERY CHARACTER just to make sure
;
	mov	dx, [UR_LCR]
	mov	al, 80h
	out	dx, al
	IO_Delay
	sub	al, al
	mov	dx, [UR_DLM]
	out	dx, al
	IO_Delay
	mov	dx, [UR_DLL]
	mov	al, 12
	out	dx, al
	IO_Delay
	mov	al, 3
	mov	dx, [UR_LCR]
	out	dx, al
	IO_Delay
	mov	dx, [UR_DAT]
	in	al, dx				; Clear any pending key
	IO_Delay

	mov	dx, [UR_LSR]
IC_Wait_For_Key:
	in	al, dx
	IO_Delay
	test	al, 1
	jz	IC_Wait_For_Key
;
;   Crank it out!
;
	mov	dx, [UR_DAT]
	in	al, dx
	IO_Delay
	pop	edx
	ret


IC_No_COM_IO:
	mov	al, 27
	ret

EndProc In_Com


BeginDoc
;******************************************************************************
;
;   Out_Debug_Chr
;
;   DESCRIPTION:
;
;   ENTRY:
;	AL contains character to output
;
;   EXIT:
;
;   USES:
;	Nothing
;
;==============================================================================
EndDoc

BeginProc Out_Debug_Chr, Async_Service, NO_LOG

	cmp	[Mono_Output],1 	;Q: mono ouput requested?
	je	short ODC_To_Mono	;   Y: jump to mono out chr

	cmp	[Debug_Installed], 1	;Q: debugger installed?
	jne	short out_com		;   N: output directly

	push	eax
	push	edx
	mov	dl, al
	mov	eax, DS_Out_Char
	int	Debug_Serv_Int
	pop	edx
	pop	eax
	ret

ODC_To_Mono:
	VMMjmp	Out_Mono_Chr

EndProc Out_Debug_Chr


;******************************************************************************
;
;   out_com
;
;   DESCRIPTION:    Reprograms COM and outputs a character (stolen from DEB386).
;
;   ENTRY:	    AL character to output
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc out_com, NO_LOG

	push	edx
	push	eax

	cmp	[Debug_IO_Port], 0
	jl	SHORT OC_ignore
	je	SHORT OC_No_COM_IO
;
;   Initialize the port on EVERY CHARACTER just to make sure
;
	mov	dx, [UR_LCR]
	mov	al, 80h
	out	dx, al
	IO_Delay
	sub	al, al
	mov	dx, [UR_DLM]
	out	dx, al
	IO_Delay
	mov	dx, [UR_DLL]
	mov	al, 12
	out	dx, al
	IO_Delay
	mov	al, 3
	mov	dx, [UR_LCR]
	out	dx, al
	IO_Delay
	mov	dx, [UR_LSR]

Wait_Til_Ready:
	in	al, dx
	IO_Delay
	test	al, 020h
	jz	Wait_Til_Ready
;
;   Crank it out!
;
	mov	dx, [UR_DAT]
	pop	eax
	out	dx, al
	IO_Delay
	pop	edx
	ret


OC_No_COM_IO:
	push	ecx
	mov	ecx, 14 			; Must be a multiple of 2
	mov	dx, 61h
Bleep_Loop:
	in	al, dx
	xor	al, 10b
	IO_Delay
	out	dx, al
	push	ecx
	shl	ecx, 4
Pause:	loopd	Pause
	pop	ecx
	loopd	Bleep_Loop
	pop	ecx
OC_ignore:
	pop	eax
	pop	edx
	ret

EndProc out_com


;******************************************************************************
;
;   Show_Near_Label
;
;   DESCRIPTION:    call the debugger to display a label less than or equal
;		    to the given address
;
;   ENTRY:	    AX is selector, ECX is offset of address to try to find
;		    a symbol for
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Show_Near_Label, NO_LOG

	cmp	[Debug_Installed], 1	;Q: debugger installed?
	jne	short No_Label		;   N: No label found

	push	eax
	push	ebx
	push	ecx
	mov	ebx, ecx
	mov	ecx, eax
	mov	eax, DS_Out_Symbol
	int	Debug_Serv_Int
	pop	ecx
	pop	ebx
	pop	eax
FDone:
	ret

No_Label:
	pushad
	push	ecx
	push	eax
	mov	al,'('
	call	out_com
	pop	eax
	call	Out_Hex_Word
	mov	al,':'
	call	out_com
	pop	eax
	rol	eax, 10h			;	AX = High word
	call	Out_Hex_Word			;	Display it
	rol	eax, 10h			;	AX = Low word
	call	Out_Hex_Word			; Display AX in hex
	mov	al,')'
	call	out_com
	popad
	jmp	short FDone

EndProc Show_Near_Label


;******************************************************************************
;		   M O N O   O U T P U T   R O U T I N E S
;******************************************************************************

VMM_DATA_SEG

Col	db	0
Row	db	0

VMM_DATA_ENDS

;******************************************************************************
;
; Clear_Mono_Screen
;
; ENTRY:
;
; EXIT:
;
; USES:
;	Flags
;
;==============================================================================
BeginProc Clear_Mono_Screen, Async_Service, NO_LOG

	cmp	[Mono_Output], 0
	jz	short @F
	pushad
	mov	eax,00000720h
	mov	edi,[PhysLinearBase]
	add	edi,0B0000h
	mov	ecx,80*25
	cld
	rep	stosw
	popad
@@:
	ret

EndProc Clear_Mono_Screen


;******************************************************************************
;
;   MONO_Scroll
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

BeginProc MONO_Scroll, NO_LOG

	cmp	[Mono_Output], 0
	jz	short @F
	pushad
	mov	edi,[PhysLinearBase]
	add	edi,0B0000h
	lea	esi, [edi+80*2]
	mov	ecx,80*24
	cld
	rep movsw

	mov	eax,00000720h
	mov	ecx, 80
	rep stosw

	popad
@@:
	ret

EndProc MONO_Scroll

;******************************************************************************
;
;   Get_Mono_Chr - Retrieve char/att at current cursor pos
;
;   DESCRIPTION:
;
;   ENTRY: Cursor pos set
;
;   EXIT:  AH = Attribute at cursor pos
;	   AL = Character
;
;   USES:  FLAGS,EAX
;
;==============================================================================

BeginProc Get_Mono_Chr, Async_Service, NO_LOG

	xor	eax, eax
	push	edx
	cmp	[Mono_Output], 0
	jz	short MGCDone
	mov	al,' '
	mov	ah,07h
	mov	DH,[Row]
	mov	DL,[Col]
	cmp	dh,25
	jae	short MGCDone
	cmp	dl,80
	jae	short MGCDone
	push	ebx
	push	edi
	movzx	ebx,dh
	mov	edi,ebx
	shl	edi,7		; X 128
	shl	ebx,5		; X  32
	lea	edi,[edi.ebx+0B0000h]
	movzx	edx,dl
	shl	edx,1
	add	edi,edx
	add	edi,[PhysLinearBase]
	mov	ax,word ptr [edi]
	pop	edi
	pop	ebx
MGCDone:
	pop	edx
	ret

EndProc Get_Mono_Chr

;******************************************************************************
;
;   Out_Mono_Chr
;
;   DESCRIPTION:
;
;   ENTRY: AL = Character
;		If EAX == 0 Special "with attribute" form
;			BL = Character
;			BH = Attribute
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Out_Mono_Chr, Async_Service, NO_LOG

	cmp	[Mono_Output], 0
	jz	short OMC_Ignore
	pushad
	or	eax,eax
	jnz	short OMC_Normal
	mov	ax,bx
	jmp	short OMC_ProcChr

OMC_Normal:
	mov	ah,07h		; normal char attribute
OMC_ProcChr:
	cmp	AL,13		; Carriage return
	je	short OMC_CharRet
	cmp	AL,10		; Line Feed
	je	short OMC_LineFeed
	mov	DH,[Row]
	mov	DL,[Col]
	call	MONO_OutChar
	inc	[Col]
	cmp	[Col],80	; Q: End of that row
	jb	short OMC_Exit	;    N: done
				;    Y: force CR

OMC_CharRet:
	inc	[Row]
	cmp	[Row],25	; Q: Past last row of screen?
	jb	short OMC_LineFeed ;	N: Go Ahead
	dec	[Row]		;    Y: Fix Row, and Scroll
	call	MONO_Scroll
OMC_LineFeed:
	mov	[Col],0
	jmp	short OMC_Exit

OMC_Exit:
	popad
OMC_Ignore:
	ret

EndProc Out_Mono_Chr



;******************************************************************************
;
;   Out_Mono_String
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

BeginProc Out_Mono_String, Async_Service, NO_LOG

	cmp	[Mono_Output], 0
	jz	short @F
	pushad
	mov	[Mono_Output], 1
	VMMcall Out_Debug_String
	mov	[Mono_Output], -1
	popad
@@:
	ret

EndProc Out_Mono_String

;******************************************************************************
;
;   Set_Mono_Cur_Pos
;
;   DESCRIPTION:
;
;   ENTRY:  DL = Column
;	    DH = Row
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Set_Mono_Cur_Pos, Async_Service, NO_LOG

	pushad
	mov	[Row],DH
	mov	[Col],DL
	popad
	ret

EndProc Set_Mono_Cur_Pos

;******************************************************************************
;
;   Get_Mono_Cur_Pos
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT: DL = Column
;	  DH = Row
;
;   USES:
;
;==============================================================================

BeginProc Get_Mono_Cur_Pos, Async_Service, NO_LOG

	pushad
	mov	DH,[Row]
	mov	DL,[Col]
	popad
	ret

EndProc Get_Mono_Cur_Pos


;******************************************************************************
;		    PROCEDURES ONLY CALLED BY MMGR
;******************************************************************************

;******************************************************************************
;
; MONO_OutChar
;
; ENTRY:
;	AL = Character
;	AH = Attribute
;	DL = Column
;	DH = Row
; EXIT:
;	None
; USES:
;	Flags
;
;==============================================================================
BeginProc MONO_OutChar, NO_LOG

	pushad
	cmp	dh,25
	jae	short MOCDone
	cmp	dl,80
	jae	short MOCDone
	movzx	ebx,dh
	mov	edi,ebx
	shl	edi,7		; X 128
	shl	ebx,5		; X  32
	lea	edi,[edi.ebx+0B0000h]
	movzx	edx,dl
	shl	edx,1
	add	edi,edx
	add	edi,[PhysLinearBase]
	mov	word ptr [edi],ax
MOCDone:
	popad
	ret

EndProc MONO_OutChar

VMM_CODE_ENDS

ENDIF

	END
