;***************************************************************************
;                                                                          *
;   Copyright (C) 1983,1984 by Microsoft Inc.                              *
;                                                                          *
;***************************************************************************
;
;	History -- last first
;
;	19 jun 89	------		Received from Olivetti
;
;***************************************************************************

        TITLE   Disable - disable mouse interrupts

include kbdmouse.inc

sBegin  DATA        ; Beginning of data segment

	EXTRN	    InquireData:WORD
        EXTRN       event_proc:DWORD
        EXTRN       enabled:WORD
	EXTRN	    keybd_int:DWORD
	EXTRN	    logitech_present:WORD
	EXTRN	    mouse_mode:WORD
	EXTRN	    mode1:BYTE
	EXTRN	    mode1d:BYTE
	EXTRN	    exit_mode:WORD
	EXTRN	    DataCodeAlias:WORD

sEnd    DATA        ; End of data segment

sBegin  CODE        ; Beginning of code segment
assumes CS,CODE
assumes DS,DATA
	EXTRN	SetMode:Near
	EXTRN	FreeSelector:FAR

; Disable() - disable hardware mouse interrupts, restoring
; the previous mouse interrupt handlers.
;
cProc   Disable,<PUBLIC,FAR>,<si,di>

cBegin  Disable

; Do nothing if not enabled
        cmp     [enabled],0
	jz	done

; see if 6300 mouse is enabled.

	cmp	[InquireData].msExists,0
	jz	done

; switch mouse modes
	cmp	[logitech_present],0	; is Logitech driver here?
	jz	default			; no, use our default
	mov	ax,33			; restore entry mode
	mov	bx,[mouse_mode]		
	int	33h			
	jmp short defaultend

; do mode 1
default:
	lea	bx,mode1		; keybase mode
	cmp	exit_mode,0
	jnz	ResetMode
	lea	bx,mode1d		; keybase mode disabled
ResetMode:
	mov	cx,10
	call	SetMode

; reset keyboard interrupts
;
defaultend:
	mov	ax,2509h
	push	ds
	lds	dx,[keybd_int]
	int	21h
	pop	ds

; now release the code seg alias for the data segment that we had allocated

	cCall	FreeSelector,<DataCodeAlias>	;free it

	mov	[enabled],0

done:

cEnd    Disable

sEnd    CODE            ; End of code segment

END
