PAGE 58,132
TITLE DNETSTR.ASM - Strings for DECNET.ASM
;*****************************************************************************
;*                                                                           *
;*  (C) Copyright MICROSOFT Corp., 1989                                      *
;*  Copyright (c) 1990,1991                                                  *
;*  by DIGITAL Equipment Corporation, Maynard, Mass. All Rights Reserved.    *
;*                                                                           *
;*  This software is furnished under a license and may be used and  copied   *
;*  only  in  accordance  with  the  terms  of  such  license and with the   *
;*  inclusion of the above copyright notice. This software or  any  other    *
;*  copies  thereof may not be provided or otherwise made available to any   *
;*  other person. No title to and ownership of	the  software  is  hereby    *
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
	.386p

	PUBLIC	Min_Net_Buf_Str
	PUBLIC	DMA_Net_String
	PUBLIC	NetBuff_Error_Title
	PUBLIC	NetBuff_Error_Text
	PUBLIC	VDNET_Cant_Nuke_VM
	PUBLIC	VDNET_Stupid_User
	PUBLIC	VDNET_Big_Huge_Error
	PUBLIC	VDNET_Insuff_Buff_Msg
	PUBLIC	VDNET_Min_Buff_Size
	PUBLIC	VDNET_Hang_Err_Msg
	PUBLIC	Token_Ring_Search_Str
	PUBLIC	Time_Out_Str
	PUBLIC	Map_Non_Buff_Str
        PUBLIC  Make_Sync_Async_Str
        PUBLIC  VDNET_BadTestGlobal_Text
        .xlist
	INCLUDE VMM.INC
	.list

VxD_IDATA_SEG

DMA_Net_String	db  "NetDMASize", 0
Min_Net_Buf_Str db  "DNETHeapSize", 0
Token_Ring_Search_Str	db  "TokenRingSearch", 0
Time_Out_Str	db  "NetAsynchTimeout", 0
Map_Non_Buff_Str db "NetAsynchFallback", 0
Make_Sync_Async_Str db "DNETNoBlock", 0

;
;   This message will be displayed whenever the NetBuff module can not allocate
;   a mapping page for hook control blocks.
;
NetBuff_Error_Title db "Virtual Network Device Error", 0

NetBuff_Error_Text LABEL BYTE
    db	"The Virtual Network Device was unable to initialize. "
    db	"Programs that use the network may not function properly.", 0

VDNET_BadTestGlobal_Text LABEL BYTE
   db "TestGlobalV86Mem failure.",13,10,13,10
   db "This may be caused by a conflict "
   db "between an EMS memory manager and Windows. "
   db "Remove or upgrade your EMS memory manager.", 0

VxD_IDATA_ENDS

;******************************************************************************

VxD_DATA_SEG
;
;   This message will be displayed whenever a user attempts to close a VM
;   that has network requests outstanding.
;
VDNET_Cant_Nuke_VM LABEL BYTE
    db	"This application should not be terminated because it is currently "
    db	"communicating on the network. You should quit this "
    db	"application using its exit command,", 0

;
;   This message is displayed if the user exits a VM that has pending network
;   requests and VDNET was able to cancel them.
;
VDNET_Stupid_User LABEL BYTE
    db	"This application was communicating on the network when you terminated "
    db	"it. Although Windows attempted to restore the state of the "
    db	"network, you may have problems with network communications until "
    db	"you restart your computer.", 0

;
;   This message is displayed if the user exits a VM that has pending network
;   requests and VDNET was NOT able to cancel them.
;
VDNET_Big_Huge_Error LABEL BYTE
    db	"This application was communicating on the network when you terminated "
    db	"it. Windows was unable to restore the state of the "
    db	"network. You need to restart your computer.", 0

;
;   This message is displayed whenever a network request is made that is too
;   large to buffer. The Min_Buff_Size field will be filled in by the VDNET
;   device before it displays the message.
;
VDNET_Insuff_Buff_Msg LABEL BYTE
    db	"This application requires a larger buffer for transferring "
    db	"information over the network. You can increase the "
    db	"buffer size by modifying the DNETHeapSize setting in "
    db	"your SYSTEM.INI file.",0Dh, 0Ah, 0Ah
    db	"Include or modify the following setting in the [386Enh] "
    db	"section of your SYSTEM.INI file:",0Dh,0Ah,0Ah
    db	"    DNETHeapSize="
VDNET_Min_Buff_Size  db  "   "	 ; 3 digits for buffer size
    db	0Dh, 0Ah, 0Ah
    db	"If the DNETHeapSize value is still too low, this "
    db	"message will appear again, suggesting a new value "
    db	"for you to try.",0

;
;   This message is displayed when a VM enters a critical section due to
;   network I/O and hangs the computer.
;
VDNET_Hang_Err_Msg LABEL BYTE

    db	"This program is causing your system to lock up. Do you want to "
    db	"end it?", 0

VxD_DATA_ENDS

	END
