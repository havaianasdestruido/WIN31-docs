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
;===============================================================================
;		File	MSDOS.INC
;===============================================================================

MSDOS				equ	21h

DosCreateHandle 		equ	3ch
DosCloseHandle			equ	3eh

DosGetMachineName		equ	5e00h
DosGetAssignListEntry		equ	5f02h
DosMakeAssignListEntry		equ	5f03h
DosCancelAssignListEntry	equ	5f04h
DosGetAssignListEntry2		equ	5f05h	; !!! undocumented !!!

DosSerialDevice 		equ	03h	; Returned by DosGetAssignListEntry
DosBlockDevice			equ	04h

AssignListEntry struc
		aleLocalName	db	16 dup ( ? )
		aleRemoteName	db	128 dup ( ? )
AssignListEntry ends
