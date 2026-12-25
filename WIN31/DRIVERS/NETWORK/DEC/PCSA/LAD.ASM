;*****************************************************************************
;*                                                                           *
;*  (C) Copyright MICROSOFT Corp., 1989                                      *
;*  Copyright (c) 1990,1991                                                  *
;*  by DIGITAL Equipment Corporation, Maynard, Mass.  All Rights Reserved.   *
;*                                                                           *
;*  This software is furnished under a license and may be used and  copied   *
;*  only  in  accordance  with  the  terms  of  such  license and with the   *
;*  inclusion of the above copyright notice.  This software or  any  other   *
;*  copies  thereof may not be provided or otherwise made available to any   *
;*  other person.  No title to and ownership of  the  software  is  hereby   *
;*  transferred.                                                             *
;*                                                                           *
;*  The information in this software is subject to change  without  notice   *
;*  and  should  not  be  construed  as  a commitment by DIGITAL Equipment   *
;*  Corporation.                                                             *
;*                                                                           *
;*  DIGITAL assumes no responsibility for the use or  reliability  of  its   *
;*  software on equipment which is not supplied by DIGITAL.                  *
;*                                                                           *
;*  This software module is a derivative of a module from Microsoft          *
;*  Corporation's VNETBIOS sources.                                          *
;*****************************************************************************
page            60, 132
title           Access to LAD Connections
;===============================================================================
;               Filename        LAD.ASM
;===============================================================================
; REVISIONS:    21/03/1990      Initial Version
;               08/07/1990      Save flags before freeing memory for CONNECT
;                               and DISCONNECT
;               16/07/1990      Mark CDS inuse before checking if it is a LAD
;                               drive, then restore flag back
;               30/07/1990      Using global INDEX variable for assignment list entry
;               05/09/1990      Remove CASE sensitivity from node, service, and passwords
;               14/09/1990      Removing CASE sensitivity of a number causes funny results
;               02/10/1990      Adding better return codes to LAD support
;===============================================================================

                memM    equ     1                               ; Middle memory model
                ?WIN    =       1                               ; Windows prolog/epilog
                ?PLM    =       1                               ; Pascal calling convention

;               .xlist
include         cmacros.inc
include         windows.inc
include         wnet.inc
include         msdos.inc
include         int31.inc
include         lad.inc
                .list

                .sall

;===============================================================================
; ============= DATA SEGMENT ===================================================
;===============================================================================

sBegin          DATA

LADInfo         dw  0                                   ; LAD drive information
MaxDrive        dw  0                                   ; Maximum number of physical drives
MemoryHandle    dw  0                                   ; PROTECTED mode memory handle
MemorySegment   dw  0                                   ; REAL mode memory segment
CDSSelector     dw  0                                   ; Selector value for CDS Segment
LSBSelector     dw  0                                   ; Selector value for LSB Segment

SysVars         dd  0                                   ; Pointer to the System Variable Structure

Srb             db  (size SrbStructure) dup (0)         ; LAD Srb Structure
Int31Data       db  (size Real_Mode_Call_Struc) dup (0) ; INT 31h Call Structure
Int31Available  db  0                                   ; INT 31h services are available
FirstLAD        db  0                                   ; First LAD Drive
NumberLADs      db  0                                   ; Number of LAD drives on system
NetFlag         db  0                                   ; Flag signifying a FILE service
IsPaused        db  0                                   ; Flag signifying that disk redirection has been paused
NoLAD_EXE       db  0                                   ; Flag signifyinf that LAD.EXE is not loaded

IF 0 ; what is this for? /AWN
nIndex          dw  0                                   ; Save our own index
ENDIF

sEnd            DATA

externFP        GlobalDOSAlloc
externFP        GlobalDOSFree

;===============================================================================
; ============= CODE SEGMENT ===================================================
;===============================================================================

createSeg       _LAD, LADCODE, BYTE, PUBLIC, CODE
sBegin          LADCODE
                assumes CS, LADCODE
                assumes DS, DATA

;===============================================================================
subttl          InitializeLAD
page
;===============================================================================
;
; DESCRIPTION . Initialize the information for LAD drive connections
; ENTRY .......
; EXIT ........ CARRY flag set if LAD drives were found
; COMMENT .....
;
;===============================================================================

cProc           InitializeLAD, <FAR, PUBLIC, NODATA>, <ax, bx, cx, dx, si, di, es>

cBegin
;--------------------------------------------------------------------
;       First, lets see if we are running in REAL or PROTECTED mode
;--------------------------------------------------------------------
                mov     ax, 1686h
                int     2Fh                                     ; Check for presence of INT 31h services
                test    ax, ax                                  ; Are we in protected mode?
                jnz     FindSys                                 ; No, continue
                mov     ( Int31Available ), 1                   ; Yes, set a flag when we need it

;--------------------------------------------------------------------
;       Next, get the pointer to the system variables
;--------------------------------------------------------------------
FindSys:
                mov     ah,GETSYSVARS
                xor     al, al
                int     MSDOS                                   ; Get the pointer to the system variable structure

                mov     di, offset SysVars                      ; Get pointer to hold System Variables structure
                mov     [di], es
                mov     [di+2], bx

;--------------------------------------------------------------------
;       Then, get the number of maximum drives
;--------------------------------------------------------------------
GetMaxInfo:
                xor     ah, ah
                mov     al, byte ptr es:[bx].sv_drive_count
                mov     ( MaxDrive ), ax                        ; Get the maximum number of drives

;-------------------------------------------------------------------------------
;       Next, get the LAD information
;-------------------------------------------------------------------------------
FindLAD:
                lea     di, Srb                                 ; Get pointer to SRB Structure
                push    ds                                      ;
                pop     es                                      ; Set ES:DI to initial pointer of SRB Structure

                mov     cx, (size SrbStructure)                 ; Get size of structure to allocate
                cCall   AllocDOSMemoryBlock                     ; Allocate memory for the SRB Structure
                jc      InitCompleted                           ; Memory couldn't be allocated
                mov     word ptr es:[di].srb_status, 0          ; Clear the status
                mov     byte ptr es:[di].srb_cmd, LAD_INS_CHECK ; Check for LAD drive

                mov     bx, 0                                   ; Start with the first drive (A:)
                mov     ch, 08h
                mov     cl, LAD_INS_CHECK
                mov     dx, di

                cCall   IsLADInstalled                          ; Is the LAD.EXE TSR installed?

CheckDrives:
                push    es
                push    di
                call    GetCDSPtr                               ; Get CDS Pointer for this drive
                push    es:[di].cds_flags                       ; Save original copy of flags so as not to destroy
                mov     es:[di].cds_flags, CDS_IS_INUSE         ; Force CDS flags to be used to check

                mov     ax, 440Dh                               ; Set function to check for LAD
                call    DOSInt                                  ; Execute DOS interrupt

                pop     es:[di].cds_flags                       ; Restore the copy of the flags
                pop     di
                pop     es

                jc      NextDrive                               ; Is it a LAD?

                mov     al, es:[di].srb_units                   ; Yes, get the number of LAD drives
                mov     ah, es:[di].srb_start_unit              ;      and the first LAD drive
                dec     ah
                mov     ( FirstLAD ), ah                        ; Save first LAD
                mov     ( NumberLADs ), al                      ;      and number of LAD drives
                mov     ( LadInfo ), ax                         ; Save for testing if installed
                jmp     short InitCompleted
NextDrive:
                inc     bx                                      ; Get next drive
                cmp     bx, ( MaxDrive )                        ; Have we tested every drive yet?
                jl      CheckDrives                             ; No, try again
InitCompleted:
                cCall   FreeDOSMemoryBlock                      ; Free the memory allocated for the SRB Structure
                jc      NoLADsFound                             ; Error freeing memory
                cmp     ( NumberLADs ), 0                       ; Were there any LAD drives around?
                jg      LADsFound                               ; Yes, return
NoLadsFound:
                clc                                             ; No, clear CARRY flag
                jmp     short Initialized
LADsFound:
                stc                                             ; set CARRY flag so they known we have LADs
Initialized:

cEnd

;===============================================================================
subttl          ConnectLADDrive
page
;===============================================================================
;
; DESCRIPTION . Try to connect the service to a LAD drive if possible
; ENTRY .......
; EXIT ........ CARRY FLAG: (0)-success, (1)-failure
;               AX = error code
; COMMENT .....
;
;===============================================================================

cProc           LADConnectDrive, <FAR, PUBLIC>, <bx, cx, dx, si, di, es>

                parmd   lpszlocalname
                parmd   lpszremotename

cBegin
                cmp     ( NumberLADs ), 0                       ; Are there any LAD drives?
                jg      CheckLAD                                ; Yes, continue
                mov     ax, WN_NOT_SUPPORTED                    ; Issue not supported response
                jmp     CantConnect                             ; No, can't connect to any
CheckLAD:
                push    ds
                xor     bh, bh
                lds     si, ( lpszLocalName )
                mov     bl, byte ptr [si]                       ; Get drive letter
                sub     bl, 'A'                                 ; Zero-base the drive letter
                and     bl, not (20h)                           ; Remove CASE sensitivity
                pop     ds

DiskService:
                cmp     ( LADInfo ), 0                          ; Is LAD Installed?
                jnz     CheckLower                              ; Yes, check the lower boundary
                mov     ax, WN_NOT_SUPPORTED                    ; Issue not supported response
                jmp     CantConnect                             ; No, can't connect to it then
CheckLower:
                mov     al, ( FirstLAD )                        ; Get first LAD drive
                cmp     bl, al                                  ; Is this drive before the first LAD drive?
                jge     CheckUpper                              ; No, check upper boundary
                mov     ax, WN_BAD_LOCALNAME                    ; Issue bad localname response
                jmp     CantConnect                             ; Yes, can't connect to it then
CheckUpper:
                add     al, ( NumberLADs )                      ;
                inc     bl                                      ; Get the last LAD drive ( this makes it 1-based )
                cmp     bl, al                                  ; Is this drive after the LAD drives?
                jle     SetupSRB                                ; No, this is a valid LAD drive letter, setup the SRB structure
                mov     ax, WN_BAD_LOCALNAME                    ; Issue bad localname response
                jmp     CantConnect                             ; Yes, can't connect to it then
SetupSRB:
                lea     di, Srb                                 ; Setup SRB Structure
                push    ds                                      ;
                pop     es                                      ; Set ES:DI to initial pointer of SRB Structure

                mov     cx, (size SrbStructure)                 ; Get size of structure to allocate
                cCall   AllocDOSMemoryBlock                     ; Allocate memory for the SRB Structure
                jnc     SetupInformation                        ; Everything fine on this end
                mov     ax, WN_OUT_OF_MEMORY                    ; Issue out of memory response
                jmp     CantConnect                             ; Memory couldn't be allocated
SetupInformation:
                mov     es:[di].srb_cmd, LAD_CONNECT            ; Add data to structure
                mov     es:[di].srb_drive_id, bl

                push    ds                                      ; Save DS register
                push    bx                                      ; Save Drive to connect
                lds     si, ( lpszRemoteName )                  ; Get Remote Name
                lea     bx, [di].srb_node_name                  ; Get pointer to nodename
                mov     cx, 0                                   ; Reset length counter
                mov     es:[di].srb_n_len, cl                   ; Set the node name length to 0
                mov     es:[di].srb_svc_len, cl                 ; Set the service name length to 0
                mov     es:[di].srb_pw_len, cl                  ; Set the password length to 0
GetNode:
                cmp     byte ptr [si], '\'                      ; Is the first character a '\'?
                jne     GetService                              ; No, save it as a service name
                inc     si
                cmp     byte ptr [si], '\'                      ; Is the next character a '\'?
                jne     GetService                              ; No, save it as a service name
                inc     si
                mov     cx, 0                                   ; Reset length counter
SaveNode:
                mov     al, [si]                                ; Get character in NodeName
                inc     si                                      ; Setup for next character
                cmp     al, '\'                                 ; Have we ended the node name string?
                je      GetService                              ; Yes, get the service
                test    al, 0FFh                                ; Are there anything characters in the node name?
                jnz     KeepLoading                             ; Yes, keep loading it up
                pop     bx                                      ; Restore the stack
                pop     ds                                      ; Restore the stack
                mov     ax, WN_BAD_NETNAME                      ; Issue bad netname response
                jmp     CantConnect                             ; No, this is an invalid field
KeepLoading:
                cmp     al, '9'                                 ; Is this character numeric?
                jle     StoreNode                               ; Yes, just store the character
                and     al, not (20h)                           ; Remove CASE sensitivity
StoreNode:
                mov     es:[bx], al                             ; Store the character
                inc     bx                                      ; Increment the index pointer
                inc     cx                                      ; Increment the counter
                jmp     short SaveNode                          ; Get the next character
GetService:
                mov     es:[di].srb_n_len, cl                   ; Save the length of the node name string
                lea     bx, [di].srb_service_name               ; Get pointer to Service Name
                mov     cx, 0                                   ; Reset length counter
SaveService:
                mov     al, [si]                                ; Get character in Service
                inc     si                                      ; Setup for next character
                cmp     al, '%'                                 ; Are we using no username/password?
                je      FinishUpLAD                             ; Yes, finish up the date structure
                test    al, 0FFh                                ; Have we completed the string?
                jz      GetPassword                             ; Yes, get the password
                cmp     al, '9'                                 ; Is this character numeric?
                jle     StoreService                            ; Yes, just store the character
                and     al, not (20h)                           ; Remove CASE sensitivity
StoreService:
                mov     es:[bx], al                             ; Store the character
                inc     bx                                      ; Increment the index pointer
                inc     cx                                      ; Increment the counter
                jmp     short SaveService                       ; Get the next character
GetPassword:
                mov     es:[di].srb_svc_len, cl                 ; Save the length of the service name string
                mov     cx, 0                                   ; Reset length counter
                lea     bx, [di].srb_password                   ; Get pointer to Password
SavePassword:
                mov     al, [si]                                ; Get character in Password
                inc     si                                      ; Setup for next character
                test    al, 0FFh                                ; Have we completed the string?
                jz      FinishUpLAD                             ; Yes, finish up information and try to connect
                cmp     al, '9'                                 ; Is this character numeric?
                jle     StorePassword                           ; Yes, just store the character
                and     al, not (20h)                           ; Remove CASE sensitivity
StorePassword:
                mov     es:[bx], al                             ; Store the character
                inc     bx                                      ; Increment the index pointer
                inc     cx                                      ; Increment the counter
                jmp     short SavePassword                      ; Get the next character
FinishUpLAD:
                mov     es:[di].srb_pw_len, cl                  ; Save the length of the password string
                mov     es:[di].srb_write_enb, 2                ;
                mov     es:[di].srb_fast_mode, 1                ;
                pop     bx                                      ; Restore the drive number
                pop     ds                                      ; Restore the DS register
                cCall   MarkCDSInuse                            ; Set INUSE flag to allow us to connect to it
                mov     ax, WN_NOT_CONNECTED                    ; Issue not connected response
                jc      CantConnect                             ; Oh well, couldn't make this drive available
ConnectLAD:
                push    bx                                      ; Save the drive in case we fail
                mov     ax, 440Dh                               ; Try connecting to LAD
                mov     ch, 08h
                mov     cl, LAD_CONNECT
                mov     dx, di                                  ; Move the pointer to the SRB Structure into DX
                cCall   DOSInt                                  ; Execute DOS interrupt
                pop     bx                                      ; Restore the drive number
                jc      NoConnection                            ; LAD Failure
                                                                ; Do post-mortem stuff
                xor     ax, ax                                  ; Return 0 status
                clc                                             ; Success, at last!
                jmp short EntryCompleted

NoConnection:
                cCall   MarkCDSFree                             ; Try to disable the drive
                mov     ax, WN_NOT_CONNECTED                    ; Issue not connected response
CantConnect:
                stc                                             ; Better luck next time
EntryCompleted:
                pushf                                           ; Save result flags
                cCall   FreeDOSMemoryBlock                      ; Free the memory allocated for the SRB Structure
                popf                                            ; Restore result flags
cEnd

;===============================================================================
subttl          LADDisconnectDrive
page
;===============================================================================
;
; DESCRIPTION . Try to disconnect the service to a LAD drive if possible
; ENTRY ....... carry set => error
; EXIT ........ CARRY FLAG: (0)-success, (1)-failure
;               AX = error code
; COMMENT .....
;
;===============================================================================

cProc           LADDisConnectDrive, <FAR, PUBLIC>, <bx, cx, dx, si, di, es>

                parmD   lpszName

cBegin
                cmp     ( NumberLADs ), 0                       ; Are there any LAD drives?
                jg      CheckLAD2                               ; Yes, continue
                mov     ax, WN_BAD_LOCALNAME                    ; Issue bad localname response
                jmp     CantDisconnect                          ; No, return
CheckLAD2:
                push    ds
                xor     bh, bh
                lds     si, ( lpszName )
                mov     bl, byte ptr [si]                       ; Get drive letter
                sub     bl, 'A'                                 ; Zero-base the drive letter
                and     bl, not (20h)                           ; Remove CASE sensitivity
                pop     ds

                mov     al, ( FirstLAD )                        ; Get first LAD drive
                cmp     bl, al                                  ; Is this drive before the first LAD drive?
                jge     CheckUpper2                             ; No, check upper boundary
                mov     ax, WN_BAD_LOCALNAME                    ; Issue bad localname response
                jmp     CantDisconnect                          ; Yes, can't disconnect it then
CheckUpper2:
                add     al, ( NumberLADs )                      ;
                inc     bl                                      ; Get the last LAD drive ( this makes it 1-based )
                cmp     bl, al                                  ; Is this drive after the LAD drives?
                jle     DiskService2                            ; No, this is a valid LAD drive letter
                mov     ax, WN_BAD_LOCALNAME                    ; Issue bad localname response
                jmp     CantDisconnect                          ; Yes, can't disconnect it then
DiskService2:
                cmp     ( LADInfo ), 0                          ; Is LAD Installed?
                jnz     CheckDriveState                         ; Yes, check the state of the drive
                mov     ax, WN_NOT_SUPPORTED                    ; Issue not supported response
                jmp     CantDisconnect                          ; No, can't disconnect it then
CheckDriveState:
                lea     di, Srb                                 ; Setup SRB Structure for disconnection
                push    ds                                      ;
                pop     es                                      ; Set ES:DI to initial pointer of SRB Structure

                mov     cx, (size SrbStructure)                 ; Get size of structure to allocate
                cCall   AllocDOSMemoryBlock                     ; Allocate memory for the SRB Structure
                mov     ax, WN_OUT_OF_MEMORY                    ; Issue out of memory response
                jc      CantDisconnect                          ; Memory couldn't be allocated

                mov     ( NetFlag ), 0                          ; Clear the flag of a FILE service
                cCall   IsNetDrive                              ; First, is this a FILE service?
                jnc     CheckIfInuse                            ; No, we must check to see if it is being used
                mov     ( NetFlag ), 1                          ; Signify that this is a NETWORK drive
                jmp     short CheckIfLADInuse                   ; We must now check to see if it is being used as a DISK service
CheckIfInuse:
                cCall   IsDriveInuse                            ; Is the drive being used?
                mov     ax, WN_FUNCTION_BUSY                    ; Issue function busy response
                jc      CantDisconnect                          ; Yes, can't disconnect
CheckIfLADInuse:
                cCall   IsLADInuse                              ; Is the LAD drive inuse?
                mov     ax, WN_FUNCTION_BUSY                    ; Issue function busy response
                jnc     CantDisconnect                          ; No, then we can't disconnect it if it hasn't been connected
PauseRedir:
                cmp     ( NetFlag ), 1                          ; Is this a NETWORK drive?
                jne     SetDataInSRB                            ; No, then don't try to turn off the disk redirection
                cCall   PauseDRDR                               ; Pause the disk redirection so we can talk to it
                mov     ( IsPaused ), 1                         ; Set the flag signifying the disk redirection has been paused
SetDataInSRB:
                mov     es:[di].srb_cmd, LAD_DISCONNECT         ; Add data to structure
                mov     es:[di].srb_drive_id, bl

                push    bx
                mov     ax, 440Dh                               ; Try disconnecting to LAD
                mov     ch, 08h
                mov     cl, LAD_DISCONNECT
                mov     dx, di                                  ; Move the pointer to the SRB Structure into DX
                cCall   DOSInt                                  ; Execute DOS interrupt
                pop     bx

                pushf                                           ; Save the flag states

                cmp     ( NetFlag ), 1                          ; Was this a network drive?
                jne     DisconnContinue                         ; No, continue

                cmp     ( IsPaused ), 1                         ; Has the disk redirection been paused?
                jne     DisconnContinue                         ; No, continue

                cCall   ContinueDRDR                            ; Resume the Redirector
                mov     ( IsPaused ), 0                         ; Clear the paused flag

DisconnContinue:
                popf                                            ; Restore the flag states
                mov     ax, WN_FUNCTION_BUSY                    ; Issue function busy response
                jc      CantDisconnect

                cCall   MarkCDSFree                             ; Try to disable the drive
                xor     ax, ax                                  ; Return 0 status
                jmp     short DisconnectEnded

CantDisconnect:
                stc                                             ; Assume failure (real confident, huh?)
DisconnectEnded:
                pushf                                           ; Save result flags
                cCall   FreeDOSMemoryBlock                      ; Free the memory allocated for the SRB Structure
                popf                                            ; Restore result flags

cEnd

;*******************************************************************************
; This section is for internal routines used to clean up unnesessary confusion ;
;*******************************************************************************

;===============================================================================
subttl          MarkCDSInuse
page
;===============================================================================
;
; DESCRIPTION . Marks the CDS flag INUSE so that we can connect to it
; ENTRY ....... BX contains the DRIVE NUMBER (1-based)
; EXIT ........ CARRY FLAG is set if FAILURE
; COMMENT .....
;
;===============================================================================

cProc           MarkCDSInuse, <NEAR, PUBLIC, NODATA>, <di, es>

cBegin
                cCall   GetCDSPtr                               ; Get pointer to the CDS structure for drive (BX)
                jc      CantSetInuse                            ; Invalid entry, can't be set

                or      word ptr es:[di].cds_flags, CDS_IS_INUSE ; Make the drive available
                clc                                             ; Success!
                jmp     short MarkSetEnded
CantSetInuse:
                stc                                             ; Failure!
MarkSetEnded:

cEnd

;===============================================================================
subttl          MarkCDSFree
page
;===============================================================================
;
; DESCRIPTION . Clears the CDS flag of the INUSE bit so that the drive is disabled
; ENTRY ....... BX contains the DRIVE NUMBER (1-based)
; EXIT ........ CARRY FLAG is set if FAILURE
; COMMENT .....
;
;===============================================================================

cProc           MarkCDSFree, <NEAR, PUBLIC, NODATA>, <ax, di, es>

cBegin
                cCall   GetCDSPtr                               ; Get pointer to the CDS structure for drive (BX)
                jc      CantFree                                ; Invalid entry, can't be freed

                mov     ax, CDS_IS_LOCAL                        ; Set Local Disk bit
                or      ax, CDS_IS_NET                          ; Set Network bit
                or      ax, CDS_IS_SPLICED                      ; Set Spliced bit
                test    es:[di].cds_flags, ax                   ; Can to drive be set?
                jnz     CantFree                                ; Nope, not this one
                and     word ptr es:[di].cds_flags, not CDS_IS_INUSE ; Disable the drive

                clc                                             ; Success!
                jmp     short MarkFreeEnded
CantFree:
                stc                                             ; Failure!
MarkFreeEnded:

cEnd

;===============================================================================
subttl          DOSInt
page
;===============================================================================
;
; DESCRIPTION . Executes a DOS interrupt depending on whether we are in REAL
;               or PROTECTED mode
; ENTRY ....... ALL registers
; EXIT ........ ALL registers
; COMMENT ..... Stores DS register in structure with ES value, this value must
;               be the REAL mode segment value
;===============================================================================

cProc           DOSInt, <NEAR, PUBLIC, NODATA>, <ds, es>

cBegin
                cmp     ( Int31Available ), 1                   ; Are we running in protected mode?
                jne     DoRealMode                              ; No, continue
DoProtMode:
                push    di                                      ; Save version of DI register to store in structure

                mov     di, offset Int31Data
                push    ds
                pop     es                                      ; Set ES:DI to the pointer

                mov     [di].RealMode_AX, ax                    ; Store all of the data registers
                mov     [di].RealMode_BX, bx                    ;
                mov     [di].RealMode_CX, cx                    ;
                mov     [di].RealMode_DX, dx                    ;
                mov     [di].RealMode_SI, si                    ; Store all of the index registers
                pop     ax                                      ;    Bring back DI register
                mov     [di].RealMode_DI, ax                    ;    and store in structure
                mov     [di].RealMode_CS, cs                    ; Store all of the segment registers

                mov     ax, ( MemorySegment )                   ;    Use only the Memory Segment received from the allocation
                mov     [di].RealMode_DS, ax                    ;        and store in structure
                mov     [di].RealMode_ES, ax                    ;        as both DS and ES register

                mov     ax, 0300h                               ; Simulate REAL Mode Interrupt
                xor     bx, bx
                mov     bl, MSDOS                               ; Get interrupt number
                mov     cx, 0                                   ; Copy nothing from the stack
                int     31h                                     ; Execute Protected Mode interrupt
                jc      ProtModeEnded                           ; We weren't successful

                mov     ax, es:[di].RealMode_AX                 ; Get all of the registers
                mov     bx, es:[di].RealMode_BX                 ;    except ES and DI
                mov     cx, es:[di].RealMode_CX                 ;    for obvious reasons
                mov     dx, es:[di].RealMode_DX                 ;
                mov     si, es:[di].RealMode_SI                 ;

                push    es:[di].RealMode_Flags                  ; Save FLAGS on the stack
                push    es:[di].RealMode_DI                     ; Save DI register on the stack
                pop     di                                      ; Recall DI register
                popf                                            ; Recall FLAGS
ProtModeEnded:
                jmp     short InterruptEnded
DoRealMode:
                int     MSDOS                                   ; Execute Real Mode interrupt
InterruptEnded:

cEnd

;===============================================================================
subttl          AllocDOSMemoryBlock
page
;===============================================================================
;
; DESCRIPTION . Allocates a Real Mode memory block if we are in PROTECTED mode.
;               Otherwise, it returns unchanged
; ENTRY ....... CX = number of bytes to allocate
;               ES:DI = current pointer to memory
; EXIT ........ CARRY FLAG cleared means success
;               ES:DI = new pointer to memory
; COMMENT ..... If in REAL mode the AX register value will be set to the DS
;                  register.
;               If in PROTECTED mode the ES register contains the Selector and
;                  the AX register contains the Segment.
;
;               NOTE: MemorySegment and MemoryHandle will be set if successful
;
;===============================================================================

cProc           AllocDOSMemoryBlock, <NEAR, PUBLIC, NODATA>, <ax, bx, cx, dx>

cBegin
                cmp     ( Int31Available ), 1                   ; Are we running in protected mode?
                jne     ValidAttempt                            ; No, then no need to allocate memory
AllocateMemory:
                push    cx                                      ; Save the number of bytes needed

                xor     bx, bx
                push    bx                                      ; Push HIWORD(0)
                push    cx                                      ; Push Bytes needed in DWORD format on stack
                cCall   GlobalDOSAlloc                          ; Allocate DOS Memory
                pop     cx                                      ; Restore the number of bytes needed
                or      ax, ax                                  ; Any problems?
                jnz     GetPointer                              ; No, get adress pointer
                stc                                             ; Yes, set CARRY flag and return
                jmp     short AllocateEnded
GetPointer:
                push    dx                                      ; Store REAL mode paragraph address
                push    ax                                      ; Store PROTECTED mode handle
                pop     es                                      ; Set ES to PROTECTED mode selector
                pop     ax                                      ; Set AX to REAL mode segment
                mov     ( MemorySegment ), ax                   ; Save REAL mode memory segment
                mov     ( MemoryHandle ), es                    ; Save PROTECTED mode memory handle
ClearMemory:
                xor     ax, ax                                  ; Clear byte to store
                xor     di, di                                  ; Memory starts at 0 offset
                repnz   stosb                                   ; Clear the allocated memory at ES:DI
                xor     di, di                                  ; Memory starts at 0 offset
ValidAttempt:
                clc                                             ; Success!
AllocateEnded:

cEnd

;===============================================================================
subttl          FreeDOSMemoryBlock
page
;===============================================================================
;
; DESCRIPTION . Frees the memory block created from the AllocDOSMemoryBlock call
;               if one was created
; ENTRY ....... nothing
; EXIT ........ nothing
; COMMENT .....
;
;===============================================================================

cProc           FreeDOSMemoryBlock, <NEAR, PUBLIC, NODATA>, <ax, bx, cx, dx>

cBegin
                cmp     ( Int31Available ), 1                   ; Are we running in protected mode?
                jne     NoFreeing                               ; No, then no memory was allocated
FreeMemory:
                cmp     ( MemoryHandle ), 0                     ; Was a memory block allocated?
                je      NoFreeing                               ; No, then no memory was allocated

                push    ( MemoryHandle )                        ; Push the DOS memory handle returned from AllocDOSMemoryBlock
                cCall   GlobalDOSFree                           ; Free the DOS Memory
                jc      short FreeEnded                         ; Return if problems
ClearPointer:
                mov     ( MemorySegment ), 0                    ; Reset REAL mode memory segment
                mov     ( MemoryHandle ), 0                     ; Reset PROTECTED mode memory handle
                jmp     short FreeEnded
NoFreeing:
                clc                                             ; Success!
FreeEnded:

cEnd

;===============================================================================
subttl          GetCDSPtr
page
;===============================================================================
;
; DESCRIPTION . Returns a pointer to the CDS Structure
; ENTRY ....... BX contains the DRIVE NUMBER (1-based)
; EXIT ........ ES:DI points to the CDS Structure of the DRIVE (0-based)
; COMMENT .....
;
;===============================================================================

cProc           GetCDSPtr, <NEAR, PUBLIC, NODATA>, <ax, bx, cx, dx, si>

cBegin
                mov     di, offset SysVars                      ; Get pointer to hold System Variables structure
                mov     es, [di]
                mov     si, [di+2]
                lea     di, es:[si].sv_pcds                     ; Get the address of the pointer to the CDS list
                mov     al, es:[si].sv_cds_count                ; Get the CDS limit

                mov     dx, es:[di+2]                           ; Get the segment
                mov     si, es:[di]                             ;     and the offset of the CDS Structure
; DX:SI contains the pointer to the CDS Structure

                cmp     ( CDSSelector ), 0                      ; Have we already received the selector?
                jne     RetrieveSelector                        ; Yes, just use it
                cCall   ConvertSegment                          ; Convert segment to selector (PROTECTED mode only)
                jc      InvalidEntry                            ; Error in converting segment
                mov     ( CDSSelector ), es                     ; Save CDS Selector
RetrieveSelector:
                mov     es, ( CDSSelector )                     ; Get retrieved selector
                dec     bx                                      ; Set for 0-based selection
                cmp     bl, al                                  ; Is it within the CDS limit?
                jge     InvalidEntry                            ; Nope, can't connect this one
                mov     ax, bx                                  ; Save it in case we are under DOS 4.0
                mov     cl, (size CDSStructure)
CheckIfDOS4:
                push    cx                                      ; Save size of CDS Structure
                push    ax                                      ; Save drive number
                mov     ah, GETDOSVERSION                       ; DOS get version
                int     MSDOS
                cmp     al, 04                                  ; Are we running under DOS 4.0?
                pop     ax                                      ; Restore drive number
                pop     cx                                      ; Restore size of CDS Structure
                jge     GetIndex                                ; Yes, then don't bother with the extra bytes
                sub     cl, 7                                   ; Subtract the difference between DOS 4.0 and DOS 3.x structure
GetIndex:
                mul     cl
                mov     bx, ax                                  ; Get the offset of the index into the CDS table
                add     bx, si                                  ; Add the initial offset of the CDS list

;               ES:BX contains pointer to CDS structure for 0-based DRIVE (BL)
                mov     ax, es
                cmp     ax, 0                                   ; Is the pointer valid?
                je      InvalidEntry                            ; No, return

                mov     di, bx                                  ; Set DI register to offset of CDS pointer
                clc                                             ; Success!
                jmp     short GotCDSPointer
InvalidEntry:
                stc                                             ; Failure!
GotCDSPointer:

cEnd

;===============================================================================
subttl          ConvertSegment
page
;===============================================================================
;
; DESCRIPTION . Converts a segment value into a selector
; ENTRY ....... DX contains the segment value
; EXIT ........ ES contains the selector in PROTECTED mode
; COMMENT .....
;
;===============================================================================

cProc           ConvertSegment, <NEAR, PUBLIC, NODATA>, <ax, bx, cx, dx, si>

cBegin
                cmp     ( Int31Available ), 1                   ; Are we running in protected mode?
                jne     NoConvert                               ; No, then just set ES to DX

GetConversion:
                mov     ax, 0002h
                mov     bx, dx                                  ; Get segment value
                int     31h                                     ; Convert REAL mode segment to PROTECTED mode selector
                jc      ConvertEnded                            ; Unsuccessful attempt to convert segment
                mov     es, ax                                  ; Get PROTECTED mode selector
                jmp     short ConvertEnded
NoConvert:
                mov     es, dx                                  ; Set the ES register to the REAL mode segment
                clc
ConvertEnded:

cEnd

;===============================================================================
subttl          IsNetDrive
page
;===============================================================================
;
; DESCRIPTION . Checks whether this is a NETWORK drive
; ENTRY ....... BX contains the DRIVE NUMBER (1-based)
; EXIT ........ CARRY flag set if it is a NETWORK drive
; COMMENT .....
;
;===============================================================================

cProc           IsNetDrive, <NEAR, PUBLIC, NODATA>, <ax, di, es>

cBegin
                cCall   GetCDSPtr                               ; Get pointer to the CDS structure for drive (BX)
                jc      CantCheck                               ; Invalid entry, can't be checked, assume it is

                mov     ax, CDS_IS_NET                          ; Set Network bit
                test    es:[di].cds_flags, ax                   ; Is this a NETWORK drive?
                jnz     CantCheck                               ; Yup, it is!

                clc                                             ; Nope, it's not!
                jmp     short NetDriveEnded
CantCheck:
                stc                                             ; Set CARRY flag indicating a NETWORK drive
NetDriveEnded:

cEnd

;===============================================================================
subttl          IsDriveInuse
page
;===============================================================================
;
; DESCRIPTION . Checks whether the drive is inuse
; ENTRY ....... BX contains the DRIVE NUMBER (1-based)
; EXIT ........ CARRY flag set if it is inuse
; COMMENT .....
;
;===============================================================================

cProc           IsDriveInuse, <NEAR, PUBLIC, NODATA>, <ax, di, es>

cBegin
                cmp     ( IsPaused ), 1                         ; Has the disk redirection been paused?
                jne     NotPaused                               ; No, continue
                cCall   ContinueDRDR                            ; Turn on the disk redirection
                mov     ( IsPaused ), 2                         ; Set the flag so we repause it on the way out
NotPaused:
                cCall   GetCDSPtr                               ; Get pointer to the CDS structure for drive (BX)
                jc      CantCheck                               ; Invalid entry, can't be checked, assume it is

                mov     ax, CDS_IS_LOCAL                        ; Set Local Disk bit
                or      ax, CDS_IS_NET                          ; Set Network bit
                or      ax, CDS_IS_SPLICED                      ; Set Spliced bit
                test    es:[di].cds_flags, ax                   ; Is this drive inuse?
                jnz     ItsInuse                                ; Yup, it is!

                clc                                             ; Nope, it's not!
                jmp     short InuseChecked
ItsInuse:
                stc                                             ; Set CARRY flag indicating its inuse
InuseChecked:
                pushf                                           ; Save the flags
                cmp     ( IsPaused ), 2                         ; Did we have to turn on the redirection?
                jne     NotContinued                            ; No, return
                cCall   PauseDRDR                               ; Turn off the disk redirection
                mov     ( IsPaused ), 1                         ; Set the flag back
NotContinued:
                popf                                            ; Restore the flags
cEnd

;===============================================================================
subttl          PauseDRDR
page
;===============================================================================
;
; DESCRIPTION . Turns off the disk redirection
; ENTRY .......
; EXIT ........ CARRY flag set if it has been paused
; COMMENT .....
;
;===============================================================================

cProc           PauseDRDR, <NEAR, PUBLIC, NODATA>, <ax, bx, di, es>

cBegin
                mov     ax, SET_ASSIGN_MODE             ; Set assign mode
                mov     bx, PAUSE_REDIR                 ; Turn off disk redirection
                int     MSDOS                           ; do it!
cEnd

;===============================================================================
subttl          ContinueDRDR
page
;===============================================================================
;
; DESCRIPTION . Turns on the disk redirection
; ENTRY .......
; EXIT ........ CARRY flag set if has been unpaused
; COMMENT .....
;
;===============================================================================

cProc           ContinueDRDR, <NEAR, PUBLIC, NODATA>, <ax, bx>

cBegin
                mov     ax, SET_ASSIGN_MODE             ; Set assign mode
                mov     bx, CONTINUE_REDIR              ; Turn on disk redirection
                int     MSDOS                           ; do it!
cEnd

;===============================================================================
subttl          IsLADInuse
page
;===============================================================================
;
; DESCRIPTION . Checks whether the LAD drive is inuse
; ENTRY ....... BX contains the DRIVE NUMBER (1-based)
;               ES:DI contains the pointer to the SRB structure
; EXIT ........ CARRY flag set if it is inuse
; COMMENT .....
;
;===============================================================================

cProc           IsLADInuse, <NEAR, PUBLIC, NODATA>, <di, es>

cBegin
                cCall   GetLSBPtr                               ; Get pointer to LSB Structure in ES:DI
                jc      LADInuseEnded                           ; Can't check if it is

                test    es:[di].lsb_status, 0FFh                ; Is the status variable set?
                jz      LADNotInuse                             ; No, then the LAD drive is not inuse
LADInuse:
                stc                                             ; LAD drive is inuse
                jmp     short LADInuseEnded
LADNotInuse:
                clc                                             ; LAD drive is not inuse
LadInuseEnded:
cEnd

;===============================================================================
subttl          GetLSBPtr
page
;===============================================================================
;
; DESCRIPTION . Returns a pointer to the LSB Structure
; ENTRY ....... BX contains the DRIVE NUMBER (1-based)
;               ES:DI contains the pointer to the SRB structure
; EXIT ........ ES:DI points to the LSB Structure of the DRIVE (0-based)
; COMMENT .....
;
;===============================================================================

cProc           GetLSBPtr, <NEAR, PUBLIC, NODATA>, <ax, bx, cx, dx, si, ds>

cBegin
                mov     es:[di].srb_cmd, LAD_GET_STATS          ; Get the status of the LAD drives

                push    bx                                      ; Save drive number
                xor     ax, ax
                mov     ah, LAD_GET_STATS                       ; Get the status of the LAD drive
                mov     bx, di                                  ; Set the offset to the SRB structure
                cCall   IOCTLInt                                ;
                pop     bx                                      ; Restore drive number

                mov     dx, word ptr es:[di].srb_buffer+2       ; Get the segment
                mov     si, word ptr es:[di].srb_buffer         ;     and the offset of the LSB Structure
; DX:SI contains the pointer to the LSB Structure

                cmp     ( LSBSelector ), 0                      ; Have we already received the selector?
                jne     UseSelector                             ; Yes, just use it
                cCall   ConvertSegment                          ; Convert segment to selector (PROTECTED mode only)
                jc      InvalidPointer                          ; Error in converting segment
                mov     ( LSBSelector ), es                     ; Save CDS Selector
UseSelector:
                mov     es, ( LSBSelector )                     ; Get retrieved selector
                dec     bx                                      ; Set for 0-based selection
                sub     bl, ( FirstLAD )                        ; Start offset from first LAD drive
                mov     ax, bx
                mov     cl, (size LsbStructure)
                mul     cl
                mov     bx, ax                                  ; Get the offset of the index into the LSB table
                add     bx, si                                  ; Add the initial offset of the LSB list
; ES:BX contains pointer to LSB structure for 0-based DRIVE (BL)
                mov     ax, es
                cmp     ax, 0                                   ; Is the pointer valid?
                je      InvalidPointer                          ; No, return

                mov     di, bx                                  ; Set DI register to offset of LSB pointer
                clc                                             ; Success!
                jmp     short GotLSBPointer
InvalidPointer:
                stc                                             ; Failure!
GotLSBPointer:

cEnd

;===============================================================================
subttl          IOCTLInt
page
;===============================================================================
;
; DESCRIPTION . Executes an IOCTL interrupt depending on whether we are in REAL
;               or PROTECTED mode
; ENTRY ....... ALL registers
; EXIT ........ ALL registers
; COMMENT ..... Stores DS register in structure with ES value, this value must
;               be the REAL mode segment value
;===============================================================================

cProc           IOCTLInt, <NEAR, PUBLIC, NODATA>, <ds, es>

cBegin
                cmp     ( Int31Available ), 1                   ; Are we running in protected mode?
                jne     DoRealModeLAD                           ; No, continue
DoProtModeLAD:
                push    di                                      ; Save version of DI register to store in structure

                mov     di, offset Int31Data
                push    ds
                pop     es                                      ; Set ES:DI to the pointer

                mov     [di].RealMode_AX, ax                    ; Store all of the data registers
                mov     [di].RealMode_BX, bx                    ;
                mov     [di].RealMode_CX, cx                    ;
                mov     [di].RealMode_DX, dx                    ;
                mov     [di].RealMode_SI, si                    ; Store all of the index registers
                pop     ax                                      ;    Bring back DI register
                mov     [di].RealMode_DI, ax                    ;    and store in structure
                mov     [di].RealMode_CS, cs                    ; Store all of the segment registers

                mov     ax, ( MemorySegment )                   ;    Use only the Memory Segment received from the allocation
                mov     [di].RealMode_DS, ax                    ;        and store in structure
                mov     [di].RealMode_ES, ax                    ;        as both DS and ES register

                mov     ax, 0300h                               ; Simulate REAL Mode Interrupt
                xor     bx, bx
                mov     bl, IOCTL                               ; Get interrupt number
                mov     cx, 0                                   ; Copy nothing from the stack
                int     31h                                     ; Execute Protected Mode interrupt
                jc      ProtModeLADEnded                        ; We weren't successful

                mov     ax, es:[di].RealMode_AX                 ; Get all of the registers
                mov     bx, es:[di].RealMode_BX                 ;    except ES and DI
                mov     cx, es:[di].RealMode_CX                 ;    for obvious reasons
                mov     dx, es:[di].RealMode_DX                 ;
                mov     si, es:[di].RealMode_SI                 ;

                push    es:[di].RealMode_Flags                  ; Save FLAGS on the stack
                push    es:[di].RealMode_DI                     ; Save DI register on the stack
                pop     di                                      ; Recall DI register
                popf                                            ; Recall FLAGS
ProtModeLADEnded:
                jmp     short LADInterruptEnded
DoRealModeLAD:
                int     IOCTL                                   ; Execute Real Mode interrupt
LADInterruptEnded:

cEnd

;===============================================================================
subttl          LADGetConnection
page
;===============================================================================
;
; DESCRIPTION . Checks if the given drive number is a LAD drive
; EXIT ........ CARRY flag if LAD drive
; COMMENT .....
;
;===============================================================================
;
cProc           LADGetConnection, <FAR, PUBLIC>, <bx, cx, si, di, ds, es>

                parmD   lpszLocalName
                parmD   lpszRemoteName
                parmD   lpIndex                                 ; 0-based drive #

cBegin
                les     bx, ( lpIndex )                         ; Get pointer to entry list number
                mov     bx, es:[bx]                             ; Get entry list number
                                                                ; Since we're starting from the first LAD drive
                                                                ;  we don't need to check the lower limits
CheckMax:
                sub     bl, ( FirstLAD )                        ; index into LADs
                jl      NotLADDrive
                cmp     bl, ( NumberLADs )                      ; Is this drive after the LAD drives?
                jge     NotLADDrive                             ; Yes, I guess it's not a LAD drive

IF 0 ;I don't think this serves any useful purpose
                mov     ( nIndex ), 0                           ; If we're checking in the LAD drives, clear our index
ENDIF
                test    ( NoLAD_EXE ), 0FFh                     ; Has LAD.EXE been installed?
                jnz     NotLADDrive                             ; No, then we can't get any information

                lea     di, Srb                                 ; Setup SRB Structure
                push    ds                                      ;
                pop     es                                      ; Set ES:DI to initial pointer of SRB Structure
                mov     cx, (size SrbStructure)                 ; Get size of structure to allocate
                cCall   AllocDOSMemoryBlock                     ; Allocate memory for the SRB Structure
                jc      NotLADDrive                             ; Can't allocate memory, assume its not

                add     bl, ( FirstLAD )                        ; Start from first LAD drive
                inc     bx                                      ; Make it 1-based

                cCall   GetLSBPtr                               ; Get pointer to LAD's LSB structure
                jc      NotLADDrive                             ; pointer couldn't be received, assume it not valid

;;AWN - Check if it is really in use, not just old, stale data
;;
                test    es:[di].lsb_status, 0FFh                ; Is the status variable set?
                jz      NotLADDrive                             ; No, then the LAD drive is not inuse

                push    es
                pop     ds
                mov     si, di                                  ; Move ES:DI to DS:SI
GetLocal:
                les     di, ( lpszLocalName )                   ; Get local buffer
                add     bl, 'A'                                 ; Get drive letter
                dec     bx                                      ; Correct the drive letter from previously
                mov     byte ptr es:[di], bl
                mov     byte ptr es:[di+1], ':'                 ; Add COLON
                mov     byte ptr es:[di+2], 0                   ; NULL-terminate string
GetRemote:
                les     di, ( lpszRemoteName )                  ; Get remote buffer
                mov     bx, si                                  ; Use BX as pointer to LSB structure
                xor     cx, cx                                  ; Clear counter
                mov     byte ptr es:[di], '\'                   ;
                mov     byte ptr es:[di+1], '\'                 ; Add node name prefix '\\'
                add     di, 2                                   ; Update buffer pointer
                mov     cl, [bx].lsb_n_len                      ; Get length of node name
                lea     si, [bx].lsb_name                       ; Get pointer into LSB for node name string
CopyNode:
                rep     movsb                                   ; Copy node name from DS:SI to ES:DI of length CX
                mov     byte ptr es:[di], '\'                   ; Add service name prefix '\'
                inc     di                                      ; Adjust buffer pointer
                mov     cl, [bx].lsb_svc_len                    ; Get length of service name
                lea     si, [bx].lsb_service_name               ; Get pointer into LSB for service name
CopyService:
                rep     movsb                                   ; Copy service name from DS:SI to ES:DI of length CX
                mov     byte ptr es:[di], 0                     ; NULL-terminate string
IsLADDrive:
                stc                                             ; It is a LAD drive
                jmp     short LeaveIt
NotLADDrive:

IF 0 ; Whatever this was supposed to do is a mystery to me /AWN
                les     bx, ( lpIndex )                         ; Get pointer to entry list number
                mov     ax, ( nIndex )
                mov     es:[bx], ax                             ; Set entry list number from ours
                inc     ( nIndex )                              ; Increment to next index
ENDIF

                clc                                             ; Not a LAD drive!
LeaveIt:
                mov     ax, 0                                   ; Clear AX register
cEnd

;===============================================================================
subttl          IsLADInstalled
page
;===============================================================================
;
; DESCRIPTION . Checks if LAD.EXE has been started
; ENTRY ....... DS:DX contains the pointer to the SRB structure
;               BX = 0
; EXIT ........ CARRY flag if LAD.EXE not installed
; COMMENT ..... Sets the variable "NoLAD_EXE" if LAD.EXE wasn't installed
;
;===============================================================================
;
cProc   IsLADInstalled,<PUBLIC,NEAR>,<ax, bx, cx, dx, si, di>

cBegin
                mov     ah, LAD_INS_CHECK
                cCall   IOCTLInt                                ; Check if LAD.EXE installed
                jnc     CheckEnded                              ; LAD.EXE has been loaded
                mov     ( NoLAD_EXE ), 1                        ; Set flag to show that LAD.EXE has not been installed
CheckEnded:
cEnd

;===============================================================================
; ============= END OF LAD =====================================================
;===============================================================================

sEnd            LADCODE
                end
