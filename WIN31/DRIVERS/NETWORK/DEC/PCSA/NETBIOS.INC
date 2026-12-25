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
;		File	NETBIOS.INC
;===============================================================================

NETBIOS 				equ	5ch

NetBiosReset				equ	32h	; General commands
NetBiosCancel				equ	35h
NetBiosAdaptorStatus			equ	33h
NetBiosUnlink				equ	70h

NetBiosAddUniqueName			equ	30h	; Name service commands
NetBiosAddGroupName			equ	36h
NetBiosDeleteName			equ	31h

NetBiosSendSpecificDatagram		equ	20h	; Datagram commands
NetBiosReceiveSpecificDatagram		equ	21h
NetBiosSendBroadcastDatagram		equ	22h
NetBiosReceiveBroadcastDatagram 	equ	23h

NetBiosCall				equ	10h	; Session commands
NetBiosListen				equ	11h
NetBiosHangup				equ	12h
NetBiosSend				equ	14h
NetBiosChainSend			equ	17h
NetBiosReceive				equ	15h
NetBiosReceiveAny			equ	16h
NetBiosSessionStatus			equ	34h

NETBIOS_ASYNC				equ	80h

NCB		struc
		ncbCommand		db	?
		ncbReturnCode		db	?
		ncbLocalSession 	db	?
		ncbNumber		db	?
		ncbBuffer		dd	?
		ncbLength		dw	?
		ncbCallName		db	16 dup ( ? )
		ncbName 		db	16 dup ( ? )
		ncbReceiveTimeout	db	?
		ncbSendTimeout		db	?
		ncbPostAddress		dd	?
		ncbNetworkNumber	db	?
		ncbCommandComplete	db	?
		ncbReserved		db	14 dup ( ? )
NCB		ends
