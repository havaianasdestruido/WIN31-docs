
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

VDNET_CB_Struc   STRUC
VDNET_CB_Hook_List  dd	    0
VDNET_CB_Flags	    dd	    0
VDNET_CB_Struc   ENDS

VNF_VM_Dead	    EQU     00000001b
VNF_VM_Dead_Bit     EQU     0
VNF_In_Crit	    EQU     00000010b
VNF_In_Crit_Bit     EQU     1
VNF_Timed_Out	    EQU     00000100b
VNF_Timed_Out_Bit   EQU     2


HCB_Next	EQU	DWORD PTR  [-04h]
HCB_Flags	EQU	DWORD PTR  [-08h]
HCB_VM_Handle	EQU	DWORD PTR [-0Ch]
HCB_Real_IOCB	EQU	DWORD PTR [-10h]
HCB_IOCB_Lin_Addr EQU	DWORD PTR [-14h]
HCB_Buf1_Handle EQU	DWORD PTR [-18h]
HCB_Buf2_Handle EQU	DWORD PTR [-1Ch]

HCB_Header_Size EQU	1Ch
HCB_Size	EQU	SIZE NIOCB_STRUC + HCB_Header_Size


HF_Wait_For_IRET	EQU	000000001b
HF_Wait_For_IRET_Bit	EQU	0
HF_Wait_For_POST	EQU	000000010b
HF_Wait_For_POST_BIT	EQU	1
HF_Wait_For_Sim_POST	EQU	000000100b
HF_Wait_For_Sim_POST_Bit EQU	2
HF_POST_Crit		EQU	000001000b
HF_POST_Crit_Bit	EQU	3
HF_From_PM		EQU	000010000b
HF_From_PM_Bit		EQU	4
HF_IOCB_Active		EQU	000100000b
HF_IOCB_Active_Bit	EQU	5
HF_Canceled		EQU	001000000b
HF_Canceled_Bit 	EQU	6
HF_Nonblocking		EQU	010000000b
HF_Nonblocking_Bit	EQU	7
HF_Canceling		EQU	100000000b
HF_Canceling_Bit	EQU	8
HF_Suspend_Until_Post   EQU     1000000000b
HF_Suspend_Until_Post_Bit EQU   9

HF_Busy_Mask EQU HF_Wait_For_IRET OR HF_Wait_For_POST OR HF_Wait_For_Sim_POST OR HF_POST_Crit OR HF_Canceling

