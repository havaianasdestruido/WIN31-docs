;===============================================================================
;		File	WNETCONS.INC
;===============================================================================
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

;		Connection List Structure

CONNLIST	struc
		clLocal 		dw	?	; redirected local device
		clRemote		dw	?	; name of remote resource
		clStatus		dw	?	; status see NGC_
		clType			dw	?	; see STYPE_
CONNLIST	ends

;		Values for CONNLIST.clStatus

		WNGC_OK 		equ	00h	; Ok
		WNGC_PAUSED		equ	01h	; The connection is paused
		WNGC_DISCONNECTED	equ	02h	; The connection is disconnected
		WNGC_ERROR		equ	03h	; The network is down (again!)

;		Values for CONNLIST.clType

		WNGC_DISKTREE		equ	01h
		WNGC_PRINTQ		equ	02h
		WNGC_DEVICE		equ	03h
		WNGC_IPC		equ	04h
