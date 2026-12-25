;***************************************************************************
;*                                                                         *
;* DSUMOUSE.ASM - Mouse detection code.                                    *
;*                                                                         *
;***************************************************************************

memM = 1       ; Medium Model
?WIN = 0       ; No windows prolog / epilog code (std epilog / prolog).
?PLM = 0       ; CPROC calling convention.  NOT Pascal

INCLUDE cmacros.inc     ;* must be version 2.09 or higher
INCLUDE dsumouse.inc
INCLUDE hw_asm_c.inc

externFP <ArcnetCardPresent>
sBegin  DATA

LATLSBSave           db  ?
LATMSBSave           db  ?
LCRSave              db  ?
MCRSave              db  ?
IERSave              db  ?
fSingle8259          db  0
DWFinalCount         dw  2 dup (0)
DWCurrCount          dw  2 dup (0)

COM_3_4_ADDRS        LABEL     WORD
		     dw  03E8h
		     dw  02E8h

sEnd   DATA

sBegin  CODE

assumes CS, CODE
assumes DS, DATA

;*****************************************************************************
;
; GetMouseID
;
;*****************************************************************************
cProc   GetMouseID <PUBLIC,FAR>, <ES, DS, SI, DI>
        localW  MouseID
cBegin  GetMouseID

        mov     MouseID,NO_MOUSE    ; Initialize the return value.

        call    LookForPS2Mouse
        cmp     ax,NO_MOUSE
        jne     gmid_end

        call    LookForInportMouse
        cmp     ax,NO_MOUSE
        jne     gmid_end

        call    LookForBusMouse
        cmp     ax,NO_MOUSE
        jne     gmid_end

        call    LookForSerialMouse

gmid_end:

cEnd    GetMouseID

;*****************************************************************************
;
; LookForPS2Mouse
;
;*****************************************************************************
LookForPS2Mouse  PROC  NEAR
;
; Lets make the Int 15h, C201h BIOS call to reset the pointing device.
; If the call is supported, and returns success then we know that we have
; a PS/2 mouse.
;
      stc
      mov       bx,0ffffh           ; Initialize, see later if it changes.
      mov       ax,0c201h
      int       15h                 ; Reset Pointing device.
      jc        No_PS2_Mouse        ; Function call unsuccesful.

      cmp       bh,0ffh             ; BH should be device ID, it should not
      je        No_PS2_Mouse        ;   be what we initialized it to (FF).
;
; The following sequence of Int 15h calls will determine if a Logitech
; PS/2 mouse is present.  This information was obtained from Logitech.
;
      mov       ax,0C203h           ; Set resolution to 1 cnt/mm
      mov       bh,0h
      int       15h
      jc        PS2_Mouse             

      mov       ax,0C206h           ; Set scaling to 1:1
      mov       bh,1h
      int       15h
      jc        PS2_Mouse             

      mov       ax,0C206h           ; Set scaling to 1:1
      mov       bh,1h
      int       15h
      jc        PS2_Mouse             

      mov       ax,0C206h           ; Set scaling to 1:1
      mov       bh,1h
      int       15h
      jc        PS2_Mouse             

      mov       ax,0C206h           ; Get status
      mov       bh,0h
      int       15h
      jc        PS2_Mouse             

      or        cl,cl               ; Is resolution 1 cnt/mm?
      jz        PS2_Mouse           ; Yes, then not a Logitech.
;
; If cl is not zero (i.e. 1 cnt/mm) then it is the number of buttons
; and we've found a Logitech 3-button PS/2 mouse
;
LT_PS2_Mouse:
      mov       ax,LT_MOUSE
      jmp short PS2MouseFound

PS2_Mouse:
      mov       ax,MSPS2_MOUSE
      jmp short PS2MouseFound

No_PS2_Mouse:
      mov       ax,NO_MOUSE

PS2MouseFound:
      ret

LookForPS2Mouse  ENDP


;*****************************************************************************
;
; LookForInportMouse
;
;*****************************************************************************
LookForInportMouse PROC NEAR

      mov       dx,INPORT_FIRST_PORT + 2 ; Get address of ID register.

inport_try_again:
      call      TestForInport         ; Does an InPort exist at this address?
      jnc       inport_found          ; No carry ! Inport found !

      sub       dx,4                  ; Nope, try the next possible port.
      cmp       dx,INPORT_LAST_PORT + 2
      jae       inport_try_again

      mov       ax,NO_MOUSE
      jmp short no_inport

inport_found:
      mov       ax,MSPS2_MOUSE

no_inport:
      ret

LookForInportMouse ENDP


;*****************************************************************************
;
; LookForBusMouse
;
;  This procedure will attempt to find a bus mouse adaptor in the system
;          and will return the results of this search.
;
;  ENTRY   None.
;
;  EXIT    NC              Bus mouse adaptor was found
;
;          CY              Bus mouse not found.
;
;  ALTERS  AX, BX, CX, DX
;
;*****************************************************************************
LookForBusMouse PROC NEAR

;
; We determine if the bus mouse adaptor is present by attempting to
;       program the 8255A, and then seeing if we can write a value out to
;       Port B on the 8255A and get that value back. If we can, we assume
;       that we have a bus mouse adaptor.
;
      mov       dx,BUS_INIT        ; Get address of 8255A control port.
      mov       al,BUS_INIT_VALUE  ; Get proper value.
      DelayOut  dx,al              ; Set up 8255A.
      mov       ax,0A5A5h          ; Get a signature byte.
      address   BUS_SIG BUS_INIT   ; Get address of Port B.
      DelayOut  dx,al              ; Set Port B with signature.
      DelayIn   al,dx              ; Read back Port B.

      cmp       al,ah              ; Does it match signature byte?
      jne       No_Bus_Mouse       ; Nope - no bus mouse adaptor

      mov       ax,MSPS2_MOUSE
      jmp short Bus_Mouse_Found

No_Bus_Mouse:
      mov       ax,NO_MOUSE

Bus_Mouse_Found:
      ret

LookForBusMouse ENDP


;*****************************************************************************
;
; LookForSerialMouse
;
;*****************************************************************************
LookForSerialMouse PROC NEAR

      mov       ax,CRT_Data_Seg         ; Get ROM BIOS Data segment.
      mov       es,ax                   ; Establish addressability to it.
      assume    es:nothing

      xor       di,di                   ; Assume starting at COM1

serial_try_again:
      mov       dx,es:[di]              ; Get base address of COM port to test.
      or        dx,dx                   ; Does this port exist?
      jnz       serial_test_port        ; Yes, go and test it.
      cmp       di,4                    ; If this is COM3 or COM4, use the
      jb        serial_next_port        ;  internal addresses for them.
      je        @F                      ; If we have COM3, DX=0.
      inc       dx                      ; If we have COM4, DX=2.
      inc       dx                      ; ...

@@:
      mov       bx,dx                   ; BX has index into our table.
      cmp       bx,2                    ; Are we about to look at COM4 ?
      jne       NotCom4

      cCall     ArcnetCardPresent
      or        ax,ax                   ; if Arcnet Present do not do
      jnz       No_Serial_Mouse         ;   COM4 test as the Arcnet Card will
                                        ;   be Reset.

NotCom4:
      mov       dx,COM_3_4_Addrs[bx]    ; Get base address of the COM port.

serial_test_port:
;
; First, do a quick test to make sure something out there responds like a
;       COM port.
;
      push      dx                      ; Save base address.
      address   IIR RXB                 ; Address Interrupt ID register.
      DelayIn   al,dx                   ; AL=contents of Interrupt ID reg.
      pop       dx                      ; Restore base address.
      test      al,0F8h                 ; Make sure bits 3-7 are all 0!
      jnz       serial_next_port        ; No COM port -> no mouse.

      call      TestForSerial           ; Is a serial mouse attached to port?
      cmp       ax,NO_MOUSE
      jne       Serial_Mouse_Found      ; Yes!

serial_next_port:                       ; No serial mouse on this COM port.
      add       di,2                    ; Otherwise, move to the next possible
      cmp       di,8                    ; port and try there.
      jb        serial_try_again        ; Look for COM1 through COM4.

No_Serial_Mouse:
      mov       ax,NO_MOUSE

Serial_Mouse_Found:
      ret

LookForSerialMouse ENDP

;*****************************************************************************
;
;  TestForInport
;
;  This procedure will attempt to find an InPort mouse at the given base
;          I/O address. Note that if an InPort is found, it will be left
;          in a state where it will not be generating any interrupts.
;
;  ENTRY   DX              I/O address of InPort Identification Register
;
;  EXIT    NC              An Inport was found 
;          CY              No Inport was found
;
;  ALTERS  AX, BX, CX, DX, SI
;
;*****************************************************************************
TestForInport   PROC    NEAR

;
; Since the identification register alternates between returning back
;       the Inport chip signature and the version/revision, if we have an
;       InPort chip, the chip signature will be read in one of the following
;       two reads. If it isn't, we do not have an InPort chip.
;

        mov     bl,INPORT_ID
        in      al,dx                   ; Read ID register.
        cmp     al,bl                   ; Is value the InPort chip signature?
        je      possible_inport         ; Yes, go make sure we have an InPort.
        in      al,dx                   ; Read ID register again.
        cmp     al,bl                   ; Is value the InPort chip signature?
        jne     inport_not_found        ; No, return error

;
; At this point, we managed to read the InPort chip signature, so we have
;       a possible InPort chip. The next read from the ID register will
;       return the version/revision. We then make sure that the ID register
;       alternates between the chip signature and this version/revision. If
;       it does, we have an InPort chip.
;

possible_inport:
        in      al,dx                   ; Read version/revision.
        mov     ah,al                   ; Save it.
        mov     cx,5                    ; Test ID register 5 times.

inport_check:
        in      al,dx                   ; Read ID register.
        cmp     al,bl                   ; Make sure it is the chip signature.
        jne     inport_not_found        ; If not, we don't have an InPort chip.
        in      al,dx                   ; Read ID register.
        cmp     al,ah                   ; Make sure version/revision is same.
        jne     inport_not_found        ; If not, we don't have an InPort chip.
        loop    inport_check            ; Test desired number of times.

        clc
        ret
;
; At this point, we know we have an InPort chip.
;

inport_not_found:                       ; We don't have an InPort chip.
        stc                             ; Show failure.
        ret                             ; Return to caller.

TestForInport   ENDP

;*****************************************************************************
;
; TestForSerial
;
;*****************************************************************************
TestForSerial   PROC    NEAR

      call      SaveCOMSetting

      call      SetupCOMForMouse        ; Set up COM port to talk to mouse.

      mov       cx,SHORTDELAY           ; Use a short delay time.
      call      ResetSerialMouse        ; Reset mouse to see if it is there.
      cmp       ax,NO_MOUSE
      jne       TFS_Found

      mov       cx,LONGDELAY            ; Maybe the mouse is just slow.
      call      ResetSerialMouse        ; Reset mouse to see if it is there.
      cmp       ax,NO_MOUSE
      jne       TFS_Found

      call      TestForLogitechSerial   ; Maybe it's a Logitech Series C

TFS_Found:
      push      ax                      ; Save return value
      call      RestoreCOMSetting
      pop       ax
      ret

TestForSerial   ENDP

;*****************************************************************************
;
;       SaveCOMSetting
;
;       This procedure will save the current state of the COM port given.
;
;       ENTRY   DX              Base address of COM port.
;
;       EXIT    none
;
;       ALTERS  AX
;
;       CALLS   none
;


SaveCOMSetting  PROC    NEAR

        push    dx                      ; Save base I/O address.
        address LCR RXB                 ; Get address of Line Control Register.
        DelayIn al,dx                   ; Get current contents.
        mov     [LCRSave],al            ; Save them.
        or      al,LC_DLAB              ; Set up to access divisor latches.
        DelayOut dx,al
        address LATMSB LCR              ; Get address of high word of divisor
        DelayIn al,dx                   ; latch and save its current contents.
        mov     [LATMSBSave],al
        address LATLSB LATMSB           ; Get address of low word of divisor
        DelayIn al,dx                   ; latch and save its current contents.
        mov     [LATLSBSave],al
        address LCR LATLSB              ; Get address of Line Control Register
        mov     al,[LCRSave]            ; and disable access to divisor.
        and     al,NOT LC_DLAB
        DelayOut dx,al
        address MCR LCR                 ; Get address of Modem Control Register
        DelayIn al,dx                   ; and save its current contents.
        mov     [MCRSave],al
        address IER MCR                 ; Get address of Interrupt Enable Reg-
        DelayIn al,dx                   ; ister and save its current contents.
        mov     [IERSave],al
        pop     dx                      ; Restore base I/O address.
        ret

SaveCOMSetting  ENDP

;*****************************************************************************
;
;       RestoreCOMSetting
;
;       This procedure will restore the state of the COM port.
;
;       ENTRY   DX              Base address of COM port.
;
;       EXIT    none
;
;       ALTERS  AX
;
;       CALLS   none
;
RestoreCOMSetting       PROC    NEAR
      
      push      dx                      ; Save base I/O address.
      address   LCR RXB                 ; Get address of Line Control Register.
      mov       al,LC_DLAB              ; Set up to access divisor latches.
      DelayOut  dx,al
      address   LATMSB LCR              ; Get address of high word of divisor
      mov       al,[LATMSBSave]         ; and restore it.
      DelayOut  dx,al
      address   LATLSB LATMSB           ; Get address of low word of divisor
      mov       al,[LATLSBSave]         ; and restore it.
      DelayOut  dx,al
      address   LCR LATLSB              ; Get address of Line Control Register
      mov       al,[LCRSave]            ; and restore it, disabling access to
      and       al,NOT LC_DLAB          ; the divisor latches.
      DelayOut  dx,al
      address   MCR LCR                 ; Get addres of Modem Control Register
      mov       al,[MCRSave]            ; and restore it.
      DelayOut  dx,al
      address   IER MCR                 ; Get address of Interrupt Enable Reg-
      mov       al,[IERSave]            ; ister and restore it.
      DelayOut  dx,al
      pop       dx                      ; Restore base I/O address.
      ret

RestoreCOMSetting       ENDP

;*****************************************************************************
;
;       SetupCOMForMouse
;
;       This procedure will set up the given COM port so that it can talk to
;               a serial mouse.
;
;       ENTRY   DX              Base address of COM port to set up
;
;       EXIT    COM port set up, all interrupts disabled at COM port
;
;       ALTERS  AX
;
;       CALLS   none
;
SetupCOMForMouse        PROC    NEAR

        push    dx                      ; Save base I/O address.
        address LCR RXB                 ; Get address of Line Control Reg.
        mov     al,LC_DLAB              ; Set up to access divisor latches.
        DelayOut dx,al
        address LATMSB LCR              ; Get address of high word of divisor
        mov     al,HIGH DIV_1200        ; latch and set it with value for
        DelayOut dx,al                  ; 1200 baud.
        address LATLSB LATMSB           ; Get address of low word of divisor
        mov     al,LOW DIV_1200         ; latch and set it with value for
        DelayOut dx,al                  ; 1200 baud.
        address LCR LATLSB              ; Get address of Line Control Reg.
        mov     al,LC_BITS7 + LC_STOP1 + LC_PNONE
        DelayOut dx,al                  ; Set 7,n,1; disable access to divisor.
        address IER LCR                 ; Get address of Int. Enable Register
        xor     al,al                   ; Disable all interrupts at the COM
        DelayOut dx,al                  ; port level.
        address LSR IER                 ; Get address of Line Status Reg.
        DelayIn al,dx                   ; Read it to clear any errors.
        pop     dx                      ; Restore base I/O address
        ret

SetupCOMForMouse        ENDP

;*****************************************************************************
;
; ResetSerialMouse
;
; This procedure will reset a serial mouse on the given COM port and will
; return an indication of whether a mouse responded or not.
;
; The function now also checks for the presence of a 'B' as well as an 
; 'M' to determine the presence of a pointing device.  Also, if the 'M' is 
; followed by a '3' the serial mouse is a Logitech.
;
; Mouse     returns M
; Ballpoint returns B
;
; ENTRY   DX    Base I/O address of COM port to use
;         CX    Number of msecs to use for delays
;
; EXIT    AX    Mouse Type
;
;*****************************************************************************
ResetSerialMouse PROC NEAR

      push      dx                  ; Save environment.
      push      si
      push      di
      push      es

      address   IER RXB             ; Get address of Interrupt Enable Reg.       
      DelayIn   al,dx               ; Get current contents of IER and       
      push      ax                  ; save them.       
      push      dx                  ; Save address of IER.       
      xor       al,al               ; Disable all interrupts at the       
      DelayOut  dx,al               ; COM port level.       

      address   MCR IER             ; Get address of Modem Control Reg.       
      mov       al,MC_DTR           ; Set DTR active; RTS, OUT1, and OUT2       
      DelayOut  dx,al               ; inactive. This powers down mouse.       

      push      cx                  ; Save amount of time to delay.       
      call      SetupForWait        ; Set up BX:CX and ES:DI properly for       
      assume    es:nothing          ; upcoming delay loop.       

      address   RXB MCR             ; Get address of Receive Buffer.       
;
; Now, we wait the specified amount of time, throwing away any stray
; data that we receive. This gives the mouse time to properly reset
; itself.
;
rsm_waitloop:
      DelayIn   al,dx               ; Read and ignore any stray data.
      call      IsWaitOver          ; Determine if we've delayed enough.
      jnc       rsm_waitloop        ; If not, keep waiting.

; Wait is over.

      address   LSR RXB             ; Get address of Line Status Reg.
      DelayIn   al,dx               ; Read it to clear any errors.
      address   MCR LSR             ; Get address of Modem COntrol Reg.
      mov       al,MC_DTR+MC_RTS+MC_OUT2 ; Set DTR, RTS, and OUT2 active
                                         ; OUT1 inactive.
      DelayOut  dx,al               ; This powers up the mouse.

      pop       cx                  ; Get amount of time to delay.
      call      SetupForWait        ; Set up BX:CX and ES:DI properly for
      assume    es:nothing          ; the upcoming delay loop.
;
; We give the mouse the specified amount of time to respond by sending
; us an M. If it doesn't, or we get more than 5 characters that aren't
; an M, we return a failure indication.
;

      address   LSR MCR             ; Get address of Line Status Reg.
      mov       si,5                ; Read up to 5 chars from port.
      mov       bl,'3'              ; '3' will follow 'M' on Logitech.
      mov       bh,'B'              ; 'B' for BALLPOINT
      mov       ah,'M'              ; Get an M. (We avoid doing a cmp al,M
                                    ; because the M could be left floating
                                    ; due to capacitance.)
rsm_getchar:
      DelayIn   al,dx               ; Get current status.
      test      al,LS_DR            ; Is there a character in Receive Buff?
      jnz       rsm_gotchar         ; Yes! Go and read it.
      call      IsWaitOver          ; No, determine if we've timed out.
      jnc       rsm_getchar         ; Haven't timed out; keep looking.

      mov       bx,NO_MOUSE
      jmp short rsm_leave           ; Timed out. Leave with NO_MOUSE.

rsm_gotchar:
      address   RXB LSR             ; Get address of Receive Buffer.
      DelayIn   al,dx               ; Get character that was sent to us.
      cmp       al,ah               ; Is it an M?
      jne       check_for_b
;
; We received an 'M', now wait for next character to see if it is a '3'.
;
      mov       cx,1                ; Wait between 55.5 and 111ms for
      call      SetupForWait        ;   next character.
      address   LSR RXB             

rsm_waitfor3:
      DelayIn   al,dx               ; Get current status.
      test      al,LS_DR            ; Is there a character in Receive Buff?
      jnz       rsm_gotchar3        ; Yes! Go and read it.
      call      IsWaitOver          ; No, determine if we've timed out.
      jnc       rsm_waitfor3        ; Haven't timed out; keep looking.

; Not a Logitech - must be a standard Microsoft compatible serial mouse.

      jmp short rsm_notLT

rsm_gotchar3:
      address   RXB LSR             ; Get address of Receive Buffer.
      DelayIn   al,dx               ; Get character that was sent to us.
      cmp       al,bl               ; Is it a 3?
      jne       rsm_notLT

      mov       bx,LT_MOUSE         ; Yes, we've found a Logitech M+ series,
      jmp short rsm_leave           ;   3 button mouse

rsm_notLT:
      mov       bx,MSPS2_MOUSE      ; We didn't get the '3' after the 'M'
      jmp short rsm_leave           ; We still have a standard serial mouse.

check_for_b:
      cmp       al,bh               ; Is it a B?
      jne       rsm_next_char

      mov       bx,MSPS2_MOUSE      ; We've found a BallPoint Mouse
      jmp short rsm_leave

rsm_next_char:
      address   LSR RXB             ; Oh well. Get address of LSR again.
      dec       si                  ; Have we read 5 chars yet?
      jnz       rsm_getchar         ; Nope, we'll give him another try.

; We've read many characters - No a single 'M' or 'B' in the lot.

      mov       bx,NO_MOUSE

rsm_leave:
      pop       dx                  ; Get address of IER.
      pop       ax                  ; Get old value of IER.
      DelayOut  dx,al               ; Restore IER.

      pop       es                  ; Restore environment.
      assume    es:nothing
      pop       di
      pop       si
      pop       dx
      mov       ax,bx               ; Set return value.
      ret

ResetSerialMouse        ENDP

;*****************************************************************************
;
; SetupForWait
;
; This procedure accepts the number of milliseconds that we will want
; to delay for and will set things up for the wait.
;
; ENTRY   CX    Number of Clock ticks to wait for.
;
;*****************************************************************************
SetupForWait    PROC    NEAR

      push      ax                  ; Do your saving !
      push      es

      xor       ax,ax
      mov       es,ax               ; Point to 40:6C = 0:46C

      cli
      mov       ax,es:[LW_ClockTickCount+2]
      mov       [DWFinalCount+2],ax       ; Save ending time (HiWord)
      mov       ax,es:[LW_ClockTickCount] ; Get tick count in AX.
      sti

      add       ax,cx               ; [Current + delay] = delay ends.
      mov       [DWFinalCount],ax   ; Save ending time (LoWord)
      jnc       SFW_End
      
      inc       [DWFinalCount+2]

SFW_End:
      pop       es                  ; Restore now !
      pop       ax
      
      ret

SetupForWait    ENDP

;*****************************************************************************
;
;       IsWaitOver
;
;       This procedure accepts the current time and the ending time and
;       return and indication of whether the current time is past
;       the ending time.
;
;       ENTRY  None
;
;       EXIT    carry clear     Current time is not past ending time
;               carry set       Current time is past ending time
;
;       ALTERS  none
;
;*****************************************************************************
IsWaitOver PROC NEAR

      push      ax                            ; Preserve AX
      push      es                            ; Preserve ES
      xor       ax,ax
      mov       es,ax                         ; Point to 40:6C = 0:46C

      cli
      mov       ax,es:[LW_ClockTickCount]
      mov       [DWCurrCount],ax              ; Save current time (LoWord)
      mov       ax,es:[LW_ClockTickCount+2]   ; Get tick count in AX.
      sti

      cmp       [DWFinalCount+2],ax           ; Compare HiWords
      ja        WaitNotOver                   ; Carry will be clear if wait
                                              ;   is not over.
      mov       ax,es:[LW_ClockTickCount]     ; Compare Lowords
      cmp       [DWFinalCount],ax             ; This will set CY accordingly

WaitNotOver:
      pop       es                            ; Restore ES
      pop       ax                            ; Restore AX
      ret

IsWaitOver ENDP

;*****************************************************************************
;
;  TestForLogitechSerial 
;
;     This procedure will detect the presence of a Logitech Series C
;     serial mouse is present
;
;*****************************************************************************
TestForLogitechSerial PROC NEAR

      call      setupForLogitechSerial ; set COM port to talk to this mouse

      address   IER RXB             ; Get address of Interrupt Enable Reg.
      DelayIn   al,dx               ; Get current contents of IER and
      xor       al,al               ; Disable all interrupts at the
      DelayOut  dx,al               ; COM port level.
      address   MCR IER             ; Get address of Modem Control Reg.
      mov       al,MC_DTR           ; Set DTR active; RTS, OUT1, and OUT2
      DelayOut  dx,al               ; inactive. This powers down mouse.
      mov       cx,9d               ; wait for 1/2 second to pwrdwn mouse
      call      SetupForWait        ; Set up BX:CX and ES:DI properly for
      assume    es:nothing          ; upcoming delay loop.

      address   LSR MCR             ; Get address of Line Status Reg.
;
; Now, we wait the specified amount of time, throwing away any stray
; data that we receive. This gives the mouse time to properly reset
; itself.
;
lt_waitloop:
      DelayIn   al,dx               ; Read and ignore any stray data.
      call      IsWaitOver          ; Determine if we've delayed enough.
      jnc       lt_waitloop         ; If not, keep waiting.

      address   MCR LSR             ; Get address of Modem COntrol Reg.
      mov       al,MC_DTR+MC_RTS+MC_OUT2 ; Set DTR, RTS, and OUT2 active
                                         ; OUT1 inactive.
      DelayOut  dx,al               ; This should power up the mouse.

      mov       cx,9d               ; wait for 1/2 second to pwrup mouse
      call      SetupForWait        ; Set up BX:CX and ES:DI properly for
      assume    es:nothing          ; upcoming delay loop.
                                    ; ask for current baud rate
lt_waitloop2:
      call      IsWaitOver          ; Determine if we've delayed enough.
      jnc       lt_waitloop2

      address   TXB MCR             ; Get address of Transmit Buffer.
      mov       al, 073h            ; Ask for status - send 's'
      DelayOut  dx,al

      mov       cx,1                ; Wait at least 55.5 ms for response.
      call      SetupForWait
      assume    es:nothing
      
      address   RXB TXB             ; Get address of Receive Buffer.

lt_waitloop3:
      DelayIn   al,dx               ; Get character that was sent to us.
      call      IsWaitOver
      jnc       lt_waitloop3

      and       al,10111111b        ; Mask off the mode bit. bit 6.
      cmp       al, 0fh             ; al = Fh means command understood
      jne       no_lt_found

      mov       ax,LT_MOUSE
      jmp short lt_leave

no_lt_found:
      mov       ax,NO_MOUSE

lt_leave:
      ret

TestForLogitechSerial ENDP

;*****************************************************************************
;
;	setupForLogitechSerial
;
;	This procedure will set up the given COM port so that it can talk to
;		a Logitech C series serial mouse.
;
;	ENTRY	DX   Base address of COM port to set up
;
;	EXIT	COM port set up, all interrupts disabled at COM port
;
;	ALTERS	AX
;
;	CALLS	none
;
setupForLogitechSerial	PROC	NEAR

	push	dx		; Save base I/O address.
	address	LCR RXB		; Get address of Line Control Reg.
	mov	al,LC_DLAB	; Set up to access divisor latches.
	DelayOut  dx,al
	address	LATMSB  LCR	; Get address of high word of divisor
	mov	al,HIGH DIV_1200	; latch and set it with value for
	DelayOut  dx,al		; 1200 baud.
	address	LATLSB LATMSB	; Get address of low word of divisor
	mov	al,LOW DIV_1200	; latch and set it with value for
	DelayOut  dx,al		; 1200 baud.
	address	LCR  LATLSB	; Get address of Line Control Reg.
	mov	al,LC_BITS8 + LC_STOP1 + LC_PNONE
	DelayOut  dx,al		; Set 7,n,1; disable access to divisor.
	address	IER  LCR		; Get address of Int. Enable Register
	xor	al,al		; Disable all interrupts at the COM
	DelayOut  dx,al		; port level.
	address	LSR  IER		; Get address of Line Status Reg.
	DelayIn	al,dx		; Read it to clear any errors.
	pop	dx		; Restore base I/O address
	ret

setupForLogitechSerial	ENDP

sEnd     CODE

end




