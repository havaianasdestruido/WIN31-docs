        page 60, 132

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   midia.asm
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

        externNP <midSendPartBuffer>

        externB <gbIntBit>
        externB <gbOldIntMaskBit>
        externW <gwIntConPort>
        externW <gwPort>

ifdef DEBUG
        externD <_gdwDebugMODWriteErrors>
        externD <_gdwDebugMODataWrites>
        externD <_gdwDebugMOShortMsgs>
        externD <_gdwDebugMOShortMsgsRS>
        externD <_gdwDebugMOShortMsgsBogus>
        externD <_gdwDebugMOLongMsgs>

        externD <_gdwDebugMIBytesRcvd>
        externD <_gdwDebugMIShortMsgsRcvd>
        externD <_gdwDebugMILongMsgsRcvd>
        externW <_gwDebugMILongErrors>
        externW <_gwDebugMIShortErrors>

        externD <_gdwDebugMidiDrvCallbacks>
endif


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

        globalB gbMidiInFlags,      0
        globalB gbMidiOutFlags,     0

ifdef DEBUG
        globalW gwDebugQueueOF,     0
        globalW gwDebugInQueue,     0
        globalW gwDebugMaxInQueue,  0
        globalW gwDebugQueueKick,   0
endif

sEnd Data


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
;
;   code segment
;
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

sBegin CodeSeg

        assumes cs, CodeSeg
        assumes ds, Data

ifdef DEBUG
;---------------------------------------------------------------------------;
;   DebugMidi
;---------------------------------------------------------------------------;

        assumes ds, nothing
        assumes es, nothing

        public DebugMidi
DebugMidi proc far

        pushf
        pusha
        push    es
        push    ds

        mov     ax, DGROUP              ; set up local DS
        mov     ds, ax
        assumes ds, Data

        D1      < >
        D1      <MIDI--Debug Dump-O-Matic>
        D1      <--------------------------------------------------------------------->

        D1      <MIDI Output:>
        mov     ax, [_gdwDebugMODWriteErrors].lo
        mov     bx, [_gdwDebugMODWriteErrors].hi
        mov     cx, [_gdwDebugMODataWrites].lo
        mov     dx, [_gdwDebugMODataWrites].hi
        D1      <   gdwDebugMODWriteErrors:#BX#AXh     gdwDebugMODataWrites:#DX#CXh>

        mov     ax, [_gdwDebugMOShortMsgs].lo
        mov     bx, [_gdwDebugMOShortMsgs].hi
        mov     cx, [_gdwDebugMOShortMsgsRS].lo
        mov     dx, [_gdwDebugMOShortMsgsRS].hi
        D1      <      gdwDebugMOShortMsgs:#BX#AXh    gdwDebugMOShortMsgsRS:#DX#CXh>

        mov     ax, [_gdwDebugMOShortMsgsBogus].lo
        mov     bx, [_gdwDebugMOShortMsgsBogus].hi
        mov     cx, [_gdwDebugMOLongMsgs].lo
        mov     dx, [_gdwDebugMOLongMsgs].hi
        D1      < gdwDebugMOShortMsgsBogus:#BX#AXh       gdwDebugMOLongMsgs:#DX#CXh>

        D1      < >
        D1      <MIDI Input:>
        mov     ax, [_gdwDebugMIBytesRcvd].lo
        mov     bx, [_gdwDebugMIBytesRcvd].hi
        mov     cx, [_gdwDebugMIShortMsgsRcvd].lo
        mov     dx, [_gdwDebugMIShortMsgsRcvd].hi
        D1      <      gdwDebugMIBytesRcvd:#BX#AXh  gdwDebugMIShortMsgsRcvd:#DX#CXh>

        mov     ax, [_gdwDebugMILongMsgsRcvd].lo
        mov     bx, [_gdwDebugMILongMsgsRcvd].hi
        mov     cx, [_gdwDebugMidiDrvCallbacks].lo
        mov     dx, [_gdwDebugMidiDrvCallbacks].hi
        D1      <   gdwDebugMILongMsgsRcvd:#BX#AXh gdwDebugMidiDrvCallbacks:#DX#CXh>

        mov     ax, [_gwDebugMILongErrors]
        mov     bx, [_gwDebugMIShortErrors]
        D1      <      gwDebugMILongErrors:#AXh         gwDebugMIShortErrors:#BXh>

        D1      < >
        D1      <MIDI Queue Stuff:>
        mov     ax, [gwDebugQueueOF]
        mov     bx, [gwDebugMaxInQueue]
        D1      <           gwDebugQueueOF:#AXh            gwDebugMaxInQueue:#BXh>

        mov     ax, [gwDebugQueueKick]
        D1      <         gwDebugQueueKick:#AXh>

        D1      < >

        pop     ds
        assumes ds, nothing
        pop     es
        popa
        popf
        ret

DebugMidi endp
endif


;---------------------------------------------------------------------------;
;
;   CritEnter
;
;       saves the current state of the interrupt flag on the stack then
;       disables interrupts.
;
;   Registers Destroyed:
;       BX, FLAGS
;
;---------------------------------------------------------------------------;

        assumes ds, nothing
        assumes es, nothing

cProc CritEnter <FAR, PASCAL, PUBLIC>, <>
cBegin nogen
        pop     dx                      ; get return addr
        pop     ax
        pushf
        pushf
        pop     bx
        test    bh, 2                   ; if interrupts are already off, don't
        jz      no_cli                  ; ... blow ~300 clocks doing the cli
        cli
no_cli:
        push    ax
        push    dx
        ret
cEnd nogen


;---------------------------------------------------------------------------;
;
;   CritLeave
;
;       restore the interrupt state saved by CritEnter
;
;   Registers Destroyed:
;       BX, FLAGS
;
;---------------------------------------------------------------------------;

        assumes ds, nothing
        assumes es, nothing

cProc CritLeave <FAR, PASCAL, PUBLIC>, <>
cBegin nogen
        pop     dx                      ; get return addr
        pop     ax

        pop     bx
        test    bh, 2
        jz      no_sti
        sti
no_sti:
        push    ax
        push    dx
        ret
cEnd nogen



BUG <xxxAcquireHardware: VxD stuff needs to be implemented someday>

;---------------------------------------------------------------------------;
;
;   WORD FAR PASCAL modAcquireHardware( void )
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;       IF success
;           AX = 0, go ahead and open
;       ELSE
;           AX = non-zero error code:
;
;   USES:
;       Flags, AX, BX, DX
;
;---------------------------------------------------------------------------;

        assumes ds, Data
        assumes es, nothing

cProc modAcquireHardware <FAR, PASCAL, PUBLIC> <>
cBegin

        D2 <modAcquireHardware>

        mov     ax, -1                      ; assume bad news
        test    [gbMidiOutFlags], MOF_ALLOCATED
        jnz     mod_AH_Exit                 ; Q: is the hardware available?

        D2 <acquire>

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   NOTE: if we have a VxD underneath this driver, this is the place to tell
;   it that we need the MIDI output hardware...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        or      [gbMidiOutFlags], MOF_ALLOCATED
        xor     ax, ax                      ; success

mod_AH_Exit:

cEnd


;---------------------------------------------------------------------------;
;
;   WORD FAR PASCAL modReleaseHardware( void )
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;       IF success
;           AX = 0, go ahead and close
;       ELSE
;           AX = non-zero error code:
;
;   USES:
;       Flags, AX, BX, DX
;
;---------------------------------------------------------------------------;

        assumes ds, Data
        assumes es, nothing

cProc modReleaseHardware <FAR, PASCAL, PUBLIC> <>
cBegin

        D2 <modReleaseHardware>

        mov     ax, -1                      ; assume bad news
        test    [gbMidiOutFlags], MOF_ALLOCATED
        jz      mod_RH_Exit                 ; exit if not allocated.


        D2 <release>

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   NOTE: if we have a VxD underneath this driver, this is the place to tell
;   it that we no longer need the MIDI output hardware...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        and     [gbMidiOutFlags], not MOF_ALLOCATED
        xor     ax, ax                      ; success

mod_RH_Exit:

cEnd


;---------------------------------------------------------------------------;
;
;   WORD FAR PASCAL midAcquireHardware( void )
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;       IF success
;           AX = 0, go ahead and open
;       ELSE
;           AX = non-zero error code:
;
;   USES:
;       Flags, AX, BX, DX
;
;---------------------------------------------------------------------------;

        assumes ds, Data
        assumes es, nothing

cProc midAcquireHardware <FAR, PASCAL, PUBLIC> <>
cBegin

        D2 <midAcquireHardware>

        mov     ax, -1                      ; assume bad news
        test    [gbMidiInFlags], MIF_ALLOCATED
        jnz     mid_AH_Exit                 ; Q: is the hardware available?


        D2 <acquire>

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   NOTE: if we have a VxD underneath this driver, this is the place to tell
;   it that we need the MIDI input hardware...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
        
        or      [gbMidiInFlags], MIF_ALLOCATED
        xor     ax, ax                      ; success

mid_AH_Exit:

cEnd


;---------------------------------------------------------------------------;
;
;   WORD FAR PASCAL midReleaseHardware( void )
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;       IF success
;           AX = 0, go ahead and close
;       ELSE
;           AX = non-zero error code:
;
;   USES:
;       Flags, AX, BX, DX
;
;---------------------------------------------------------------------------;

        assumes ds, Data
        assumes es, nothing

cProc midReleaseHardware <FAR, PASCAL, PUBLIC> <>
cBegin

        D2 <midReleaseHardware>

        mov     ax, -1                      ; assume bad news
        test    [gbMidiInFlags], MIF_ALLOCATED
        jz      mid_RH_Exit


        D2 <release>

;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;
;   NOTE: if we have a VxD underneath this driver, this is the place to tell
;   it that we no longer need the MIDI input hardware...
;- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -;

        and     [gbMidiInFlags], not MIF_ALLOCATED
        xor     ax, ax                      ; success

mid_RH_Exit:

cEnd

;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; @doc INTERNAL 
;
; @api void | mpuFlushBuffer | Flushes any data in the on-card buffer.
;       This is done when input is (re)started.
;
; @comm If there's more than one byte in the buffer, it takes some time for
;       the DSR to go low again.  With some experimentation, 50 loops worked
;       for a 386 33 MHz.
;
; @rdesc None.
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        assumes ds, Data
        assumes es, nothing

cProc mpuFlushBuffer <NEAR, PUBLIC> <>
cBegin

        D2 <flush>

        mov     dx, [gwPort]            ; get the base port address

mfb_Next_Byte:

        inc     dx                      ; point to status port
        mov     cx, 50                  ; setup loop counter - see comment

mfb_Try_Again:

        in      al, dx                  ; read status
        test    al, DSR                 ; see if there is data (DSR is low)  
        jz      mfb_Data_Available      ; jump if there is data
        loop    mfb_Try_Again           ; try again

        jmp     mfb_Exit                ; jump if timed out

mfb_Data_Available:

        dec     dx                      ; point to data port
        in      al, dx                  ; read data
        jmp     mfb_Next_Byte           ; see if there's more data


mfb_Exit:

cEnd


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; @doc INTERNAL 
;
; @api WORD | midStart | This function starts midi input.  Since we're
;       running in uart mode, that just means we enable our interrupt.
;
; @rdesc There is no return value.
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        assumes ds, Data
        assumes es, nothing

cProc midStart <FAR, PUBLIC> <>
cBegin

        D2 <midStart>

        test    [gbMidiInFlags], MIF_STARTED
        jnz     mid_Start_Exit          ; exit if already started

ifdef DEBUG
        xor     ax, ax
        mov     [gwDebugQueueOF], ax
        mov     [gwDebugMaxInQueue], ax
        mov     [gwDebugQueueKick], ax
endif

        EnterCritAndTrashBX             ; !!! Trashes BX !!!

        cCall   mpuFlushBuffer          ; get rid of any crud in FIFO

        mov     dx, [gwIntConPort]
        in      al, dx                  ; get mask bits
        mov     ah, [gbIntBit]
        not     ah
        and     al, ah                  ; enable ints
        out     dx, al

        or      [gbMidiInFlags], MIF_STARTED

        LeaveCritAndTrashBX             ; !!! Trashes BX !!!

mid_Start_Exit:

cEnd


;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;
; @doc INTERNAL 
;
; @api WORD | midStop | This function stops midi input.  Since we're
;       running in uart mode, that just means we disable our interrupt.
;
; @rdesc There is no return value.
;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

        assumes ds, Data
        assumes es, nothing

cProc midStop <FAR, PUBLIC> <>
cBegin

        D2 <midStop>

        test    [gbMidiInFlags], MIF_STARTED
        jz      mid_Stop_Exit           ; Q: are we already stopped?

        EnterCritAndTrashBX             ; !!! Trashes BX !!!

        and     [gbMidiInFlags], not MIF_STARTED
        mov     dx, [gwIntConPort]
        in      al, dx
        or      al, [gbIntBit]
        out     dx, al                  ; mask our ints on PIC

        LeaveCritAndTrashBX             ; !!! Trashes BX !!!

        cCall   midSendPartBuffer       ; send any unfinished headers back


ifdef DEBUG
        call    DebugMidi
endif

mid_Stop_Exit:

cEnd

sEnd CodeSeg

        end
