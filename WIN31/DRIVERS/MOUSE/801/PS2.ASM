	page	,132
;-----------------------------Module-Header-----------------------------;
; Module Name:	PS2.ASM
;
; Windows mouse driver data and initialization routines for using the
; PS/2 mouse port.
;
; Created: 21-Aug-1987
; Author:  Mr. Mouse [mickeym], Walt Moore [waltm]
;
; Modifications:
;
; 10-Sep-1991  jimmat  Incorporated code to handle PS/2 mouse interrupts
; directly instead of using BIOS call back.  This handler is used for
; Standard mode--386 Enhanced mode continues to use the BIOS call back.
; (for now).
;
; 28-Mar-1990  jimmat  Also disabled interrupts on Int 33h enable
; call from ps2_disable routine.  This has the same problem as the Int 15h
; calls documented below (in this case, it's the DOS mouse driver making
; the Int 15h calls, not the Windows driver).
;
; 07-Feb-1990. -by- Jim Mathews [jimmat] & Amit Chatterjee [amitc]
; Across all INT 15H calls in the enable and disable procedures we will
; mask off all interrupts but for IRQ 1 & 2. This was done to fix a bug that
; occured on TANDY 2500XL machines. 
;
; On these machines the mouse port communicates with the 8042 keyboard 
; controller which is also used by HIMEM.SYS to toggle the state of the A20
; line. A command byte that is output to the 8042 and is intended for the 
; mouse port is preceeded by a special 'escape' byte (D4H) which tells the
; 8042 that the next byte is for the mouse. If an interrupt causes the DOSX
; to switch to protected mode after the escape byte has been output but before
; the actual mouse command could be output, then DOSX would program the 8042
; to enable the A20 line and make the 8042 lose the synchronization with the
; BIOS code. To take care of this problem we disble all interrupts but for
; IRQ 1 & 2 when we make INT 15H mouse related calls.
;
; Copyright (c) 1986,1987  Microsoft Corporation
;
; Exported Functions:
;	None
; Public Functions:
;	ps2_enable
;	ps2_disable
;	ps2_search
; Public Data:
;	None
; General Description:
;	This module contains the functions to find, enable, disable,
;	and process interrupts for an 8255 Bus Mouse.
;-----------------------------------------------------------------------;

	title	PS/2 Mouse Hardware Dependent Code

	.xlist
	include cmacros.inc
	include mouse.inc
	.list


	??_out	PS2


	externNP hook_us_in		;Hook us into our interrupt
	externNP unhook_us		;Hook us out of our interrupt
IFNDEF	WIN20
	externFP GetSystemMsecCount
	externFP GetPrivateProfileInt
ENDIF


GET_DOS_VERSION equ	30h		;Int 21h, get dos version number
PT_DEV_PRES	equ	00000100b	;Pointing device is installed


;	Subfunctions to int 15h

I15_GET_CONFIG		equ	0C0h	;Get configuration
I15_MOUSE_SUBFUNC	equ	0C2h	;Mouse subfunction to int 15h

PS2MSF_ENAB_DISAB	equ	0	;  Enable/Disable subfunction
PS2MSF_RESET		equ	1	;  Reset
PS2MSF_SET_SAMPLE	equ	2	;  Set sample rate
PS2MSF_SET_RES		equ	3	;  Set resolution
PS2MSF_GET_DEVICEID	equ	4	;  Get device ID
PS2MSF_INIT		equ	5	;  Initialize subfunction
PS2MSF_SET_SCALING	equ	6	;  Set scaling
PS2MSF_INSTALL_IH	equ	7	;  Install interrupt handler

;	parameters for the subfunctions, usually passed in BH

PS2M_PACKET_SIZE	equ	3	;Use three byte packets for mouse
PS2M_TRANS_ERROR	equ	4	;Transmission error code
PS2M_CNTS_PER_MM	equ	3	;3 count per mm = ~ 200 ppi
PS2M_DISABLE		equ	0	;Disable the mouse
PS2M_ENABLE		equ	1	;Enable the mouse
PS2M_SCALING		equ	1	;1:1 scaling
PS2M_SAMPLING_10	equ	0	;10 reports per second
PS2M_SAMPLING_40	equ	2	;40 reports per second
PS2M_SAMPLING_100	equ	5	;100 reports per second
PS2M_BALLPOINT_ID	equ	2	;Device ID for Ballpoint.


;	PS_2 status byte definition

PS2_B1_STATUS	equ	00000001b	;Status of left button
PS2_B2_STATUS	equ	00000010b	;Status of right button
;		equ	00000100b
;		equ	00001000b
PS2_NEG_X	equ	00010000b	;X delta is negative
PS2_NEG_Y	equ	00100000b	;Y delta is negative

;	8042 keyboard controller equates

DATA_8042	equ	60h		;8042 data port
STATUS_8042	equ	64h		;8042 status port
CMD_8042	equ	64h		;8042 command port

DATA_AVAIL	 equ	01h		;Data available status bit
IN_BUF_FULL	 equ	02h		;Input buffer full status bit
AUX_OUT_BUF_FULL equ	20h		;Aux output buffer full status bit

DISABLE_AUX	equ	0A7h		;Disable aux interface command
ENABLE_AUX	equ	0A8h		;Enable aux interface command

;	PS/2 state equates

STATE_WAIT_FOR_DATA	EQU	01h	;Wait for a packet of data before
					; grabbing all interrupts.
STATE_EOI_NEXT_TIME	EQU	02h	;Next interrupt we start doing EOI's
					; ourselves.
STATE_REVERT_TO_BIOS	EQU	03h	;Nonstandard hardware, revert to using
					; BIOS for mouse data


sBegin	Data

externW	WinFlags			;Windows environment flags.
externB vector				;Vector # of mouse interrupt
externB mouse_flags			;Various flags as follows
externW enable_proc			;Address of routine to	enable mouse
externW disable_proc			;Address of routine to disable mouse
externB device_int			;Start of mouse specific int handler
externW IntCS				;CS alias for Data Segment
externB fBallpoint			;Ballpoint presence flag
externB	fPhoenixBIOS			;Use BL aot BH for PS/2 GetDeviceID.
externW ResetRoutine			;Address of routine to reset mouse.

IFDEF	DBGCODE
externB	PS2IDBefore			;ID before Ballpoint mode.
externB	PS2IDAfter			;ID after Ballpoint mode.
ENDIF	; DBGCODE

sEnd	Data


sBegin	Code
assumes cs,Code

IFNDEF	WIN20
szIniFile	db	'SYSTEM.INI',0
szSection	db	'Standard',0
szSyncTime	db	'MouseSyncTime',0
ENDIF

page

;	This is the start of the data which will be copied into
;	the device_int area reserved in the data segment.  For
;	386 Enhanced mode only.

PS2_START	equ	this word


;--------------------------Interrupt-Routine----------------------------;
; ps2_int - Mouse Interrupt Handler for the PS/2 Mouse under
;	    386 Enhanced mode Windows.
;
; This is the handler for the interrupt generated by the PS/2
; mouse.  It will reside in the Data segment.
;
; Entry:
;	DS = Data
; Returns:
;	AX = status
;	BX = delta X
;	CX = delta Y
; Error Returns:
;	None
; Registers Preserved:
;	SI,DS,ES,BP
; Registers Destroyed:
;	AX,BX,CX,DX,DI,FLAGS
; Calls:
;	None
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing


PS2_PROC_START	equ	$-PS2_START	;Delta to this procedure
		.errnz	PS2_PROC_START	;Must be first

ps2_int proc	near

	mov	bx,wptr device_int[PS2_DELTA_X]
	if2
	.errnz	PS2_DELTA_Y-PS2_DELTA_X-1
	endif

	mov	al,bptr device_int[PS2_STATUS]
	push	ax

	mov	cl,3			;LR=button, XY=sign
;					;AX = xxxxxxxx xxYXxxRL
	shl	al,cl			;AX = xxxxxxxx XxxRL000, Carry=Y
	sbb	dh,dh			;Set sign of Y motion.
	mov	dl,bh			;DX=Y motion.
	neg	dx			;They're backwards.
	shl	al,1			;AX = xxxxxxxx xxRL0000, Carry=X
	sbb	bh,bh			;BX=X motion.

	pop	ax			;Restore button status.
	cmp	[fBallpoint],0		;Are we on a Ballpoint?
	jnz	process_ballpoint	;Yes, process for it.
	and	al,00000011b		;Keep only button status.
	jmp	short process_buttons

process_ballpoint:
	dec	cx			;CL=2.
	shl	bl,1			;Get x7 into proper place.
	shl	al,cl			;x7 in carry.
	rcr	bl,1			;BX=correct X motion.
	shr	al,cl			;Move button status back.
	and	al,00001111b		;Keep button status.

process_buttons:
	cbw				;AX=00000000 00004231
	xchg	ax,bx			;Get button status into form 00002413.
	mov	bl,device_int[BUTTON_XLATE][bx]
	xchg	ax,bx
	mov	cx,dx			;CX=Y motion

	and	[mouse_flags],NOT MF_DATA ; Clear data flag.
	ret

ps2_int endp

;	PS2_DELTA_X is where the delta X returned by the PS2 mouse
;	handler will be stored.

PS2_DELTA_X	equ	$-PS2_START	;Delta to this byte
		db	0

;	PS2_DELTA_Y is where the delta Y returned by the PS2 mouse
;	handler will be stored.

PS2_DELTA_Y	equ	$-PS2_START	;Delta to this byte
		db	0

;	PS2_STATUS is where the status returned by the PS2 mouse
;	handler will be stored.

PS2_STATUS	equ	$-PS2_START	;Delta to this byte
		db	0

page

;	BUTTON_XLATE is used to transform button status from the
;	 form 00004231 to 00002413.

BUTTON_XLATE	equ	$-PS2_START	;Delta to this table.

	db	0000b			; 0000 -> 0000
	db	0010b			; 0001 -> 0010
	db	0001b			; 0010 -> 0001
	db	0011b			; 0011 -> 0011

	db	1000b			; 0100 -> 1000
	db	1010b			; 0101 -> 1010
	db	1001b			; 0110 -> 1001
	db	1011b			; 0111 -> 1011

	db	0100b			; 1000 -> 0100
	db	0110b			; 1001 -> 0110
	db	0101b			; 1010 -> 0101
	db	0111b			; 1011 -> 0111

	db	1100b			; 1100 -> 1100
	db	1110b			; 1101 -> 1110
	db	1101b			; 1110 -> 1101
	db	1111b			; 1111 -> 1111

page
;--------------------------Interrupt-Routine----------------------------;
; ps2_soft_int - Mouse Interrupt Handler for the PS/2 Mouse
;
; This is the back end interrupt handler for the PS/2.	This is the
; routine that the BIOS will call when it finally passes the mouse
; event on to the installed handler.
;
; This routine just stores the passed data and sets a flag for the
; front end indicating that there is mouse data available.  This
; is required since the BIOS handler will not issue reenable mouse
; interrupts until this routine returns, which would allow interrupts
; to be missed.
;
; Entry:
;	byte ptr ss:[sp][0Ch] = status
;	byte ptr ss:[sp][0Ah] = delta X
;	byte ptr ss:[sp][08h] = delta Y
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	All
; Registers Destroyed:
;	None
; Calls:
;	None
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

PS2_SOFT_START	equ	$-PS2_START	;Delta to this procedure

ps2_soft_int	proc	far

;	Great care was taken to not have any labels in the following
;	code to prevent the stupid assembler from complaining (yes,
;	we have to deal with MASM ourselves).

	assumes cs,Code
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

status	equ	byte ptr [bp+0ch]
delta_x equ	byte ptr [bp+0ah]
delta_y equ	byte ptr [bp+08h]

	push	bp
	mov	bp,sp
	push	ax
	push	ds
IFDEF	WIN20
	mov	ax,cs
ELSE	;NOT WIN20
	mov	ax,_DATA
ENDIF	;NOT WIN20
	mov	ds,ax
	mov	al,delta_x
	mov	ah,delta_y
	mov	wptr device_int[PS2_DELTA_X],ax
	.errnz	PS2_DELTA_Y-PS2_DELTA_X-1
	mov	al,status
	mov	bptr device_int[PS2_STATUS],al
	or	[mouse_flags],MF_DATA
	pop	ds
	pop	ax
	pop	bp
	ret				;Will restore the flags for us

ps2_soft_int	endp


PS2_INT_LENGTH	= $-PS2_START		;Length of code to copy
	.errnz	PS2_INT_LENGTH gt MAX_INT_SIZE

display_int_size  %PS2_INT_LENGTH
page

;------------------------------------------------------------------------
;	This is the start of the data which will be copied into
;	the device_int area reserved in the data segment.  This is
;	for Standard mode only!

; Note that in Standard mode, we have to coordinate our processing of
;	interrupts directly with the commands that we issue to the mouse.
;	If we do not, we grab interrupts that were meant for the BIOS, and
;	the BIOS fails the calls that we make.
;
; As well, there is a window between when we enable the mouse to start
;	sending packets and when we start to process the interrupts
;	directly. If a mouse packet starts in that window, the BIOS will
;	handle the first byte(s) of the packet and we will grab the last
;	byte(s) of the packet. Since we think they are the start of a
;	packet, the mouse is now out of sync.
;
; If the mouse interface is not hardware compatible with a PS/2, the
;	driver will revert to using the BIOS interface rather than
;	handling the hardware interrupts directly.  For example, the
;	TI TravelMate 3000 has a PS/2 style mouse, but the data doesn't
;	come through the AUX port of the 8042 interface.

STD_PS2_START	equ	this word


;--------------------------Interrupt-Routine----------------------------;
; std_ps2_int - Mouse Interrupt Handler for the PS/2 Mouse under
;		Standard mode Windows.
;
; This is the handler for the interrupt generated by the PS/2
; mouse.  It will reside in the Data segment.
;
; Entry:
;	DS = Data
; Returns:
;	AX = status
;	BX = delta X
;	CX = delta Y
; Error Returns:
;	None
; Registers Preserved:
;	SI,DS,ES,BP
; Registers Destroyed:
;	AX,BX,CX,DX,DI,FLAGS
; Calls:
;	None
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing


STD_PS2_PROC_START	equ	$-STD_PS2_START		;Delta to this procedure
			.errnz	STD_PS2_PROC_START	;Must be first

std_ps2_int	proc	near

; If we aren't in a special state, just process this interrupt normally.

	mov	al, bptr device_int[STD_PS2_STATE]

	cmp	al, STATE_REVERT_TO_BIOS	;dropped back to BIOS handler?
	je	packet_complete 		;  Yup

	or	al, al				;state == 0? (normal)
	jz	normal_interrupt		;  Yup

	cmp	al, STATE_WAIT_FOR_DATA
	jne	state_eoi

; We were waiting for a packet of data and we have received it. Update
;  mouse_flags and the state and then process this packet of data.

state_waiting:
	and	[mouse_flags],NOT (MF_CALL_PREVIOUS+MF_DATA)
	mov	bptr device_int[STD_PS2_STATE],STATE_EOI_NEXT_TIME
	jmp	short packet_complete

; We were in the state where we are to start doing EOI's ourselves. Update
;  mouse_flags and the state and then process this interrupt.

state_eoi:
	and	[mouse_flags],NOT MF_NO_EOI
	mov	bptr device_int[STD_PS2_STATE],0

normal_interrupt:

; Check if the "AuxOutputBufferFull" bit is set in the 8042 status
; register.  If not, this isn't our interrupt and it must be chained
; on to the previous handler.

	in	al,STATUS_8042
	and	al,AUX_OUT_BUF_FULL + DATA_AVAIL
	cmp	al,AUX_OUT_BUF_FULL + DATA_AVAIL
	je	OurInt

	or	[mouse_flags],MF_CHAIN_INT	;Not ours, tell caller to chain.
	ret

OurInt:

IFDEF	IS_THIS_USEFUL	;------------------------------------------------

; Check for the InputBufferFull bit to be set in the 8042 Status Register.
; This is in preparation for disabling the Auxiliary port (which controls
; the mouse) in the 8042.

	mov	cx,300			;Put a limit on how many times we check.
@@:
	in	al,STATUS_8042		;Get the status byte.
	test	al,IN_BUF_FULL		;Is InputBufferFull bit set?
	jz	MIDisableMouse		;Nope, the 8042 has data ready for us.
	loop	@B			;Yes, go wait for 8042 to finish.
	jmp	short MIReadMouseData	;Oops, never cleared, skip the disable.

MIDisableMouse:
	mov	al,DISABLE_AUX		;8042 Command: Disable Mouse Interface.
	out	CMD_8042,al
	io_delay

MIReadMouseData:
	in	al,STATUS_8042		;If the "AuxOutputBufferFull" bit is
	test	al,AUX_OUT_BUF_FULL	; still set, we will read in the byte
	in	al,DATA_8042		; of data and use it, otherwise the
	jnz	MIDataByteHandler	; data is invalid.
	xor	al,al			; ...

MIDataByteHandler:
ELSE
	in	al,DATA_8042		;Read in the byte of data.
ENDIF	;----------------------------------------------------------------

; We've got a byte of data!  Now, see if we've got a complete packet (ie: we've
; gotten three consecutive interrupts, the first containing the "status byte"
; (which contains the button events), the second containing the DeltaX, and
; the last containing the DeltaY value).

; If SYSTEM.INI/[Standard]/MouseSyncTime= != 0, see if it's been that many
; milliseconds since the last mouse interrupt.	If so force the start of
; a new mouse packet.  This allows the mouse to stay in sync if a mouse
; interrupt should be missed.

	xor	bx, bx
IFNDEF	WIN20
	mov	cx, wptr device_int[STD_PS2_SYNC_TIME]
	jcxz	std_norm_packet

	push	ax				; save mouse data
	call	GetSystemMsecCount		; calc time since last mouse int
	xor	bx, bx
	mov	cx, ax
	xchg	cx, wptr device_int[STD_PS2_LAST_BYTE_TIME]
	sub	ax, cx
	mov	cx, dx
	xchg	cx, wptr device_int[STD_PS2_LAST_BYTE_TIME+2]
	sbb	dx, cx
	pop	cx
	xchg	ax, cx				; al = mouse data
	jnz	std_new_packet
	cmp	cx, wptr device_int[STD_PS2_SYNC_TIME]	; long enough to start
	jae	std_new_packet				;   a new packet?
ENDIF

std_norm_packet:

	mov	bl,device_int[STD_PACKET_COUNT]

std_new_packet:

	mov	device_int[STD_PACKET_DATA][bx],al
	inc	bx
	mov	device_int[STD_PACKET_COUNT],bl

	mov	ah,bl		       ;Assume incomplete packet (flag 4 caller)
	cmp	bl,3		       ;If it isn't complete, enable the mouse
	jl	EnableAndExit	       ; and exit.

; Get the data from the completed three byte packet.

packet_complete:
	mov	bptr device_int[STD_PACKET_COUNT],0	;Reset index to 0.

	mov	bx,wptr device_int[STD_PS2_DELTA_X]
IF2
	.errnz	STD_PS2_DELTA_Y-STD_PS2_DELTA_X-1
ENDIF

	mov	al,bptr device_int[STD_PS2_STATUS]
	push	ax

	mov	cl,3			;LR=button, XY=sign
					;AX = xxxxxxxx xxYXxxRL
	shl	al,cl			;AX = xxxxxxxx XxxRL000, Carry=Y
	sbb	dh,dh			;Set sign of Y motion.
	mov	dl,bh			;DX=Y motion.
	neg	dx			;They're backwards.
	shl	al,1			;AX = xxxxxxxx xxRL0000, Carry=X
	sbb	bh,bh			;BX=X motion.

	pop	ax			;Restore button status.
	cmp	[fBallpoint],0		;Are we on a Ballpoint?
	jnz	std_process_ballpoint	;Yes, process for it.
	and	al,00000011b		;Keep only button status.
	jmp	short std_process_buttons

std_process_ballpoint:
	dec	cx			;CL=2.
	shl	bl,1			;Get x7 into proper place.
	shl	al,cl			;x7 in carry.
	rcr	bl,1			;BX=correct X motion.
	shr	al,cl			;Move button status back.
	and	al,00001111b		;Keep button status.

std_process_buttons:
	cbw				;AX=00000000 00004231
	xchg	ax,bx			;Get button status into form 00002413.
	mov	bl,device_int[STD_BUTTON_XLATE][bx]
	xchg	ax,bx
	mov	cx,dx			;CX=Y motion

EnableAndExit:

IFDEF	IS_THIS_USEFUL	;------------------------------------------------

; Check for the InputBufferFull bit to be set in the 8042 Status Register.
; This is in preparation for enabling the Auxiliary port (which controls
; the mouse) in the 8042.

	push	ax			;Save return values!
	push	cx			;...

	mov	cx,300			;Put a limit on how many times we check.
@@:
	in	al,STATUS_8042		;Get the status byte.
	test	al,IN_BUF_FULL		;Is InputBufferFull bit set?
	jz	SendReEnable		;Nope, the 8042 has data ready for us.
	loop	@B			;Yes, go wait for 8042 to finish.
	jmp	short @F

SendReEnable:
	mov	al,ENABLE_AUX		;8042 Cmd: Enable Mouse Events.
	out	CMD_8042,al
	io_delay
@@:
	pop	cx
	pop	ax

ENDIF	;----------------------------------------------------------------

	and	[mouse_flags],NOT MF_DATA ; Clear data flag.
	ret

std_ps2_int endp


; STD_PACKET_COUNT indicates which mouse data byte is expected next

STD_PACKET_COUNT equ	$-STD_PS2_START
		db	0

; STD_PACKET_DATA will store accumulated mouse data.  Individual bytes can
; be access at STD_PS2_STATUS, STD_PS2_DELTA_X, and STD_PS2_DELTA_Y.

STD_PACKET_DATA equ	$-STD_PS2_START

STD_PS2_STATUS	equ	$-STD_PS2_START
		db	0

STD_PS2_DELTA_X equ	$-STD_PS2_START
		db	0

STD_PS2_DELTA_Y equ	$-STD_PS2_START
		db	0

; STD_PS2_STATE will hold the current state to coordinate the interrupt
; handler with the mouse commands being issued.

STD_PS2_STATE	equ	$-STD_PS2_START
		db	0

IFNDEF	WIN20
STD_PS2_LAST_BYTE_TIME equ	$-STD_PS2_START
		dd	0

STD_PS2_SYNC_TIME equ	$-STD_PS2_START
		dw	0
ENDIF

;	STD_BUTTON_XLATE is used to transform button status from the
;	 form 00004231 to 00002413.

STD_BUTTON_XLATE    equ $-STD_PS2_START     ;Delta to this table.

	db	0000b			; 0000 -> 0000
	db	0010b			; 0001 -> 0010
	db	0001b			; 0010 -> 0001
	db	0011b			; 0011 -> 0011

	db	1000b			; 0100 -> 1000
	db	1010b			; 0101 -> 1010
	db	1001b			; 0110 -> 1001
	db	1011b			; 0111 -> 1011

	db	0100b			; 1000 -> 0100
	db	0110b			; 1001 -> 0110
	db	0101b			; 1010 -> 0101
	db	0111b			; 1011 -> 0111

	db	1100b			; 1100 -> 1100
	db	1110b			; 1101 -> 1110
	db	1101b			; 1110 -> 1101
	db	1111b			; 1111 -> 1111

page
;--------------------------Interrupt-Routine----------------------------;
; ps2_soft_int - Mouse Interrupt Handler for the PS/2 Mouse
;
; This is the back end interrupt handler for the PS/2.	This is the
; routine that the BIOS will call when it finally passes the mouse
; event on to the installed handler.
;
; This routine is not used in Std mode!
;
;-----------------------------------------------------------------------;

STD_PS2_SOFT_START  equ $-STD_PS2_START     ;Delta to this procedure

std_ps2_soft_int   proc far

; See equates in the enhanced mode software interrupt handler!
; Save the data away in the same place that we would build a packet
;  ourselves!

	push	bp
	mov	bp,sp
	push	ax
	push	ds
IFDEF	WIN20
	mov	ax,cs
ELSE	;NOT WIN20
	mov	ax,_DATA
ENDIF	;NOT WIN20
	mov	ds,ax

	mov	al,delta_x
	mov	ah,delta_y
	mov	wptr device_int[STD_PS2_DELTA_X],ax
	.errnz	STD_PS2_DELTA_Y-STD_PS2_DELTA_X-1
	mov	al,status
	mov	bptr device_int[STD_PS2_STATUS],al

	or	[mouse_flags],MF_DATA

; STATE_REVERT_TO_BIOS means we are always expecting mouse data from
; the BIOS interface.

	cmp	bptr device_int[STD_PS2_STATE],STATE_REVERT_TO_BIOS
	je	packet_set

; STATE_WAIT_FOR_DATA is set for the first mouse packet after being
; enabled.

	cmp	bptr device_int[STD_PS2_STATE],STATE_WAIT_FOR_DATA
	jne	@f

	and	[mouse_flags],NOT MF_CALL_PREVIOUS
	jmp	short packet_set

; Received an unexpected BIOS mouse notification!  This may happen
; if the mouse interface isn't hardware compatible with a PS/2 mouse.
; Revert back to using the BIOS mouse interface.

@@:
	mov	bptr device_int[STD_PS2_STATE], STATE_REVERT_TO_BIOS
	or	[mouse_flags], MF_CALL_PREVIOUS + MF_NO_EOI

packet_set:
	pop	ds
	pop	ax
	pop	bp
	ret

std_ps2_soft_int   endp


STD_PS2_INT_LENGTH  = $-STD_PS2_START		;Length of code to copy
	.errnz	STD_PS2_INT_LENGTH gt MAX_INT_SIZE

display_int_size  %STD_PS2_INT_LENGTH
page

;---------------------------Public-Routine------------------------------;
; ps2_search - Search for active PS/2 mouse port
;
; A search will be made for a mouse attached to a PS/2 via the
; keyboard/mouse port.
;
; Entry:
;	None
; Returns:
;	'C' set if found
;	  AX = address of interrupt routine if interrupt vector found
;	  SI = offset within the Code segment of the handler
; Error Returns:
;	'C' clear if not found
; Registers Preserved:
;	DS,BP
; Registers Destroyed:
;	AX,BX,DX,DI,SI,ES,FLAGS
; Calls:
;	int 15h
;	int 21h
;	int 11h
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data

		public	ps2_search
ps2_search	proc	near

	stc				;assume call might fail
	mov	ah,I15_GET_CONFIG	;Get configuration parameters
	int	15h
	jc	ps2_machine_not_found	;int 15 not supported

	mov	al,es:[bx][2]		;AL = system model byte

	mov	bl,71h			;71h is 8086 machine h/w int vector
;	mov	bh,09h			;09h is 8086 machine h/w irq #
	cmp	al,0FAh 		;8086 machine?
	je	ps2_machine_found	;  yes

	mov	bl,74h			;74h is 286/386 machines h/w int vector
;	mov	bh,0Ch			;0Ch is 286/386 machines h/w irq #
	cmp	al,0FCh 		;286 machines?
	je	ps2_machine_found	;  Yes
	cmp	al,0F8h 		;386 machines?
	jne	ps2_machine_not_found	;  No, wrong machine.

ps2_machine_found:
	mov	vector,bl		;Save vector #
	mov	ah,GET_DOS_VERSION	;Get DOS version
	int	21h
	cmp	al,3			;Check for DOS 3.x+
	jl	ps2_cant_use_it 	;Wrong DOS
	int	11h			;Check equipment table
	test	al,PT_DEV_PRES		;Pointing device installed?
	jz	ps2_cant_use_it 	; No, mouse hardware not present

	call	PS2BallpointTest	;Check if we have a Ballpoint.

	test	[WinFlags],WF_ENHANCED	;Under enhanced mode Windows?
	jnz	ps2_enhanced

	or	[mouse_flags],MF_ON_SLAVEPIC	;Std mode
	mov	si,CodeOFFSET std_ps2_int	;  uses this int routine
	mov	cx,STD_PS2_INT_LENGTH
	jmp	short @F

ps2_enhanced:
	or	[mouse_flags],MF_CALL_PREVIOUS + MF_NO_EOI
	mov	si,CodeOFFSET ps2_int
	mov	cx,PS2_INT_LENGTH
@@:
	mov	enable_proc,CodeOFFSET ps2_enable
	mov	disable_proc,CodeOFFSET ps2_disable
	mov	[ResetRoutine],CodeOFFSET PS2HardwareReset
	stc				;Show mouse was found
	ret

ps2_cant_use_it:
	mov	vector,-1		;Restore to "no mouse" value

ps2_machine_not_found:
	clc				;'C' clear shows not found
	ret

ps2_search	endp
page

;---------------------------Private-Routine-----------------------------;
; ps2_enable - Enable PS/2 Mouse
;
; The PS/2 mouse will be initialized and the interrupt vector hooked.
;
; Entry:
;	None
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,SI,DI,ES<FLAGS
; Calls:
;	PS2HardwareReset
;	hook_us_in
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

		public	ps2_enable	;Public for debugging
ps2_enable	proc	near

	call	PS2HardwareReset
	jc	ps2_leave		;Leave if error.

ps2_hook_us_in:
	call	hook_us_in		;Hook our vector.  Won't alter IRQ mask

; If Standard mode, read SYSTEM.INI/[Standard]/MouseSyncTime= value for
; auto resync'ing interval (in milliseconds). Zero == disabled.

IFNDEF	WIN20
	.286
	test	[WinFlags], WF_ENHANCED
	jnz	ps2_leave

	push	cs
	push	CodeOFFSET szSection
	push	cs
	push	CodeOFFSET szSyncTime
	push	500				; default = 500 ms.
	push	cs
	push	CodeOFFSET szIniFile
	cCall	GetPrivateProfileInt
	mov	wptr device_int[STD_PS2_SYNC_TIME], ax
	.8086
ENDIF

ps2_leave:
	ret

ps2_enable	endp

;---------------------------Private-Routine-----------------------------;
; PS2HardwareReset - Reset the PS/2 mouse
;
; The PS/2 mouse is reset and properly initialized.
;
; Entry:
;	None
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,SI,DI,ES<FLAGS
; Calls:
;	PS2BallpointTest
;	int 15h
; History:
;-----------------------------------------------------------------------;

	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

	public	PS2HardwareReset	;Public for debugging
PS2HardwareReset	PROC	NEAR

; If Standard mode, let BIOS handle all interrupts and
;  ignore any packets we get.

	test	[WinFlags],WF_ENHANCED
	jnz	@F
	or	[mouse_flags],MF_CALL_PREVIOUS+MF_NO_EOI
	mov	bptr device_int[STD_PS2_STATE],0

@@:
	call	PS2BallpointTest	;Let it do the INIT and RESET commands.
	jc	ps2_leave		;Leave if error.
					;CX is set correctly!

ps2_set_res:
	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_SET_RES
	mov	bh,PS2M_CNTS_PER_MM
	call	IssueMouseCommand	;Send command to mouse.
	jc	ps2_set_res

ps2_install_ih:
	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_INSTALL_IH
	push	IntCS			;ES:BX is software int handler address
	pop	es
	assumes es,nothing
	mov	bx,DataOFFSET device_int[PS2_SOFT_START]	;Enh mode
	test	[WinFlags],WF_ENHANCED
	jnz	@f
	mov	bx,DataOFFSET device_int[STD_PS2_SOFT_START]	;Std mode
@@:
	call	IssueMouseCommand	;Send command to mouse.
	jc	ps2_install_ih

; If Standard mode, flag that we are waiting for a packet of data to be
;  received before we will start handling all interrupts ourselves. Also,
;  clear the packet counter.

	test	[WinFlags],WF_ENHANCED
	jnz	@F
	mov	bptr device_int[STD_PS2_STATE],STATE_WAIT_FOR_DATA
	mov	bptr device_int[STD_PACKET_COUNT],0
@@:

ps2_scaling:
	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_SET_SCALING
	mov	bh,PS2M_SCALING
	call	IssueMouseCommand	;Send command to mouse.
	jc	ps2_scaling

ps2_samples:
	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_SET_SAMPLE
	mov	bh,PS2M_SAMPLING_40
	call	IssueMouseCommand	;Send command to mouse.
	jc	ps2_samples

ps2_enabling:
	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_ENAB_DISAB
	mov	bh,PS2M_ENABLE
	call	IssueMouseCommand	;Send command to mouse.
	jc	ps2_enabling

	ret

PS2HardwareReset	ENDP

;---------------------------Private-Routine-----------------------------;
; PS2BallpointTest - Test for presence of Ballpoint
;
; The PS/2 mouse will be placed into Ballpoint mode. This consists of
;	of doing the INIT and RESET commands, followed by setting the
;	sample rate to 10hz. A Get Device ID command is then issued to
;	determine if a Ballpoint is present.
;
; Entry:
;	None
; Returns:
;	Carry clear
;	CH		# retries left
;	CL		error code to do retry on
;	[fBallpoint]	True if we have a Ballpoint
; Error Returns:
;	Carry set
; Registers Preserved:
;	DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,SI,DI,ES,FLAGS
; Calls:
;	IssueMouseCommand
; History:
;-----------------------------------------------------------------------;

	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

		public	PS2BallpointTest	;Public for debugging
PS2BallpointTest	proc	near

	mov	[fBallpoint],0			;Assume no Ballpoint.
	mov	cx,20 shl 8 + PS2M_TRANS_ERROR	;# retries, error code

pbt_init:
	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_INIT
	mov	bh,PS2M_PACKET_SIZE
	call	IssueMouseCommand	;Send command to mouse.
	jc	pbt_init

pbt_reset:
	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_RESET
	call	IssueMouseCommand	;Send command to mouse.
	jc	pbt_reset

IFDEF	DBGCODE				;Get the ID before Ballpoint mode.

pbt_get_deviceID_debug:
	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_GET_DEVICEID
	call	IssueMouseCommand	;Send command to mouse.
	jc	pbt_get_deviceID_debug
	cmp	[fPhoenixBIOS],0	;Move the Device ID into BH if we
	je	@F			; were told to look for it in BL.
	xchg	bl,bh			; ...
@@:					; ...
	mov	[PS2IDBefore],bh	;Save Device ID before Ballpoint mode.

ENDIF	; DBGCODE

; We will set the sampling rate to 10hz. This has no effect on a
;	mouse, but causes a Ballpoint to start acting like a Ballpoint.

pbt_samples:
	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_SET_SAMPLE
	mov	bh,PS2M_SAMPLING_10
	call	IssueMouseCommand	;Send command to mouse.
	jc	pbt_samples

pbt_get_deviceID:
	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_GET_DEVICEID
	call	IssueMouseCommand	;Send command to mouse.
	jc	pbt_get_deviceID

	cmp	[fPhoenixBIOS],0	;Move the Device ID into BH if we
	je	@F			; were told to look for it in BL.
	xchg	bl,bh			; ...
@@:					; ...
IFDEF	DBGCODE
	mov	[PS2IDAfter],bh		;Save Device ID after Ballpoint mode.
ENDIF	;DBGCODE

	cmp	bh,PS2M_BALLPOINT_ID	;Is this a Ballpoint?
	jne	@F
	mov	[fBallpoint],bh
@@:
	clc				;Show no error.
	ret

PS2BallpointTest	endp

IssueMouseCommand	proc	near

	call	IssueInt15		;Do INT 15h with interrupts disabled.
	jnc	imc_leave		;No error.
	cmp	ah,cl			;Was it transmission error?
	jne	imc_failure		;No, abort.
	dec	ch			;Are we out of retries?
	jz	imc_failure		;Yes, abort.
	stc				;Flag to try command again.

imc_leave:				;Carry set/clear appropriately.
	ret

imc_failure:
	pop	ax			;Throw away return address.
	stc				;Show failure.
	ret				;Return to caller's caller.

IssueMouseCommand	endp

page

;---------------------------Private-Routine-----------------------------;
; ps2_disable - Disable PS/2 Mouse
;
; The interrupt vector will be restored, and an enable call made
; to any Int 33h mouse driver.
;
; Entry:
;	None
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,SI,DI,ES,FLAGS
; Calls:
;	int 15h
;	int MOUSE_SYS_VECT
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

		public	ps2_disable
ps2_disable	proc	near

	or	[mouse_flags],MF_CALL_PREVIOUS + MF_NO_EOI

	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_ENAB_DISAB
	mov	bh,PS2M_DISABLE
	call	IssueInt15		;INT 15H with interrupts disabled

	call	unhook_us

;	Restore any possible Int 33h mouse

	test	mouse_flags,MF_INT33H
	jz	ps2_disable_exit	;No int 33h mouse

	mov	ax,I15_MOUSE_SUBFUNC shl 8 + PS2MSF_SET_SAMPLE
	mov	bh,PS2M_SAMPLING_100
	call	IssueInt15		;INT 15H with interrupts disabled

	mov	ax,INT33H_ENABLE	;Enable old mouse driver if it's
	call	IssueInt33		; there

ps2_disable_exit:
	ret

ps2_disable	endp

;----------------------------------------------------------------------------;
; IssueInt15:								     ;
;									     ;
; Does an INT 15H with all interrupts but for IRQ 1 & 2 disabled at the PIC. ;
; (please read the modification history list at the begining of the file     ;
;  for more information on this.)					     ;
;									     ;
; Note: This routine assumes SI is not being passed to/from the interrupt    ;
;	handler!							     ;
;----------------------------------------------------------------------------;

IssueInt15 proc near

	push	si			;save, used as work reg
	call	DisableInts
	push	si			;save old mask
	int	15h
	pop	si			;get old mask
	call	EnableInts		;  and restore
	pop	si
	ret

IssueInt15 endp

;------------------------------------------------------------------------
; IssueInt33:
;
; Issue an Int 33h instruction with all interrupts except IRQ 1 & 2 masked
; off in the master PIC.  See IssueInt15 & modification history for more
; information.
;
; Note: This routine assumes SI is not being passed to/from the interrupt
;	handler!
;------------------------------------------------------------------------

IssueInt33 proc near

	push	si			;save entry SI
	call	DisableInts		;disable ints, old mask retruned in SI
	push	si			;save old mask
	int	MOUSE_SYS_VEC
	pop	si			;get old mask
	call	EnableInts		;  and restore
	pop	si
	ret

IssueInt33 endp

;------------------------------------------------------------------------

DisableInts proc near

	push	ax
	in	al,21h			;get the current interrupt mask
	mov	si,ax			;  and return it in SI
	or	al,11111001b		;mask off all but IRQ 1 & 2
	io_delay
	out	21h,al
	pop	ax
	ret

DisableInts endp

EnableInts proc near

	push	ax			;restore PIC mask using value in SI
	mov	ax,si
	out	21h,al
	pop	ax
	ret

EnableInts endp

;----------------------------------------------------------------------------;
sEnd	Code
end
