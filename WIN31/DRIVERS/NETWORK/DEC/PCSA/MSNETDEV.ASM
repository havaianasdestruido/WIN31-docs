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
page		60, 132
title		Device mode dialog
;===============================================================================
; Filename	MSNETDEV.ASM
; Copyright	(C) 1989 by Research Machines Ltd.
;		(C) 1989-1990 by Microsoft Corporation
;===============================================================================
; REVISIONS:	15/03/1989	Initial version
;		23/03/1989	Change to segment name / file name
;		23/03/1989	Update to spec 0.58
;		31/03/1989	Tidied up comments.
;		19/03/1989	Add pretty DeviceMode dialog box
;		1989-1990	Made it work...
;===============================================================================

		memM	equ	1			; Middle memory model
		?WIN	=	1			; Windows prolog/epilog
		?PLM	=	1			; Pascal calling convention

		.xlist
include 	cmacros.inc
include 	windows.inc
include 	wnet.inc
		.list

IDDEVMODE	equ	100
IDWARNING	equ	101
IDD_STARTUPWARN equ	200
IDD_STARTUPRESTORE equ  201
IDD_VDNETTEXT   equ     299
IDD_VDNETVER    equ     300
IDD_VDNETVERDOT equ     301
IDD_VDNETVMIN   equ     302
IDD_VDNETVMINDOT equ    303
IDD_VDNETPATCH  equ     304

		.sall

;===============================================================================
; ============= EXTERNAL FUNCTIONS =============================================
;===============================================================================

externFP	DialogBox
externFP	GetDlgItem
externFP	IsDlgButtonChecked
externFP	CheckDlgButton
externFP	SetDlgItemInt
externFP	SetDlgItemText
externFP	EndDialog
externFP	GetProfileInt
externFP	WriteProfileString
externFP	LockSegment
externFP	UnlockSegment

;===============================================================================
; ============= DATA SEGMENT ===================================================
;===============================================================================

sBegin		DATA

externW 	hLibraryModule

globalD 	lpfnDevmode,<far ptr DeviceModeDialog>, 1

globalB 	szSection,<'Windows',0>, 1
globalB 	szTag,<'NetWarn',0>, 1
globalB 	szNetSection, <'Network',0>, 1
globalB 	szRestore, <'Restore',0>, 1

VDNETver        db 3 dup (0)

sEnd		DATA

;===============================================================================
; ============= CODE SEGMENT ===================================================
;===============================================================================

createSeg	_DEV, DEVCODE, BYTE, PUBLIC, CODE
sBegin		DEVCODE
		assumes CS, DEVCODE
		assumes DS, DATA


cProc	IsWarningEnabled, <NEAR, PUBLIC>
cBegin
    cCall   LockSegment,<DS>

    push    ds
    lea     bx, szSection
    push    bx

    push    ds
    lea     bx, szTag
    push    bx

    mov     ax, 1
    push    ax

    call    GetProfileInt

    push    ax

    cCall   UnlockSegment, <DS>

    pop     ax
cEnd

cProc	IsRestoreEnabled, <NEAR, PUBLIC>
cBegin
    cCall   LockSegment,<DS>

    push    ds
    lea     bx, szNetSection
    push    bx

    push    ds
    lea     bx, szRestore
    push    bx

    mov     ax, 1
    push    ax

    call    GetProfileInt

    push    ax

    cCall   UnlockSegment, <DS>

    pop     ax
cEnd


;===============================================================================
; ============= EXPORTED FUNCTIONS =============================================
;===============================================================================

;===============================================================================
subttl		DeviceModeDialog
page
;===============================================================================
;
; DESCRIPTION .
; ENTRY .......
; EXIT ........
; COMMENTS ....
;
;===============================================================================

cProc		DeviceModeDialog, <FAR, PUBLIC>

    parmW   hDlg
    parmW   wMsg
    parmW   wParam
    parmD   lParam

    localW  wNoWarn
cBegin

;---------------------------------------------------------------
; Dispatch to appropriate code
;---------------------------------------------------------------

    cmp     ( wMsg ), WM_INITDIALOG
    je	    WMInitDialog

    cmp     ( wMsg ), WM_COMMAND
    jne     nope
    jmp	    WMCommand

nope:
    jmp     NotProcessed

;---------------------------------------------------------------
; Process WM_INITDIALOG
;---------------------------------------------------------------

WMInitDialog:
    push    di
    call    IsWarningEnabled
    cmp     ax, 1
    sbb     ax, ax
    neg     ax
    mov     cx, IDD_STARTUPWARN
    cCall   CheckDlgButton, <hDlg, cx, ax>
    call    IsRestoreEnabled
    mov     cx, IDD_STARTUPRESTORE
    cCall   CheckDlgButton, <hDlg, cx, ax>

; Check for VDNET
    xor     ax,ax
    mov     es,ax           ; so we can tell if we failed
    mov     ax, 1684h
    mov     bx, 4340h       ;VDNET device ID
    int     2fh
    mov     ax,es
    test    ax,ax
    jz      WMI_dont
    xor     ax,ax           ; function 0 - get version
    push    cs
    mov     cx,offset gotit
    push    cx
    push    es
    push    di
    retf                   ; call device API entry point
gotit:
    xor     bx,bx
    mov     di,bx
    mov     bl,al
    mov     al,ah
    mov     ah,0
    xchg    bx,di
    push    ax
    shr     ax,1
    shr     ax,1
    shr     ax,1
    shr     ax,1
    mov     cx, IDD_VDNETVER

    cCall   SetDlgItemInt, <hDlg, cx, ax, bx>

    mov     cx, IDD_VDNETVMIN
    pop     ax
    and     ax,7
    xor     bx,bx

    cCall   SetDlgItemInt, <hDlg, cx, ax, bx>

    xor     ax,ax
    mov     cx, IDD_VDNETPATCH
    cCall   SetDlgItemInt, <hDlg, cx, di, ax>
    jmp     short WMI_done

WMI_dont:
    mov     cx, IDD_VDNETTEXT
    xor     ax,ax
    cCall   SetDlgItemText, <hDlg, cx, ax, ax>

    ; nuke the version number dots, too
    mov     cx, IDD_VDNETVERDOT
    xor     ax,ax
    cCall   SetDlgItemText, <hDlg, cx, ax, ax>
    mov     cx, IDD_VDNETVMINDOT
    xor     ax,ax
    cCall   SetDlgItemText, <hDlg, cx, ax, ax>
WMI_done:
    pop     di
    jmp     Processed

;---------------------------------------------------------------
; Process WM_COMMAND
;---------------------------------------------------------------

WMCommand:
    cmp     ( wParam ), IDOK
    je	    WMIDOK

    cmp     ( wParam ), IDCANCEL
    je	    WMIDCANCEL

    jmp     NotProcessed


;---------------------------------------------------------------
; Process WM_COMMAND IDOK
;---------------------------------------------------------------
WMIDOK:
    ;	    lock our ds so string don't move
    cCall   LockSegment, <ds>

    ;	    is the dialog for not warning set?
    push    hDlg
    mov     ax, IDD_STARTUPWARN
    push    ax
    call    IsDlgButtonChecked

    cmp     ax, 1		    ; is ax >= 1?
    sbb     ax, ax		    ; 0 if ==, -1 if >= 1
    neg     ax			    ; ==> 0 or 1
    add     al, '0'		    ; convert to '1' or '0'

    mov     wNoWarn, ax 	    ; put in memory

    lea     bx, szSection
    push    ds
    push    bx

    lea     bx, szTag
    push    ds
    push    bx

    lea     bx, wNoWarn
    push    ss
    push    bx

    call    WriteProfileString

    ; for 3.1 - allow persistant connections to be shut off

    ;	    is the button for restoring connections set?
    push    hDlg
    mov     ax, IDD_STARTUPRESTORE
    push    ax
    call    IsDlgButtonChecked
    mov     bx, '0'
    or	    ax, ax
    jz	    @F
    inc     bx
@@:

    mov     wNoWarn, bx 	    ; put in memory

    lea     bx, szNetSection
    push    ds
    push    bx

    lea     bx, szRestore
    push    ds
    push    bx

    lea     bx, wNoWarn
    push    ss
    push    bx

    call    WriteProfileString


    cCall   UnlockSegment, <ds>

    ; FALL THRU

;---------------------------------------------------------------
; Process WM_COMMAND IDCANCEL
;---------------------------------------------------------------
WMIDCANCEL:
    sub     ax,ax
    Arg     hDlg
    Arg     ax
    cCall   EndDialog

    jmp     short Processed

;---------------------------------------------------------------
; Exit without having processed message
;---------------------------------------------------------------

NotProcessed:
    sub     ax,ax
    jmp     short DeviceModeDialogExit

;---------------------------------------------------------------
; Exit after processing message
;---------------------------------------------------------------

Processed:
    mov     ax, TRUE

;---------------------------------------------------------------
; Exit one way or another
;---------------------------------------------------------------

DeviceModeDialogExit:

cEnd

;===============================================================================
subttl		WNetDeviceMode
page
;===============================================================================
;
; DESCRIPTION . Allow access to network functions not supported by WinNet
;		Display version / copyright messages
; ENTRY ....... hWnd is a handle to the window for dialog boxes etc
; EXIT ........
; COMMENTS ....
;
;===============================================================================

cProc		WNetDeviceMode, <FAR, PUBLIC>

		parmW	hWnd
cBegin

;---------------------------------------------------------------
; Display / process dialog box
;---------------------------------------------------------------

    RegPtr  lpszDialog, dx, ax

    mov     ax,IDDEVMODE
    cwd

    Arg     hLibraryModule			    ; hInst
    Arg     lpszDialog
    Arg     hWnd				    ; hWndParent
    Arg     lpfnDevmode
    cCall   DialogBox				    ; Modal Dialog Box

;---------------------------------------------------------------
; Return to caller
;---------------------------------------------------------------

     or      ax,ax
     jz      WnetDeviceModeExit

     mov     ax,WN_WINDOWS_ERROR

WNetDeviceModeExit:

cEnd

;===============================================================================
subttl		PostWarning
page
;===============================================================================
;
; DESCRIPTION . If the NetWarn flag is enabled, warn the user that his net
;		software is not running.
; ENTRY .......
; EXIT ........
; COMMENTS .... Using same dlg function as device mode for now
;
;===============================================================================

cProc		PostWarning, <FAR, PUBLIC>
cBegin

;---------------------------------------------------------------
; Display / process dialog box
;---------------------------------------------------------------

    call    IsWarningEnabled
    or	    ax,ax
    jz	    PW_Exit

    RegPtr  lpszDialog, dx, ax

    mov     ax,IDWARNING
    cwd
    sub     cx, cx

    Arg     hLibraryModule			    ; hInst
    Arg     lpszDialog
    Arg     cx					    ; hWndParent
    Arg     lpfnDevmode
    cCall   DialogBox				    ; Modal Dialog Box

PW_Exit:

cEnd

;===============================================================================
; ============= END OF MSNETDEV ================================================
;===============================================================================

sEnd		DEVCODE
		end
