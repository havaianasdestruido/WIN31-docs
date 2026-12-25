;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989
;
;   Title:	windebug.inc -
;
;   Version:	1.00
;
;   Date:	14-Apr-1989
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   14-Apr-1989 RAP
;
;==============================================================================

WinDebugBuf STRUC
Pid		dd  ?
Tid		dd  ?
Cmd		dd  ?
Value		dd  ?
AddrOff 	dd  ?
AddrSeg 	dw  ?
Buffer		dd  ?
Len		dd  ?
Index		dd  ?
MTE		dd  ?
Client_EAX	dd  ?
Client_EBX	dd  ?
Client_ECX	dd  ?
Client_EDX	dd  ?
Client_ESI	dd  ?
Client_EDI	dd  ?
Client_EBP	dd  ?
Client_ESP	dd  ?
Client_EIP	dd  ?
Client_EFlags	dd  ?
Client_CS	dw  ?
Client_CSAcc	db  ?
Client_CSAtr	db  ?
Client_CSBase	dd  ?
Client_CSLim	dd  ?
Client_DS	dw  ?
Client_DSAcc	db  ?
Client_DSAtr	db  ?
Client_DSBase	dd  ?
Client_DSLim	dd  ?
Client_ES	dw  ?
Client_ESAcc	db  ?
Client_ESAtr	db  ?
Client_ESBase	dd  ?
Client_ESLim	dd  ?
Client_FS	dw  ?
Client_FSAcc	db  ?
Client_FSAtr	db  ?
Client_FSBase	dd  ?
Client_FSLim	dd  ?
Client_GS	dw  ?
Client_GSAcc	db  ?
Client_GSAtr	db  ?
Client_GSBase	dd  ?
Client_GSLim	dd  ?
Client_SS	dw  ?
Client_SSAcc	db  ?
Client_SSAtr	db  ?
Client_SSBase	dd  ?
Client_SSLim	dd  ?
WinDebugBuf ENDS

Addr	equ fword ptr AddrOff


; WinDebug commands:
DBG_C_Null	    equ 0
DBG_C_ReadMem	    equ 1
DBG_C_ReadReg	    equ 3	    ; unsupported
DBG_C_WriteMem	    equ 4
DBG_C_WriteReg	    equ 6	    ; unsupported
DBG_C_Go	    equ 7
DBG_C_Term	    equ 8	    ; Reserved for Codeview
DBG_C_SStep	    equ 9
DBG_C_Stop	    equ 10
DBG_C_NumToAddr     equ 13
DBG_C_GetLibName    equ 16
DBG_C_Connect	    equ 21
DBG_C_Disconnect    equ 28

; Windows specific
DBG_C_GetInfo	    equ 100
DBG_C_SendChar	    equ 101
DBG_C_HandleToAdr   equ 102
DBG_C_GetStopEntry  equ 103
DBG_C_KillTask	    equ 104
DBG_C_NP_WriteMem   equ 105     ; non-persistant write mem similar to
				; DBG_C_WriteMem, but writes aren't cached
				; so if a segment is discarded, then the
				; write is gone!
DBG_C_RegisterCallBack equ 106	; Register a callback address to be
				; called when certain events occur
				; in Windows.

DBG_N_SwitchIn	equ	0Eh	; A task is being switched in
DBG_N_SwitchOut	equ	0Dh	; A task is being switched out
				; DS task handle

DBG_N_LoadSeg	equ	50h	; A segment has been loaded
				; SI type:  0 - code selector
				;	    1 - data selector
				; BX segment #
				; CX actual selector
				; DX data instance
				; ES:DI pointer to module name

DBG_N_FreeSeg	equ	52h	; A segment is about to be freed
				; BX segment value



DBG_C_NoPurge       equ 107     ; Make a code segment non-discardable
DBG_C_Purge         equ 108     ; Make a code segment discardable

DBG_SC_DumpGblHeap  equ 1
DBG_SC_DumpLocHeap  equ 2
DBG_SC_DumpModList  equ 5
DBG_SC_DumpQuit     equ -1

DBG_SC_GlobalHandle equ 0
DBG_SC_LocalHandle  equ 1


; WinDebug notifcations:
DBG_N_Success	    equ 0
DBG_N_Error	    equ -1
DBG_N_SStep	    equ -3
DBG_N_Breakpoint    equ -4
DBG_N_ProcTerm	    equ -6
DBG_N_Exception     equ -7
DBG_N_LibLoad	    equ -8
DBG_N_AsyncStop     equ -11

; Windows specific
DBG_N_Seg	    equ -100	     ; unused
DBG_N_InfoAvail     equ -101
DBG_N_InfoReq	    equ -102
DBG_N_ModStart	    equ -103
DBG_N_ModUnload     equ -104
