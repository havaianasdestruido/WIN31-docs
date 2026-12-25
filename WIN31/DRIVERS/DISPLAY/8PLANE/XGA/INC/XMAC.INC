;/***************************************************************************
;/* Module Name:
;/*   XMAC.INC
;/* Description:
;/*   Contains macros used to interface to the Eway hardware.
;/* Entry Points:
;/*   None
;/* Publics:
;/*   winentry     - save 32-bit regs at Windows entry points
;/*   winexit      - save 32-bit regs at exit points to Windows
;/*   memregbase   - get access to Eway h/w
;/*   memregread   - read memory mapped register contents
;/*   memregwrite  - write memory mapped register value
;/*   ioregread    - read value from I/O area
;/*   ioregwrite   - write value to I/O area
;/*   iodstrread   - read dword string from I/O area
;/*   iodstrwrite  - write dword string to I/O area
;/*   waitshort    - wait for Eway to finish current operation
;/* Programmers:
;/*   Various
;/* Date:
;/*   17/2/90
;/* Change Activity:
;/*  <D33<   01/06/90 PRH  Created macros to save/restore 32-bit
;/*                        regs for Windows entry points.
;/*  <MWC<   18/06/90 MWC  Macros for driver critical sections
;/*  <P125<  25/06/90 MWC  Save Gs/Fs On WinEntry/Exit
;/*  <P136<  10/07/90 RJN  Change Start_Critical macro to check hardware
;/*                        state instead of flag set by VDD
;/*  <P154<  23/07/90 RJN  Reverse PTR136 as it introduces a BUG
;/* <P0032<  13/08/91 OPG  The mask problem on the 80286 processor causes
;/*                        the Hardward Interrupt State not to be restored by
;/*                        popf from a previously saved flag.
;/*                        RestoreInterrupt macro is introduced to carry out
;/*                        this task.
;/*                        DisableInterrupt macro is also introduced which
;/*                        save the flag register onto the stack and disable the
;/*                        Hardware Interrupt.
;/***************************************************************************



;WAIT_TEST equ 0               ; If defined => do a waitshort test (see later)




;/*----------------------------------------------------------------------------
;/* Macro Name:      WINENTRY          ;<D33<
;/* Purpose:
;/*   To save EDI, ESI, EBP at Windows entry points. This macro must be placed
;/*   immediately after the cBegin macro.
;/* Assumptions:
;/*   None
;/* IN:
;/* OUT:
;/* SIDE EFFECTS:
;/* NOTES:
;/*----------------------------------------------------------------------------

winentry        macro                   ;<D33<
                                        ;<D33<
                push    ebp             ;<D33<
                push    edi             ;<D33<
                push    esi             ;<D33<
                push    gs              ;<P125<
                push    fs              ;<P125<
                                        ;<D33<
                endm                    ;<D33<

;/*----------------------------------------------------------------------------
;/* Macro Name:      WINEXIT            ;<D33<
;/* Purpose:
;/*   To restore EDI, ESI, EBP at exit from Windows entry points. This macro
;/*   must be placed immediately before the 'cEnd' macro.
;/* Assumptions:
;/*   None
;/* IN:
;/* OUT:
;/* SIDE EFFECTS:
;/* NOTES:
;/*----------------------------------------------------------------------------

winexit         macro                   ;<D33<
                                        ;<D33<
                pop     fs              ;<P125<
                pop     gs              ;<P125<
                pop     esi             ;<D33<
                pop     edi             ;<D33<
                pop     ebp             ;<D33<
                                        ;<D33<
                endm                    ;<D33<

;/*----------------------------------------------------------------------------
;/* Macro Name:      MEMREGBASE
;/* Purpose:
;/*   To provide access to the Eway memory mapped registers for subsequent
;/*   reads/writes using memregread/memregwrite resp.
;/* Assumptions:
;/*   The global variable MemRegBaseAddr is set up by initialisation code
;/* IN:
;/* OUT:
;/*   gs:bx point to the base address of the Eway memory mapped registers
;/* SIDE EFFECTS:
;/* NOTES:
;/*----------------------------------------------------------------------------

memregbase      macro

                lgs     bx,[MemRegBaseAddr]

                endm



;/*----------------------------------------------------------------------------
;/* Macro Name:      MEMREGREAD
;/* Purpose:
;/*   To read data from an Eway memory mapped register
;/* Assumptions:
;/*   A memregbase has been performed and gs:bx left intact
;/* IN:
;/*   inreg     - the 80x86 register to place the result in
;/*   regnum    - the offset of the Eway register to read
;/* OUT:
;/*   The register specified by inreg contains the value in the specified
;/*   Eway register
;/* SIDE EFFECTS:
;/* NOTES:
;/*   It is possible to detect code trying to write a PixOp without having
;/*   waited for the hardware to finish its previous op by defining the
;/*   'variable' WAIT_TEST, and re-building.
;/*   Any violations cause an interrupt to stop a symbolic debugger.
;/*   NEEDS  externB  WaitFlag in all source files (or include xdata.inc!)
;/*   May force short jumps out of range when incorporated!!
;/*----------------------------------------------------------------------------

memregread      macro   inreg, regnum
                local   wait_issued

                ; Check for a waitshort before PixOp
                IFDEF WAIT_TEST
                        push    ds              ; Save current data segment
                        push    ax              ;
                        mov     ax, Seg WaitFlag        ; Get access to flag
                        mov     ds, ax

                        IFIDNI  <regnum>,<pixel_op>
                                mov     ds:[WaitFlag], FALSE
                        ELSE
                                cmp     ds:[WaitFlag], TRUE
                                je      wait_issued
                                int     03h     ; Stop symbolic debugger
                                mov     ds:[WaitFlag], FALSE
                        wait_issued:
                        ENDIF

                        pop     ax              ;
                        pop     ds              ; Restore data segment
                ENDIF


                ; Read the data
                mov     inreg,gs:[bx+regnum]

                endm




;/*----------------------------------------------------------------------------
;/* Macro Name:      MEMREGWRITE
;/* Purpose:
;/*   To write data to an Eway memory mapped register
;/* Assumptions:
;/*   A memregbase has been performed and gs:bx left intact
;/* IN:
;/*   outreg    - the 80x86 register containing the data to write out
;/*   regnum    - the offset of the Eway register to write
;/* OUT:
;/* SIDE EFFECTS:
;/* NOTES:
;/*   See notes for memregbase
;/*----------------------------------------------------------------------------

memregwrite     macro   regnum,outreg
                local   wait_issued

                ; Check for a waitshort before PixOp
                IFDEF WAIT_TEST
                        push    ds              ; Save current data segment
                        push    ax
                        mov     ax, Seg WaitFlag        ; Get access to flag
                        mov     ds, ax

                        IFIDNI  <regnum>,<pixel_op>
                                mov     ds:[WaitFlag], FALSE
                        ELSE
                                cmp     ds:[WaitFlag], TRUE
                                je      wait_issued
                                int     03h     ; Stop symbolic debugger
                                mov     ds:[WaitFlag], FALSE
                        wait_issued:
                        ENDIF

                        pop     ax
                        pop     ds              ; Restore data segment
                ENDIF



                ; Perform the write operation
                mov     gs:[bx+regnum],outreg

                endm







;/*----------------------------------------------------------------------------
;/* Macro Name:      IOREGREAD
;/* Purpose:
;/*   To read data from the specified I/O port
;/* Assumptions:
;/*   The global variable IORegBaseAddr is set up by initialisation code
;/* IN:
;/*   inreg     - the 80x86 register in which the result is to be placed
;/*   regnum    - the number of the I/O port to read from
;/* OUT:
;/*   The register specified by inreg is filled with the I/O port contents
;/* SIDE EFFECTS:
;/*   dx is overwritten
;/* NOTES:
;/*----------------------------------------------------------------------------

ioregread       macro   inreg,regnum

                mov     dx, [IoRegBase]
                add     dx, regnum
                in      inreg, dx

                endm



;/*----------------------------------------------------------------------------
;/* Macro Name:      IODSTRREAD
;/* Purpose:
;/*   To read a string of DWORD data from the specified I/O port
;/* Assumptions:
;/*   The global variable IORegBaseAddr is set up by initialisation code
;/* IN:
;/*   regnum    - the number of the I/O port to read from
;/*   cx        - the number of DWORDs to read
;/*   ES:DI     - the start location of the resulting string
;/* OUT:
;/*   ES:DI     - doesn't point to the start of the string anymore
;/* SIDE EFFECTS:
;/*   dx is overwritten
;/* NOTES:
;/*   Make sure the value of the direction flag is correct!
;/*----------------------------------------------------------------------------

iodstrread      macro   regnum

                mov     dx, [IoRegBase]
                add     dx, regnum
                rep     insd

                endm






;/*----------------------------------------------------------------------------
;/* Macro Name:      IOREGWRITE
;/* Purpose:
;/*   To write data to a specified I/O port
;/* Assumptions:
;/*   The global variable IORegBaseAddr is set up by initialisation code
;/* IN:
;/*   outreg    - the 80x86 register whose value is to be written out
;/*   regnum    - the number of the I/O port to write to
;/* OUT:
;/* SIDE EFFECTS:
;/*   dx is overwritten
;/* NOTES:
;/*----------------------------------------------------------------------------

ioregwrite      macro   regnum,outreg

                mov     dx,[IoRegBase]
                add     dx,regnum
                out     dx,outreg

                endm



;/*----------------------------------------------------------------------------
;/* Macro Name:      IODSTRWRITE
;/* Purpose:
;/*   To write a string of DWORD data to the specified I/O port
;/* Assumptions:
;/*   The global variable IORegBaseAddr is set up by initialisation code
;/* IN:
;/*   regnum    - the number of the I/O port to write to
;/*   cx        - the number of DWORDs to write
;/*   DS:SI     - the start location of the source string
;/* OUT:
;/*   DS:SI     - doesn't point to the start of the string anymore
;/* SIDE EFFECTS:
;/*   dx is overwritten
;/* NOTES:
;/*   Make sure the value of the direction flag is correct!
;/*----------------------------------------------------------------------------

iodstrwrite     macro      regnum

                mov     dx,[IoRegBase]
                add     dx,regnum
                rep     outsd

                endm







;/*----------------------------------------------------------------------------
;/* Macro Name:      WAITSHORT
;/* Purpose:
;/*   To wait until the Eway hardware is no longer busy, by polling in a
;/*   tight loop
;/* Assumptions:
;/*   The global variable MemRegBaseAddr is set up by initialisation code
;/* IN:
;/* OUT:
;/* SIDE EFFECTS:
;/*   If the hardware has just started its operation you're going to
;/*   waste a lot of time, and slow down Eway somewhat!
;/* NOTES:
;/*   MUST perform one of these before starting any PixOp, (or writing to Vram
;/*   on Eway 2). See notes in Memregread for how this can be checked.
;/*----------------------------------------------------------------------------

waitshort       macro
                local   lop




                IFDEF WAIT_TEST
                        push    ds              ; Save current data segment
                        push    ax
                        mov     ax, Seg WaitFlag        ; Get access to flag
                        mov     ds, ax
                        mov     ds:[WaitFlag], TRUE
                        pop     ax
                        pop     ds              ; Restore data segment
                ENDIF


                lop:
                test    byte ptr gs:[bx+pi_control],pi_busy
                jnz     short lop


                endm
;/*----------------------------------------------------------------------------
;/* Macro Name: Start_Critical
;/* Purpose:
;/*   Tests To See If Driver Has Screen Focus
;/*        If Not, Jumps To An Named Exit Label
;/*        Otherwise, Declares A Critical Section
;/*        And Executes The Ensuing Code
;/*
;/* Assumptions:
;/*        Proper Exit Label Provided, And Suitable
;/*        Return Values Prepared.
;/*        Windows Calls With Switch Forground/Background
;/*        In Sswitch Using int 2fh.
;/* IN:
;/* OUT:
;/* SIDE EFFECTS:
;/* NOTES:
;/*        Microsoft intend to go pre-emptive On Version 3.1
;/*        This will require the Vdd to co-operate with the
;/*        Critical Section Stuff.
;/*----------------------------------------------------------------------------

Start_Critical Macro Label_To_Skip_Code
        Local  Driver_Has_Focus
ifNdef Driver_Focused
        externW Driver_Focused
endif
;       push   ax
;       mov    ax,4003H
;       int    2FH
;       pop    ax

;       mov     dx, [IoRegBase]   ;<P136< <P154< Operating mode register is
;       in      al, dx            ;<P136< <P154< at zero offset
;       and     al, 04h           ;<P136< <P154< mask off vga/native bit
;       cmp     al, 0             ;<P136< <P154< if set we are in native mode

        cmp    Driver_Focused,0   ;<P136< <P154< no longer test flag - ok do!
        jne    Driver_Has_Focus
        jmp    Label_To_Skip_Code
Driver_Has_Focus:
        endm

;/*----------------------------------------------------------------------------
;/* Macro Name: End_Critical
;/* Purpose:
;/*
;/*        Finishes A Critical Section Off
;/*
;/* Assumptions:
;/* IN:
;/* OUT:
;/* SIDE EFFECTS:
;/* NOTES:
;/*        Microsoft intend to go pre-emptive On Version 3.1
;/*        This will require the Vdd to co-operate with the
;/*        Critical Section Stuff.
;/*----------------------------------------------------------------------------
End_Critical Macro
;       push   ax
;       mov    ax,4004H
;       int    2FH
;       pop    ax
        endm

;/*----------------------------------------------------------------------------
;/* Macro Name:  DisableInterrupt                <P0032<
;/*
;/* Purpose:     Disable hardware interrupt
;/*
;/* Assumptions:
;/* IN:
;/* OUT:
;/* SIDE EFFECTS:
;/* NOTES:
;/*----------------------------------------------------------------------------
DisableInterrupt Macro
        pushf
        cli
endm

;/*----------------------------------------------------------------------------
;/* Macro Name:  RestoreInterrupt                <P0032<
;/*
;/* Purpose:     Restore the hardware interrupt flag. This macro will restore
;/*              the state of the interrupt flag to what it was before
;/*              DisableInterrupt.
;/*
;/* Assumptions: The flag register has been saved to the top of the stack.
;/* IN:          reg, optional. When pass the register is used to hold the
;/*              the flag from the stack for checking.
;/*
;/* OUT:
;/* SIDE EFFECTS:
;/* NOTES:       Flags other than the Hardware Interrupt may or may not be
;/*              restored depends on whether a working register is passed in.
;/*----------------------------------------------------------------------------
RestoreInterrupt Macro   reg
ifnb  <reg>         ; A working register is passed in
  pop reg&x         ; All other flags are discarded.
  test  reg&h, 2
	jz	@f
	sti
@@:
else                ; else use bp. Also all other flags are restored as well.
	push	bp
	mov	bp, sp
	test	byte ptr [bp+3], 2
	jz	@f
	sti
@@:
	pop	bp
	popf
endif
	endm


