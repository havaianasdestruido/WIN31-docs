;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   COMM.ASM
;
;   Copyright (c) Microsoft Corporation 1990. All rights reserved.
;
;   This module contains code to write a string to the COM port
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

?PLM=1  ; pascal call convention
?WIN=0  ; Windows prolog/epilog code

        .286
        .xlist
        include cmacros.inc                   
;       include windows.inc
        .list

        WF_CPU286       equ 0002h

        ifdef DEBUG
            DEBUG_RETAIL equ 1
        endif

        externA     __0040h                 ; in KERNEL
        externA     __B000h                 ; in KERNEL

        externFP    OutputDebugString       ; in KERNEL

        externFP    wvsprintf               ; in USER

        SCREENWIDTH  equ 80
        SCREENHEIGHT equ 25
        SCREENBYTES  equ (SCREENWIDTH*2)
        DEFATTR      equ 07

        LASTLINE     equ ((SCREENHEIGHT-1)*SCREENBYTES)

BUFFER_SIZE = 256

;******************************************************************************
;
;   SEGMENTS
;
;******************************************************************************

createSeg _TEXT,    CodeRes, word, public, CODE
createSeg FIX,      CodeFix, word, public, CODE
createSeg INTDS,    DataFix, byte, public, DATA

;******************************************************************************
;
;   FIXED DATA
;
;******************************************************************************
ifdef DEBUG_RETAIL
sBegin  DataFix
        globalW fDebugOutput, 0
sEnd    DataFix
endif

;******************************************************************************
;
;   NON FIXED DATA
;
;******************************************************************************
ifdef DEBUG
sBegin  Data
        globalW _fDebug, 0
sEnd    Data
endif

ifdef DEBUG

sBegin  CodeRes
        assumes cs,CodeRes
        assumes ds,nothing
        assumes es,nothing

;******************************************************************************
;
;   dprintf    - output a MMSYSTEM debug string with formatting
;
;   if the mmsystem global fDebug==0, no ouput will be sent
;
;==============================================================================
        assumes ds,Data
        assumes es,nothing

?PLM=0
cProc   dprintf, <FAR, C, PUBLIC>, <>
        ParmD   szFormat
        ParmW   Args
        LocalV  szBuffer, BUFFER_SIZE
cBegin
        cmp     [_fDebug],0
        jz      dprintf_exit

        lea     ax,szBuffer
        lea     bx,Args
        cCall   wvsprintf, <ss,ax, szFormat, ss,bx>

        lea     ax,szBuffer
        push    ss
        push    ax
        call    far ptr OutputDebugStr

dprintf_exit:

cEnd
?PLM=1

sEnd

endif

;******************************************************************************
;
;******************************************************************************
sBegin  CodeFix
        assumes cs,CodeFix
        assumes ds,nothing
        assumes es,nothing

        externW CodeFixDS                       ; in STACK.ASM
        externW CodeFixWinFlags

ifdef DEBUG

;******************************************************************************
;
;   dout       - output a MMSYSTEM debug string
;
;   if the mmsystem global fDebug==0, no ouput will be sent
;
;==============================================================================
        assumes ds,Data
        assumes es,nothing

public  dout
dout   proc far

        cmp     [_fDebug],0
        jnz     OutputDebugStr
        retf 4

dout  endp

endif; DEBUG

ifdef DEBUG_RETAIL  ; only need this in the DEBUG version!

;*****************************************************************************
;   @doc EXTERNAL DDK
;
;   @api void | OutputDebugStr | This function sends a debugging message 
;      directly to the COM1 port or to a secondary monochrome display 
;      adapter. Because it bypasses DOS, it can be called by low-level
;      callback functions and other code at interrupt time.
;
;   SYSTEM.INI
;
;   [mmsystem]
;       DebugOutput = 0 - output disabled
;                     1 - output goes to COM1 device
;                     2 - output goes to MONO monitor
;                     3 - output goes to OutputDebugString
;
;   @parm LPSTR | lpOutputString | Specifies a far pointer to a 
;      null-terminated string.
;
;   @comm This function is available only in the debugging version of 
;      Windows. The DebugOutput keyname in the [mmsystem] 
;      section of SYSTEM.INI controls where the debugging information is 
;      sent. If DebugOutput is 0, all debug output is disabled. If DebugOutput
;      is 1, debug output is sent to the COM1 port. If DebugOutput is 2, debug
;      output is sent to a secondary monochrome display adapter.
;
;      To print the contents of a register, use the pound sign ("#") followed
;      by one of the following register designations: "ax", "bx", "cx", "dx", 
;      "si", "di", "bp", "sp", "al", "bl", "cl", "dl". For example, to print
;      the stack pointer and accumulator registers, pass the following string 
;      to <f OutputDebugStr>: "SP=#sp\r\nAX=#ax\r\n".
;*****************************************************************************

;*****************************************************************************
;   This function is basicly the same as OutputDebugString() in KERNEL.
;   except for the following:
;
;   output always goes directly to the COM port (never to the debugger or AUX:)
;   it is callable at interupt time (because it does not go through DOS)
;
;   it also outputs directly to the Mono monitor (iff fDebugOutput==2)
;
;   DESCRIPTION:    outputs a string to the COM port
;
;   ENTRY:          szString - string to output
;
;   EXIT:
;       none
;   USES:
;       flags
;
;==============================================================================
        assumes ds,nothing
        assumes es,nothing

cProc   OutputDebugStr, <FAR, PASCAL, PUBLIC>, <>
        ParmD   szString
        localV  buffer,BUFFER_SIZE
        localB  DebugOut
cBegin
        push    ds
        push    ax

        mov     ds,[CodeFixDS]
        assumes ds,DataFix

        mov     ax,[fDebugOutput]
        or      ax,ax
        mov     DebugOut,al

        pop     ax
        pop     ds
        assumes ds,nothing

        jz      ods_exit_quick

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
        test    cs:[CodeFixWinFlags],WF_CPU286
        jz      pusha_386
pusha_286:
        pusha
        push    0               ; push gs
        push    0               ; push fs
        jmp     short pusha_done
pusha_386:
	.386
        pushad
        push    gs
        push    fs
	.286
pusha_done:
	push	ds
        push    es

        mov     bx,sp                   ; SS:BX --> saved registers

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
        cld

        lds     si, szString
        push    ss
        pop     es
        lea     di,buffer
        mov     cx,BUFFER_SIZE

        call    format_string

        push    ss
        pop     ds
        lea     si,buffer
        mov     al,DebugOut

        cmp     al,1
        je      ods_out_com

        cmp     al,2
        jne     ods_out_win

ods_out_test_mon:
        mov     ax,__B000h
        mov     es,ax
        ;
        ; check for CVW running on the mono monitor, by looking at the
        ; screen @(0,2) for "Fi" with correct attribs (ie the file menu)
        ;
        ; we have to do it this way because we are at interupt time and
        ; can't call any KERNEL service.
        ;
        cmp     es:[4],7046h        ; F
        jne     ods_out_mon
        cmp     es:[6],7069h        ; i
        jne     ods_out_mon

ods_out_win:
        cCall   OutputDebugString, <ds,si>
        jmp     short ods_exit

ods_out_mon:
        call    out_mon
        jmp     short ods_exit

ods_out_com:
        call    out_com

ods_exit:
        pop     es
        pop     ds
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
        test    cs:[CodeFixWinFlags],WF_CPU286
        jz      popa_386
popa_286:
        add     sp,4                ; pop fg and gs
        popa
        jmp     short popa_done
popa_386:
        .386
        pop     fs
        pop     gs
        popad
	.286
popa_done:
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
ods_exit_quick:
cEnd

;******************************************************************************
;
;   out_com
;
;   DESCRIPTION:    Reprograms COM and outputs a character (stolen from DEB386).
;
;   ENTRY:	    DS:SI - string to output
;                   DX - COM port base (COM1: or COM2:)
;   EXIT:
;
;   USES:
;
;==============================================================================
        assumes ds,nothing
        assumes es,nothing

UR_DAT	equ	0000h		; Data port
UR_IEN	equ	0001h		; Interrupt enable
UR_IER	equ	0002h		; interrupt ID
UR_LCR	equ	0003h		; line control registers
UR_MCR	equ	0004h		; modem control register
UR_LSR	equ	0005h		; line status register
UR_MSR	equ	0006h		; modem status regiser
UR_DLL	equ	0000h		; divisor latch least sig
UR_DLM  equ     0001h           ; divisor latch most sig

; -------------------------------------------------------
; Delay for I/O Instructions...

IO_Delay MACRO
	jmp	short $+2
        jmp     short $+2
	ENDM

out_com proc    near

        mov     ax,__0040h          ; get first com port address from BIOS area
        mov     es,ax
        assumes es,nothing
        mov     dx,es:[0]

        or      dx,dx               ; no com port, get out fast!
        jz      out_com_exit

	add	dx, UR_LSR

out_com_loop:

Wait_Til_Ready:
	in	al, dx
	IO_Delay
	test	al, 020h
	jz	Wait_Til_Ready
;
;   Crank it out!
;
	add	dx, UR_DAT - UR_LSR
	lodsb
	or	al,al
	jz	out_com_exit
	out	dx, al
	sub	dx, UR_DAT - UR_LSR
	IO_Delay
	jmp	short out_com_loop

out_com_exit:
	ret

out_com endp

;******************************************************************************
;
;   out_mon
;
;   DESCRIPTION:    output a character to the mono monitor
;
;   ENTRY:	    DS:SI - string to output
;                   ES    -> __B000h
;   EXIT:
;
;   USES:
;
;==============================================================================
        assumes ds,nothing
        assumes es,nothing

out_mon proc    near
        mov     ah,DEFATTR

        mov     di,LASTLINE
        mov     cx,es:[LASTLINE+SCREENBYTES]
        cmp     cx,SCREENBYTES
        jae     out_mon_loop
        add     di,cx

out_mon_loop:
	lodsb

	or	al,al
	je	out_mon_exit
        cmp     al,10
        je      out_mon_lf
        cmp     al,13
        je      out_mon_cr

        stosw

        cmp     di,LASTLINE+SCREENBYTES
	jb	out_mon_loop

out_mon_lf:
        push    si
        push    ds

        push    es
        pop     ds

        xor     di,di
        mov     si,SCREENBYTES
        mov     cx,(SCREENHEIGHT-1)*SCREENWIDTH
        rep     movsw

        mov     al,' '
        mov     cx,SCREENWIDTH
        rep     stosw

        pop     ds
        pop     si
out_mon_cr:
	mov	di,LASTLINE
        jmp     short out_mon_loop

out_mon_exit:
        sub     di,LASTLINE
        mov     es:[LASTLINE+SCREENBYTES],di
	ret

out_mon endp

;******************************************************************************
;
;   format_string
;
;   DESCRIPTION:    takes a sting and formats it, replacing all #reg with
;		    the value of the register.
;
;   ENTRY:	    DS:SI - string to format
;                   ES:DI - formated string.
;                   CX    - max size.
;   EXIT:
;
;   USES:
;
;==============================================================================
        assumes ds,nothing
        assumes es,nothing

format_string proc near

        dec     cx                      ; leave room for a '\0'
fs_loop:
        lodsb
	cmp	al,'#'
	je	fs_register
	stosb
	or	al,al
        loopnz  fs_loop
fs_death:
        xor     al,al
        stosb
	ret

fs_register:
        cmp     cx,8
        jle     fs_death
        push    cx
        push    di
        call    Out_Register
        pop     ax
        pop     cx
        sub     ax,di
        add     cx,ax
        jle     fs_death
        jg      fs_loop

format_string endp

;******************************************************************************
;
;   Out_Register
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

Out_Register    proc    near

        call    Get_Register
        jnc     or_not_reg

        cmp     cl, 2                       ; Q: Word output?
	jb	SHORT or_Out_Byte	    ;	 display byte
	je	SHORT or_Out_Word	    ;	 display word
or_Out_DWord:
        xchg    dx,ax
	call	Out_Hex_Word		    ; Display AX in hex
        xchg    dx,ax
or_Out_Word:
        jmp     Out_Hex_Word                ; Display AX in hex

or_Out_Byte:
	xchg	al, ah			    ; swap bytes to print just
        jmp     Out_Hex_Byte                ; the low one!

or_not_reg:
	movsb
	ret

Out_Register    endp

;******************************************************************************
;
;   Get_Register
;
;   DESCRIPTION:
;
;   ENTRY:
;       DS:SI   --> input register (ie "#ax")
;       SS:BX   --> saved registers (push es,ds,fs,gs,pusha)
;   EXIT:	    Carry set if register value found
;                       DX:AX = register value
;                       CL    = value size   (1, 2, 4)
;
;   USES:
;
;==============================================================================

Reg_Offset_Table LABEL WORD                     ; Order of PUSHA
        dw      "ES"
        dw      "DS"
        dw      "FS"
        dw      "GS"
        dw      "DI"
	dw	"SI"
	dw	"BP"
	dw	"SP"
	dw	"BX"
	dw	"DX"
	dw	"CX"
        dw      "AX"

Get_Register    proc    near
        and     bx,not 1
        push    di

	push	si			    ; Save string pointer
	xor	ax, ax			    ; Zero AX
        mov     cl, 2                       ; CL = 2 (assume word output)

        lodsw                               ; Get 1st char
        and     ax, not 2020h               ; upper case it
        xchg    al, ah                      ; Move 1st char to AH

        cmp     ah,'E'
	jne	OSC1_NORMAL_REG
        add     cl,cl
	mov	ah,al
	lodsb				    ; get real
        and     al,not 20h                  ; upper case it

        cmp     ah,'S'                      ; handle #es and #esi
        jne     OSC1_Reg_Search
        cmp     al,'I'
        je      OSC1_Reg_Search
        dec     si
        mov     al,ah
        mov     ah,'E'
        shr     cl,1

OSC1_NORMAL_REG:
        cmp     al,'L'                      ; is it AL
        je      @f
        cmp     al,'H'                      ; is it AH
        jne     OSC1_WORD
        inc     bx
@@:     mov     cl,1
        mov     al, 'X'
OSC1_WORD:

OSC1_Reg_Search:
	xor	di, di			    ; DI = 0
OSC1_Special_Loop:
	cmp	ax, Reg_Offset_Table[di]    ; Q: Is this the register?
	je	SHORT OSC1_Out_Reg	    ;	 Y: Output it
        add     di,2                        ;    N: Try the next one
        cmp     di,12*2                     ; Size of a pusha + ds + es
        jb      OSC1_Special_Loop           ;

OSC1_Ignore_Special:			    ; OOPS!  backup and ignore special
	pop	si			    ; Restore original string ptr
	dec	si			    ; back up to special char
	clc
	jmp	short gr_exit

OSC1_Out_Reg:
        test    cs:[CodeFixWinFlags],WF_CPU286
        jnz     Out_Reg286
	cmp	al,'S'			    ; segment reg?
        je      @f
        sub     di,4
	shl	di,1
@@:     mov     ax, ss:[bx+di][0]           ; AX = Value to output (low)
        mov     dx, ss:[bx+di][2]           ; DX = Value to output (high)
Out_Done:
	add	sp, 2			    ; Trash pushed SI
	stc
gr_exit:
        pop     di
        ret

Out_Reg286:
        mov     ax, ss:[bx+di][0]           ; AX = Value to output (low)
        xor     dx,dx
        jz      Out_Done

Get_Register    endp

;******************************************************************************
;
;   Out_Hex_Word
;
;   Outputs the value in AX to the COM port in hexadecimal.
;
;------------------------------------------------------------------------------

Out_Hex_Word	proc	near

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

Out_Hex_Word	endp

;******************************************************************************
;
;   Out_Hex_Char
;
;   Outputs the low nibble in AL to the COM port.
;
;------------------------------------------------------------------------------

Hex_Char_Tab LABEL BYTE
	db	"0123456789ABCDEF"

Out_Hex_Char	proc	near

	push	ax
	push	bx
	mov	bx, ax
	and	bx, 1111b
	mov	al, Hex_Char_Tab[bx]
	stosb
	pop	bx
	pop	ax
	ret

Out_Hex_Char	endp

else; DEBUG

;
;   in the retail version stub out the OutputDebugStr function
;
cProc   OutputDebugStr, <FAR, PASCAL, PUBLIC>, <>
;       ParmD   szString
cBegin  nogen

        retf 4

cEnd    nogen

endif; DEBUG_RETAIL

sEnd
end
