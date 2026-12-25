page            60, 132
title           Access to MSNET Functions
;===============================================================================
;               Filename        MSNET.ASM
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
;               Copyright       (C) 1989 by Research Machines
;               Copyright       (C) 1989-1990 by Microsoft Corporation
;               Copyright       (C) 1990 by Digital Equipment Corportation
;===============================================================================
; REVISIONS:    24/02/1989      Initial Version
;               15/03/1989      Add WNetCreateHandle and WNetCloseHandle
;               16/03/1989      Change to STANDARD procedures (save si, di, es)
;               29/03/1989      Change to WNetCancelConnection - allow net path
;               30/03/1989      Added MSNetGetMachineName. Updated comments.
;               21/03/1990      Added Local Area Disk (LAD) support
;               30/07/1990      Check for SERIAL devices before checking LAD drives
;               30/07/1990      Saving INDEX number for getting assignment list entry
;               02/10/1990      Use error code returned from LADConnectDrive and LADDisConnectDrive
;===============================================================================

                memM    equ     1                               ; Middle memory model
                ?WIN    =       1                               ; Windows prolog/epilog
                ?PLM    =       1                               ; Pascal calling convention

                .xlist
include         cmacros.inc
include         windows.inc
include         wnet.inc
include         msdos.inc
                .list

                .sall

externFP        UTLStricmpColon                                 ; In file UTILS.ASM
externFP        UTLIsSerialDevice                               ; In file UTILS.ASM
externFP        UTLIsNetworkPath                                ; In file UTILS.ASM
externFP        UTLAppendTrailingColon                          ; In file UTILS.ASM

externFP        LADConnectDrive                                 ; In file LAD.ASM
externFP        LADDisConnectDrive                              ; In file LAD.ASM
externFP        LADGetConnection                                ; In file LAD.ASM

externFP        lstrcmp
externFP        lstrcpy
externFP        lstrlen

;===============================================================================
; ============= DATA SEGMENT ===================================================
;===============================================================================

sBegin          DATA

public ErrorXTbl
ErrorXTbl   db  00h, WN_SUCCESS             ; Yay, no error
            db  05h, WN_ACCESS_DENIED       ; access denied
            db  08h, WN_OUT_OF_MEMORY       ; out of memory somewhere
            db  13h, WN_ACCESS_DENIED       ; write protected disk
            db  18h, WN_BAD_VALUE           ; bad struct length
            db  32h, WN_NOT_SUPPORTED       ; net not supported
            db  35h, WN_BAD_NETNAME         ; network name not found
            db  40h, WN_BAD_NETNAME         ; network name deleted
            db  41h, WN_ACCESS_DENIED       ; network access denied
            db  44h, WN_BAD_NETNAME         ; net name limit exceeded?????
            db  54h, WN_NOT_CONNECTED       ; too many redirections
            db  55h, WN_ALREADY_CONNECTED   ; connection already used
            db  56h, WN_BAD_PASSWORD        ; password is incorrect

NERRORS     equ ($-ErrorXTbl)/2

sEnd            DATA

;===============================================================================
; ============= CODE SEGMENT ===================================================
;===============================================================================

createSeg       _MSN, MSNCODE, BYTE, PUBLIC, CODE                            
sBegin          MSNCODE
                assumes CS, MSNCODE
                assumes DS, DATA

;===============================================================================
subttl          MapMSDOSErrorCode
page
;===============================================================================
;
; DESCRIPTION . Convert MSDOS error code into a Windows errorcode
; ENTRY ....... carry set => error
; EXIT ........ ax = Windows error
; COMMENT .....
;
;===============================================================================

cProc MapMSDOSError, <NEAR, PUBLIC>
cBegin <nogen>

    jnc     maperror_none

    mov     ah, 59h             ; get error code
    sub     bx, bx
    int     21h

    mov     bl, al              ; save dos error code
    push    si
    lea     si, ErrorXTbl       ; point to table
    mov     cx, NERRORS

maperror_loop:
    lodsw
    cmp     al,bl
    jz      maperror_exit
    loop    maperror_loop

    pop     si
    mov     ax, WN_NET_ERROR    ; generic error code
    ret

maperror_exit:
    pop     si
    mov     al,ah
    sub     ah,ah
    ret

maperror_none:

    sub     ax, ax              ; WN_SUCCESS
    ret

cEnd   <nogen>

;===============================================================================
; ============= PUBLIC FUNTIONS ================================================
;===============================================================================

;===============================================================================
subttl          MSNetMakeAssignListEntry
page
;===============================================================================
;
; DESCRIPTION . Redirect a local device across the network
; ENTRY ....... lpszLocalName -> device name
;               lpszRemoteName -> net path including password
;               nUserValue = 0 (usually)
; EXIT ........ AX = SUCCESS or not
; COMMENT .....
;
;===============================================================================

cProc           MSNetMakeAssignListEntry, <FAR, PUBLIC>, <si, di>

                parmD   lpszLocalName
                parmD   lpszRemoteName
                parmW   nUserValue

cBegin
;---------------------------------------------------------------
; Find out if the local name is a printer or disk drive. NULL
; device names count as drives for now
;---------------------------------------------------------------

                Arg     lpszLocalName                           ;
                cCall   UTLIsSerialDevice                       ;
                or      ax,ax
                jnz     DeviceIsSerial                          ;

;------------------------------------------------------------------
; MLB - Find out if the local name is a DISK or FILE service drive.
;       If DISK, try connecting to a LAD drive.  If not, or FAILURE,
;       try connecting as if it were a FILE service.
;------------------------------------------------------------------
                Arg     lpszLocalName
                Arg     lpszRemoteName
                cCall   LADConnectDrive                         ; Was the connection successful?
                jnc     EntryAdded                              ; Yes, return

                cmp     ax, WN_NOT_SUPPORTED                    ; Are LAD drives supported?
                je      AddFileService                          ; No, then we can try the FILE service

                cmp     ax, WN_BAD_LOCALNAME                    ; Is this a bad LAD drive letter?
                jne     EntryDone                               ; No, a real error occurred
AddFileService:
                mov     bl, 4                                   ; Device is block, or NULL
                jmp     short MakeALEntry                       ;
DeviceIsSerial: mov     bl, 3

;---------------------------------------------------------------
; Make the assign list entry
;---------------------------------------------------------------
MakeALEntry:
                push    ds
                mov     ax, DosMakeAssignListEntry
                mov     cx, nUserValue
                lds     si, ( lpszLocalName )
                les     di, ( lpszRemoteName )
                int     MSDOS
                pop     ds
EntryAdded:                                             ; MLB - Added for successful
                                                        ;       LAD Connection
                call    MapMSDOSError
EntryDone:
cEnd

;===============================================================================
subttl          MSNetCancelAssignListEntry
page
;===============================================================================
;
; DESCRIPTION . Cancel a redirection across the network
; ENTRY ....... lpszName points to a local / remote name to cancel
; EXIT ........ AX holds return code
; COMMENT ..... If szName is a full network path, we must use the local device
;               name if there is one. NOT IMPLEMENTED YET.
;
;===============================================================================

cProc           MSNetCancelAssignListEntry, <FAR, PUBLIC>, <si>

                parmD   lpszName

cBegin

WNCECancel:
;---------------------------------------------------------------
; Find out if the local name is a printer or disk drive. NULL
; device names count as drives for now
;---------------------------------------------------------------
                Arg     lpszName                                ;
                cCall   UTLIsSerialDevice                       ;
                or      ax,ax
                jnz     CancelFileService                       ;

;------------------------------------------------------------------
; MLB - Find out if the local name is a DISK or FILE service drive.
;       If DISK, try disconnecting the LAD drive.  If not, or FAILURE,
;       try disconnecting as if it were a FILE service.
;------------------------------------------------------------------
                Arg     lpszName
                cCall   LADDisConnectDrive                      ; Was the disconnection successful?
                jnc     EntryDeleted                            ; Yes, return

                cmp     ax, WN_NOT_SUPPORTED                    ; Are LAD drives supported?
                je      CancelFileService                       ; No, then we can try the FILE service

                cmp     ax, WN_BAD_LOCALNAME                    ; Is this a bad LAD drive letter?
                jne     WNCEExit                                ; No, a real error occurred

CancelFileService:
                push    ds
                mov     ax, DosCancelAssignListEntry
                lds     si,lpszName
                int     MSDOS
                pop     ds
EntryDeleted:                                           ; MLB - Added for successful
                                                        ;       LAD Disconnection
                call    MapMSDOSError
WNCEExit:

cEnd

;===============================================================================
subttl          MSNetGetAssignListEntry
page
;===============================================================================
;
; DESCRIPTION . Return an assign list entry
; ENTRY ....... lpLocal -> space for a local assign list entry (16)
; ENTRY ....... lpRemote -> space for a remote assign list entry (128)
;               nIndex = index into assign list
; EXIT ........ AX = SUCCESS or not
;               BX = 3 for printer, 4 for drive
;               CX = user value
; COMMENTS ....
;
;===============================================================================

cProc           MSNetGetAssignListEntry, <FAR, PUBLIC>, <bx, si, di, ds, es>

                parmD   lpLocal
                parmD   lpRemote
                parmD   lpIndex

                localW  nIndex
cBegin
;------------------------------------------------------------------
; MLB - Find out if the local name is a DISK or FILE service drive.
;       If DISK, try getting the LAD drive information.  If not, or FAILURE,
;       try getting the FILE service information.
;------------------------------------------------------------------
                push    es
                push    bx
                les     bx, ( lpIndex )
                mov     bx, word ptr es:[bx]
                mov     ( nIndex ), bx
                pop     bx
                pop     es

                Arg     lpLocal
                Arg     lpRemote
                Arg     lpIndex
                cCall   LADGetConnection                        ; Was the request successful?
                jnc     GetFileService                          ; No, try it as a FILE service
                clc                                             ;     Inform them that no error was received
                jmp     short EntryReceived                     ; Yes, return

GetFileService:
                push    ds                                      ; Save DS
                mov     ax, DosGetAssignListEntry
                les     bx, ( lpIndex )
                mov     bx, es:[bx]                             ; Get index into list
                lds     si, ( lpLocal )                         ; Get pointer to local name
                les     di, ( lpRemote )                        ; Get pointer to remote name
                int     MSDOS
                pop     ds                                      ; Restore DS
EntryReceived:                                                  ; MLB - Added for successful
                push    es
                push    bx
                push    ax
                les     bx, ( lpIndex )
                mov     ax, ( nIndex )
                mov     word ptr es:[bx], ax
                pop     ax
                pop     bx
                pop     es
                                                                ;       LAD Disconnection
                call    MapMSDOSError
                mov     bh, 0
cEnd

;===============================================================================
subttl          MSNetFindLocalSession
page
;===============================================================================
;
; DESCRIPTION .
; ENTRY .......
; EXIT ........
; COMMENT .....
;
;===============================================================================

cProc           MSNetFindLocalSession, <FAR, PUBLIC>, <SI,DI>

                parmD   lpszLocalName

                localW  nIndex
                localW  nSessionNumber
                localW  nTreeID

                localV  rgbALE, <size AssignListEntry>
cBegin
                lea     si,rgbALE

;---------------------------------------------------------------
; Now we need to flip through the assign entry list looking for
; the local device name.
;---------------------------------------------------------------

WNFLSStart:     mov     ( nIndex ), 0                           ; First entry

                push    ds
                mov     ax,ss
                mov     ds,ax
                mov     es,ax

WNFLSNextEntry:
                mov     ax, DosGetAssignListEntry2              ; As function 5f02h
                mov     bx, ( nIndex )                          ; but returns session
                lea     di, rgbALE.aleRemoteName
                lea     si, rgbALE.aleLocalName                 ; make ds:si -> local name
                push    bp                                      ;
                int     MSDOS                                   ;
                mov     cx, ax                                  ; Tree ID
                mov     ax, bp                                  ;
                pop     bp                                      ;
                mov     ( nSessionNumber ), ax                  ; Save session
                mov     ( nTreeID ), cx                         ; Save Tree ID

                jnc     CheckLocal                              ; A session found.
                jmp     short WNFLSExit                         ; End of list.

;---------------------------------------------------------------
; Does the local name in the assign list match the name we are
; looking for?
;---------------------------------------------------------------

CheckLocal:     lea     bx, rgbALE.aleLocalName                 ;

                Arg     lpszLocalName                           ; Compare strings
                Arg     RegPairSsBx                             ;
                cCall   UTLStricmpColon                         ;
                or      ax,ax
                je      WNFLSSuccess                               ;

;---------------------------------------------------------------
; Try next assign list entry                      ;
;---------------------------------------------------------------

                inc     ( nIndex )
                jmp     short WNFLSNextEntry

;---------------------------------------------------------------
; The local net path has been found in the assign list. The
; session number is in ( nSessionNumber ).
;---------------------------------------------------------------

WNFLSSuccess:   mov     ax,nSessionNumber
                mov     cx,nTreeID

WNFLSExit:
                pop     ds

cEnd

;===============================================================================
subttl          MSNetFindLocalName
page
;===============================================================================
;
; DESCRIPTION .
; ENTRY .......
; EXIT ........
; COMMENT .....
;
;===============================================================================

cProc           MSNetFindLocalName, <FAR, PUBLIC>, <si>

                parmD   lpszRemoteName
                parmD   lpszLocalName

                localW  nIndex
                localW  nReturnCode

                localV  rgbALE, <size AssignListEntry>
cBegin

;---------------------------------------------------------------
; Now we need to flip through the assign entry list looking for
; the remote device name.
;---------------------------------------------------------------

WNFLNStart:     mov     ( nIndex ), 0                           ; First entry

WNFLNNextEntry: StandardSave                                    ; Save SI, DI, DS
                mov     ax,ss
                mov     ds,ax
                mov     es,ax
                mov     ax, DosGetAssignListEntry               ; Function 5f02h
                mov     bx, ( nIndex )                          ;
                lea     si, rgbALE.aleLocalName
                lea     di, rgbALE.aleRemoteName
                int     MSDOS                                   ;

                StandardRestore                                 ; Restore SI, DI, DS

                jnc     CheckForMatch                           ; An entry found.
                mov     ax , not WN_SUCCESS                     ; End of list.
                jmp     short WNFLNExit

;---------------------------------------------------------------
; Does the remote name in the assign list match the name we are
; looking for?
;---------------------------------------------------------------

CheckForMatch:  lea     bx, rgbALE.aleRemoteName                ;

                Arg     lpszRemoteName                          ; Compare strings
                Arg     RegPairSsBx                             ;
                cCall   LStrcmp                              ;
                cmp     ax, 0                                   ; Equal ?
                je      WNFLNSuccess                            ;

;---------------------------------------------------------------
; Try next assign list entry
;---------------------------------------------------------------

                inc     ( nIndex )
                jmp     short WNFLNNextEntry

;---------------------------------------------------------------
; The remote net path has been found in the assign list.
; Copy the associated local name to the users buffer.
;---------------------------------------------------------------

WNFLNSuccess:   lea     bx, rgbALE.aleLocalName             ;

                Arg     lpszLocalName
                Arg     RegPairSsBx
                cCall   LStrcpy
                mov     ax, WN_SUCCESS

WNFLNExit:

cEnd

;===============================================================================
subttl          MSNetGetMachineName
page
;===============================================================================
;
; DESCRIPTION . Returns the local machine name using DosGetMachineName
; ENTRY ....... lpszMachineName points to space for machine name
; EXIT ........ AX hold WN_SUCCESS or not
;               szMachineName completed with local machine name
; COMMENT .....
;
;===============================================================================

cProc           MSNetGetMachineName, <FAR, PUBLIC>, <si, di>

                parmD   lpszMachineName

cBegin
;---------------------------------------------------------------
; Call dos to get the local machine name.
;---------------------------------------------------------------

                push    ds

                mov     ax, DosGetMachineName
                lds     dx, ( lpszMachineName )
                int     MSDOS

                pop     ds
                call    MapMSDOSError

cEnd

;===============================================================================
subttl          MSNetCreateHandle
page
;===============================================================================
;
; DESCRIPTION .
; ENTRY .......
; EXIT ........
; COMMENT .....
;
;===============================================================================

cProc           MSNetCreateHandle, <FAR, PUBLIC>

                parmD   lpszName
                parmW   nAttribute

                localW  handle
cBegin
                mov     ( nReturnCode ), NULL                   ; Ever pessimistic

                mov     ah, DosCreateHandle
                lds     dx, ( lpszName )
                mov     cx, ( nAttribute )
                int     MSDOS
                jc      ch_nohandle

                mov     handle, ax
                xchg    bx, ax              ; handle in bx
                mov     ax, 4400h           ; get device bits
                int     21h
                jc      ch_skipbits         ; handle error
                sub     dh, dh
                or      dl, 20h             ; set raw mode bit
                mov     bx, handle
                mov     ax, 4401h           ; set device bits
                int     21h
ch_skipbits:
                mov     ax, handle
                jmp     short create_exit

ch_nohandle:
                call    MapMSDosError
                neg     ax                  ; hack, return negative
create_exit:

cEnd

;===============================================================================
subttl          MSNetCloseHandle
page
;===============================================================================
;
; DESCRIPTION .
; ENTRY .......
; EXIT ........
; COMMENT .....
;
;===============================================================================

cProc           MSNetCloseHandle, <FAR, PUBLIC>, <si, di, ds>

                parmW   nHandle

cBegin
                mov     ah, DosCloseHandle
                mov     bx, ( nHandle )
                int     MSDOS

                call    MapMSDOSError

cEnd

;===============================================================================
; ============= END OF MSNET ===================================================
;===============================================================================

sEnd            MSNCODE
                end
