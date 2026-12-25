;**** Enable.asm ***********************************************************
;                                                                          *
;   Copyright (C) 1983,1984 by Microsoft Inc.                              *
;                                                                          *
;***************************************************************************
;
;	History -- last first
;
;	22 jun 89	peterbe		Renamed wait: to lWait:
;	19 jun 89	------		Received from Olivetti
;
;***************************************************************************

        TITLE   Enable - enable mouse interrupts

include kbdmouse.inc

sBegin  DATA        ; Beginning of data segment

	EXTRN	    InquireData:WORD
        EXTRN       event_proc:DWORD
        EXTRN       enabled:WORD
	EXTRN	    attmouse_int:FAR
	EXTRN	    keybd_int:DWORD
	EXTRN	    logitech_present:WORD
	EXTRN	    mouse_mode:WORD
	EXTRN	    mode2:BYTE
	EXTRN	    DataCodeAlias:WORD


sEnd    DATA        ; End of data segment

sBegin  CODE        ; Beginning of code segment
assumes CS,CODE
assumes DS,DATA

	externFP	AllocDStoCSAlias

;
; Enable( eventProc ) - enable hardware mouse interrupts, with the passed
; procedure address being the target of all mouse events.
;
cProc   Enable,<PUBLIC,FAR>,<si,di>
        Parmd   eventProc

cBegin  Enable

; get a code seg alias for the data segment

	cCall	AllocDStoCSAlias,<ds>	;get a code seg alias for DS
	mov	DataCodeAlias,ax	;save it

; Save away passed address of event procedure

        les     bx,eventProc
        mov     WORD PTR [event_proc],bx
        mov     WORD PTR [event_proc+2],es

; All done, if reenabling a different event procedure
        cmp     [enabled],0
	jnz	done

; Is Mouse 6300 referenced in WIN.INI

	cmp	[InquireData].msExists,0
	jz	done

; save away current kbd vector
	mov	ax,3509h
	int	21h
	mov	word ptr [keybd_int],bx
	mov	word ptr [keybd_int+2],es

; point keyboard interrupt to the mouse driver
	mov	ax,2509h
	mov	dx, dataOFFSET attmouse_int
	push	ds			;save
	mov	ds,DataCodeAlias	;code alias for data seg
	int	21h
	pop	ds			;restore ds

; see if logitech driver present
	cmp	[logitech_present],0
	jz	mymode2
	mov	ax,33			; set mode 2
	xor	bx,bx
	int	33h
	jmp	endmode2	

; change to mode 2 ('mouse-base' or graphics mode -- mouse motion sends
; delta-x/delta-y sequence of bytes.  This also sets the scan codes for
; the mouse buttons.
;
mymode2:
	lea	bx,mode2
	mov	cx,5
	Call	SetMode
endmode2:
	mov	[enabled],-1
done:
cEnd    Enable

public	SetMode
SetMode proc	near
        EnterCrit
sndout:
	in	al,KBD_STATUS
	test	al,00000010b
	jnz	sndout
	push	cx
	mov	cx,100
lWait:	loop	lWait
	pop	cx
	mov	al,[bx]
	out	KBD_DATA,al
	inc	bx
	loop	sndout
        LeaveCrit
	ret
SetMode endp

sEnd    CODE            ; End of code segment

END
