PAGE 58,132
;******************************************************************************
TITLE deblink.asm - communication link between Win386 and Deb386
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	deblink.asm - communication link between Win386 and Deb386
;
;   Version:	1.00
;
;   Date:	16-Aug-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   16-Aug-1988 RAP original
;
;==============================================================================

	.386p

;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************

	INCLUDE VMMSys.Inc
	INCLUDE Debug.Inc
	INCLUDE DebugSys.Inc

IFDEF DEBUG	; THIS ENTIRE FILE IS DEBUGGING ONLY CODE


VMM_CODE_SEG
EXTRN	Trace_Init:NEAR
EXTRN	Deb_Query:NEAR
EXTRN	DEBUG_ValidateLinear:NEAR
EXTRN	DEBUG_PhysToLinear:NEAR
EXTRN	Debug_Get_DL_Addr:NEAR
VMM_CODE_ENDS


VMM_ICODE_SEG

;******************************************************************************
;
;   Query_Init
;
;   DESCRIPTION:
;	Sets up protected mode int for Deb386 to initiate requests
;
;   ENTRY:
;	Nothing
;
;   EXIT:
;	Nothing
;
;   USES:
;	Nothing
;
;==============================================================================

BeginProc Query_Init, PUBLIC

	CallRet Trace_Init		; init trace stuff!

EndProc Query_Init

VMM_ICODE_ENDS


VMM_CODE_SEG

;******************************************************************************
;
;   Deb_Server
;
;   DESCRIPTION:    Service handler for debug requests
;
;   ENTRY:
;	Client_EAX = service function request
;			service 0 - query for installation, returns 0F386h
;			service 1 - processes command string
;			service 2 - convert physical address to linear
;			service 3 - check linear address validity
;			service 4 - map VM's low memory
;			service 5 - unmap VM's low memory
;			service 6 - get dyna-link procedure address
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Deb_Server, PUBLIC

	mov	eax, [ebp.Client_EAX]
	cmp	ax, Max_Win386_Services
	ja	short DS_Error

	shl	eax, 2
	jmp	cs:[eax+services]

services	label dword
	dd	OFFSET32 DS_Init
	.errnz	Win386_Alive
	dd	OFFSET32 Deb_Query
	.errnz	Win386_Query - 1
	dd	OFFSET32 DS_AdrCvt
	.errnz	Win386_PhysToLinr - 2
	dd	OFFSET32 DS_AdrChk
	.errnz	Win386_AddrValid - 3
	dd	OFFSET32 DS_Map
	.errnz	Win386_MapVM - 4
	dd	OFFSET32 DS_Unmap
	.errnz	Win386_UnmapVM - 5
	dd	OFFSET32 Debug_Get_DL_Addr
	.errnz	Win386_GetDLAddr - 6

DS_AdrChk:
	mov	esi, [ebp.Client_ESI]	; get Client's parameters
	movzx	ecx, [ebp.Client_CX]
	call	DEBUG_ValidateLinear
	jnc	short DS_Adr_Okay
DS_Adr_Failed:
	xor	ax, ax			; update Client's result reg with FALSE
	jmp	short DS_Exit_with_AX

DS_AdrCvt:
	mov	esi, [ebp.Client_ESI]	; get Client's parameters
	movzx	ecx, [ebp.Client_CX]
	call	DEBUG_PhysToLinear
	jc	short DS_Adr_Failed
	mov	[ebp.Client_ESI], eax	; update Client reg with linear adr
DS_Adr_Okay:
	mov	ax, 1			; update Client's result reg with True
	jmp	short DS_Exit_with_AX

DS_Map:
%OUT add map low memory call
	jmp	short DS_Exit

DS_Unmap:
%OUT add unmap low memory call
	jmp	short DS_Exit

DS_Error:
	Debug_Out "Bad service request in Deb_Query [eax = #eax]"
	jmp	short DS_Exit

DS_Init:
	mov	ax, 0F386h

DS_Exit_with_AX:
	mov	[ebp.Client_AX], ax	; update Client's result reg with AX

DS_Exit:
	ret

EndProc Deb_Server


VMM_CODE_ENDS

ENDIF

	END
