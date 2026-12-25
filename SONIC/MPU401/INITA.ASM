        page 60, 132

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   inita.asm
;
;   Copyright (c) 1991 Microsoft Corporation.  All Rights Reserved.
;
;   This module is a device driver for the Roland MPU-401 board.
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        PMODE = 1

        .xlist
        include cmacros.inc                   
        include windows.inc
        include mmsystem.inc
        include mmddk.inc
        include mpu401.inc
        .list

        ?PLM=1                          ; Pascal calling convention
        ?WIN=0                          ; NO! Windows prolog/epilog code


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   extrn declarations
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;; 

        externFP <mpuISR>

        externFP <midAcquireHardware>
        externFP <midReleaseHardware>
        externFP <modAcquireHardware>
        externFP <modReleaseHardware>

        externFP <midStart>
        externFP <midStop>


        externB <gbMidiInFlags>         ; in midia.asm
        externB <gbMidiOutFlags>        ; in midia.asm


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   segmentation
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

IFNDEF SEGNAME
        SEGNAME equ <_TEXT>
ENDIF

createSeg %SEGNAME, CodeSeg, word, public, CODE


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   data segment
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

sBegin Data

        globalD gdwOldISR,          0

        globalW gwPort,             -1
        globalB gbInt,              -1
        globalB gbIntBit,           0
        globalW gwIntConPort,       0
        globalW gwEOICommands,      0

        globalW gwMidiInPersistence,0
        globalB gbOldIntMaskBit,    0
        globalB _gfEnabled,         0

sEnd Data

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   code segment
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

sBegin CodeSeg

        assumes cs, CodeSeg
        assumes ds, Data

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; @doc INTERNAL 
;
; @api void | mpuCommandWrite | This function writes a byte to the
;       MPU-401 command port.
;
; @parm AL | The command byte to write.
;
; @rdesc The carry flag is set if the read times out.
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        assumes ds, Data
        assumes es, nothing

cProc mpuCommandWrite <NEAR, PUBLIC> <>
        ParmW   wPort
        ParmB   bCommandByte
cBegin

        mov     al, bCommandByte
        D2 <mpuCommandWrite:#AL>

BUG <mpuCommandWrite: doesn't work if data coming in on Music Quest (no ACK)>

        mov     dx, wPort               ; get the base port address
        inc     dx                      ; point to status port

        xor     cx, cx

mcw_Wait_Hardware_Ready:

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   NOTE: ALWAYS read the data port and toss it...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

if 0
        in      al, dx                  ; read status
        test    al, DSR
        jnz     mcw_Wait_Continue
endif

        dec     dx                      ; point to data port
        in      al, dx                  ; read data and bit bucket it
        inc     dx                      ; point to status port

mcw_Wait_Continue:

        in      al, dx                  ; read status
        test    al, DRR                 ; Q: can we write command?
        jz      mcw_Hardware_Ready      ;   Y: then do it!

;;;;;;;;D3 <to1>
        loop    mcw_Wait_Hardware_Ready ; loop while busy

        D1 <MPUCMD-TO>
        AssertT 1

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   timed out--hardware might just be in a gummed up state, so if we are
;   trying to RESET the adapter, then go for it!
;   DX = (wPort + 1)-->the command/status port
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     al, bCommandByte
        cmp     al, MPU_CMD_RESET       ; Q: reset command?
        jne     mcw_Hardware_Error      ;   N: then fail!

        D2 <FORCE-RESET>
        out     dx, al                  ; send reset command to command port
        jmp     mcw_Exit_Success        ; succeed no matter what...


mcw_Hardware_Error:

        D2 <HARDWARE-ERROR>
        mov     ax, -1                  ; fail!
        jmp     mcw_Exit


mcw_Hardware_Ready:

        mov     al, bCommandByte
        out     dx, al                  ; send byte to command port

        cmp     al, MPU_CMD_RESET       ; Q: reset command (no-ack sent)?
        je      mcw_Exit_Success        ;   Y: succeed if it is...

        xor     cx, cx                  ; timeout value for ACK

mcw_Wait_ACK:

        in      al, dx                  ; get status
        test    al, DSR
        jz      mcw_Read_Data_Byte
;;;;;;;;D3 <to2>
        loop    mcw_Wait_ACK            ; wait for DSR to go low

        D2 <NO-ACK>
        mov     ax, 1                   ; fail!
        jmp     mcw_Exit


mcw_Read_Data_Byte:

        dec     dx                      ; point to data port
        in      al, dx                  ; read data
        inc     dx                      ; back to status port
        cmp     al, 0FEh                ; Q: is this the ACK?
        jne     mcw_Wait_ACK            ;   N: must be data; bit-bucket it


mcw_Exit_Success:

        xor     ax, ax                  ; success!

mcw_Exit:

cEnd


;---------------------------------------------------------------------------;
;
;   InitGetConfiguration
;
;   DESCRIPTION:
;       This function returns the current settings of the hardware for
;       this driver.  We do NOT want too many pieces of code accessing
;       the hardware dependent variables--this is a gateway for the config
;       dialog box only.  No other 'C' code should need this information.
;
;   ENTRY:
;       Nothing.
;
;   EXIT:
;       DWORD -- hi-word is the int, lo-word is the port base.
;
;   HISTORY:
;       10/ 9/91     cjp     created
;
;---------------------------------------------------------------------------;

        assumes ds, Data
        assumes es, nothing

cProc InitGetConfiguration <FAR, PUBLIC> <>
cBegin

        mov     ax, [gwPort]
        mov     dl, [gbInt]
        xor     dh, dh

        D1 <InitGetConfiguration: wPort:#AX  bInt:#DL>

cEnd


;---------------------------------------------------------------------------;
;
;   InitVerifyConfiguration
;
;   DESCRIPTION:
;       This function is responsible for verifying that the configuration
;       information is correct.  We attempt to detect the hardware and
;       gaurantee that the configuration information is valid.  This function
;       should be written in such a way that it can be called _at any time_
;       (enabled or disabled) to verify settings.  Believe it or not, it is
;       ok (but NOT desirable) to crash here... if we DO crash, the .INI
;       settings will NOT be written, so the user can reboot their machine.
;
;       DO EVERYTHING POSSIBLE TO MAKE THIS FUNCTION AS SAFE AND CRASH
;       PROOF AS POSSIBLE!  DO NOT DO STUPID THINGS!  THIS IS *VERIFYING*
;       SETTINGS-->NOT AUTO-DETECTING THE HARDWARE.
;
;   ENTRY:
;       wPort   : port base of MPU-401 to verify.
;       bInt    : int (IRQ) of MPU-401 to verify.
;
;   EXIT:
;       if zero, success
;       else error code.
;
;   HISTORY:
;       10/ 9/91     cjp     created
;
;---------------------------------------------------------------------------;

        assumes ds, Data
        assumes es, nothing

cProc InitVerifyConfiguration <FAR, PUBLIC> <>
        ParmW   wPort
        ParmB   bInt
cBegin

        mov     dx, wPort
        mov     bl, bInt
        D1 <InitVerifyConfiguration: wPort:#DX  bInt:#BL>

        mov     al, bl
        cbw
        or      ax, dx
        cmp     ax, -1
        je      ivc_Exit                ; return -1, improper configuration!

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   If gwPort is set, we cannot muck with the same hardware!! so check for
;   this case and assume the selection is valid. (for example, we may be
;   'enabled' and someone is reconfiguring something in the drivers applet)
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        cmp     [gwPort], dx            ; Q: port same as current?
        jne     ivc_Verify_Hardware     ;   N: then go ahead and poke around

        xor     ax, ax                  ; assume success (IRQ???????)
        jmp     ivc_Exit


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   We are not enabled or the port is not the same as the current one, so
;   anything is game!  We don't need to worry about a VxD cuz that is taken
;   care of above...
;   At this point, the port and IRQ could be valid, so check the hardware
;       DX = wPort
;       BL = bInt
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

ivc_Verify_Hardware:

BUG <InitVerifyConfiguration: think of a CLEAN way to verify IRQ>

        cCall   mpuCommandWrite, <wPort, MPU_CMD_RESET>
        or      ax, ax
        jnz     ivc_Exit

        cCall   mpuCommandWrite, <wPort, MPU_CMD_UART_MODE>

ivc_Exit:

cEnd


;---------------------------------------------------------------------------;
;
;   InitSetConfiguration
;
;   DESCRIPTION:
;       This routine is used to initialize all variables needed to handle
;       the hardware based on INI settings.  It is _assumed_ that the IRQ
;       and Port Base are valid!
;
;   ENTRY:
;       parmW wPort             :   The port base to be 'set.'
;       parmB bInt              :   The IRQ to be 'set.'
;       parmW wMidiInPersistence:   MIDI input persistence
;
;   EXIT:
;       FALSE if failed; non-zero if success
;
;   HISTORY:
;       10/ 9/91     cjp     created
;
;---------------------------------------------------------------------------;

        assumes ds, Data
        assumes es, nothing

cProc InitSetConfiguration <NEAR, PUBLIC> <>
        ParmW   wPort
        ParmB   bInt
        ParmW   wMidiInPersistence
cBegin

        AssertT [_gfEnabled]             ; !!! this would be very bad

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   set the port base and MIDI input persistence
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     ax, wPort
        mov     [gwPort], ax
        mov     ax, wMidiInPersistence
        mov     [gwMidiInPersistence], ax


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;  set the IRQ specific variables appropriately...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     al, bInt
        mov     ah, 1                   ; create PIC mask for IRQ in AH
        mov     cl, al
        cmp     al, 08h                 ; Q: slave or master IRQ?
        jae     isc_Slave_IRQ

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   IRQ is for 'master' PIC--set global variables for IRQ appropriately
;   AL = bInt
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        shl     ah, cl
        mov     [gbIntBit], ah          ; save PIC mask for IRQ

        mov     [gwIntConPort], PIC_IMR_MASTER

        mov     ch, 60h                 ; specific EOI command
        or      ch, al                  ; EOI command for master
        xor     cl, cl                  ; no slave command
        jmp     isc_Save_IRQ_Info


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   IRQ is for 'slave' PIC--set global variables for IRQ appropriately
;   AL = bInt
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

isc_Slave_IRQ:

        sub     cl, 08h
        shl     ah, cl
        mov     [gbIntBit], ah          ; save PIC mask for IRQ

        mov     [gwIntConPort], PIC_IMR_SLAVE

        or      cl, 60h                 ; specific EOI command for slave
        mov     ch, 62h                 ; EOI command for master (cascaded)


isc_Save_IRQ_Info:

        mov     [gwEOICommands], cx     ; save EOI commands for ISR
        mov     [gbInt], al             ; set 'gbInt' to return value
        errn$ isc_Exit


isc_Exit:

ifdef DEBUG
        mov     ax, [gwPort]
        D1      <gwPort:#AX>
        mov     al, [gbInt]
        D2      <gbInt:#AL>
        mov     al, [gbIntBit]
        D2      <gbIntBit:#AL>
        mov     ax, [gwIntConPort]
        D2      <gwIntConPort:#AX>
endif

        mov     ax, 1                   ; return success

cEnd


;---------------------------------------------------------------------------;
;
;   InitResetAdapter
;
;   DESCRIPTION:
;       This function is responsible for putting the adapter into a known
;       state from a random state.
;
;   ENTRY:
;
;   EXIT:
;       if AX == 0, success
;       else FAIL!
;
;   HISTORY:
;       10/ 9/91     cjp     created
;
;---------------------------------------------------------------------------;

        assumes ds, Data
        assumes es, nothing

cProc InitResetAdapter <FAR, PUBLIC> <>
        ParmB   bMode
cBegin

        D1 <InitResetAdapter>

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   This function should ONLY be called if all output/input is suspended
;   and or disabled!  (for example just before leaving Disable and almost
;   first thing during Enable to put hardware in a 'known' state).  In
;   order to keep any VxD underneath us and other VM's happy, we must ask
;   permission to touch the hardware-->if we cannot gain access, then DON'T
;   touch the hardware!!!
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        cCall   modAcquireHardware
        or      ax, ax                  ; Q: can we get it?
        jnz     ira_Exit                ;   N: then don't hose hardware!!!

        cCall   mpuCommandWrite, <gwPort, MPU_CMD_RESET>
        push    ax                      ; save return value
        or      ax, ax
        jnz     ira_Release_Hardware    ; hmm...

        cmp     bMode, IRA_MODE_POWERON
        je      ira_Release_Hardware    ; succeed

        pop     ax                      ; dump previous return value
        cCall   mpuCommandWrite, <gwPort, MPU_CMD_UART_MODE>
        push    ax                      ; save return value

ira_Release_Hardware:

        cCall   modReleaseHardware      ; release it for public consumption!
        pop     ax                      ; restore return value

ira_Exit:

cEnd


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; @doc INTERNAL
;
; @api LPFUNC | InitSetInterruptVector | This function will hook the correct
;       interrupt vector for the supplied IRQ.
;
; @rdesc The return value is the previous interrupt handler.
;
; @xref 
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        assumes ds, Data
        assumes es, nothing

cProc InitSetInterruptVector <NEAR, PUBLIC> <>
        ParmB   bIRQ
        ParmD   lpNewISR
cBegin

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   convert IRQ to interrupt vector...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     al, bIRQ
        mov     ah, 08h
        cmp     al, ah                  ; Q: slave or master IRQ?
        jl      isv_Continue

        mov     ah, (70h - 08h)         ;   slave

isv_Continue:

        add     al, ah                  ; AL = interrupt vector

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   get old interrupt vector (AL == interrupt vector)
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     ah, 35h
        int     21h                     ; get the old vector in es:bx

        push    es                      ; save for a bit
        push    bx


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   set new interrupt vector (AL == interrupt vector)
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     ah, 25h
        push    ds
        lds     dx, lpNewISR
        assumes ds, nothing
        int     21h                     ; set the new vector
        pop     ds

        pop     ax                      ; restore old ISR for return value
        pop     dx                      ; ... DX:AX is old handler

cEnd


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; @doc INTERNAL 
;
; @api WORD | midSuspend | This function suspends midi input.
;
; @rdesc The return value is non-zero if failed; zero if success.
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        assumes ds, Data
        assumes es, nothing

cProc midSuspend <NEAR, PUBLIC> <>
cBegin

        D2 <midSuspend>

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   ALWAYS: restore PIC mask to original state.  this _may_ leave the IRQ
;   unmasked; but this is ok because the ISR deals with it...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        EnterCritAndTrashBX             ; !!! Trashes BX !!!
        mov     dx, [gwIntConPort]
        in      al, dx

        mov     ah, [gbIntBit]
        not     ah
        and     al, ah
        or      al, [gbOldIntMaskBit]

        out     dx, al
        LeaveCritAndTrashBX             ; !!! Trashes BX !!!


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   Release the hardware if we own it.  If a VxD is installed, no ints will
;   be reflected into the Windows VM after releasing the hardware... so
;   we will REALLY be suspended.  If no VxD, the ISR will start ignoring
;   ints until the interrupt vector is unhooked.
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        xor     ax, ax                          ; assume success
        test    [gbMidiInFlags], MIF_ALLOCATED
        jz      mid_Suspend_Exit                ; exit if hardware not allocated

        test    [gbMidiInFlags], MIF_STARTED    ; Q: currently active?
        jz      mid_Suspend_Release             ;   N: then just release hardware

        call    midStop
        or      [gbMidiInFlags], MIF_RESTART    ; flag we need to restart...

mid_Suspend_Release:

        cCall   midReleaseHardware              ; AX == 0 if success...
        or      [gbMidiInFlags], MIF_SUSPENDED

mid_Suspend_Exit:

cEnd


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; @doc INTERNAL 
;
; @api WORD | midRestart | This function resumes paused midi input.  Since
;       we're running in uart mode, that just means we enable our interrupt.
;
; @rdesc The return value is non-zero if failed; zero if success.
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        assumes ds, Data
        assumes es, nothing

cProc midReactivate <NEAR, PUBLIC> <>
cBegin

        D2 <midReactivate>

        test    [gbMidiInFlags], MIF_SUSPENDED
        jz      mid_Reactivate_Success  ; succeed if not suspended...

        D2 <reactivating>

        cCall   midAcquireHardware
        or      ax, ax                  ; Q: we get it?
        jnz     mid_Reactivate_Exit     ;   N: fail!

        test    [gbMidiInFlags], MIF_RESTART
        jz      mid_Reactivate_Success  ; succeed if wasn't started...
        call    midStart                ; start it back up

mid_Reactivate_Success:

        and     [gbMidiInFlags], not (MIF_RESTART or MIF_SUSPENDED)
        xor     ax, ax                  ; success

mid_Reactivate_Exit:

cEnd


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; @doc INTERNAL 
;
; @api WORD | modSuspend | This function suspends midi output.
;
; @rdesc The return value is non-zero if failed; zero if success.
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        assumes ds, Data
        assumes es, nothing

cProc modSuspend <NEAR, PUBLIC> <>
cBegin

        D2 <modSuspend>

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   Release the hardware if we own it.
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        xor     ax, ax
        test    [gbMidiOutFlags], MOF_ALLOCATED
        jz      mod_Suspend_Exit

        cCall   modReleaseHardware
        or      [gbMidiOutFlags], MOF_SUSPENDED

mod_Suspend_Exit:

cEnd


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; @doc INTERNAL 
;
; @api WORD | modRestart | This function resumes paused midi input.  Since
;       we're running in uart mode, that just means we enable our interrupt.
;
; @rdesc The return value is non-zero if failed; zero if success.
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        assumes ds, Data
        assumes es, nothing

cProc modReactivate <NEAR, PUBLIC> <>
cBegin

        D2 <modReactivate>

        xor     ax, ax                  ; assume success
        test    [gbMidiOutFlags], MOF_SUSPENDED
        jz      mod_Reactivate_Exit

        D2 <reactivating>

        cCall   modAcquireHardware
        or      ax, ax                  ; Q: can we get hardware?
        jnz     mod_Reactivate_Exit     ;   N: bummer (stay suspended!)

        and     [gbMidiOutFlags], not MOF_SUSPENDED
        xor     ax, ax                  ; success

mod_Reactivate_Exit:

cEnd


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; @doc INTERNAL
;
; @api WORD | Enable | This function enables the card.
;
; @rdesc The return value is zero if the call is successful otherwise
;       and error code is returned.
;
; @xref Disable
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        assumes ds, Data
        assumes es, nothing

cProc Enable <FAR, PUBLIC> <>
cBegin
         
        D1 <Enable>

        mov     al, [gbInt]
        cbw     
        or      ax, [gwPort]
        cmp     ax, -1
        jne     enable_We_Are_Configured
        jmp     enable_Exit


enable_We_Are_Configured:

        xor     ax, ax
        cmp     [_gfEnabled], al        ; Q: are we already enabled?
        jne     enable_Exit             ;   Y: then succeed


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   disable the card's interrupt at the PIC
;
;   retail win386 3.0 gets upset if we mask an already masked IRQ
;   so we only mask it if needed.  Also, we MUST restore the PIC to its
;   previous state when Disabling...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

enable_Mask_IRQ:

        EnterCritAndTrashBX             ; !!! Trashes BX !!!
        mov     dx, [gwIntConPort]
        in      al, dx

        mov     ah, al
        and     ah, [gbIntBit]          ; get original mask state for IRQ
        mov     [gbOldIntMaskBit], ah   ; save it for disable
        jnz     @F                      ; if already masked, don't do again

        or      al, [gbIntBit]
        out     dx, al                  ; mask our interrupt
@@:     LeaveCritAndTrashBX             ; !!! Trashes BX !!!


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   reset the adapter because we don't know what state it is in and force
;   it into UART mode...  if this succeeds, then there is a very very
;   good chance that the rest of this function will also.
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        cCall   InitResetAdapter, <IRA_MODE_UART>
        or      ax, ax
        jnz     enable_Exit             ; non-zero return == fail!


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   set our ISR--save old interrupt vector
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     dx, seg mpuISR
        mov     ax, offset mpuISR
        mov     bl, [gbInt]
        cCall   InitSetInterruptVector, <bx, dx, ax>

        mov     [gdwOldISR].sel, dx
        mov     [gdwOldISR].off, ax

        inc     [_gfEnabled]            ; mark as being enabled (we're ready!)

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   reactivate MIDI input and output if it was active during Disable...
;   if ANY of this fails, we're really hosed!!
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        cCall   modReactivate           ; !!! MIDI _output_ first !!!
        cCall   midReactivate

        D1      <Enable ok>
        xor     ax, ax                  ; no error

enable_Exit:

cEnd


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; @doc INTERNAL 
;
; @api WORD | Disable | This function disables the driver.
;
; @rdesc The return value is zero if the call is successful otherwise
;       and error code is returned.
;
; @xref Enable
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        assumes ds, Data
        assumes es, nothing

cProc Disable <FAR, PUBLIC> <>
cBegin

        D1 <Disable>

        xor     ax, ax                  ; no error
        cmp     [_gfEnabled], al        ; Q: are we currently enabled?
        je      disable_Exit            ;   N: then exit (success)

        mov     [_gfEnabled], al

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   Suspend MIDI input and output if it is going...  NOTE: if any of these
;   operations fail, there isn't much we can do about it... so continue
;   on and hope for the best.  If this DID happen, we probably don't have
;   a chance of getting re-Enabled; which is correct behavior.
;
;   NOTE: we suspend MIDI _input_ first because a callback could be generated
;   that would cause MIDI _output_.  In this way, MIDI input being suspended
;   will suspend MIDI output-->and we don't have to check if output is 
;   suspended in the ISR... blah blah blah.
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        cCall   midSuspend              ; !!! MIDI _input_ first !!!
        cCall   modSuspend
        cCall   InitResetAdapter, <IRA_MODE_POWERON>


;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   restore the old interrupt vector
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        mov     bl, [gbInt]
        cCall   InitSetInterruptVector, <bx, [gdwOldISR].sel, [gdwOldISR].off>

        xor     ax, ax
        D2 <Disable ok>


disable_Exit:


cEnd

sEnd CodeSeg

        end

