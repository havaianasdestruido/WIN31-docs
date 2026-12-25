        page    ,132
;============================================================================
; CSERIES.ASM
;
; Windows mouse driver data and initialization routines for C Series Device
;
; Copyright (c) 1990,1991       Logitech Inc.
;
;============================================================================


	.xlist
	include cmacros.inc
	include lmouse.inc
        include windefs.inc
	include ins8250.inc
        include structs.inc
	.list

        externFP Enable
        externFP Disable
	externNP HookInt		;Hook us into our interrupt
	externNP UnHookInt		;Hook us out of our interrupt
	externNP EnableInt 	        ;Enable us at the 8259

;
;============================================================================
;
sBegin	Data
EXTRN   io_base:WORD
EXTRN   vector:BYTE
EXTRN   mask_8259:BYTE
EXTRN	AllocCSToDSAlias:far
EXTRN	FreeSelector:far

        
externB DragFlag			;Drag lock flag
externB DragButtonDown
externB DragButtonUp
externB DragButtonUpDn

externW MouseButtons
externB vector				;Vector # of mouse interrupt
externB mask_8259			;8259 interrupt enable mask
externB mouse_flags			;Various flags as follows
externW io_base 			;Mouse port base address
externW enable_proc			;Address of routine to	enable mouse
externW disable_proc			;Address of routine to disable mouse
externB IntHandler			;Start of mouse specific int handler
externW interrupt_rate			;Maximum interrupt rate of mouse
externD event_proc			;Mouse event procedure when enabled

mousecommport           dw      0FFFFH  ;indicate none 0=com1 2=com2
ButtonData              db      0       ;button report
ButtonNum               dw      0       ;number of buttons
bios_offset             dw      0
delay_factor            dw      0       ;delay factor
other_wait_counter      dw      0       ;delay factor
active_port             dw      0       ;ptr to port parms we are using
port_proposed           db      0       ;COM port proposed by SYSTEM.INI
baud_rate               db      0       ;value for the 8250 divisor latch
div_latch               db      48      ;value for divisor latch (2400 bauds)
bRate_letter            db      'o'     ;letter for 2400 bauds
ButtonData2             db      0       ;testing button report
ButtonData2Flag         db      1       ;testing button report flag


;NOTE: do not change order

SaveBlock       LABEL   WORD
Interrupt_Enable_Reg    db      0
Modem_Control_Reg       db      0
Line_Control_Reg        db      0
Divisor_LSB             db      0
Divisor_MSB             db      0


serParms2   LABEL   WORD
                                
        DW      2F8h                    ;iobase
        DB      0Bh                     ;interrupt vector number
        DB      11110111b               ;interrupt request mask (IRQ 3)
        DW      BIOSOFFSETCOM2          ;index to bios com1

serParms1       LABEL   WORD
        DW      3F8h                    ;iobase
        DB      0Ch                     ;interrupt vector number
        DB      11101111b               ;interrupt request mask (IRQ 4)
        DW      BIOSOFFSETCOM1          ;index to bios com2

;============================================================================

sEnd	Data


sBegin	Code
assumes cs,Code
page

SER_START	equ	this word

;============================================================================
; CSeriesInt - Mouse Interrupt Handler for C Series Mouse
;
;         MM Series Data Format
; Bit   7   6   5   4   3   2   1   0
;Byte1  1   0   0   Sx  Sy  L   M   R
;Byte2  0  x6        thru          x0
;Byte3  0  y6        thru          y0
;===========================================================================

	assumes cs,Code
	assumes ds,nothing
	assumes es,nothing
	assumes ss,nothing

SER_PROC_START	equ	$-SER_START	;Delta to this procedure
CSeriesInt	proc	far
;
	push	ax
	push	bx
	push	cx
	push	dx
	push	si
	push	di
	push	bp
	push	ds
	push	es
	mov	ax, _DATA
	mov	ds, ax
	assumes ds, Data
;
;       Test for wake up
;
;	mov	di, io_base		;Port base address
;	lea	dx, [di].ACE_LSR 	;Status register
;        in      al, dx                  
;        test    al, ACE_OR + ACE_FE +ACE_BI    ;Over-run or framing error?
;        jz      g188                    ;->no
;        cCall   Disable                 ;Shut down the device
;        xor     dx, dx
;        farPtr  ep_segoff, dx, dx
;        cCall   Enable, <ep_segoff>     ;Wake up the device
;g188:
        mov     dx, [io_base]
        in      al, dx                  ;get data
        mov     dl, al
        and     dl, 11100000b           ;isolate sync byte
        cmp     dl, 10000000b           ;is this sync?
        jnz     xory                    ;->no
;
;       process button information
;
        mov     ButtonData2, al         ;for stuck button test
        xor     dx,dx                   ;indicate primary button up
        mov     wptr IntHandler[int_cond],dx
                                        ;zero interrupt conditions
        mov     cl,00000100b            ;mask off buttons
        call    DoButton
        jz      no_pb_change
        ja      pb_down
;
;       primary button just released
;
        or      bptr IntHandler[int_cond],00000100b
        jmp SHORT no_pb_change
;
;       primary button just pressed
;
pb_down:
        or      bptr IntHandler[int_cond],00000010b
no_pb_change:
;
;       process right most button
;
        mov     cl,00000001b
        call    DoButton
        jz      no_sb_change
        ja      sb_down
;
;       secondary button just released
;
        or      bptr IntHandler[int_cond],00010000b
        jmp SHORT no_sb_change
;
;       secondary button just pressed
;
sb_down:
        or      bptr IntHandler[int_cond],00001000b
no_sb_change:
;
;       process middle button
;
        mov     cl,00000010b
        call    DoButton
        jz      no_mb_change
        ja      mb_down
;
;       middle button just released
;
        or      bptr IntHandler[int_cond],01000000b
        jmp SHORT no_mb_change
;
;       middle button just pressed
;
mb_down:
        or      bptr IntHandler[int_cond],00100000b
no_mb_change:
        mov     bptr IntHandler[button_info], al
        xor     ax,ax
        mov     wptr IntHandler[delta_y],ax
        mov     wptr IntHandler[delta_x],ax
        mov     bptr IntHandler[mstate],1 
                                        ;now we are looking for x...
ignore:
        xor     ax,ax
        jmp SHORT serial_eoi
;
;       process x or y delta
;
xory:
        cmp     bptr IntHandler[mstate],1
                                        ;are we waiting for X?
        jb      ignore                  ;->no, we want sync
        ja      do_delta_y              ;if above must be for Y
        test    bptr IntHandler[button_info], 10h
                                        ;number positive ?
        jnz     x_pos                   ;->no
        not     al
        inc     al
x_pos:
        mov     bptr IntHandler[delta_x],al
        mov     bptr IntHandler[mstate],2
                                        ;now, looking for Y
        jmp SHORT ignore
do_delta_y:
        test    bptr IntHandler[button_info], 08h
                                        ;number postive ?
        jz      y_pos                   ;->yes
        not     al
        inc     al
y_pos:
        cbw
        mov     cx, ax
        mov     al, bptr IntHandler[delta_x]
        cbw
        mov     bx,ax                   ;get horizontal motion
        mov     bptr IntHandler[mstate], 0
                                        ;we are looking for sync.
        or      ax,cx                   ;or in vertical motion
        jz      nomove                  ;if zero, cursor didnt move
        or      bptr IntHandler[int_cond],00000001b;cursor moved..remember
;
nomove:
        mov     ax,wptr IntHandler[int_cond]


;
;
;       This is a test patch to see if we can find the problem with
;       a machine/mouse combination that has not been very nice about
;       reporting the primary button being released.
;


        test    ButtonData2, 00000100b  ;Primary button down?
        jnz     g275                    ;->yes
        cmp     ButtonData2Flag, 1      ;Did we force an up report?
        jz      g276                    ;->yes
        and     ax, not SF_B1_UPDN      ;Trash any delta for the button
        or      ax, SF_B1_UP            ;Force an up report!
        mov     ButtonData2Flag, 1      ;Indicate force happened
        jmp SHORT g276
g275:
        mov     ButtonData2Flag, 0      ;Indicate force should happened
g276:

serial_eoi:
	cbw				;MSB will always be zero for us
	or	ax,ax			;only call out if something happened
	jnz	ser8250_data            ;no EOI until processing done...
	mov	al,EOI
	out	ACK_PORT,al             ;no report so EOI and bye...
	jmp SHORT ser8250_no_data





ser8250_data:
;===========================
;       DragLock Logic
;
;       We need to fix the case where draglock is turned off by
;       the control panel!
;
;===========================
;        cmp     Modifiers.Drag, WMD_CPO
;        jnz     g399a
;        mov     Modifiers.Drag, WMD_DLN
;        and     al, DragButtonUpDn      ;Need a test!
;        or      al, DragButtonUp        ;Force drag button up
;        jmp SHORT g400
;g399a:
        cmp     Modifiers.Drag, WMD_DLN
        jz      g400
        test    ax, SF_AB_UPDN          ;Button activity?
        jz      g400                    ;->no
        mov     dl, DragFlag
        or      dl, dl                  ;Dragging?
        jnz     g397                    ;->yes
        test    al, SF_B3_DOWN          ;Middle button changed to down?
        jz      g397                    ;->no
        inc     dl
        mov     al, DragButtonDown      ;Drag on
        jmp SHORT  g399
g397:
        or      dl, dl                  ;Are we dragging
        jz      g400                    ;->no
        test    al, DragButtonDown      ;Turn off drag ?
        jz      g398                    ;->no
        mov     dh, DragButtonDown      ;Let's strip out the buttton down
        not     dh                      ; info in case an appplication is
        and     al, dh                  ; not aware that the button is
        xor     dl, dl                  ; already down and gets confused...
        jmp SHORT g399
;        test    al, DragButtonDown      ;Turn off drag ?
;        jz      g398                    ;->no
;        xor     dl, dl
;        jmp SHORT g399
g398:
        test    al, SF_B3_DOWN          ;Turn off drag ?
        jz      g399                    ;->no
        xor     dl, dl
        and     al, DragButtonUpDn
        or      al, DragButtonUp        ;Force drag button up
g399:     
        and     al, not SF_B3_UPDN      ;Strip middle button info
        mov     DragFlag, dl
g400:
;===========================
;       End Common Logic
;===========================
	mov	dx, MouseButtons
	mov	dx, 3
        push    ax       
	mov	al, EOI
	out	ACK_PORT, al            ;all done so now we EOI
        pop     ax
	sti
	call	event_proc
ser8250_no_data:
	pop	es
	pop	ds
	pop	bp
	pop	di
	pop	si
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	iret

CSeriesInt	endp

DoButton        proc	near
        xor     ch,ch
        mov     dl,al                   ;get local copy of button state
        and     dx,cx
        not     cx                      ;invert
                                        ;get all other bits
        and     cx,wptr IntHandler[button_state]
        or      dx,cx                   ;dx = new button states
        xchg    wptr IntHandler[button_state],dx 
                                        ;move in current state get old state
        cmp     wptr IntHandler[button_state],dx
                                        ;has it changed?
        ret
DoButton endp


page
;
;       interrupt handler variables addressed as a delta from the
;       functions offset. 
;
bios_port_index equ	$-SER_START	;bios serial port addr
		dw	0
int_cond        =	$-SER_START     ;button and flags
		dw	0
delta_x        =	$-SER_START     ;x-axis info
		dw	0
delta_y        =	$-SER_START     ;y-axis info
		dw	0
button_state    =	$-SER_START     ;last button state
		dw	0
button_info     =	$-SER_START     ;this button state
		dw	0
mstate          =	$-SER_START     ;packet counter
		db	0

SER_INT_LENGTH	= $-SER_START		;length of code to copy
	.errnz	SER_INT_LENGTH gt MAX_INT_SIZE
if2
??_out	C_Series_Serial_Mouse
endif
display_int_size  %SER_INT_LENGTH
page

;---------------------------Private-Routine-----------------------------;
; CSeriesEnable - Enable Serial Mouse
;
; The Serial mouse will be initialized, the interrupt vector hooked,
; the old interrupt mask saved, and our interrupt enabled at the 8259.
;
; Entry:
;	None
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	BP,DS
; Registers Destroyed:
;	AX,BX,CX,DX,SI,DI,ES,FLAGS
; Calls:
;	HookInt
;	EnableInt
;	CSeriesInit
;-----------------------------------------------------------------------;

	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

		public	CSeriesEnable
CSeriesEnable	proc	near

	call	HookInt		;hook us into the interrupt

;	It is possible that somebody unplugged the serial mouse
;	since we were last here.  Tough.  We'll ignore the error
;	for now.

        mov     si,active_port          ;(si) = ptr to serial parms
        call    CSeriesInit             ;initialize the mouse

;	See if BIOS knows about this card.  If so, delete if from
;	the BIOS table so other applications will not try and use it.

	mov	ax,BIOSDataSeg
	mov	es,ax
	assumes es,BIOSDataSeg
	xor	ax,ax

	mov	wptr IntHandler[bios_port_index],-1
                                        ;port address not zeroed
	mov	bx,offset rs232_data	;start of serial ports
	cmp	es:[bx],di
	je	zero_bios_port		;match
	inc	bx
	inc	bx
	cmp	es:[bx],di
	jne	save_bios_addr		;no match

zero_bios_port:
	mov	es:[bx],ax		;zero the port address
	xchg	ax,bx			;set AX = address of match
	mov	wptr IntHandler[bios_port_index],ax

save_bios_addr:
	mov	bptr IntHandler[mstate],0

	call	EnableInt		;enable 8259 interrupts

	lea	dx,[di].ACE_IER 	;enable interrupts at the 8250
	mov	al,ACE_ERBFI
	out	dx,al

	lea	dx,[di].ACE_MCR 	;also have to raise ACE_OUT2
	io_delay			;to get interrupts off the board
	in	al,dx
	or	al,ACE_OUT2
	io_delay
	out	dx,al
        nop
	mov	al,EOI
	out	ACK_PORT,al
        nop
	ret

CSeriesEnable	endp
page

;---------------------------Private-Routine-----------------------------;
; CSeriesDisable - Disable Serial Mouse
;
; The interrupt vector will be restored, the old interrupt mask
; restored at the 8259.  If the old mask shows that the mouse was
; previously enabled, it will remain enabled, else we will disable
; interrupts at the mouse itself.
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
;	UnHookInt
;-----------------------------------------------------------------------;

	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

		public	CSeriesDisable
CSeriesDisable	proc	near

	mov	di,io_base
	lea	dx,[di].ACE_IER 	;disable interrupts at the 8250
	xor	al,al
	out	dx,al
	lea	dx,[di].ACE_MCR 	;tri-state the serial board IRQ
	io_delay			;by dropping ACE_OUT2
	in	al,dx
	and	al,not ACE_OUT2
	io_delay
	out	dx,al

	call	UnHookInt		;restore everything to what it was
	jnz	serial_restore_bios_data;IRQ was previously disabled

	mov	di,io_base
	lea	dx,[di].ACE_IER 	;disable interrupts at the 8250
	mov	al,ACE_ERBFI
	out	dx,al
	lea	dx,[di].ACE_MCR 	;also have to raise ACE_OUT2
	io_delay			;to get interrupts off the board
	in	al,dx
	or	al,ACE_OUT2
	io_delay
	out	dx,al

serial_restore_bios_data:

;	See if BIOS knew about this card.  If so, restore the BIOS
;	table so other applications may use the port.

	mov	cx,wptr IntHandler[bios_port_index]
	inc	cx			;-1 = port address not zeroed out
	jcxz	done_with_serial_disable
	dec	cx			;cx has offset in 40:
	mov	ax,BIOSDataSeg
	mov	es,ax
	assumes es,BIOSDataSeg
	xchg	bx,cx
	mov	es:[bx],di		;restore port address
done_with_serial_disable:
	ret

CSeriesDisable	endp
page
;---------------------------Public-Routine------------------------------;
; LookForCseries
;
; Search for a C Series Serial Mouse
;
; ENTRY:
;	AX = Search port
; EXIT:
;	'C' set if found
;	  CX = lenght of interrupt handler
;	  SI = address of handler (in DS)
;
;-----------------------------------------------------------------------;
	assumes cs,Code
	assumes ds,Data

		public	LookForCseries
LookForCseries	proc	near

	mov	si, OFFSET serParms1    ;Assume COMM 1
        cmp     ax, WMD_ERR             ;Sequential search ?
        jz      s716                    ;->yes
        cmp     ax, WMD_C1              ;Look on COMM 1?
        jz      s723                    ;->yes
	mov	si, OFFSET serParms2
        jmp SHORT s723
s716:
        call    LookOnCom               ;COMM 1 attached?
        jc      s724                    ;->yes
	mov	si, OFFSET serParms2    ;Try COMM 2
s723:
        call    LookOnCom
s724:
        ret
LookForCseries	endp

;-----------------------------------------------------------------------;
; LookOnCom
;
; Search for a C Series Serial Mouse on the passed com port
; NOTE: The C device is always a 3 button device
; ENTRY:
;	SI = Addr if port to search
; EXIT:
;	'C' set if found
;	  CX = lenght of interrupt handler
;	  SI = address of handler (in DS)
;
;-----------------------------------------------------------------------;

LookOnCom       proc	near
                
	assumes cs,Code
	assumes ds,Data

        push    si
        mov     active_port,si          ;(si) = port to search
        call    CSeriesInit             ;Mouse attached to this port?
        pop     si
        jc      NotFound                ;->no
	mov	interrupt_rate,40
	mov	enable_proc,CodeOFFSET CSeriesEnable
	mov	disable_proc,CodeOFFSET CSeriesDisable
        mov     DriverInfo.Model, WMD_CSERIES
        mov     DriverInfo.xType, WMD_CS
        mov     ax, WMD_C1              ;Assume we attached to COM2
        cmp     si,offset serParms1     ;Correct?
        jz      s584                    ;->yes
        mov     ax, WMD_C2
s584:
        
        mov     DriverInfo.Port, ax
	mov	si,CodeOFFSET CSeriesInt
	mov	cx,SER_INT_LENGTH
	stc				;indicate mouse attached
	ret
NotFound:
	mov	vector,-1		;we trashed this and must restore it
        clc                             ;indicate no mouse attached
	ret

LookOnCom       endp
page

;---------------------------Private-Routine-----------------------------;
; CSeriesInit - Test Serial Card For A Mouse
;
; The serial port will be programmed correctly for the mouse, and
; a test made to see if one is really attached.  If found, then the
; port is correctly programmed for the mouse.  If not found, the
; port will be restored.
;
; Entry:
;	si = ptr to serial parms for port we are trying to init
; Returns:
;	'C' set if found
;	'C' clear if not found
;-----------------------------------------------------------------------;

CSeriesInit     proc    near
                public  CSeriesInit
                public  found

        assumes ds,Data
        assumes cs,Code
;
;       setup a delay factor 
;
        mov     delay_factor, 3333      ;hard wired now for 486 based machines
;                                       ;determined # by periscope timer        
;       init the vars for using this port
;
        lodsw                           ;(si) = serial parameters
        mov     [io_base],ax
        lodsb
        mov     [vector],al
        lodsb
        mov     [mask_8259],al
        lodsw
        mov     [bios_offset], ax
;
;       save state of serial card
;
        EnterCrit                       ;macro
        cld                             ;make sure direction flag clear
        mov     di, DataOFFSET Interrupt_Enable_Reg
        push    ds
        pop     es                      ;set up es pointing to ds for stosb's
        inMouse al, IER                 ;get Interrupt enable reg
        stosb                           ;store IER
        inMouse al, MCR                 ;get modem control reg
        stosb                           ;store MCR
        inMouse al, LCR                 ;get Line Control Reg
        stosb                           ;store LCR
        or      al, 10000000B           ;turn on DLAB=1
        outMouse LCR, al                ;write out new LCR
        inMouse al, LSB                 ;get divisor LSB
        stosb                           ;store LSB
        inMouse al, MSB                 ;get divisor MSB
        stosb                           ;store MSB
        mov     al, [Line_Control_Reg]  ;get back original
        outMouse LCR, al                ;restore LCR
        io_delay
        call	m_disable               ;disable the mouse interupts
        LeaveCrit
;
;       initialize serial line
;
	inMouse	al, 4
	cmp	al, 0Bh
	je	dtr_rts_already_set
	outMouse 4, 0Bh	                ;reset DTR and RTS in modem!
	mov	cx, 100
	call    wait_cx_ms
dtr_rts_already_set:
        outMouse 3, 80H                 ;get access to divisor latch
        mov     baud_rate, 96           ;(value of 96 in latch) = 1200 bauds
        outMouse 0, 96
        call    empty
        outMouse 1, 0
        outMouse 3, 0Fh                 ;return to previous value
        inMouse al, 6                   ;read and reset modem status
        outMouse 5, 0                   ;reset line status
        inMouse al, 5                   ;read it to finish reset
active_wait:
        mov     cx, delay_factor
        shl     cx, 1
        shl     cx, 1
        shl     cx, 1
        shl     cx, 1
        shl     cx, 1                   ;delay_factor * 16
        inMouse al, 5                   ;reset status
        outMouse 0, 'D'                 ;force into prompt mode
        call    empty
        
        outMouse 0, 's'                 ;request the status byte
        call    empty
        mov     dx, [io_base]
        add     dx, 5
timeloop:
        in      al, dx                  ;read status
        and     al, 1  
        jz      t_loop                  ;data not ready
        sub     dx, 5
        in      al, dx                  ;read status byte
        cmp     al, 4Fh                 ;does status simulate a 'healthy'
                                        ; SummaMouse in prompt mode?
        je      found                   ;->yes, found a C Series device
        add     dx, 5
t_loop:
        loop    timeloop
        call    change_baud_rate
        jc      was_error
        jmp SHORT active_wait
found:
        call    set_protocol
        mov     al, div_latch
        cmp     baud_rate, al           ;was port already at 2400 baud
        je      baud_rate_ok            ;->yes
        call    set_baud_rate           ;set to 2400 baud
baud_rate_ok:
        call    set_report_rate
        call     m_enable               ;enable the mouse interupts
        jmp      gotCard
was_error:
        call    restore_state           ;restore uart 
        outPort 20h, eoi                ;send EOI to interrupt controller
        stc                             ;indicate no mouse on this port
        ret
;*****************************************************************************
wait_10_ms:
        push    cx
        mov     cx, 10
wait_10_ms1:
        push    cx
        mov     cx, delay_factor
wait_10_ms2:
        loop    wait_10_ms2
        pop     cx
        loop    wait_10_ms1
        pop     cx
        ret
;*****************************************************************************
wait_cx_ms:
        push    cx
        mov     cx, delay_factor
wait_cx_ms1:
        loop    wait_cx_ms1
        pop     cx
        loop    wait_cx_ms
        ret
;*****************************************************************************
; Waits until the last char is sent. Critical for 486 based machines....
;*****************************************************************************
empty:
	push	ax
	push	cx
	mov	other_wait_counter, 20	;we wait xx milliseconds

empty_22:
	mov	cx, delay_factor	;load the delay factor
not_empty2:
	inMouse al, 5			;get line status register
	and	al, 01100000b  
	cmp	al, 60H			;test empty
	je	empty_12
	loop	not_empty2
	dec	other_wait_counter	;decrement the counter
	jnz	empty_22  		;have we waited xx MS yet?
empty_12:
	pop	cx
	pop	ax
        call    wait_10_ms              ;required for 486 based machines
	ret
;*****************************************************************************
m_enable:
        ; enable interrupt in 8250
        outMouse 1, 1                   ;enable received data interrupt only
        ret
;******************************************************************************
m_disable:
        ; disable interrupt in 8250
        outMouse 1, 0                   ;disable all interrupt
        ret
;*****************************************************************************
set_protocol:
        outMouse 0, 'S'                 ;set the protocol
        call     empty
        outMouse 3, 0Fh                 ;return to previous value
        call     empty
        call     reset_line_status
        ret
;******************************************************************************
set_report_rate:
        outMouse 0, 'N'                 ;set number reports per second
        call     empty
        call     reset_line_status
        ret
;******************************************************************************
reset_line_status:
        inMouse  al, 5                  ;read it to finish reset
        inMouse al,0
        inMouse al,0
        ret
;******************************************************************************
set_baud_rate:
        call     empty
        outMouse 0, 2AH                 ;escape to special command mode
        call     empty
        outMouse 0, bRate_letter        ;set mouse baud rate 2400 bauds
        call     empty
                                        ;change the RS232 baud rate to xx00 bauds
        outMouse 3, 8FH                 ;get access to divicor latch
        call     empty
        outMouse 0, div_latch           ;value for good baud-rate
        call     empty
        outMouse 1, 0
        call     empty
        outMouse 3, 0Fh                 ;return to previous value
        call     empty
        ret
;******************************************************************************
change_baud_rate:
        outMouse 3, 8FH                 ;get access to divisor latch
        call     empty
                                        ;calculate the new baud rate
        shr      baud_rate,1            ;divide baud_rate by 2
                                        ;effect : multiply the baud rate by 2
        cmp      baud_rate,6            ;valid rate to try ?
        je       error_message          ;->no
        outMouse 0, baud_rate           ;set the new baud_rate
        call     empty
        outMouse 1, 0       
        call     empty
        outMouse 3, 0Fh                 ;return to previous value
        call     empty
        outMouse 5, 0                   ;reset line status
        call     empty
        inMouse  al, 5                  ;read it to finish reset
        clc                             ;indicate success
        ret
error_message:
        stc     
        ret

gotCard:
        outPort  20h, eoi               ; send EOI to interrupt controller
	clc			        ;'C' to show found
        ret

CSeriesInit      endp

restore_state   proc    near
public restore_state

assumes CS,Code
assumes DS,Data
    EnterCrit
        mov     al, [Line_Control_Reg]  ;get LCR
        or      al, 10000000B           ;set dlab=1
        outMouse LCR, al                
        mov    al, [Divisor_LSB]        ;get LSB
        outMouse LSB, al                ;set it
        mov    al, [Divisor_MSB]        ;get MSB
        outMouse MSB, al                
        mov    al, [Modem_Control_Reg]  ;get modem control register
        outMouse MCR, al                ;restore it
        mov    al, [Line_Control_Reg]
        outMouse LCR, al
        mov    al, [Interrupt_Enable_Reg]
        outMouse IER, al                ;restore Interrupt_Enable_reg
    LeaveCrit
        ret
restore_state endp            

sEnd	Code
end
;=================================PVCS======================================
;
;$Header:   P:/SRC/WIN-DRIV/PVCS/CSERIES.ASV   2.17   09 Jan 1992 18:42:10   Wynn  $
;
;$Log:   P:/SRC/WIN-DRIV/PVCS/CSERIES.ASV  $
;  
;     Rev 2.17   09 Jan 1992 18:42:10   Wynn
;  Windows 3.1 retail
;  
;     Rev 2.15   26 Nov 1991 13:46:36   Wynn
;  MouseWare 6.10
;  
;     Rev 2.14   15 May 1991 13:44:20   Wynn
;  FINAL RELEASE
;  
;     Rev 2.13   13 May 1991 10:29:26   Wynn
;  No change.
;  
;     Rev 2.12   23 Apr 1991  8:08:20   Wynn
;  Fixed 3 button drag lock bug
;  
;     Rev 2.11   08 Apr 1991  7:43:50   Wynn
;  No change.
;  
;     Rev 2.10   27 Mar 1991 12:15:34   Wynn
;  
;     Rev 2.8   15 Mar 1991 10:58:30   Wynn
;  
;     Rev 2.4   15 Mar 1991  9:46:22   Wynn
;  beta2
;  
;     Rev 2.2   01 Mar 1991 11:52:42   Wynn
;  Fixed problem with M series attaching to C series logic
;  
;     Rev 2.1   27 Feb 1991 15:30:14   Wynn
;  beta1
;  
;     Rev 2.0   05 Feb 1991  9:50:36   Wynn
;  Initial revision.
