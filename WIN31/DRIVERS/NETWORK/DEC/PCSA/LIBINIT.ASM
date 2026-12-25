page            60, 132
title           Library Initialisation
;===============================================================================
;               Filename        LOADLIB.ASM
;               Copyright       (C) 1989 by Research Machines
;               Copyright       (C) 1989, 1990 Microsoft Corp.
;               Copyright       (C) 1990 by Digital Equipment Corporation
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
;
;===============================================================================
; REVISIONS:    24/02/1989      Initial version
;===============================================================================

                memM    equ     1                       ; Middle memory model
                ?WIN    =       1                       ; Windows prolog/epilog
                ?PLM    =       1                       ; Pascal calling convention


                .xlist
include         cmacros.inc
include         windows.inc
include         wnet.inc
                .list

externFP        PostWarning
externFP        InitializeLAD

;===============================================================================
; ============= DATA SEGMENT ===================================================
;===============================================================================

sBegin          DATA

globalW         hLibraryModule, 0, 1

sEnd            DATA

;===============================================================================
; ============= CODE SEGMENT ===================================================
;===============================================================================

sBegin          CODE
                assumes CS, CODE
                assumes DS, DATA

;===============================================================================
subttl          LibraryInitialisation
page
;===============================================================================

cProc           LibraryInit, <FAR, PUBLIC, NODATA>

cBegin
                mov     hLibraryModule, di

                mov     ax,00FFh                ; check if network installed

                cCall   InitializeLAD           ; Initialize LAD information
                jc      short li_exit           ; Jump if LAD drives were available

                int     2Ah
                mov     al,ah                   ; 0 in AH iff net not installed
                cmp     ax,0
                jnz     li_exit
not_installed:
                cCall   PostWarning
                sub     ax,ax                   ; return FALSE to unload
li_exit:

cEnd

cProc           WEP, <FAR, PUBLIC, NODATA>

;   parmW       fLeaving

cBegin  <nogen>

    xor     ax, ax
    retf    2

cEnd    <nogen>

;===============================================================================
; ============= END OF LOADLIB =================================================
;===============================================================================

sEnd            CODE

                end     LibraryInit
