;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1990. All Rights Reserved.        ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; This routine contains the code for a NetBios global stub segment handler.  ;
; All of this code is in a separate segment that is copied down to a global  ;
; memory area. This piece of code also will be a Switcher API aware piece.   ;
;----------------------------------------------------------------------------;

	?win = 0

	?DF = 1
	include cmacros.inc
	.xlist
	include woasegs.inc
	include woaswapi.inc
	include macros.mac
	include njmp.mac
	include woanetb.inc
	.list

	.8086

;----------------------------------------------------------------------------;
; define any public labels or eqautes here.				     ;
;----------------------------------------------------------------------------;

	public	SIZE_NB_GLOBAL_STUBSIZE

;----------------------------------------------------------------------------;

sBegin NetBiosGlobalSeg

	assumes	cs,NetBiosGlobalSeg

;----------------------------------------------------------------------------;
; declare public labels and names.					     ;
;----------------------------------------------------------------------------;
	
;----------------------------------------------------------------------------;
; declare variables defined in other files.				     ;
;----------------------------------------------------------------------------;


;----------------------------------------------------------------------------;
; define data areas that we need in this file.				     ;
;----------------------------------------------------------------------------;

NBSwapiCurApp	dw	0		;current app, none to start with
NBPrevInt2f	dd	?		;address of previous INT 2F handler
NBSwapiCallOutBlock	db SIZE Switch_call_back_Info dup (0)
NBSwapiApiInfo	API_Info_Struc <SIZE API_Info_Struc,API_NETBIOS,3,10,API_SL_API>

;----------------------------------------------------------------------------;
; define data areas that we need in this file.				     ;
;----------------------------------------------------------------------------;

NumPendingAsyncRequests	dw	0	;# of requests which can't be switch out of

lpfnSwitcherCallIn	dd	0	;call in address of the switcher

HCB_List	dw	0		;linked list of low HCB/NCB/Buffers

Prev2Aand5CAddrs label dword
lpfnOldInt2A	dd	?		;old int vector 2Ah.
lpfnOldInt5C	dd	?		;old int vector 5Ch.

	.errnz	Prev2Aand5CAddrs - lpfnOldInt2A
	.errnz	lpfnOldInt5C - lpfnOldInt2A - 4

lpfnPrevNetISR	dd	?		;chain address (INT 5c or Int 2a)

; The ApiMapTbl converts an NCB Command code (0-7F) into a code that
; identifies the particular mapping routine to execute.

GlobalMemMgrCallIn dd	0		;call in address of global memory manager

ApiMapTbl	label	byte
	db	ApiMapUnknown		;00h -
	db	ApiMapUnknown		;01h -
	db	ApiMapUnknown		;02h -
	db	ApiMapUnknown		;03h -
	db	ApiMapUnknown		;04h -
	db	ApiMapUnknown		;05h -
	db	ApiMapUnknown		;06h -
	db	ApiMapUnknown		;07h -
	db	ApiMapUnknown		;08h -
	db	ApiMapUnknown		;09h -
	db	ApiMapUnknown		;0Ah -
	db	ApiMapUnknown		;0Bh -
	db	ApiMapUnknown		;0Ch -
	db	ApiMapUnknown		;0Dh -
	db	ApiMapUnknown		;0Eh -
	db	ApiMapUnknown		;0Fh -
	db	ApiMapNone		;10h - Call
	db	ApiMapNone		;11h - Listen
	db	ApiMapNone		;12h - Hang up
	db	ApiMapUnknown		;13h -
	db	ApiBufferIn		;14h - Send
	db	ApiBufferOut		;15h - Receive
	db	ApiBufferOut		;16h - Receive any
	db	ApiChainSend		;17h - Chain send
	db	ApiMapUnknown		;18h -
	db	ApiMapUnknown		;19h -
	db	ApiMapUnknown		;1Ah -
	db	ApiMapUnknown		;1Bh -
	db	ApiMapUnknown		;1Ch -
	db	ApiMapUnknown		;1Dh -
	db	ApiMapUnknown		;1Eh -
	db	ApiMapUnknown		;1Fh -
	db	ApiBufferIn		;20h - Send datagram
	db	ApiBufferOut		;21h - Receive datagram
	db	ApiBufferIn		;22h - Send broadcast datagram
	db	ApiBufferOut		;23h - Receive broadcast dgram
	db	ApiMapUnknown		;24h -
	db	ApiMapUnknown		;25h -
	db	ApiMapUnknown		;26h -
	db	ApiMapUnknown		;27h -
	db	ApiMapUnknown		;28h -
	db	ApiMapUnknown		;29h -
	db	ApiMapUnknown		;2Ah -
	db	ApiMapUnknown		;2Bh -
	db	ApiMapUnknown		;2Ch -
	db	ApiMapUnknown		;2Dh -
	db	ApiMapUnknown		;2Eh -
	db	ApiMapUnknown		;2Fh -
	db	ApiMapNone		;30h - Add name
	db	ApiMapNone		;31h - Delete name
	db	ApiMapNone		;32h - Reset
	db	ApiMapOut		;33h - Adapter status
	db	ApiMapOut		;34h - Session status
	db	ApiCancel		;35h - Cancel
	db	ApiMapNone		;36h - Add group name
	db	ApiMapUnknown		;37h -
	db	ApiMapUnknown		;38h -
	db	ApiMapUnknown		;39h -
	db	ApiMapUnknown		;3Ah -
	db	ApiMapUnknown		;3Bh -
	db	ApiMapUnknown		;3Ch -
	db	ApiMapUnknown		;3Dh -
	db	ApiMapUnknown		;3Eh -
	db	ApiMapUnknown		;3Fh -
	db	ApiMapUnknown		;40h -
	db	ApiMapUnknown		;41h -
	db	ApiMapUnknown		;42h -
	db	ApiMapUnknown		;43h -
	db	ApiMapUnknown		;44h -
	db	ApiMapUnknown		;45h -
	db	ApiMapUnknown		;46h -
	db	ApiMapUnknown		;47h -
	db	ApiMapUnknown		;48h -
	db	ApiMapUnknown		;49h -
	db	ApiMapUnknown		;4Ah -
	db	ApiMapUnknown		;4Bh -
	db	ApiMapUnknown		;4Ch -
	db	ApiMapUnknown		;4Dh -
	db	ApiMapUnknown		;4Eh -
	db	ApiMapUnknown		;4Fh -
	db	ApiMapUnknown		;50h -
	db	ApiMapUnknown		;51h -
	db	ApiMapUnknown		;52h -
	db	ApiMapUnknown		;53h -
	db	ApiMapUnknown		;54h -
	db	ApiMapUnknown		;55h -
	db	ApiMapUnknown		;56h -
	db	ApiMapUnknown		;57h -
	db	ApiMapUnknown		;58h -
	db	ApiMapUnknown		;59h -
	db	ApiMapUnknown		;5Ah -
	db	ApiMapUnknown		;5Bh -
	db	ApiMapUnknown		;5Ch -
	db	ApiMapUnknown		;5Dh -
	db	ApiMapUnknown		;5Eh -
	db	ApiMapUnknown		;5Fh -
	db	ApiMapUnknown		;60h -
	db	ApiMapUnknown		;61h -
	db	ApiMapUnknown		;62h -
	db	ApiMapUnknown		;63h -
	db	ApiMapUnknown		;64h -
	db	ApiMapUnknown		;65h -
	db	ApiMapUnknown		;66h -
	db	ApiMapUnknown		;67h -
	db	ApiMapUnknown		;68h -
	db	ApiMapUnknown		;69h -
	db	ApiMapUnknown		;6Ah -
	db	ApiMapUnknown		;6Bh -
	db	ApiMapUnknown		;6Ch -
	db	ApiMapUnknown		;6Dh -
	db	ApiMapUnknown		;6Eh -
	db	ApiMapUnknown		;6Fh -
	db	ApiMapNone		;70h - Unlink
	db	ApiMapUnknown		;71h -
	db	ApiMapNone		;72h - Ungerman Bass Register
	db	ApiBufferIn		;73h - Ungerman Bass SendNmc
	db	ApiMapNone		;74h - Ungerman Bass Callniu
	db	ApiMapNone		;75h - Ungerman Bass Calladdr
	db	ApiMapNone		;76h - Ungerman Bass Listenaddr
	db	ApiBufferIn		;77h - Ungerman Bass SendPkt
	db	ApiBufferOut		;78h - Ungerman Bass RcvPkt
	db	ApiBufferIn		;79h - Ungerman Bass SendAttn
	db	ApiBufferOut		;7Ah - Ungerman Bass RcvAttn
	db	ApiBufferOut		;7Bh - Ungerman Bass Listenniu
	db	ApiBufferOut		;7Ch - Ungerman Bass RcvRaw
	db	ApiBufferIn		;7Dh - Ungerman Bass SendNmc2
	db	ApiMapUnknown		;7Eh -
	db	ApiMapNone		;7Fh - Install check

; The next table maps the (Windows/386 compatible) code from ApiMapTbl
; to the bit flags which control our entry/exit mapping.

EntryExitFlags	label	byte
	db	BUFF_IN+BUFF_OUT	;ApiMapUnknown
	db	0			;ApiMapNone
	db	BUFF_IN 		;ApiMapIn
	db	BUFF_OUT		;ApiMapOut
	db	BUFF_IN+BUFF_OUT	;ApiMapInOut
	db	BUFF_CHAIN		;ApiChainSend
	db	BUFF_CANCEL		;ApiCancel
	db	BUFF_IN 		;ApiBufferIn
	db	BUFF_OUT		;ApiBufferOut
	db	BUFF_IN+BUFF_OUT	;ApiBufferInOut

;----------------------------------------------------------------------------;
; define local constants.						     ;
;----------------------------------------------------------------------------;

; The following equates define the codes that map between a NCB Command code
; and the mapping flags used to process it.  To be compatible with Windows/386,
; these values are all increments of 4 (they use 32 bit offsets).  These
; values should always correspond to the values used by the Windows/386
; NetBIOS mapping!

ApiMapUnknown	EQU	00h
ApiMapNone	EQU	04h
ApiMapIn	EQU	08h
ApiMapOut	EQU	0Ch
ApiMapInOut	EQU	10h
ApiChainSend	EQU	14h
ApiCancel	EQU	18h
ApiBufferIn	EQU	1Ch
ApiBufferOut	EQU	20h
ApiBufferInOut	EQU	24h


; The following equates define the bit flags which identify the actions
; to take on entry and exit of a NetBIOS request.

BUFF_IN 	EQU	01h		;Buffer data to the int handler
BUFF_OUT	EQU	02h		;Buffer data from the int handler
BUFF_CHAIN	EQU	04h		;Special chain send buffering
BUFF_CANCEL	EQU	08h		;Special cancel buffering
BUFF_NOSPACE	EQU	10h		;no space to allocate buffer

REPLACE_MAP_TABLE EQU	1607h		;Int2fh replace net map table service
VNETBIOS_DEV_ID   EQU	14h		;VNETBIOS device ID

;----------------------------------------------------------------------------;
; define the call-in jump table.				             ;
;----------------------------------------------------------------------------;

NBSwapiCallOutTable  label word
	
	dw	NBSwapiCallOut_AppInactive	;AX=0  --- INIT_SWITCHER
	dw	NBSwapiCallOut_QuerySuspend	;AX=1  --- QUERY_SUSPEND
	dw	NBSwapiCallOut_AppInactive	;AX=2  --- SUSPEND_SESSION
	dw	NBSwapiCallOut_ResumeSession	;AX=3  --- RESUME_SESSION
	dw	NBSwapiCallOut_SessionActive	;AX=4  --- SESSION_ACTIVE
	dw	NBSwapiCallOut_AppInactive	;AX=5  --- CREATE_SESSION
	dw	NBSwapiCallOut_AppInactive	;AX=6  --- DESTROY_SESSION
	dw	NBSwapiCallOut_SwitcherExit	;AX=7  --- SWITCHER_EXIT

SWAPI_MAX_CALL_OUT equ 7			;highest call number

;----------------------------------------------------------------------------;
; InitNetBiosHandler							     ;
;									     ;
; DESCRIPTION:								     ;
;     This routine initializes the switcher's netbios handler. Here we have  ;
;     decide whether NetBios is atall installed or not and if it is, then    ;
;     hook appropriate interrupt handlers.				     ;
;									     ;
; ENTRY:								     ;
;    None.								     ;
; EXIT:									     ;
;    None.								     ;
; USES:									     ;
;    None:								     ;
;----------------------------------------------------------------------------;

	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing

cProc	InitNetBiosHandler,<NEAR,PUBLIC,PASCAL>,<ds>

cBegin

	smov	ds,cs			;get our segment
	assumes	ds,NetBiosGlobalSeg

; The network installation check has already been passed, hook the network
; interrupts now.

	mov	ax,352Ah		;get/store old Int 2Ah vector
	int	21h
	assumes	es,NOTHING

; save the original INT 2AH vector.

	mov	word ptr lpfnOldInt2A,bx
	mov	word ptr [lpfnOldInt2A+2],es

	mov	ax,355Ch		;get/store old Int 5Ch vector
	int	21h

; save the original INT 5CH vector.

	mov	word ptr lpfnOldInt5C,bx
	mov	word ptr [lpfnOldInt5C+2],es

; now we need to set out own hooks.

	mov	ax,252Ah		;set new Int 2Ah handler
	mov	dx,NetBiosGlobalSegOFFSET Int2AISR	
	int	21h

	mov	ax,255Ch		;set new Int 5Ch handler
	mov	dx,NetBiosGlobalSegOFFSET Int5CISR
	int	21h

; See if anybody wants to provide a different NetBIOS mapping table

	xor	cx,cx			;subf'n zero
	mov	es,cx			;preset address to copy to NULL
	mov	di,cx
	mov	ax,REPLACE_MAP_TABLE

; Switcher net extender API call to substitute alternate NETBIOS mapping table

	mov	bx,VNETBIOS_DEV_ID	;VNETBIOS device ID
	int	2Fh

; ES:DI contains address of alternate mapping table or NULL

	mov	cx,es			;Q: valid table pointer ?
	jcxz	inm70			;N: NULL...keep current table

;Y: copy table pointed to by es:di to table area (simple replace)

	mov	ax,ds			;string move source (int 2F provided) table
	mov	es,ax			;in ds:si, and destination ApiMapTbl in the
	mov	ds,cx			;data segment now in es:di
	mov	si,di
	mov	di,offset ApiMapTbl	;ptr to table
	mov	cx,64			;copy over 128 byte table
	cld
	rep	movsw
	mov	ds,ax			;recall data segment

inm70:
	clc

cEnd
;----------------------------------------------------------------------------;
; Int2AISR								     ;
;									     ;
; DESCRIPTION:							             ;
;     This traps the INT 2AH vector and looks for asynchronous NetBios calls.;
;     If it finds one, it jumps off to the INT 5CH handler.		     ;
;									     ;
;----------------------------------------------------------------------------;

	assumes	ds,NOTHING
	assumes	es,NOTHING
	assumes	ss,NOTHING

Int2AISR proc far

	cld				;cya...
	cmp	ah,1			;we only need to map the Int 2Ah
	jz	@f			;  ah = 1 & 4 services--if it's
	cmp	ah,4			;  not one of those, just pass it
	jz	@f			;  on down the chain...
	jmp	[lpfnOldInt2A]		;chain on.
@@:
	push	bx			;save caller's bx
	mov	bx,0			;indicate we came from int 2A handler
	jmp	short DoNetRqst 	;int 2Ah/5Ch common code

Int2AISR endp
;----------------------------------------------------------------------------;
; Int5CISR:							             ;
;								             ;
; Traps Int 5C calls. This code special cases asynchronous NetBios calls. For;
; these calls it creates a HCB in global memory and then makes the call on   ;
; the HCB.								     ;
;----------------------------------------------------------------------------;

	assumes	ds,NOTHING
	assumes	es,NOTHING
	assumes	ss,NOTHING

Int5CISR  proc	far

	cld				;cya...
	push	bx			;save caller's bx
	mov	bx,4			;indicate we came from int 5C

; The following is some common code bot for 2A and 5C interrupt processing.

DoNetRqst	label	far		;start of int 2Ah/5Ch common code

	pushem	ax,ds			;save
	push	cs			;move the address of the
	pop	ds			;  proper real mode interrupt
	assumes	ds,NetBiosGlobalSeg	;  handler (2A or 5C) to global var

; get the address of the previous handler of the interrupt. BX is either 0 or
; 4 at this point and that is an index into two set of DWORD far pointers.

	mov	ax,wptr Prev2Aand5CAddrs[bx]
	mov	wptr lpfnPrevNetISR,ax
	mov	ax,wptr Prev2Aand5CAddrs[bx+2]
	mov	wptr [lpfnPrevNetISR+2],ax

	popem	ax,ds			;restore caller's environment
	assumes	ds,NOTHING
	pop	bx			;restore

; now create a save all the registers on the stack and create equates for 
; accessing the users registers from the stack.

	push	bp   			;will serve as index into stack
	mov	bp,sp			; bp ---> [bp]
	pushem	ax,bx,cx,dx,si,di,ds,es ;save all registers on stack

; now stack looks like:  bp--->[bp][ax][bx][cx][dx][si][di][ds][es]
; to access use [bp-n],  n:     0   -2  -4  -6  -8 -10 -12 -14 -16
; create the equates now.

	I5C_USER_BP	equ	0
	I5C_USER_AX	equ	-2
	I5C_USER_BX	equ	-4
	I5C_USER_CX	equ	-6
	I5C_USER_DX	equ	-8
	I5C_USER_SI	equ	-10
	I5C_USER_DI	equ	-12
	I5C_USER_DS	equ	-14
	I5C_USER_ES	equ	-16

	smov	ds,cs			;load our data segment
	assumes	ds,NetBiosGlobalSeg

; If this is a cancel request, find the target NCB in the low heap. We will 
; simply update the NCB to cancell the HCB in global memory.

	test	al,BUFF_CANCEL		;cancel request?
	jz	i5c_not_cancel

	mov	di,HCB_Header_Size	;ES:DI -> low heap Cancel NCB

	cli				;don't want list changing while looking
	call	FindTargetNCB		;BX:DX = SEG:OFF of target NCB
	sti	       
	jc	@f

; point cancel NCB to point to low heap target NCB

	mov	es:[di.NCB_Buffer_Off],dx
	mov	es:[di.NCB_Buffer_Seg],bx
@@:

i5c_not_cancel:

; check to see if this is an asynchronous request or not. If it is not, 
; we need to do no more.

	test	byte ptr es:[bx.NCB_Command],NB_NoWait
	njz	i5c_ChainDownStream

; if either the NCB or any of the buffers are in Local memory, we will have
; to trap the call, else we will chain it on.

	call	IsLocalNetBiosCall	;is it a local netbios call
	jc	i5c_ChainDownStream	;no, it is totally global, chain on

; it is an asynchronous request. Allocate global memory for a copy of the
; HCB and any extra buffers that we need.

	xor	dx,dx
	mov	cx,HCB_SIZE		;DX:CX = # bytes low heap required

	call	GetEntryExitFlags	;AX=Entry flags / ES:BX -> PM NCB

	test	al,BUFF_IN+BUFF_OUT+BUFF_CHAIN ;need to allocate a low buffer?
	jz	i5c_conv_to_para	     	;no.

	add	cx,es:[bx.NCB_Length]	;if so, add in it's length
	adc	dx,0
	add	cx,1fh			;allow space to align buffer
	adc	dx,0			;  on a paragraph boundry
	and	cx,not 0fh

	test	al,BUFF_CHAIN		;a 2nd weird-o buffer?
	jz	i5c_conv_to_para

	add	cx,word ptr es:[bx.NCB_CallName]    ;yes, add in it's len also
	adc	dx,0
	add	cx,1fh			;allow space to align buffer
	adc	dx,0			;  on a paragraph boundry
	and	cx,not 0fh

i5c_conv_to_para:

; Convert the size in DX:CX to paragraphs in CX. If the result does not fit 
; in CX we will fail.

	push	ax			;save

REPT	4				;divide by 16
   	shr	dx,1			;get next hight bit
	rcr	cx,1			;accumulate in CX, drive low bit off
ENDM
	cmp	dx,0			;result too big ?
	jnz	i5c_alloc_fails		;yes.
	pop	ax			;restore

i5c_alloc:

	push	ax			;save entry/exit flags
	cli				;treat allocate as critical section
	call	AllocateLowBlock	;allocate conventional memory for
	jnc	i5c_alloc_ok		;  HCB/NCB and maybe buffer

i5c_alloc_fails:

; the allocation has failed. If we had tried to allocate only an HCB, there
; is nothing much that we can do about this. If we let the call go through
; on the original NCB, we will never allow a switch as we can't keep track
; of when the call will complete. In this case we will fail the call with
; an error code which would imply that the network handler has run out of
; resources. If the above call failed because we could not allocate data
; buffers, we will retry the allocation only with an HCB and not switch 
; out till such an HCB request has been completed.

	pop	ax			;get back entry exit flags.
	push	ax			;save it back
	test	al,BUFF_IN+BUFF_OUT+BUFF_CHAIN ;tried to allocate a low buffer?
;	jz	i5c_fail_the_call	;no, fail this call.

; try to do the allocation just for the HCB.

	mov	cx,(HCB_SIZE + 15)/16	;size in bytes for HCB (para allign).
	call	AllocateLowBlock	;allocate conventional memory for
	jc	i5c_fail_the_call	;too low on space, fail the call
	mov	es,ax			;load the segment address
	pop	ax			;get back the entry exit flags.
	or	ax,BUFF_NOSPACE		;no space for data buffers in global mem
	push	ax			;save flags.
	mov	ax,es			;get back allocated segment
	jmp	short i5c_create_HCB	;create the HCB now.

i5c_fail_the_call:

	pop	ax			;throw away entry/exit flags
	popem	ax,bx,cx,dx,si,di,ds,es ;restore 
	pop	bp			;restore frame pointer
	assumes	ds,nothing

; set the error code to mean out of resources.

	mov	ax,RC_Resources		;return code
	mov	es:[bx.NCB_RetCode],al	;set return code in NCB too.
	mov	es:[bx.NCB_Cmd_Cplt],al	;set comand complete code also.
	iret				;return to app.

i5c_ChainDownStream:

	assumes	ds,NetBiosGlobalSeg
	popem	ax,bx,cx,dx,si,di,ds,es ;restore 
	pop	bp			;restore frame pointer
	assumes	ds,nothing
	jmp	[lpfnPrevNetIsr]	;chain on

i5c_alloc_ok:

	assumes	ds,NetBiosGlobalSeg

; Copy the PM NCB to the low heap and add our extra HCB fields

	mov	es,ax

i5c_create_HCB:

	xor	di,di			;es:di -> low heap block

	cld
	stosw				;HCB_Handle
	mov	ax,bx			;entry time BX
	stosw				;HCB_USR_NCB_Off
	mov	ax,[bp].I5C_USER_ES	;get entry time ES
	stosw				;HCB_USR_NCB_Seg
	mov	ax,HCB_List
	stosw				;HCB_Next
	xor	ax,ax
	stosw				;HCB_Flags = 0
	mov	ax,NBSwapiCurApp	;get the ID of the AP
	stosw				;identifies whose request it is
	mov	HCB_List,es		;link HCB to head of list
	sti		

; now copy the actual NCB

	push	ds
	mov	ds,[bp].I5C_USER_ES
	assume	ds:NOTHING
	errnz	<size NCB_Struc and 1>	;if odd # bytes, can't just movsw
	mov	si,bx			;ES:DI->low NCB, DS:SI->PM NCB
	mov	cx,size NCB_Struc / 2
	rep	movsw
	pop	ds
	assumes	ds,NetBiosGlobalSeg

; update the Post Address in the Low NCB.

	mov	di,HCB_Header_Size	;ES:DI -> low NCB.

; the address of the stub code that will handle the POST is AX:0. Save this
; in the HCB.

	mov	wptr es:[di.NCB_Post_Off],NetBiosGlobalSegOFFSET NetBiosStubCode
	mov	wptr es:[di.NCB_Post_Seg],cs
	or	byte ptr es:[di.HCB_FLAGS],HCB_ISSUED

; Update the interrupt handler's registers to point to the low NCB

	mov	dx,es			;points to the Low HCB
	mov	bx,HCB_Header_Size	;points to the NCB part of the HCB
	pop	ax			;refresh entry flags

; if we have allocated only a HCB when we needed data buffers too, set a flag
; to indicate this.

	test	al,BUFF_NOSPACE		;did we run out of buffer space ?
	jz	i5c_see_about_buffers	;no.

; set a flag in the HCB to say that we should not try to deal with buffers
; when this one is posted and also increment a count of number of asynchronous
; request that are active and will not let us switch out.

	or	byte ptr es:[di.HCB_FLAGS],HCB_NOSPACE
	inc	[NumPendingAsyncRequests]
	jmp	short i5c_patch_users_ESBX	

i5c_see_about_buffers:

	pushem	bx,dx			;DX:BX -> HCB, save it

; If necessary, update NCB buffer pointer(s) and copy buffer(s) to low heap

	test	al,BUFF_IN+BUFF_OUT+BUFF_CHAIN	;a buffer to point to?
	jz	i5c_no_buf_in

	add	bx,size NCB_Struc + 0fh ;get address of buffer, rounded up
	adc	dx,0			;  to the next higher paragraph
	and	bx,not 0fh

	push	ds
	mov	ds,[bp].I5C_USER_ES
	mov	si,[bp].I5C_USER_BX	;DS:SI -> users NCB
	assume	ds:NOTHING

	mov	di,HCB_Header_Size	;ES:DI -> low NCB
	mov	es:[di.NCB_Buffer_Off],bx
	mov	es:[di.NCB_Buffer_Seg],dx

	test	al,BUFF_IN+BUFF_CHAIN	;actually need to copy buffer?
	jz	i5c_buf_in_done

	mov	cx,ds:[si.NCB_Length]			;CX = buffer len
	lds	si,dword ptr ds:[si.NCB_Buffer_Off]	;DS:SI -> buffer

	push	ax
	xor	ax,ax
	call	CopyBuffer		;copies DS:SI to lma BX:DX len CX
	pop	ax

	test	al,BUFF_CHAIN
	jz	i5c_buf_in_done

	add	bx,es:[di.NCB_Length]	;BX:DX = lma of 2nd low heap buffer
	adc	dx,0
	add	bx,0fh
	adc	dx,0
	and	bx,not 0fh

	mov	word ptr es:[di.NCB_CallName+2],bx	;2nd buffer loc stored
	mov	word ptr es:[di.NCB_CallName+4],dx	;  at callname + 2

	mov	ds,[bp].I5C_USER_ES
	mov	si,[bp].I5C_USER_BX	;DS:SI -> PM NCB

	mov	cx,word ptr ds:[si.NCB_CallName]	;CX = buffer len
	lds	si,dword ptr ds:[si.NCB_CallName+2]	;DS:SI -> buffer

	xor	ax,ax
	call	CopyBuffer		;copies DS:SI to BX:DX len CX

i5c_buf_in_done:

	pop	ds
	assumes ds,NetBiosGlobalSeg

i5c_no_buf_in:

	popem	bx,dx			;restore pointer to HCB

i5c_patch_users_ESBX:

	mov	[bp].I5C_USER_ES,dx	;point int handler's ES:BX to low NCB
	mov	[bp].I5C_USER_BX,bx

; now restore the saved register frame.

	popem	ax,bx,cx,dx,si,di,ds,es ;restore 
	pop	bp			;restore frame pointer
	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing

; Invoke the appropriate real mode interrupt handler (2Ah or 5Ch),
; reestablish our stack frame with the handler's returned registers,
; and then back to protected mode

	pushf				;call-iret protocol
	cli
	call	[lpfnPrevNetISR]	;call down stream
        cli
	push	bp			;save frame pointer
	mov	bp,sp			;build stack frame with users regs
        pushem	ax,bx,cx,dx,si,di,ds,es

; at this point restore the ES:BX on the stack frame to the value that was
; at call in time.

	mov	ax,es:[bx.HCB_USR_NCB_Seg]
	mov	[bp].I5C_USER_ES,ax	;point int handler's ES:BX to low NCB
	mov	ax,es:[bx.HCB_USR_NCB_Off]
	mov	[bp].I5C_USER_BX,ax

	mov	ax,es:[bx.HCB_Handle]	;recover selector to current NCB/buff

	smov	ds,cs			;get back our data segment
	assumes	ds,NetBiosGlobalSeg

; With some network drivers, and some NoWait commands, the operation may
; get 'posted' even before the driver IRETs from the issue call.  If this
; has happened, the HCB_POSTED flag will be set.  In this case, the caller's
; NCB and (possibly) buffer has already been updated, so we just discard
; the low heap block and exit.	If the operation hasn't been posted already,
; we copy back the updated NCB info, and maybe a buffer.  Note that interrupts
; are disabled, so we don't get 'posted' half way through this operation--
; that would be bad.

	mov	es,ax
	mov	di,HCB_Header_Size	;es:di -> low heap NCB

	test	byte ptr es:[di.HCB_Flags],HCB_POSTED	;already posted?
	jnz	i5c_release				;  yes, just discard

	and	byte ptr es:[di.HCB_Flags],not HCB_ISSUED   ;so post rtn knows

	push	ax			;save handle for later
	call	UpdateNCB		;update the caller's NCB
	call	GetEntryExitFlags	;AX=Exit Flags / ES:BX->PM NCB

; check to see if buffers have to be copied.

	test	es:[bx.NCB_Command],NB_NoWait	;don't copy buff now if NoWait
	jnz	i5c_no_buf_out

; if the request was one where we could allocate only a HCB when we needed
; to allocate buffers too, we must not try to copy data out and must decrement
; the count of such outstanding request.

	test	byte ptr es:[di.HCB_Flags],HCB_NOSPACE;ran out of space ?
	jz	i5c_see_about_copying_out

; yes it is a special net request.

	dec	[NumPendingAsyncRequests]
	jmp	short i5c_no_buf_out

i5c_see_about_copying_out:

	test	al,BUFF_OUT
	jz	i5c_no_buf_out

	pop	ax			;handle to low block back
	push	ax

	call	CopyBufferOut		;copy low heap buffer to pm app buffer

i5c_no_buf_out:

; If this was a Wait operation (or NoWait that failed), we are finished with
; the low heap block and can release it now.

	pop	ax			;recover handle to low heap block
	test	es:[bx.NCB_Command],NB_NoWait	;if Wait, go release now
	jz	i5c_release

	cmp	es:[bx.NCB_RetCode],RC_Pending
	jz	i5c_done

; Most NetBIOS implementations seem to (correctly) set the RetCode to
; RC_Pending on NoWait requests.  However, it seems that some Novell
; NetBIOS implementations can return RetCode == 00 but Cmd_Cplt ==
; RC_Pending (FFh).  So, if it is a NoWait request, and RetCode isn't
; Pending, also check the Cmd_Cplt code.

	cmp	es:[bx.NCB_Cmd_Cplt],RC_Pending
	jz	i5c_done

i5c_release:

	call	DeLink			;DeLink HCB/NCB/Buffers from lnk list
	call	FreeLowBlock		;free the low heap block

; Finished! (at least for now)	Restore caller's regs/stack and return

i5c_done:

        popem	ax,bx,cx,dx,si,di,ds,es	;restore all registers
	pop	bp			;restore frame pointer

	iret

Int5CISR endp
;----------------------------------------------------------------------------;
; IsLocalNetBiosCall:							     ;
;									     ;
; If either the NCB or any of the buffers are in local memory, this call     ;
; would return with carry clear. If the NCB and all buffers are in global mem;
; it would return with carry set.					     ;
;									     ;
; ENTRY:								     ;
;	DS = NetBiosGlobalSeg							     ;
;       BP = points to stack frame built of caller's registers		     ;
;----------------------------------------------------------------------------;
IsLocalNetBiosCall proc near

	assumes	ds,NetBiosGlobalSeg

	pushem	ax,bx,cx,di,es		;save
	call	GetEntryExitFlags	;returns with flags in AX, NCB in ES:BX

; check to see if the NCB is in local memory or not.

	mov	di,bx			;ES:DI points to NCB buffer
	mov	cx,SIZE	NCB_Struc	;size of buffer
	push	ax			;save flags
	call	NBTestMemoryRegion	;find out it is local or not
	or	ax,ax			;if totaly global then AX = 0
	pop	ax			;restore the flags
	jnz	ILNBC_Local		;it is a local call

; if no buffers are specified we are done

	test	al,BUFF_IN+BUFF_OUT+BUFF_CHAIN ;any buffers ?
	jz	ILNBC_Global		;no, it is a global call.

; check to see if the first buffer is in global memory or not

	pushem	es,bx			;save
	mov	cx,es:[bx.NCB_Length]	;get the length
	mov	di,es:[bx.NCB_Buffer_Off];get the offset
	mov	es,es:[bx.NCB_Buffer_Seg];es:di -> buffer
	push	ax			;save flags
	call	NBTestMemoryRegion	;find out it is local or not
	or	ax,ax			;if totaly global then AX = 0
	pop	ax			;restore the flags
	popem	es,bx			;restore
	jnz	ILNBC_Local		;it is a local call

; check to see if there is a second buffer or not.

	test	al,BUFF_CHAIN		;is there another ?
	jz	ILNBC_Global		;no, it is a global call.

; find out whether the second buffer is global or not.
	
	mov	cx,wptr es:[bx.NCB_CallName]	;get the length
	mov	di,wptr es:[bx.NCB_CallName.2];get the offset
	mov	es,wptr es:[bx.NCB_CallName.4];es:di -> buffer
	call	NBTestMemoryRegion	;find out it is local or not
	or	ax,ax			;is it global ?
	jnz	ILNBC_Local		;it is a local call

; the call is global.

ILNBC_Global:

	stc				;global call
	jmp	short ILNBC_Ret		;done.

ILNBC_Local:

	clc				;local call

ILNBC_Ret:

	popem	ax,bx,cx,di,es		;restore
	ret

IsLocalNetBiosCall endp
;----------------------------------------------------------------------------;
; DoDelayedNetPosting:							     ;
;									     ;
;   This function is called from the global NetBios stub, once it receives   ;
;   a SESSION_ACTIVE call out from the switcher. It traverses the list of    ;
;   NetBios requests looking for the once that are for the current app &     ;
;   'post's the application if the post has already been received by the     ;
;   global stub.							     ;
;									     ;
;   Input: none								     ;
;   Output: none							     ;
;   Errors: none							     ;
;   Uses: none								     ;
;----------------------------------------------------------------------------;

	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing

DoDelayedNetPosting proc near

	pushem	ax,bx,di,ds,es		;save
	smov	ds,cs			;get our data segment
	assumes	ds,NetBiosGlobalSeg

	pushf
	cli				;protect access to linked list

	mov	cx,HCB_List
	mov	di,HCB_Header_Size	;offset of NCB in low heap block

DDNP_Next:

	jcxz	DDNP_Done		;end of the list has been reached
	mov	es,cx			;ES:DI points to current NCB
	mov	cx,es:[di.HCB_Next]	;CX has segment of next NCB

; is this NCB for the current app ?

	mov	ax,es:[di.HCB_AppId]	;get ID in NCB
	cmp	ax,NBSwapiCurApp	;for current app ?
	jnz	DDNP_Next		;no, skip it.

; has the actual post come from the network and was delayed by the stub ?

	test	byte ptr es:[di.HCB_Flags],HCB_DELAY  ;Has this one completed?
	jz	DDNP_Next		;no, skip it

; we have one HCB for the current app which has been delayed, post it now.

	mov	ax,es:[di.HCB_Handle]	;selector to low heap block
	sti
	call	NetBiosPostRoutine	;post the NCB finally
	cli

; *** modification warning ***
; note: block has just been de-linked from list, so we MUST
; get the pointer to the next block before NetBiosPostRoutine
; is called (which calls DeLink)!

	jmp	short DDNP_Next		;continue traversing the list

DDNP_Done:

	npopf				;restore the interrupt state
	popem	ax,bx,di,ds,es		;restore
	ret

DoDelayedNetPosting endp
;----------------------------------------------------------------------------;
; NetBiosPostRoutine							     ;
;									     ;
; 	This routine handles the POST calls back to the actual POST routine  ;
;       in the application.						     ;
;									     ;
;   Input:  ax --> selector to low heap block				     ;
;   Output:								     ;
;   Errors:								     ;
;   Uses: ax,bx,es							     ;
;----------------------------------------------------------------------------;

	assumes	ds, nothing
	assumes es, nothing
	assumes ss, nothing

cProc	NetBiosPostRoutine,<NEAR,PUBLIC,PASCAL>

cBegin

	push	ds			;save
	smov	ds,cs			;get our own data segment
	assumes	ds,NetBiosGlobalSeg
	
; Update the user's copy of the NCB and copy buffer if required

	push	ax			;handle (segment) of low heap block
	call	UpdateNCB		;always update the caller's NCB
	mov	es,ax
	mov	bx,HCB_Header_Size	;ES:BX -> low heap NCB

; if this is post for a request for which we had ran out of space for data
; buffers, we need to decrement a count of such outstanding requests and 
; not think of xfering any buffer.

	test	byte ptr es:[bx.HCB_Flags],HCB_NOSPACE;ran out of space ?
	les	bx,dword ptr es:[bx.HCB_USR_NCB_Off] ;ES:BX -> User's NCB
	jz	postsub_see_about_posting_data

; yes it is a special net request.

	dec	[NumPendingAsyncRequests]
	jmp	short postsub_no_buf

postsub_see_about_posting_data:

	call	GetExitFlags2		;AX=Exit Flags
	test	al,BUFF_OUT
	jz	postsub_no_buf


	pop	ax			;handle to low block back
	push	ax			;save again
	call	CopyBufferOut		;copy low heap buffer to app's buffer

postsub_no_buf:

; Release the low heap space, unless the HCB_ISSUED flag is set (meaning
; that the net driver called us before returning from the initial Int 5Ch).
; In that case, the low heap block will be released by the Int 5Ch mapper.

	pop	ax			;recover handle to low heap block
	push	es
	mov	es,ax
	mov	di,HCB_Header_Size
	or	byte ptr es:[di.HCB_Flags],HCB_POSTED	;mark as posted
	test	byte ptr es:[di.HCB_Flags],HCB_ISSUED	;still in Int 5C code?
	pop	es
	jnz	postsub_no_release			;  yes, don't release

	call	DeLink			;DeLink HCB/NCB/Buffers from lnk list
	call	FreeLowBlock		;free the low heap block

postsub_no_release:

; Invoke the user's post routine, if there is one - AL=retcode, ES:BX->NCB

	mov	ax,es:[bx.NCB_Post_Off] ;did user specify a post routine?
	or	ax,es:[bx.NCB_Post_Seg]
	jz	postsub_done

	push	ds			;save

	pushf				;build iret frame for user's
	push	cs			; routine to return to us
	mov	ax,NetBiosGlobalSegOFFSET postsub_ret
	push	ax			;we want to return here

	mov	al,es:[bx.NCB_RetCode]	;pass ret code in al
	push	es:[bx.NCB_Post_Seg]	;invoke the user's post routine
	push	es:[bx.NCB_Post_Off]	;save post address on stack

	retf				;invoke the POST routine in user

; app's post routine returns here when finished

postsub_ret:

	pop	ds			;make sure our data seg is addressable

postsub_done:

	pop	ds			;restore entry time DS
	assumes	ds,nothing

cEnd
;----------------------------------------------------------------------------;
; CopyBufferOut:							     ;
; 									     ;
; This routine copies a buffer from the low heap block up to the app's       ;
; buffer area.								     ;
;									     ;
;   Input:  AX	  =  Segment to low heap block				     ;
;	    ES:BX -> App's NCB						     ;
;   Output: none							     ;
;   Errors: none							     ;
;   Uses:   none							     ;
;----------------------------------------------------------------------------;

	assumes	ds, NetBiosGlobalSeg
	assumes	es, nothing

CopyBufferOut	proc	near

	pushem	ax,bx,cx,dx,si,di,ds,es	;save all registers

; is there a valid buffer ?

	mov     cx,es:[bx.NCB_Buffer_Seg]
	or      cx,es:[bx.NCB_Buffer_Off]
	jz      CBO_Buffer_Is_Null

	push	ds

	mov	di,bx			;ES:DI -> App's NCB
	mov	dx,ax
	xor	bx,bx			;DX:BX = segment address of low heap block

	lds	si,dword ptr es:[di.NCB_Buffer_Off]	;DS:SI -> PM buffer
	assume	ds:NOTHING

	add	bx,size NCB_Struc + HCB_Header_Size + 0fh
	adc	dx,0
	and	bx,not 0fh		;BX:DX = lma of low heap buffer

	mov	cx,es:[di.NCB_Length]	;CX = buffer length

	mov	al,1
	call	CopyBuffer		;copies from lma BX:DX to DS:SI, len CX

	pop	ds
	assume	ds:DGROUP

CBO_Buffer_Is_Null:
	
	popem	ax,bx,cx,dx,si,di,ds,es	;restore all register
	ret

CopyBufferOut	endp
;----------------------------------------------------------------------------;
; CopyBuffer 								     ;
; 									     ;
; This routine copies a buffer of length CX from DS:SI to the lma in BX:DX   ;
; _or_ from the lma in BX:DX to DS:SI.					     ;
;									     ;
;   Input:  AX	  = direction flag, Z = from DS:SI -> lma,		     ;
;				   NZ = from lma   -> DS:SI		     ;
;	    DX:BX = lma of source or dest				     ;
;	    CX	  = length in bytes					     ;
;	    DS:SI = pointer to source or dest				     ;
;   Output: none							     ;
;   Errors: none							     ;
;   Uses:   none							     ;
;----------------------------------------------------------------------------;

	assumes	ds, nothing
	assumes	es, nothing
	assumes	ss, nothing


CopyBuffer	proc	near

	pushem	cx,si,di,ds,es		;save all registers
	pushf
	cli				;will copy with interrupts turned off
	
	or	ax,ax			;check the direction of xfer
	jnz	@f

	mov	es,dx
	mov	di,bx			;from DS:SI -> BX:DX
	jmp	short cb_copy
@@:
	xchg	si,di			;from AX:DI -> DS:SI, adjust
	smov	es,ds			;ES:DI now has destination
	mov	ds,dx
	mov	si,bx			;DS:SI has the source now

cb_copy:

	cld
	shr	cx,1			;byte count to words, low bit to CY
	rep movsw
	jnc	@f
	movsb				;get any odd byte
@@:
	npopf
	popem	cx,si,di,ds,es		;restore the saved registers
	ret

CopyBuffer	endp
;----------------------------------------------------------------------------;
; DeLink 								     ;
;									     ;
; This routine will unlink a HCB/NCB/Buffer low heap block from the HCB_List ;
; linked list.								     ;
;									     ;
;   Input:  AX = segment of block to unlink				     ;
;   Output: block unlinked						     ;
;   Uses:   none							     ;
;----------------------------------------------------------------------------;

	assumes	ds, NetBiosGlobalSeg
	assumes	es,nothing

DeLink	proc	near

	pushem	bx,cx,es
	mov	bx,HCB_Header_Size
	cmp	ax,HCB_List		;special case likely condition
	jnz	ul_search
	mov	es,ax			;ES:BX -> block to unlink
	mov	cx,es:[bx.HCB_Next]	;block is first in linked list
	mov	HCB_List,cx
	jmp	short ul_done

ul_search:

	mov	es,HCB_List		;ES:BX -> first block in list

ul_loop:

	mov	cx,es:[bx.HCB_Next]	;is this just before the block?
	cmp	ax,cx
	jz	ul_got_it
	mov	es,cx			;  no, try the next one
	jmp	short ul_loop

ul_got_it:

	push	es			;okay, cut the selected block
	mov	es,cx			;  out of the linked list
	mov	cx,es:[bx.HCB_Next]
	pop	es
	mov	es:[bx.HCB_Next],cx

ul_done:

	popem	bx,cx,es
	ret

DeLink	endp
;----------------------------------------------------------------------------;
; FindTargetNCB 							     ;
;									     ;
; This routine searches the low memory heap to locate an NCB pointed to by   ;
; another user PM NCB.							     ;
;									     ;
;   Input:  ES:DI -> Cancel NCB pointing to PM target NCB		     ;
;   Output: BX:DX =  RM SEG:OFF of target NCB in low heap		     ;
;   Error:  CY if target NCB can't be found				     ;
;   Uses:   none							     ;
;----------------------------------------------------------------------------;									     ;

	assumes ds, NetBiosGlobalSeg
	assumes	es, nothing

FindTargetNCB	proc	near

	pushem	ax,cx,di,es

	mov	bx,es:[di.NCB_Buffer_Seg]	;get selector:offset of PM
	mov	dx,es:[di.NCB_Buffer_Off]	;  target NCB to cancel

; Search low heap list looking for copy of target NCB

	mov	cx,HCB_List
	mov	di,HCB_Header_Size	;offset of NCB in low heap block

ft_next:

	jcxz	ft_err
	mov	es,cx			;ES:DI -> first/next HCB/NCB in list
	cmp	bx,es:[di.HCB_USR_NCB_Seg]	;is this the one?
	jnz	ft_not_it
	cmp	dx,es:[di.HCB_USR_NCB_Off]
	jz	ft_got_it

ft_not_it:					;  no, get ptr to next one

	mov	cx,es:[di.HCB_Next]
	jmp	short ft_next

ft_got_it:

; ES:DI now points at the low heap copy of the target NCB, convert to SEG:OFF

	mov	bx,es
	xor	dx,dx
	add	dx,di
	adc	bx,0			;BX:DX = lma of low target NCB
	dec	bx			;return the same slightly unnormalized
	add	dx,10h			;  SEG:OFF that was used initially

	clc				;found it!
	jmp	short ft_done

ft_err: stc				;couldn't find the target ?!

ft_done:

	popem	ax,cx,di,es
	ret

FindTargetNCB	endp
;----------------------------------------------------------------------------;
;   GetEntryExitFlags -- This routine looks up the entry/exit mapping	     ;
;	flags for the current NetBIOS command.				     ;
;									     ;
;   Input:  user regs on stack frame					     ;
;   Output: AX = flags							     ;
;	    ES:BX -> caller's NCB					     ;
;   Errors: none							     ;
;   Uses:								     ;
;----------------------------------------------------------------------------;

	assumes	ds,NetBiosGlobalSeg
	assumes	es,nothing
	assumes	ss,nothing

GetEntryExitFlags  proc near

	mov	es,[bp].I5C_USER_ES	;point ES:BX to pm app's NCB
	mov	bx,[bp].I5C_USER_BX	;  and get command code

GetExitFlags2	label	near

	push	di

	mov	al,es:[bx.NCB_Command]
	and	al,7Fh
	cbw

	mov	di,ax			;map NCB command code to API
	mov	al,ApiMapTbl[di]	;  mapping code via ApiMapTbl

	shr	ax,1
	shr	ax,1			;use map code to select entry/exit
	mov	di,ax			;  flags via EntryExitCode
	mov	al,EntryExitFlags[di]

	pop	di
	ret

GetEntryExitFlags  endp
;----------------------------------------------------------------------------;
;   UpdateNCB -- This routine updates the user's PM NCB copy from the	     ;
;	low heap real mode copy.					     ;
;									     ;
;   Input:  AX = segment pointing to low heap HCB/NCB			     ;
;   Output: User's NCB updated	        				     ;
;   Errors: none							     ;
;   Uses:   none							     ;
;----------------------------------------------------------------------------;

	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing

UpdateNCB	proc	near

	pushem	ax,cx,si,di,ds,es

	mov	ds,ax
	mov	si,HCB_Header_Size	;DS:SI -> low heap NCB

	les	di,dword ptr [si.HCB_USR_NCB_Off]  ;ES:DI -> protect mode NCB

	mov	al,[si.NCB_Command]	;want to check the command code later
	and	al,not NB_NoWait

	cld
	movsw
	movsw				;copy command, retcode, LSN, Num

	add	si,4			;skip the buffer pointer
	add	di,4

	movsw				;move the length

	mov	cx,34 / 2		;len of callname, name, rto, sto (words)

	cmp	al,NB_ChainSend		;funkey chain send command?
	jnz	@f

	add	si,16			;  yes, skip callname
	add	di,16
	sub	cx,16 / 2
@@:
	rep movsw			;move name, rto, sto, maybe callname

	add	si,4			;skip the post address
	add	di,4

	mov	cx,16 / 2		;move the rest
	rep movsw

	popem	ax,cx,si,di,ds,es
	ret

UpdateNCB	endp
;----------------------------------------------------------------------------;
; AllocateLowBlock:						             ;
;									     ;
;   Allocates a block from the global memory maintained by the shell.	     ;
;									     ;
; ENTRY:								     ;
;      CX = Block Size in paragraphs.					     ;
; EXIT:								     	     ;
;      CF = Set if error.						     ;
;      AX = Segment of allocated block and carry rest if successful	     ;
;----------------------------------------------------------------------------;
AllocateLowBlock proc near

	assumes	ds,NetBiosGlobalSeg
	assumes	es,nothing
	assumes	ss,nothing

; if the call in address into the shell is zero, we cannot allocate

	mov	ax,wptr [GlobalMemMgrCallIn]
	or	ax,wptr [GlobalMemMgrCallIn+2]
	jz	ALB_Err			;cannot allocate

; try to do the allocation

	push	bx			;save
	mov	bx,cx			;get para size
	mov	ax,ALLOCATE_GLOBAL_MEMORY
	call	[GlobalMemMgrCallIn]	;do the allocation
	pop	bx			;restore
	jmp	short ALB_Ret		;AX has segment if successful

ALB_Err:

	stc				;call failed

ALB_Ret:

	ret				;done.

AllocateLowBlock endp
;----------------------------------------------------------------------------;
; FreeLowBlock:								     ;
;									     ;
;   Frees a low memory block allocated from the Global Memory Manager.	     ;
;									     ;
; ENTRY:								     ;
;    AX = Segment of the block.						     ;
; EXIT:									     ;
;    status of returned by global memory manager.			     ;
;----------------------------------------------------------------------------;
FreeLowBlock proc near

	assumes	ds,NetBiosGlobalSeg
	assumes	es,nothing
	assumes	ss,nothing
	
; we had already allocated the block, thus there is no need to check for a 
; valid call in address.

	push	ax
	mov	ax,wptr [GlobalMemMgrCallIn.0]
	or	ax,wptr [GlobalMemMgrCallIn.2]
	pop	ax
	jz	@F 

	push	es			;save
	mov	es,ax			;get the segment of block in here
	mov	ax,FREE_GLOBAL_MEMORY	;free call code
	call	[GlobalMemMgrCallIn]	;do the call
	pop	es			;restore
@@:
	ret				;done

FreeLowBlock endp
;-----------------------------------------------------------------------------
; NetBiosStubCode			
;
; This routine handles the NetBios POST calls.				     ;
;									     ;
; ENTRY:								     ;
;    ES:BX	- HCB							     ;
; 									     ;
; EXIT:									     ;
;    All registers preserved but for flags.				     ;
;									     ;
; USES:									     ;
;    Flags								     ;
;									     ;
;----------------------------------------------------------------------------;
NetBiosStubCode proc far


	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing
  
	cli				;just to be sure

; is the app which made the request the current one ?

	push	ax			;save
	mov	ax,[NBSwapiCurApp]	;current app id.
	cmp	ax,es:[bx.HCB_AppId]	;do they match ?
	pop	ax			;restore
	je	NBSC_post_no_delay	;yes, we can post directly

; we can do no posting. The App which made the request has been swapped out
; we simply set a flag in the HCB and return.

	or	byte ptr es:[bx.HCB_Flags],HCB_DELAY
	jmp	short NBSC_post_done

NBSC_post_no_delay:

; we call the main POST routine in NetBiosGlobalSeg

	push	ax			;save
	mov	ax,es:[bx.HCB_Handle]	;segment to low heap block
	call   	NetBiosPostRoutine	;call the main POST routine
	pop	ax			;restore

NBSC_post_done:

        iret

NetBiosStubCode  endp
;----------------------------------------------------------------------------;
; NBSwapiCallOut:							     ;
; 									     ;
; This routine whatches the Swither API call outs and maintains a state that ;
; the NetBiosStubCode depends on.					     ;
;----------------------------------------------------------------------------;

NBSwapiCallOut	 proc far

	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing

	cmp	ax,SWAPI_MAX_CALL_OUT	;in range ?
	ja	NBSCO_Ret		;no. Return.
	push	bx			;save
	mov	bx,ax			;get the entry code
	shl	bx,1			;for indexing into jump table
	add	bx,NetBiosGlobalSegOFFSET NBSwapiCallOutTable
	mov	ax,cs:[bx] 		;get the call address
	pop	bx			;restore
	call	ax			;call the routine

NBSCO_Ret:

	ret

NBSwapiCallOut endp
;----------------------------------------------------------------------------;
; NBSwapiCallOut_QuerySuspend:						     ;
;									     ;
; Traps the query suspend call out from the switcher and if the NBFlags say  ;
; that we cannot switch out, it fails the switch attempt.		     ;
;----------------------------------------------------------------------------;
NBSwapiCallOut_QuerySuspend proc near

	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing


	mov	[NBSwapiCurApp],0	;there is no current app.
	xor	ax,ax			;assume it is OL to switch

; chack to see if we have any request from which we cannot switch out.

	cmp	[NumPendingAsyncRequests],0
	jz	NBSCO_QS_Ret		;ok to switch
	mov	ax,1			;can't allow a switch now.

NBSCO_QS_Ret:

	ret				

NBSwapiCallOut_QuerySuspend endp
;----------------------------------------------------------------------------;
; NBSwapiCallOut_AppInactive:						     ;
;									     ;
; This routine traps the QUERY_SUSPEND, SUSPEND_SESSION and DESTROY_SESSION  ;
; switcher API call outs. In all cases, it simply marks that there is no     ;
; app active.								     ;
;----------------------------------------------------------------------------;
NBSwapiCallOut_AppInactive proc near

	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing

	xor	ax,ax			;will return success
	mov	[NBSwapiCurApp],ax	;there is no active app.

; also zero out the call in address of the switcher

	mov	wptr cs:[lpfnSwitcherCallIn],ax
	mov	wptr cs:[lpfnSwitcherCallIn.2],ax
	ret				

NBSwapiCallOut_AppInactive endp
;----------------------------------------------------------------------------;
; NBSwapiCallOut_ResumeSession:						     ;
;									     ;
; This traps the RESUME_SESSION switcher API call out but does nothing, we   ;
; will actually wait till we get the SESSION_ACTIVE call before we note down ;
; what the current app is.						     ;
;----------------------------------------------------------------------------;
NBSwapiCallOut_ResumeSession proc near

	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing

	xor	ax,ax			;don't want call
	ret

NBSwapiCallOut_ResumeSession endp
;----------------------------------------------------------------------------;
; NBSwapiCallOut_SessionActive:						     ;
;									     ;
; This traps the SESSION_ACTIVE broadcast from the switcher, updates the ID  ;
; of the current app and then calls 'DoDelayedNetPosting' in the swither to  ;
; do any pending POSTing for the now current app.			     ;
;----------------------------------------------------------------------------;
NBSwapiCallOut_SessionActive proc near

	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing

	mov	[NBSwapiCurApp],bx	;save current app's ID

; now call the 'DoDelayedNetPosting' routine in the NetBiosGlobalSeg
	
	call	DoDelayedNetPosting	
	xor	ax,ax			;don't want call to fail
	ret

NBSwapiCallOut_SessionActive endp
;----------------------------------------------------------------------------;
; NBSwapiCallOut_SwitcherExit:						     ;
;									     ;
; This traps the SWITCHER_EXIT call out from the shell and takes doen all    ;
; the netbios hooks.							     ;
;----------------------------------------------------------------------------;
NBSwapiCallOut_SwitcherExit proc near

	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing

	mov	[NBSwapiCurApp],0	;no current app

	pushem	ds,dx			;save

; restore the INT 5CH vector.

	mov	dx,wptr [lpfnOldInt5c]
	mov	ds,wptr [lpfnOldInt5c.2];DS:DX -> original INT 5CH vector
	mov	ax,255ch		;set INT 5cH vector
	int	21h			;original INT 5CH handler restored

; restore the INT 2AH vector.

	mov	dx,wptr [lpfnOldInt2a]
	mov	ds,wptr [lpfnOldInt2a.2];DS:DX -> original INT 2AH vector
	mov	ax,252Ah		;set INT 2aH vector
	int	21h			;original INT 2AH handler restored

; restore the INT 2Fh vector.

	mov	dx,wptr [NBPrevInt2f]
	mov	ds,wptr [NBPrevInt2f.2]	;DS:DX -> original INT 2FH vector
	mov	ax,252fh		;set INT 2fH vector
	int	21h			;original INT 2fH handler restored

	popem	ds,ds			;restore
	xor	ax,ax			;don't want call to fail
	ret

NBSwapiCallOut_SwitcherExit endp
;----------------------------------------------------------------------------;
; NBSwapiInt2FISR:							     ;
;									     ;
; This routine traps the Swither API BuildChain broadcast.		     ;
;----------------------------------------------------------------------------;
NBSwapiInt2FISR proc far

	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing

; call down stream first.

; check to see whether we are interested in the call or not.

	cmp	ax,SWAPI_BUILD_CHAIN	;is it a build chain call ?
	jz	NBSI2FI_BuildChain	;yes.
	jmp	[NBPrevInt2f]		;chain it on

NBSI2FI_BuildChain:


; save the call in address of the switcher

	mov	wptr cs:[lpfnSwitcherCallIn],dx
	mov	wptr cs:[lpfnSwitcherCallIn.2],cx

	pushf				
	cli				;call-iret protocol
	call	[NBPrevInt2f]		;call the one previous in chain


; now point ES:BX to our CallOut Block and update various fields.

	pushem	ax,dx			;save
	mov	ax,es			;get current ES
	mov	dx,bx			;AX:DX has previous respomdents block addr
	smov	es,cs			
	mov	bx,NetBiosGlobalSegOFFSET NBSwapiCallOutBlock

; save the address of the previous respondents call out block address.

	mov	wptr es:[bx.SCBI_Next.0],dx
	mov	wptr es:[bx.SCBI_Next.2],ax    
	popem	ax,dx			;restore

; update the SCBI_Entry_Pt address.

	mov	wptr es:[bx.SCBI_Entry_Pt.2],cs
	mov	wptr es:[bx.SCBI_Entry_Pt.0],NetBiosGlobalSegOFFSET NBSwapiCallOut

;update the SCBI_Api_Ptr address.

	mov	word ptr es:[bx.SCBI_Api_Ptr],NetBiosGlobalSegOFFSET NBSwapiApiInfo
	mov	word ptr es:[bx.SCBI_Api_Ptr][2],cs

NBSI2FI_Ret:

; return.

	iret

NBSwapiInt2FISR endp
;----------------------------------------------------------------------------;
; NBTestMemoryRegion:							     ;
;									     ;
; This calls the Switcher's current call in address to figure out whether    ;
; a piece of memory is global or local. It has the same parameters as the    ;
; 'TestMemoryRegion' call in the switcher. If the switcher call in address   ;
; is 0, it assumes that the switcher has not initialized yet and therefore   ;
; concludes that the memory must be global and returns 0.		     ;
;----------------------------------------------------------------------------;
NBTestMemoryRegion proc near

	assumes	ds,NetBiosGlobalSeg

; if the call in address is still 0, return 0 (global)

	mov	ax,wptr [lpfnSwitcherCallIn]
	or	ax,wptr [lpfnSwitcherCallIn.2]
	jz	NBTMR_Ret		;done.
	mov	ax,SWAPI_TESTMEMORYREGION
	call	[lpfnSwitcherCallIn]	;find out about position

NBTMR_Ret:

	ret

NBTestMemoryRegion endp
;----------------------------------------------------------------------------;
; NBInitGlobalStub:							     ;
;									     ;
; This routine initialize the GlobalStub by hooking INT 2Fh vector.	     ;
;----------------------------------------------------------------------------;

	public	NBInitGlobalStub

NBInitGlobalStub proc far

	assumes	ds,nothing
	assumes	es,nothing
	assumes	ss,nothing

; get the current INT 2FH address.

	pushem	ax,bx,dx,ds,es		;save
	mov	ax,352FH		;get current INT 2FH address
	int	21h			;address in ES:BX

	smov	ds,cs			;get our segment
	assumes	ds,NetBiosGlobalSeg

; save the previous handlers address

	mov	wptr [NBPrevInt2f.0],bx
	mov	wptr [NBPrevInt2f.2],es

; now hook INT 2FH.

	mov	dx,NetBiosGlobalSegOFFSET NBSwapiInt2FISR
	mov	ax,252fh		;set 2FH vector
	int	21h			;vector set

; get in the call in address of the global memory manager

	mov	ax,SWAPI_GMMGR_CALLIN	;get global memory manager call in
	int	2fh			;ret values in AX, ES:BX

; save the call in address.

	or	ax,ax
	jnz	@F				;no global allocator.
	mov	wptr [GlobalMemMgrCallIn.2],es
	mov	wptr [GlobalMemMgrCallIn.0],bx
@@:

; initialize the net bios handler.

	cCall	InitNetBiosHandler

	popem	ax,bx,dx,ds,es		;restore
	assumes	ds,nothing
	ret

NBInitGlobalStub endp
;---------------------------------------------------------------------------;
; MARK OFF THE END OF THIS SEGMENT BY AN EQUATE.			    

SIZE_NB_GLOBAL_STUBSIZE equ	$-0	;we started at offset 0

sEnd	NetBiosGlobalSeg
end










