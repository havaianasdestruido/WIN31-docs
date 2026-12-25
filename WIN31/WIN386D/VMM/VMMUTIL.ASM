;******************************************************************************
TITLE VMMUTIL
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	VMMUTIL.ASM - Various VMM services
;
;   Version:	1.00
;
;   Date:	06-Oct-1988
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   06-Oct-1988 RAL Began documentation
;   23-Oct-1988 RAL Added Allocate_PM_Call_Back / Call_When_PM_Returns
;   13-Dec-1988 RAL Fixed Map_Flat for protected mode
;   04-Jan-1989 RAL New hash algorithm for V86 call-backs
;   17-Feb-1989 RAL New parameters to Call_When_VM_Returns (negative time-out)
;   27-Feb-1989 RAL More documentation
;   03-May-1989 RAL Call_When_VM_Returns + Sim_Push/Pop are 32-bit
;   04-Aug-1989 RAL Optimized Transfer_Space_Fault
;   21-Aug-1990 AC  Break Points & Call Backs allocated from one pool of memory
;   21-Aug-1990 AC  PM Call Backs use INT 30H instead of the HLT instruction
;
;==============================================================================

	.386p

	PUBLIC	Transfer_Space_Fault_Stack_Set


;******************************************************************************
;			  I N C L U D E   F I L E S
;******************************************************************************

	.XLIST
IFDEF	DBCS
	INCLUDE	Dbcs.Inc
ENDIF	; DBCS
	INCLUDE VMMSYS.Inc
	INCLUDE Debug.Inc
	INCLUDE ListMacs.Inc
	INCLUDE OptTest.Inc
	.LIST

;******************************************************************************
;		  E X T E R N A L   D E C L A R A T I O N S
;******************************************************************************

VMM_IDATA_SEG
EXTRN Sys_ROM_BP_String:BYTE
EXTRN szMaxBPs:BYTE
VMM_IDATA_ENDS

;*****************************************************************************
;                       L O C A L  C O N S T A N T S
;*****************************************************************************

TOTAL_BP_CB_NUMBERS 	equ	200	;total number of break points/call backs


;*****************************************************************************
VMM_DATA_SEG

IFDEF DEBUG
Extrn	Inv_Trapped_Faults:dword
ENDIF
Extrn	Debug_Installed:BYTE
Extrn	VM_List_Head:DWORD
Extrn	V86_Inv_Opcode_Chain:DWORD
EXTRN	initData:DWORD

IFDEF DEBUG
	PUBLIC	Return_VMBP_Segment
	PUBLIC	Return_VMBP_Offset
ENDIF

;
;   Don't change the order of these variables.  They are accessed as a DWORD.
;
Return_VMBP_Offset	dw	?
Return_VMBP_Segment	dw	?

IFDEF	DBCS
PUBLIC	DBCS_Table
DBCS_Table	db	16 DUP (0)
ENDIF	; DBCS


IFDEF DEBUG
PUBLIC V86_ARPL_Faults
V86_ARPL_Faults dd	0
ENDIF


VMM_DATA_ENDS


;******************************************************************************
;			  S T R U C T U R E S
;******************************************************************************

;----------------------------------------------------------------------------;
; All the call backs and break points in both V86 and Protected modes will   ;
; need to store the final transfer address and the correponding reference    ;
; data. The structure for accessing them is as follows:			     ;
;----------------------------------------------------------------------------;
;
;   Call Back and Break Point Transfer Node stucture.
;
CBBP_Node STRUC
CBBPN_Proc_Addr 	dd	?	;final transfer address (CB or BP)
CBBPN_Ref_Data		dd	?	;associated reference data.

IFDEF DEBUG
CBBPN_Count_Type       	dd	?	;low 2 bits have type 
					;   (1=V86 BP, 2=V86 CB, 3=PM BP
					;high bits maintain a hit-count
ENDIF

CBBP_Node ENDS

;----------------------------------------------------------------------------;
; For V86 break points we will also need to save the linear address where the;
; fault was taken and also the original instruction byte before the ARPL was ;
; stuffed in. The linear address will be stored as a DWORD and the DWORD     ;
; follwoing it will have the following information:			     ;
;									     ;
;       . BYTE  = Old Instr.						     ;
;	. WORD  = TableOffset	: explained below			     ;
;	. BYTE	= 0FFH		: explained below			     ;
;									     ;
; The information for V86 break points will be split up into two parts. The  ;
; first part will have the above structure and this part of all the break    ;
; points will be stored contiguously at the end of the break point and       ;
; call back table. The second part is the CBBP_Node (refer above) that	     ;
; will be saved at the start of the table intermixed with other V86    	     ;
; break points, call backs and PM break points and call backs. TableOffset   ;
; in the second DWORD of the first part will have the index of the second    ;
; part from the start of the table.					     ;
;									     ;
; To locate the right V86 break point we will REP SCASD the bottom part of   ;
; the table with the linear address. The HIBYTE of the DWORD liner address   ;
; will always be 0 and will thus ensure that we do not ever get a match with ;
; the second DWORD of the above structure which has a 0FFH in the high byte. ;
; (In the DEBUG version there will be a third DWORD which will be 0FFFFFFFFh ;
;  and will likewise not affect the REP SCASD instruction.)		     ;
;----------------------------------------------------------------------------;

;
;   VM break point structure
;

VMBP_Node STRUC
VMBPN_Lin_Addr	dd	?		;linear address where BP was hit
VMBPN_Old_Instr db	?		;original instruction
VMBPN_Table_Off	dw	?		;offset from end of table for 2nd part
VMBPN_Filler	db	?		;will be 0FFH always

IFDEF DEBUG
VMBPN_Unused	dd	?		;to match debug struc of other node
ENDIF

VMBP_Node ENDS


;
;   Linear address mapping list node structure
;
Map_Sel_Node STRUC
MSN_Lin_Addr	dd	?
MSN_Selector	dw	?
MSN_Flags	dw	?
Map_Sel_Node ENDS

MSFlag_GDT	EQU	00000001b
MSFlag_GDT_Bit	EQU	0

;******************************************************************************
VMM_DATA_SEG

	public	Next_PM_Call_Back_IP

Next_PM_Call_Back_IP	dd	100h * 2	;next PM BP ip.

; define the call back and break point table and the max size for it.

Max_Num_BPs		dd	?		;max number of BPs supported
CBBP_Table		dd	?		;address of table.
CBBP_Table_End		dd	?		;addr of last DWORD in table

;----------------------------------------------------------------------------;
;	TOP ==> lower address, start of table.			             ;
;       BOT ==> higher address, end of table.				     ;
;									     ;
;We will use three pointers to manipulate the call-back and break-point table;
;(referred to as the 'CBBP_Table) These are: 				     ;
;									     ;
; (Remember, V86 Call Backs and PM Break Points are allocated in the first   ;
;  free slot from the start of the table. V86 Break Points take up two slots.;
;  The first part is stored in the first available slot starting from the    ;
;  bottom of the table and the second part is saved at the first available   ;
;  slot from the start of the table.)					     ;
;									     ;
; (1) Next_CBBP_Top_Idx_From_Top:					     ;
;	   This is the index of the first free slot from the top of the table;
;	 								     ;
; (2) Next_CBBP_Bot_Idx_From_Top:					     ;
;	   This points to the first free slot as we traverse upwards starting;
;     at the bottom of the table. However the index is relative to the start ;
;     of the table.							     ;
;									     ;
;  (3) Next_CBBP_Bot_Idx_From_Bot:					     ;
; 	   Same as above but the index is relative to the last slot in the   ;
;      table.								     ;
;----------------------------------------------------------------------------;


Next_CBBP_Top_Idx_From_Top	dd	0    ;first free index from top
Next_CBBP_Bot_Idx_From_Bot	dd	0    ;first free index from bottom rel to bottom
Next_CBBP_Bot_Idx_From_Top	dd	?    ;first free index from bottom rel to top

; the offset of the start of the table of INT 30Hs for PM BPs will be saved in 
; the following variable.

Int30_Table   			dd	?     ;adress of table of INT 30s

IFDEF	DEBUG
; define some variables to store the number of faults of each type that we
; incur.
	
	public	DB_Num_V86_BP_Faults
	public	DB_Num_V86_CB_Faults
	public	DB_Num_PM_BP_Faults

DB_TY_V86BP		EQU	1		;type = V86 BP
DB_TY_V86CB		EQU	2		;type = V86 CB
DB_TY_PMBP		EQU	3		;type = PM BP

DB_Num_V86_BP_Faults	dd	0		;V86 Break Points faults
DB_Num_V86_CB_Faults	dd	0		;V86 Call Back faults
DB_Num_PM_BP_Faults  	dd	0		;PM Break Point faults

ENDIF	;DEBUG

VMM_DATA_ENDS
;******************************************************************************


VMM_CODE_SEG

BeginDoc
;******************************************************************************
;
;   Install_V86_Break_Point
;
;   DESCRIPTION:
;	This service is used to patch virtual 8086 code in a VM.  It is
;	primarily used by the DOSMGR device to place patches in the DOS BIOS.
;	Most virtual devices will have no use for this service.  A good example
;	of a "typical" use for this service is the Win386 XMS virtual device.
;	Since there is already a real mode XMS driver when Windows/386 starts,
;	the virtual XMS device must place a V86 break point at the real XMS
;	driver entry point so that it can intercept all XMS calls.
;
;	This service places a Windows/386 V86 break point instruction at the
;	specified SEG:OFFSET in the current virtual machine.  V86 break points
;	will normally be placed in global VM memory during device initial-
;	ization.  V86 break points must be placed only in RAM that will
;	have a constant linear address (they can not move or be placed in ROM).
;
;	When a VM executes the break point, control will be passed to the
;	VxD that installed it.	The client's (VM's) CS:IP will still point
;	to the break point that caused the fault so the virtual device must
;	change the CS:IP or else the break point will be executed again
;	when Windows/386 returns to the VM.  In the case of the virtual XMS
;	device it would call "Simulate_Far_Ret" to return to the code that
;	called the XMS driver.	Other devices may wish to simulate the
;	instruction that was patched out and increment the IP past the patch,
;	jump to another CS:IP using Simulate_Far_Jmp, or return from an
;	interrupt handler using Simulate_Iret.
;
;	If a particular V86 break point is no longer needed then the VxD
;	should call "Remove_V86_Break_Point".  Also, any break points that
;	are placed in global V86 code (code loaded before Windows/386 was
;	loaded) MUST be removed at System_Exit time.
;
;	NOTE:  The segment used to install a V86 break point must be the
;	code segment the virtual machine will use when it executes the code
;	that is being patched.	For example, if you place a patch at 0100:0010
;	and the virtual machine hits the break point at 00FF:0000h (which is
;	the same linear address as 0100:0010) then an error will occur even
;	though the VM executed a valid break point.
;
;   ENTRY:
;	EAX = CS:IP
;	EDX = Reference data (any dword)
;	ESI = Offset of procedure to call
;
;   EXIT:
;	If carry set then
;	    Could not install break point
;	else
;	    V86 break point successfully installed
;
;   USES:
;	Flags
;
;   CALL-BACK:
;	EAX = Client CS:IP that faulted
;	EBX = Handle of current VM
;	EDX = Reference data
;	ESI = Linear address of break point (CS << 4 + IP)
;	EBP -> Client register structure
;
;==============================================================================
EndDoc

BeginProc Install_V86_Break_Point, Service


	pushad
	mov	ebx, eax			; EBX = CS:IP to patch

; find out if there are any more slots.

	mov	eax,Next_CBBP_Bot_Idx_From_Top	; next free slot from bot rel top
	mov	ecx,Next_CBBP_Top_Idx_From_Top	; get the next free slot from bot
	sub	eax,ecx 			; eax+1 = # of free slots
	jbe	DEBFAR IVBP_Error		; jump if not at least 2 slots

; get the offset of the first free slot from the top. ECX has the index.

IFDEF	DEBUG

	.ERRNZ	SIZE CBBP_Node - 12		
	shl	ecx,2		    		; firt multiply by 4
	lea	edi,[ecx*2][ecx]		; 2*4 + 4 = 12
	add	edi,CBBP_Table			; add in the base of the table
ELSE	
	.ERRNZ	SIZE CBBP_Node - 8
	lea	edi,[ecx*8]			
	add	edi,CBBP_Table			; add in the base of the table

ENDIF

; fill in the top node.

	mov	[edi.CBBPN_Ref_Data], edx	; Save the reference data
	mov	[edi.CBBPN_Proc_Addr], esi	; Save address of proc to call

IFDEF	DEBUG

	mov	[edi.CBBPN_Count_Type], DB_TY_V86BP; type = V86 BP

ENDIF	;DEBUG

; get the linear address of the instruction where we want to stuff in the ARPL

	mov	esi, ebx			; ESI = CS:IP to replace
	shr	esi, 10h			; ESI = 0000:CS
	shl	esi, 4				; Adjust for 16 bit segment
	movzx	ebx, bx 			; EBX = IP (0 high word)
	add	esi, ebx			; ESI -> Byte to patch

; patch in the ARPL and retrieve the original code byte.

	mov	bl, VMBP_Fault_Opcode		; BL = VMBP fault instruction
	Begin_Touch_1st_Meg
	xchg	bl, BYTE PTR [esi]		; Replace byte with break point
	End_Touch_1st_Meg

; now fill in the bottom node in the call back and break point table. 

	mov	ecx,Next_CBBP_Bot_Idx_From_Top	; get the index

IFDEF	DEBUG

	.ERRNZ	SIZE VMBP_Node - 12		
	shl	ecx,2		    		; firt multiply by 4
	lea	edi,[ecx*2][ecx]		; 2*4 + 4 = 12
	add	edi,CBBP_Table			; add in the base of table
ELSE	
	.ERRNZ	SIZE VMBP_Node - 8
	lea	edi,[ecx*8]		
	add	edi,CBBP_Table			; add in the base of table
ENDIF

; fill in the bottom part.

	mov	[edi.VMBPN_Lin_Addr],esi	; save the linear address
	mov	[edi.VMBPN_Filler],0ffh		; for later search

IFDEF	DEBUG
	mov	[edi.VMBPN_Unused],0ffffffffh	; for later search
ENDIF	;DEBUG

	mov	[edi.VMBPN_Old_Instr],bl	; save the original instruction
	mov	eax,Next_CBBP_Top_Idx_From_Top	;index of the top part
	mov	[edi.VMBPN_Table_Off],ax	;save it

; update the total installed count by one. This would affect both the top 
; and bottom indices and we should also update the next PM BP ip and V86
; CB CS:IP as one more slot has been taken away.

	inc	Next_CBBP_Top_Idx_From_Top  	;next free slot from top
	inc	Next_CBBP_Bot_Idx_From_Bot  	;next free slot from bottom
	dec	Next_CBBP_Bot_Idx_From_Top	;same as above, rel to top
	add	[Next_PM_Call_Back_IP],2	;next INT 30 instruction
	inc	[Return_VMBP_Segment]		;Increment segment for next BP
	sub	[Return_VMBP_Offset], 10h	; And point to same memory


	popad
	clc
	ret

IVBP_Error:
	Debug_Out "Could not allocate memory for V86 break-point"
	popad
	stc
	ret

EndProc Install_V86_Break_Point

BeginDoc
;******************************************************************************
;
;   Remove_V86_Break_Point
;
;   DESCRIPTION:
;	This service is used to remove a V86 break point that was installed
;	using the "Install_V86_Break_Point" service.  It will restore the
;	original contents of the memory automatically.
;
;   ENTRY:
;	EAX = CS:IP of break point to remove
;
;   EXIT:
;	If carry set then
;	    ERROR: Not a valid V86 break point
;	else
;	    Previous value restored at break point SEG:OFFSET
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Remove_V86_Break_Point, Service


	pushad

; get the linear address of the break point.

	mov	ebx, eax			; save
	shr	eax, 10h			; EAX = 0000:CS
	shl	eax, 4				; Adjust for 16 bit segment
	movzx	ebx, bx 			; EBX = IP (0 high word)
	add	eax, ebx			; EAX -> linear address

; search for the linear address in the bottom half of the table.

	mov	edi,CBBP_Table_End		; start of the BP table
	mov	ecx, Next_CBBP_Bot_Idx_From_Bot ; get number of entries in bottom slot.

; convert to number of double words.

IFDEF	DEBUG
	.ERRNZ	SIZE VMBP_Node - 12
	lea	ecx,[ecx*2][ecx]		; 3 DWORDS per entry
ELSE
    	.ERRNZ	SIZE VMBP_Node - 8	
	add	ecx,ecx				; 2 DWORDS per entry
ENDIF	;DEBUG

; search for the matching entry.

	std					; search from bottom up
	repne	scasd				; loop till match
	cld					; reset dir flag
	jnz	SHORT RVMBP_Not_Found		; node not found.

; stuff back the original instruction.

	mov	cl, [edi][4].VMBPN_Old_Instr	; get the original instruction
	Begin_Touch_1st_Meg
	mov	BYTE PTR [eax], cl		; restore it
	End_Touch_1st_Meg
	popad
	clc
	ret

RVMBP_Not_Found:
	Debug_Out "Attempt to remove break point that does not exist (#EAX)"
	popad
	stc
	ret

EndProc Remove_V86_Break_Point
;******************************************************************************
;
;   V86_Invalid_Opcode
;
;   DESCRIPTION:
;	Since V86 breakpoints use the ARPL instruction to generate an
;	invalid opcode interrupt (Int 6), this procedure decodes all invalid
;	opcode faults from virtual mode.  If the fault occured from an
;	instruction other than an ARPL then the VM will be crashed, othewise
;	it will call the appropriate breakpoint handler.
;
;	Handlers will be called with the following parameters:
;
;	For V86 Break Points :
;
;	    EAX = Client CS:IP that faulted
;	    EBX = VM handle
;	    EDX = Reference data
;	    ESI = Linear offset to faulting breakpoint
;	    EBP = Client register structure
;
;	For V86 Call Backs :
;
;	    EBX = VM handle
;	    EDX = Reference data
;	    EBP = Client register structure
;
;   ENTRY:
;	Interrups disabled
;	EBP -> V86 client frame
;
;   EXIT:
;	Interrupts enabled
;
;   USES:
;
;==============================================================================

BeginProc V86_Invalid_Opcode, High_Freq, PUBLIC

	sti					; Interrupts on!
	Assert_Client_Ptr ebp

; calculate the linear address of the faulting instruction

	movzx	eax,[ebp.Client_CS]		; EAX = Client's Code Segment
	mov	ecx,eax				; save it
	mov	edx, [ebp.Client_EIP]		; EDX = Client IP (high word 0)
	shl	eax, 4				; Adjust ESI for segment
	add	eax, edx			; EAX -> Linear address of fault

; if this address matches the one that we have been using for V86 call backs
; then we know for certain that this is a V86 CB fault

;----------------------------------------------------------------------------;
; CAUTION: NOT ROMABLE CODE. THE FOLLOWING INSTRUCTION WOULD BE MODIFIED     ;
; AT RUN TIME.								     ;
;									     ;
; INSTRUCTION:	CMP EAX,[Initial_V86_CB_Lin_Addr]			     ;
; CHANGED TO:	DB  3DH			- OPCODE FOR CMP EAX,IMMD	     ;
; Initial_V86_CB_Lin_Addr dd ?		- IMMD part of the instruction.	     ;
;----------------------------------------------------------------------------;
	PUBLIC	V86_Initial_CB_Lin_Addr

	DB	3DH				; opcode of CMP EAX,IMMD

V86_Initial_CB_Lin_Addr dd 	?		; IMMD part of the instruction
;----------------------------------------------------------------------------;	

	jne	SHORT V86IO_Check_BP		; not a CB, could be a BP

; we have a V86 Call Back, obtain the index of the entry in the table.

;----------------------------------------------------------------------------;
; CAUTION: NOT ROM-ABLE CODE. THE FOLLOWING INSTRUCTION IS MODIFIED AT RUN   ;
; TIME FOR BETTER PERFORMANCE.						     ;
;									     ;
; INSTRUCTION:	SUB	ECX, V86_Initial_CB_CS				     ;
; CHANGE TO:	DB	81H, 0E9H					     ;
; V86_Initial_CS_CS DD  ?			- STUFFED IN AT RUN TIME     ;
;----------------------------------------------------------------------------;

	DB	81H,0E9H 			; opcode for SUB ECX,IMMD
V86_Initial_CB_CS	dd 	?		; provides IMMD

;----------------------------------------------------------------------------;
; CAUTION: NOT ROMABLE CODE.  IN THE FOLLOWING INSTRUCTIONS INVOLVING THE    ;
; CONSTANT 'CBBP_Table', THE DWORD RESPRESENTING THE CONSTANT WOULD BE       ;
; MODIFIED AT RUN TIME (refer to 'VM_Init_Break_Point'). 		     ;
;----------------------------------------------------------------------------;

IFDEF	DEBUG

	inc	DB_Num_V86_CB_Faults		; one more V86 CB fault
	.ERRNZ	SIZE CBBP_Node - 12		
	shl	ecx,2		    		; firt multiply by 4
	Assert_Cur_VM_Handle ebx
	add	CBBP_Table[ecx*2][ecx].CBBPN_Count_Type,4

CBBP_Table_V86IO_1D 	equ $-5			; address of IMMD in above instr

	mov	edx, CBBP_Table[ecx*2][ecx].CBBPN_Ref_Data

CBBP_Table_V86IO_2D 	equ $-4			; address of IMMD in above instr

	CallRet CBBP_Table[ecx*2][ecx].CBBPN_Proc_Addr

CBBP_Table_V86IO_3D 	equ $-5			; address of IMMD in above instr

ELSE	
	.ERRNZ	SIZE CBBP_Node - 8
	mov	edx, CBBP_Table[ecx*8].CBBPN_Ref_Data

CBBP_Table_V86IO_1 	equ $-4			; address of IMMD in above instr

	CallRet CBBP_Table[ecx*8].CBBPN_Proc_Addr

CBBP_Table_V86IO_2 	equ $-4			; address of IMMD in above instr

ENDIF
;----------------------------------------------------------------------------;

V86IO_Check_BP:

; ECX has Client_CS and EDX has Clien_EIP, save the CS:IP in EDX.

	shl	ecx,16				;get CS in high word
	or	edx,ecx				;EDX has CS:IP

; search for the linear address in the bot half of the table.

	mov	edi,CBBP_Table_End		; end of the BP table
	mov	ecx, Next_CBBP_Bot_Idx_From_Bot	; index of the next free slot

; convert to number of double words.

IFDEF	DEBUG
	.ERRNZ	SIZE VMBP_Node - 12
	lea	ecx,[ecx*2][ecx]		; 3 DWORDS per entry
ELSE
    	.ERRNZ	SIZE VMBP_Node - 8	
	add	ecx,ecx				; 2 DWORDS per entry
ENDIF	;DEBUG

; search for the matching entry.

	std					; search bottom up
	repne	scasd				; loop till match
	cld
	jnz	SHORT V86IO_Bad_Fault		; node not found.
	mov	esi,eax				; save linear address
	mov	eax,edx				; save faulting CS:IP

; now get the index of the bottom node from this node and calculate the offset
; of that node.

	movzx	ecx,[edi][4].VMBPN_Table_Off	; offset of other node

;----------------------------------------------------------------------------;
; CAUTION: NOT ROMABLE CODE.  IN THE FOLLOWING INSTRUCTIONS INVOLVING THE    ;
; CONSTANT 'CBBP_Table', THE DWORD RESPRESENTING THE CONSTANT WOULD BE       ;
; MODIFIED AT RUN TIME (refer to 'VM_Init_Break_Point'. 		     ;
;----------------------------------------------------------------------------;

IFDEF	DEBUG

	inc	DB_Num_V86_BP_Faults		; one more V86 BP fault
	.ERRNZ	SIZE CBBP_Node - 12		
	shl	ecx,2		    		; firt multiply by 4
	Assert_Cur_VM_Handle ebx
	add	CBBP_Table[ecx*2][ecx].CBBPN_Count_Type,4 

CBBP_Table_V86IO_4D 	equ $-5			; address of IMMD in above instr

	mov	edx, CBBP_Table[ecx*2][ecx].CBBPN_Ref_Data

CBBP_Table_V86IO_5D 	equ $-4			; address of IMMD in above instr

	CallRet CBBP_Table[ecx*2][ecx].CBBPN_Proc_Addr

CBBP_Table_V86IO_6D 	equ $-5			; address of IMMD in above instr

ELSE	
	.ERRNZ	SIZE CBBP_Node - 8
	mov	edx, CBBP_Table[ecx*8].CBBPN_Ref_Data

CBBP_Table_V86IO_3 	equ $-4			; address of IMMD in above instr

	CallRet CBBP_Table[ecx*8].CBBPN_Proc_Addr

CBBP_Table_V86IO_4 	equ $-4			; address of IMMD in above instr

ENDIF
;----------------------------------------------------------------------------;

V86IO_Bad_Fault:

; the fault is not a V86 BP nor a V86 CB.

IFDEF DEBUG
	bt	[Inv_Trapped_Faults],06h
	jnc	short Inv_Op_NoStop
	debug_out "Invalid Invalid Opcode fault trapped at start of fault hook dispatch"
Inv_Op_NoStop:
Extrn	StandAloneDebugDump:near
	call	StandAloneDebugDump
ENDIF
	mov	esi, 06h*4			; ESI = Fault # * 4
	jmp	[V86_Inv_Opcode_Chain]		; Chain to next handler

EndProc V86_Invalid_Opcode

VMM_CODE_ENDS

;******************************************************************************
;
;   VM_Break_Point_Init
;
;   DESCRIPTION:
;	This code initializes the V86 and PM break point services.  It scans
;	the system ROM for an ARPL instruction to use for V86 call-back
;	addresses.  It also creates a selector in the GDT to use as the PM
;	call-back code segment.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

VMM_ICODE_SEG

BeginProc VM_Break_Point_Init, PUBLIC

	pushad

; get the size of Call-back/Break-point table that we would allocate. If we
; allow for N slots, the size of table would be:
;	(N * SIZE CBBP_Node) + (N + 100H) * 2 (last part for table of INT 30s)
; or,   N * (SIZE CBBP_Node + 2) + 200H

; check to see if there is an entry for the max number of break points in the
; SYSTEM.INI file.

	mov	eax,TOTAL_BP_CB_NUMBERS		; Max_Num_BPs
	mov	edi,OFFSET32 szMaxBPs		; 'MaxBPs='
	xor	esi,esi				; [enhanced] section
	VMMCall	Get_Profile_Decimal_Int		; get back value in EAX

; calculate the page size needed.

	mov	ebx,SIZE CBBP_Node + 2		; size of a single node+size of INT 30
	mul	ebx				; N(SIZE of node + 2)
	add	eax,200H + 4095			; fixed part + round up to 4K
	and	eax,NOT 4095			; eax has size

; it is possible that we have rounded the page size up, recalculate the max
; number of break points that will fit.	 N = (SIZE Block - 200h)/(SIZE Node + 2)

	push	eax				; save block size
	xor	edx,edx				; clear out for division
	sub	eax,200h			;(refer to above equation)

; EBX is already SIZE Node + 2

	div	ebx				; quotient in EAX
	and	eax,NOT 3			; max multiple of 4

; save the maximum number of break points allowed and update related vars.

	mov	Max_Num_BPs,eax 		; save it
	dec	eax
	mov	Next_CBBP_Bot_Idx_From_Top,eax	; Idx of 1st free lower slot rel to top

	pop	eax				; get back block size
	shr	eax,12				; get number of pages

	VMMCall	_PageAllocate,<eax,PG_SYS,0,0,0,0ffffffffh,0,PageFixed>
	test	eax, eax
	jnz	SHORT @f
	Debug_Out "ERROR:  Could not allocate memory for call backs and break points"
	VMMcall Fatal_Memory_Error
@@:

	mov	CBBP_Table,edx			; save the table offset
	mov	edi,edx				; save offset

;----------------------------------------------------------------------------;
; CAUSTION: NOT ROMABLE CODE. THE FOLLOWING CODE SEGMENT KNOW REPLACES THE   ;
; 'IMMD' PART OF ALL INSTRUCTIONS THAT HAVE USED 'CBBP_Table' AS A DWORD     ;
; CONSTANT.								     ;
;----------------------------------------------------------------------------;

	sub	edx,OFFSET32 CBBP_Table		; offset from CBBP_Table

IFDEF	DEBUG

; addjust instructions in 'Transfer_Space_Fault'

	add	DWORD PTR CBBP_Table_TSF_1D,edx	
	add	DWORD PTR CBBP_Table_TSF_2D,edx	
	add	DWORD PTR CBBP_Table_TSF_3D,edx	

; adjust instructions in 'V86_Invalid_Opcode'

	add	DWORD PTR CBBP_Table_V86IO_1D,edx	
	add	DWORD PTR CBBP_Table_V86IO_2D,edx	
	add	DWORD PTR CBBP_Table_V86IO_3D,edx	
	add	DWORD PTR CBBP_Table_V86IO_4D,edx	
	add	DWORD PTR CBBP_Table_V86IO_5D,edx	
	add	DWORD PTR CBBP_Table_V86IO_6D,edx	

ELSE

; addjust instructions in 'Transfer_Space_Fault'

	add	DWORD PTR CBBP_Table_TSF_1,edx
	add	DWORD PTR CBBP_Table_TSF_2,edx

; adjust instructions in 'V86_Invalid_Opcode'

	add	DWORD PTR CBBP_Table_V86IO_1,edx	
	add	DWORD PTR CBBP_Table_V86IO_2,edx	
	add	DWORD PTR CBBP_Table_V86IO_3,edx	
	add	DWORD PTR CBBP_Table_V86IO_4,edx	

ENDIF
;----------------------------------------------------------------------------;
; calulate the offset to the last dword of the last node in the table.	     ;
;----------------------------------------------------------------------------;

	mov	eax,Max_Num_BPs			;max num of break points
	mov	ebx,SIZE CBBP_Node		;size of a node
	mul	ebx				;points to first byte after table
	sub	eax, 4				;point to last DWORD
	add	eax,CBBP_Table			;offset by start
	mov	CBBP_Table_End,eax		;save it

;----------------------------------------------------------------------------;
; Now set up the address of the table of INT 30s and initialize the table.   ;
;----------------------------------------------------------------------------;

	mov	eax,Max_Num_BPs			;get the number of break points
;	inc	eax				;one past the end
	mov	ebx,SIZE CBBP_Node		;get the size of a node
	mul	ebx				;ignore edx
	add	edi,eax				;edi -> start of table of hlts
	mov	Int30_Table,edi			;save the address
	mov	ecx,Max_Num_BPs			;get the number of BPs
	add	ecx,100h			;the fixed 100h interrupts

; we need to stuff in 2 bytes per int.

	shr	ecx,1				;for REP STOSD ((*2)/4)
	mov	eax,030CD30CDh			;INT 30 opcodes
	cld					;set proper direction
	rep	stosd				;INT 30 table initialized

;
;   Now try to find a db 63h in the ROM.  If we can't locate one, allocate
;   a byte of V86 memory.
;
	mov	al, VMBP_Fault_Opcode
	VMMcall Locate_Byte_In_ROM
	jnc	SHORT VBPI_BPI_Already_Set

	VMMcall _Allocate_Global_V86_Data_Area, <1, 0>
	test	eax, eax
	jnz	SHORT VBPI_BPI_OK
	Debug_Out "ERROR:  Could not allocate global VM data area space for VM break point"
	VMMcall Fatal_Memory_Error

VBPI_BPI_OK:
	Begin_Touch_1st_Meg
	mov	BYTE PTR [eax], VMBP_Fault_Opcode
	End_Touch_1st_Meg
VBPI_BPI_Already_Set:

; save the linear address.

	mov	V86_Initial_CB_Lin_Addr,eax 	;linear address of ARPL.

	shl	eax, 12
	shr	ax, 12

; adjust the first break point back by the total number we can allocate.

	mov	ebx,Max_Num_BPs			;total number of BPs
	rol	ebx,16				;take it to hiword
	sub	eax,ebx				;decrement the segment
	rol	ebx,16				;bring it back to loword
	shl	ebx,4				;mul by 16
	add	ax,bx				;adjust IP

	.ERRNZ Return_VMBP_Segment-Return_VMBP_Offset-2

; save as the next call back CS:IP

	mov	DWORD PTR [Return_VMBP_Offset], eax

; also save the initial CS separately, this will be used to calculate the
; index into the V86_Call_Back_Table

	shr	eax,16		    	
	mov	V86_Initial_CB_CS,eax

;
;   Set up the GDT selector for PM break points.
;
	.ERRNZ (PM_Call_Back_CS AND 11b) - App_Priv_Level

	mov	eax,Int30_Table		
	mov	ebx,Max_Num_BPs
	add	ebx,100h		;the fixed part of the table
	shl	ebx,1			;each is two bytes			
	sub	ebx,1			;limit = one less than size
	VMMcall _BuildDescriptorDWORDs, <eax, ebx, App_RX_Code, D_GRAN_BYTE, 0>
	VMMcall _SetDescriptor, <PM_Call_Back_CS, 0, edx, eax, 0>

	popad
	ret

EndProc VM_Break_Point_Init


BeginDoc
;******************************************************************************
;
;   Locate_Byte_In_ROM (INITIALIZATION ONLY)
;
;   DESCRIPTION:
;	This service scans the system ROM for a specified byte.  It is used
;	by VxDs that need to locate a single byte instruction such as an
;	iret that they would like to prevent other programs from being able
;	to modify.
;
;	Users can disable this service manually by setting:
;	    SystemROMBreakpoint=False
;	in the System.Ini file under the [386Enh] section.  Therefore, all
;	software that calls this function should expect it to fail.
;
;   ENTRY:
;	AL = Byte to locate
;
;   EXIT:
;	If carry flag is clear then
;	    Byte was found
;	    EAX = Linear address of byte (<1Mb)
;	else
;	    Byte was not located
;
;   USES:
;	Flags, EAX
;
;==============================================================================
EndDoc

BeginProc Locate_Byte_In_ROM, Service

	pushad

;----------------------------------------------------------------------------
;
;   Check the system initialization file for the string "SystemRomBreakPoint".
;   If this entry is set to "no" then we will allocate a byte of global V86
;   memory. The default is TRUE if we loaded in real mode, and FALSE if we
;   loaded in V86 Mode.
;------------------------------------------------------------------------------

	mov	eax, True			; Default = Use system ROM
	mov	esi, [initData]
	testmem [esi.ExtraFlgs],Ldr_EF_LdInV86	; Proper default?
	jz	short LBIR_DefTrue		; Yes
	mov	eax, False			; Started in V86 mode, default
						;    is do not use system ROM
LBIR_DefTrue:
	xor	esi, esi			; Look in Win386 section
	mov	edi, OFFSET32 Sys_ROM_BP_String ; Look for this string
	VMMcall Get_Profile_Boolean		; Search for the entry
	test	eax, eax			; Q: Is feature enabled
	jz	SHORT LBIR_NO_BP		; NO
	mov	al,'s'				; command line debug option
	VMMcall	Get_Debug_Options		; Q: Is feature enabled
	jz	SHORT LBIR_NO_BP		; NO

LBIR_BP:

;
;   Scan the IBM SYSTEM ROM at F000:0000-F000:FFFF for a db 63h (ARPL) that can
;   be used for the Return_VM_Break_Point.  If none is found then allocate
;   a byte in low VM memory that we can put one in.
;
	mov	edi, 0FFFFFh
	mov	ecx, 4000h
	mov	eax, [esp.Pushad_EAX]
	Begin_Touch_1st_Meg
	std
	repne	scasb
	End_Touch_1st_Meg
	jne	SHORT LBIR_No_BP
	inc	edi
	mov	[esp.Pushad_EAX], edi
	clc
	jmp	SHORT LBIR_Exit

LBIR_No_BP:
	stc
LBIR_Exit:
	cld
	popad
	ret

EndProc Locate_Byte_In_ROM


VMM_ICODE_ENDS


VMM_CODE_SEG


BeginDoc
;******************************************************************************
;
;   Allocate_V86_Call_Back, Allocate_PM_Call_Back
;
;   DESCRIPTION:
;	A V86 call-back is used to transition from V86 mode into a protected
;	mode VxD.  The call-back is a SEGMENT:OFFSET which, when executed by
;	a V86 machine, will cause a procedure in a virtual device to be called.
;
;	A PM call-back is used to transition from a protected mode
;	application to a VxD.  The call-back is a SELECTOR:OFFSET which, when
;	executed, will cause a procedure in a virtual device to be called.
;
;	These services are typically used by devices that need to be called
;	by software running in a virtual machine.  When the VM software calls
;	the call-back address then the VxD gets control and can service the
;	VM's request.
;
;	Initialization:
;		mov	edx, My_Ref_Data
;		mov	esi, OFFSET32 My_API_Procedure
;		VMMcall Allocate_V86_Call_Back
;		jc	Error
;		mov	[My_V86_Call_Back], eax
;		mov	[ebp.Client_DI], ax
;		shr	eax, 16
;		mov	[ebp.Client_ES], ax
;
;
;	My_API_Procedure:
;		. . .  (Do something here) . . .
;		VMMcall Simulate_Far_Ret
;		ret
;
;   ENTRY:
;	EDX = Reference data (any dword)
;	ESI = Procedure to call
;
;   EXIT:
;	If carry flag is clear then
;	    EAX = CS:IP of call-back address
;	else
;	    Error:  Could not allocate call-back
;	    EAX is destroyed
;
;   USES:
;	EAX, Flags
;
;   CALL-BACK:
;	EBX = Current VM handle
;	EDX = Reference data
;	EBP -> Current VM's client register structure
;
;==============================================================================
EndDoc

BeginProc Allocate_V86_Call_Back, Service

	pushad

; check to see if there is room for another call back.

	mov	eax,Next_CBBP_Top_Idx_From_Top	; get the next slot from top
	cmp	eax,Next_CBBP_Bot_Idx_From_Top	; Q: Have we hit the bottom part
	ja	SHORT AVCB_Error		;  Y:  no more free slots

; we still have more slots to go. EAX has the index of the free slot. Get to 
; corresponding offset in the table.

IFDEF	DEBUG

	.ERRNZ	SIZE CBBP_Node - 12		
	shl	eax,2		    		; firt multiply by 4
	lea	edi,[eax*2][eax]		; 2*4 + 4 = 12
	add	edi,CBBP_Table			; add in the base of table
ELSE	
	.ERRNZ	SIZE CBBP_Node - 8
	lea	edi,[eax*8]		
	add	edi,CBBP_Table			; add in the base of table
ENDIF

; now fill in the node pointed to by edi.

	mov	[edi.CBBPN_Ref_Data], edx	; Save the reference data
	mov	[edi.CBBPN_Proc_Addr], esi	; Save address of proc to call

IFDEF DEBUG
	mov	[edi.CBBPN_Count_Type], DB_TY_V86CB	; type = V86 call back.
ENDIF

; advance the free slot index from the top by 1. And also advance the PM
; Break Point IP to the next INT 30

	inc	[Next_CBBP_Top_Idx_From_Top]    ;one more slot filled up (idx rel bot)
	add	[Next_PM_Call_Back_IP],2	;next INT 30 instruction

	popad

; now update the variables for the next V86 CB

	mov	ax, [Return_VMBP_Segment]	; CS of call-back
	shl	eax, 10h			; Put it in the high word
	mov	ax, [Return_VMBP_Offset]	; IP of this call-back
	inc	[Return_VMBP_Segment]		; Increment segment for next BP
	sub	[Return_VMBP_Offset], 10h	; And point to same memory
	clc
	ret					; else success

AVCB_Error:

	Debug_Out "Out of return break points"
	popad
	mov	eax, -1
	stc
	ret

EndProc Allocate_V86_Call_Back

;******************************************************************************
;
;   Allocate_PM_Call_Back
;
;   DESCRIPTION:
;	See Allocate_V86_Call_Back above.
;
;   ENTRY:
;	EDX = Reference data (any dword)
;	ESI = Procedure to call
;
;   EXIT:
;	EAX = CS:IP of call-back
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Allocate_PM_Call_Back, Service

	pushad
	mov	eax, Next_CBBP_Top_Idx_From_Top	; get the next slot
	cmp	eax, Next_CBBP_Bot_Idx_From_Top	; is there a free slot ?
	ja	SHORT APCB_Error		; no.

; fill in the node.

IFDEF DEBUG

	.ERRNZ	SIZE CBBP_Node - 12
	shl	eax,2				; multiply by 4
	lea	edi,[eax*2][eax]		; 2*4 + 4 = 12
	add	edi,CBBP_Table			; add in the base of table
	mov	[edi.CBBPN_Proc_Addr], esi
	mov	[edi.CBBPN_Ref_Data], edx
	mov	[edi.CBBPN_Count_Type], DB_TY_PMBP
ELSE
	.ERRNZ	SIZE CBBP_Node - 8
	lea	edi,[eax*8]
	add	edi,CBBP_Table			; add in the base of table
	mov	[edi.CBBPN_Proc_Addr], esi
	mov	[edi.CBBPN_Ref_Data], edx
ENDIF

	popad
; get the IP that we want to allocate.

	mov	eax, [Next_PM_Call_Back_IP]   	; get the NEXT IP to allocate
	or	eax, PM_Call_Back_CS SHL 16	; stuff in the CS

; update the IP for the next PM BP and also the CS:IP for the next V86 BP

	inc	[Next_CBBP_Top_Idx_From_Top]   	;1 more slot filled up (idx rel top)
	add	[Next_PM_Call_Back_IP],2	;next INT 30 instruction

; now update the variables for the next V86 CB

	inc	[Return_VMBP_Segment]		; Increment segment for next BP
	sub	[Return_VMBP_Offset], 10h	; And point to same memory

	clc
	ret

APCB_Error:

	popad
	Debug_Out "ERROR:  Unable to allocate PM call-back address"
	mov	eax, -1
	stc
	ret

EndProc Allocate_PM_Call_Back




	EXTRN	Reflect_PM_Int_From_TS_Fault:NEAR
	EXTRN	Return_To_VM:NEAR
	EXTRN	Specific_Fault_Dispatch:NEAR

;******************************************************************************
;
;   Transfer_Space_Fault
;
;   DESCRIPTION:
;	This procedure is called when a
;
;   ENTRY:
;	DIRECTLY FROM IDT!  This is a Ring 0 entry point.  The EIP in the 
;	client frame is 2 more than the faulting instruction.
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Transfer_Space_Fault, High_Freq, PUBLIC

	sub	esp, 4
	pushad
	mov	ebp, esp
	mov	DWORD PTR [ebp.Client_DS], ds
	mov	DWORD PTR [ebp.Client_ES], es
	mov	DWORD PTR [ebp.Client_FS], fs
	mov	DWORD PTR [ebp.Client_GS], gs

; if the faulting CS does not match 'PM_Call_Back_CS', reflect the interrupt

	cmp	[esp.Client_CS], PM_Call_Back_CS
	jne	DEBFAR TS_Strange_Interrupt


IFDEF DEBUG
	TestMem [ebp.Client_EFlags], VM_Mask	; Q: Did int come from V86 mode
	jz	SHORT TS_Looks_OK
	Debug_Out "STRANGE!  Int 30h from V86 mode!"
TS_Looks_OK:
ENDIF

	mov	ax, VMM_DSEL
	mov	ds, eax 			; Set DS and ES
	mov	ebx, [Cur_VM_Handle]
	mov	es, eax
	mov	fs, eax
	mov	gs, eax
	mov	eax, [ebp.Client_EIP]
	sub	eax, 2
	mov	[ebp.Client_EIP], eax		 ; back to faulting instruction

;
; The following is a short-cut entry point from Fault_Dispatch.  At this point
; EAX = Current EIP, EBX = VM handle, EBP -> Client Register Structure, ESP
; has not been switched up from interrupt frame (ESP -> Client reg struc too)
;

Transfer_Space_Fault_Stack_Set LABEL NEAR

	xchg	esp, [ebx.CB_Task_ESP]

	Disable_1st_Meg

IFDEF DEBUG
IFDEF TEFTI
	EXTRN	VMM_Time_In:NEAR
	call	VMM_Time_In
ENDIF
ENDIF
	sti

	push	OFFSET32 Return_To_VM		; "Return" to this address

; get the faulting IP. This value divided by 2 will give us the node number
; in the CBBP_Table.
;
; Note that the actual compare instruction would be:
;	cmp	eax, 100h*2
; but the cmp ah, 2 is smaller and so is faster
;
	cmp	ah, 2
	jb	Reflect_PM_Int_From_TS_Fault

; jump out through the corresponding entry.

;----------------------------------------------------------------------------;
; CAUTION: NOT ROMABLE CODE.  IN THE FOLLOWING INSTRUCTIONS INVOLVING THE    ;
; CONSTANT 'CBBP_Table', THE DWORD RESPRESENTING THE CONSTANT WOULD BE       ;
; MODIFIED AT RUN TIME (refer to 'VM_Init_Break_Point'). 		     ;
;----------------------------------------------------------------------------;

; NOTE:  PM BP IPs are multiples of 2, we will use this to get to the right 
;        node. 

IFDEF	DEBUG

; EAX is already double of the index value + 2. We now need to mul by SIZE / 2

	sub	eax,200h			; get IP we need
	inc	DB_Num_PM_BP_Faults		; one more PM BP fault
	.ERRNZ	(SIZE CBBP_Node / 2) - 6	; will mul by 6 below
	shl	eax,1				; mul by 2
	add	CBBP_Table[eax*2][eax].CBBPN_Count_Type,4;one more hit

CBBP_Table_TSF_1D	equ	$ - 5  		; address of IMMD in above instr.

	mov	edx, CBBP_Table[eax*2][eax].CBBPN_Ref_Data

CBBP_Table_TSF_2D	equ	$ - 4		; address of IMMD in above instr.

	jmp	CBBP_Table[eax*2][eax].CBBPN_Proc_Addr

CBBP_Table_TSF_3D	equ	$ - 4	       ; address of IMMD in above instr.

ELSE


; NOTE:  PM BP IPs are multiples of 2, we will use this to get to the right 
;        node. 

	.ERRNZ	(SIZE CBBP_Node / 2)  - 4      ; will mul by 4 below

	mov	edx, CBBP_Table[eax*4][-200h*4].CBBPN_Ref_Data

CBBP_Table_TSF_1	equ	$-4	       ; address of IMMD in above instr.

	jmp	CBBP_Table[eax*4][-200h*4].CBBPN_Proc_Addr

CBBP_Table_TSF_2	equ	$-4	       ; address of IMMD in above instr.


ENDIF
;----------------------------------------------------------------------------;

TS_Strange_Interrupt:
	Debug_Out "Int 30h from code segment that is not PM_Call_Back_CS"
	mov	esi, 30h*4
	jmp	Specific_Fault_Dispatch

EndProc Transfer_Space_Fault
;******************************************************************************

VMM_DATA_SEG
Free_V86_Return_Hook	dd  0
Free_PM_Return_Hook	dd  0
VMM_DATA_ENDS

Return_Hook_Node STRUC
RHN_TO_Length_Or_Next	dd	?
RHN_TO_Handle		dd	?
RHN_Proc		dd	?
RHN_Ref_Data		dd	?
RHN_Return_BP		dd	?
RHN_Orig_EIP		dd	?
RHN_Orig_CS		dw	?
Return_Hook_Node ENDS

BeginDoc
;******************************************************************************
;
;   Call_When_VM_Returns
;
;   DESCRIPTION:
;	This service is normally used to watch the "back end" of a software
;	interrupt.  For example, assume that the "I16_Hook" has been placed
;	in the V86 interrupt chain (using the Hook_V86_Int_Chain service).
;	If the procedure wants to look at the return value from Int 16h it
;	would use the folloing code:
;
;	I16_Hook:
;		xor	eax, eax		; No time-out
;		mov	esi, OFFSET32 I16_Return; Call this when iret executed
;		VMMcall Call_When_VM_Returns	; Hook the return
;		stc				; Reflect to next int handler
;		ret
;
;	I16_Return:
;		(Examine results of Int 16h)
;		ret
;
;	This service actually replaces the Client_CS:IP with a call-back.
;	Since the at the point I16_Hook is executed the interrupt IRET
;	frame has not yet been built on the client's stack, the call-back
;	will be pushed on the client's IRET frame.  When the VM executes
;	an IRET to return from the interrupt, the call-back break point
;	will be executed and control will be transfered to I16_Return.
;	This service will take care of restoring the client's CS:IP to
;	their original value.
;
;
;   ENTRY:
;	EAX = Miliseconds until time-out (0 if no time-out)
;	      If negative value then call-back will be called for both time-
;	      out AND return (unless return before time-out).
;	EDX = Reference data
;	ESI = Address of procedure to call
;
;   EXIT:
;	Client_CS:EIP replaced with call-back address
;
;   USES:
;	Client_CS, Client_EIP, Flags
;
;   CALL-BACK:
;	EBX = Current VM handle
;	EDX = Reference data
;	EBP -> Client register structure
;	If carry set then
;	    Time-out occurred before VM returned
;	else
;	    Client_CS:IP restored to original value
;	    VM returned and executed break point
;	    If time-out value specified was negative then
;		If Zero flag set then
;		    Time-out DID occur.  Second call to this call-back
;		else
;		    Time-out did not and will not occur.
;
;==============================================================================
EndDoc

BeginProc Call_When_VM_Returns, High_Freq, Service

	pushad

	mov	ebx, [Cur_VM_Handle]

	lea	edi, [Free_V86_Return_Hook]
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT CWVR_Ptr_Ok
	.ERRNZ	Free_PM_Return_Hook-Free_V86_Return_Hook-4
	add	edi, 4
CWVR_Ptr_Ok:

	mov	ecx, DWORD PTR [edi]
	jecxz	SHORT Allocate_New_Hook
	mov	ebp, [ecx.RHN_TO_Length_Or_Next]
	mov	[edi], ebp

Have_Hook:
	Assert_Cur_VM_Handle ebx
	mov	ebp, [ebx.CB_Client_Pointer]
	mov	[ecx.RHN_TO_Length_Or_Next], eax
	mov	[ecx.RHN_Ref_Data], edx
	mov	[ecx.RHN_Proc], esi
	mov	esi, eax
	test	esi, esi
	jz	SHORT Save_Time_Out_Handle
	jns	SHORT Valid_Time_Out_Value
	neg	eax
Valid_Time_Out_Value:
	mov	edx, ecx
	mov	esi, OFFSET32 Hook_Return_Time_Out
	VMMcall Set_VM_Time_Out
Save_Time_Out_Handle:
	mov	[ecx.RHN_TO_Handle], esi
	movzx	eax, WORD PTR [ecx.RHN_Return_BP]
	xchg	eax, [ebp.Client_EIP]
	mov	[ecx.RHN_Orig_EIP], eax
	mov	ax, WORD PTR [ecx.RHN_Return_BP+2]
	xchg	ax, [ebp.Client_CS]
	mov	[ecx.RHN_Orig_CS], ax
	popad
	ret

Allocate_New_Hook:
	cCall	_AllocateBytes, <<SIZE Return_Hook_Node>, 0>
	test	eax, eax			; Q: Did we get the memory?
	jz	SHORT Cant_Alloc		;    N: ERROR
	mov	ecx, eax			;    Y: ECX -> New node

	mov	edx, eax			; EDX -> Node (Reference data)
	mov	esi, OFFSET32 IRET_Hook_BP_Handler; Call this routine
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT Alloc_V86_Addr
	VMMcall Allocate_PM_Call_Back
	jmp	SHORT Have_Call_Back_Addr
Alloc_V86_Addr:
	VMMcall Allocate_V86_Call_Back		; Get our return VM BP

Have_Call_Back_Addr:
	mov	[ecx.RHN_Return_BP], eax	; And save it in the new node

	mov	eax, [esp.Pushad_EAX]		; Restore params to this proc
	mov	edx, [esp.Pushad_EDX]
	mov	esi, [esp.Pushad_ESI]
	jmp	Have_Hook

Cant_Alloc:
	Debug_Out "ERROR: Call_When_VM_Returns could not allocate hook node"
	VMMcall Crash_Cur_VM

EndProc Call_When_VM_Returns


;******************************************************************************
;
;   IRET_Hook_BP_Handler
;
;   DESCRIPTION:
;	This procedure is called when a hook break point is executed.  It
;	returns the node to the list of free nodes and restores the original
;	CS:IP and calls the appropriate VxD handler
;
;   ENTRY:
;	EBX = Cur_VM_Handle
;	EBP -> Client register structure
;	EDX -> Hook node
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc IRET_Hook_BP_Handler, High_Freq

	lea	esi, [Free_V86_Return_Hook]
	TestMem [ebx.CB_VM_Status], VMStat_PM_Exec
	jz	SHORT IHBH_List_Ptr_OK
	.ERRNZ	Free_PM_Return_Hook-Free_V86_Return_Hook-4
	add	esi, 4
IHBH_List_Ptr_OK:
	mov	ecx, edx
	xchg	ecx, DWORD PTR [esi]
	mov	[edx.RHN_TO_Length_Or_Next], ecx
	mov	ax, [edx.RHN_Orig_CS]
	mov	[ebp.Client_CS], ax
	mov	eax, [edx.RHN_Orig_EIP]
	mov	[ebp.Client_EIP], eax
	mov	ecx, [edx.RHN_Proc]
	jecxz	SHORT IRET_Exit
	xor	esi, esi
	xchg	esi, [edx.RHN_TO_Handle]
	mov	edx, [edx.RHN_Ref_Data]
	test	esi, esi
	jz	SHORT IRET_Call_Proc
	VMMcall Cancel_Time_Out
	test	ecx, ecx			; Clear zero flag (ECX <> 0)
IRET_Call_Proc:
	clc					; Not a time-out
	CallRet ecx

IRET_Exit:
	ret

EndProc IRET_Hook_BP_Handler



;******************************************************************************
;
;   Hook_Return_Time_Out
;
;   DESCRIPTION:
;	This procedure works for both V86 and PM call-back services!
;	When a time-out occurs from a Call_When_V86/PM_Returns service this
;	procedure will call the call-back procedure with carry set
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Hook_Return_Time_Out, High_Freq

	xor	ecx, ecx			; ECX = 0
	mov	[edx.RHN_TO_Handle], ecx	; Nuke our time-out handle
	cmp	[edx.RHN_TO_Length_Or_Next],ecx ; Q: Negative time-out?
	jl	SHORT HRTO_Dont_Nuke_Return	;    Y: Call on return too!
	xchg	ecx, [edx.RHN_Proc]
HRTO_Call_Proc:
	mov	edx, [edx.RHN_Ref_Data]
	stc					; DID time-out
	CallRet ecx

HRTO_Dont_Nuke_Return:
	mov	ecx, [edx.RHN_Proc]
	jmp	SHORT HRTO_Call_Proc

EndProc Hook_Return_Time_Out



BeginDoc
;******************************************************************************
;
;   Simulate_Push
;
;   DESCRIPTION:
;	Pushes a word onto the current VM's client stack and decrements
;	the VM's SP by 2.
;
;   ENTRY:
;	If in V86 mode or 16 bit PM application then
;	    AX = Word to push
;	else
;	    EAX = Dword to push
;
;   EXIT:
;	(D)Word pushed on application program's stack
;
;   USES:
;	Client_ESP, Flags
;
;==============================================================================
EndDoc

BeginProc Simulate_Push, High_Freq, Service

	push	ebx
	push	ecx
	push	edx
	push	ebp

	mov	ebx, [Cur_VM_Handle]		; EBX = Handle of current VM
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame

	movzx	ecx, [ebp.Client_SS]
	mov	edx, [ebp.Client_ESP]

	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT SPush_PMode

	movzx	edx, dx
	sub	dx, 2

	shl	ecx, 4
	Begin_Touch_1st_Meg
	mov	WORD PTR [ecx+edx], ax
	End_Touch_1st_Meg

SPush_Exit:
	mov	[ebp.Client_ESP], edx
	pop	ebp
	pop	edx
	pop	ecx
	pop	ebx
	ret

SPush_PMode:
	push	fs
	mov	fs, cx
	test	[ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT SPush_Use32
	movzx	edx, dx
	sub	dx, 2
	Begin_Touch_1st_Meg
	mov	WORD PTR fs:[edx], ax
	End_Touch_1st_Meg
	pop	fs
	jmp	SPush_Exit

SPush_Use32:
	lsl	ecx, ecx
	cmp	ecx, 0FFFFh
	ja	SHORT SPush_32Bit_Stack
	movzx	edx, dx
SPush_32Bit_Stack:
	sub	edx, 4
	Begin_Touch_1st_Meg
	mov	DWORD PTR fs:[edx], eax
	End_Touch_1st_Meg
	pop	fs
	jmp	SPush_Exit

EndProc Simulate_Push


BeginDoc
;******************************************************************************
;
;   Simulate_Pop
;
;   DESCRIPTION:
;	Returns the word at the top of the current VM's client stack and
;	adds 2 to the client's SP.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EAX = Word popped from application's stack (high word 0 if use 16 app)
;
;   USES:
;	EAX, Client_ESP, Flags
;
;==============================================================================
EndDoc

BeginProc Simulate_Pop, High_Freq, Service

	push	ebx
	push	ecx
	push	edx
	push	ebp

	mov	ebx, [Cur_VM_Handle]		; EBX = Handle of current VM
	mov	ebp, [ebx.CB_Client_Pointer]	; EBP -> Client frame

	movzx	ecx, [ebp.Client_SS]
	mov	edx, [ebp.Client_ESP]

	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT SPop_PMode

	movzx	edx, dx
	shl	ecx, 4
	Begin_Touch_1st_Meg
	movzx	eax, WORD PTR [ecx+edx]
	End_Touch_1st_Meg

	add	dx, 2

SPop_Exit:
	mov	[ebp.Client_ESP], edx
	pop	ebp
	pop	edx
	pop	ecx
	pop	ebx
	ret

SPop_PMode:
	push	fs
	mov	fs, cx
	test	[ebx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT SPop_Use32
	movzx	edx, dx
	Begin_Touch_1st_Meg
	movzx	eax, WORD PTR fs:[edx]
	End_Touch_1st_Meg
	add	dx, 2
	pop	fs
	jmp	SPop_Exit

SPop_Use32:
	lsl	ecx, ecx
	cmp	ecx, 0FFFFh
	ja	SHORT SPop_32Bit_Stack
	movzx	edx, dx
SPop_32Bit_Stack:
	Begin_Touch_1st_Meg
	mov	eax, DWORD PTR fs:[edx]
	End_Touch_1st_Meg
	add	edx, 4
	pop	fs
	jmp	SPop_Exit


EndProc Simulate_Pop



BeginDoc
;******************************************************************************
;
;   Map_Flat
;
;   DESCRIPTION:
;	This service provides a convienient way of converting a SEG:OFFSET or
;	SELECTOR:OFFSET pair into a linear address.  Map_Flat works only for
;	the current VM.  It determines wether the value passed to it is a
;	V86 segment or a PM selector by the execution mode of the current VM.
;	This allows VxDs to use identical code for PM and V86 handlers.  For
;	example, assume a VxD wanted to simulate DOS reads and writes in both
;	V86 and protected mode.  It would hook both the V86 and PM int chains
;	with the same procedure:
;
;
;	VxD_DOS_Read_Hook:
;		cmp	[ebp.Client_AH], 3Fh	; Q: Is it a read
;		jne	SHORT VxD_DRH_Reflect	;    N: Reflect it
;						;    Y: DS:DX -> Read buffer
;		mov	ax, (Client_DS SHL 8) + Client_DX
;		VMMcall Map_Flat		; EAX = Lin addr of DS:DX
;		. . .
;		(Do something useful here)
;		. . .
;		clc				; Eat this int 21h
;		ret
;	VxD_DRH_Reflect:
;		stc
;		ret
;
;	Note that the above procedure does NOT need to examine the VM's
;	execution state.  By calling Map_Flat it converts the DS:DX pointer
;	into a valid linear address regardless of the VM's execution mode.
;	If the VM was running a 32-bit protected mode application then it
;	would convert the client's DS:EDX into a linear address.  For V86
;	and 16-bit protected mode applications it would ignore the high
;	word of the Client_EDX.
;
;	There is a macro called "Client_Ptr_Flat" that will generate this
;	code automatically.  Fot the example above you would use:
;
;		Client_Ptr_Flat eax, DS, DX
;
;	The first parameter specifies the 32-bit register to contain the
;	linear address.  The second parameter specifies the client's
;	segment.  The third parameter is optional and specifies the offset
;	register (if blank then an offset of 0 is assumed).
;
;	You must set AH to the equate for the client segment register you
;	want to map flat and AL to the offset register to add to the pointer
;	base.  Alternately, if you do not want an offset added to the segment
;	base you should set AL to -1 (0FFh).  This will just convert the
;	segment to a linear address.
;
;	Note that pointers in 32-bit protected mode applications, and when
;	running in "VxD_Exec" mode, will use the 32-bit offset register.
;	Therefore, the above example would use DS:EDX when the CB_VM_Status
;	field of a VM's control block has either bit set in VMStat_Use32_Mask.
;	This makes Map_Flat work for V86, 16-bit protected mode, and 32-bit
;	protected mode programs.
;
;   ENTRY:
;	AH = Offset in client structure of segment register to use.
;	AL = Offset in client structure of offset register to use
;	     OR -1 if no offset to be added to segment base
;
;   EXIT:
;	EAX = Ring 0 linear address
;	      -1 will be returned if selector is invalid
;
;   USES:
;	Flags, EAX
;
;==============================================================================
EndDoc

BeginProc Map_Flat, High_Freq, Service

	push	ecx
	push	esi
	push	ebp
	mov	ecx, [Cur_VM_Handle]
	mov	ebp, [ecx.CB_Client_Pointer]
	test	al, al
	js	SHORT MF_No_Offset
	movzx	esi, al
	mov	esi, DWORD PTR [ebp+esi]	    ; Get offset dword
MF_Get_Seg:
	movzx	eax, ah
	mov	ax, WORD PTR [ebp+eax]		    ; High word already 0!
	test	[ecx.CB_VM_Status], VMStat_PM_Exec  ; Q: From PM application?
	jnz	SHORT MF_Selector		    ;	 Y: Selector
	shl	eax, 4
	movzx	esi, si
	add	eax, esi
MF_Add_Hilin:
	add	eax, [ecx.CB_High_Linear]
	pop	ebp
	pop	esi
	pop	ecx
	ret

MF_No_Offset:
	xor	esi, esi
	jmp	MF_Get_Seg

MF_Selector:
	test	[ecx.CB_VM_Status], VMStat_Use32_Mask
	jnz	SHORT MF_Calc_Sel_Base
	movzx	esi, si
MF_Calc_Sel_Base:
	push	edx
	push	ecx
	VMMcall _SelectorMapFlat, <ecx, eax, 0>
	pop	ecx
	pop	edx
	cmp	eax, -1
	je	SHORT MF_Pop_And_Ret
	add	eax, esi
	cmp	eax, (NOWRAP_MAX_V86_PAGE SHL 12)   ; In low part of VM?
	jb	short MF_Add_Hilin		    ; Yes, add high linear
MF_Pop_And_Ret:
	pop	ebp
	pop	esi
	pop	ecx
	ret

EndProc Map_Flat

BeginDoc
;******************************************************************************
;
;   Map_Lin_To_VM_Addr
;
;   DESCRIPTION:
;	This service is used to convert a 32-bit ring 0 linear address into
;	an address that is accessable from a VM.  It works only for the
;	current virtual machine and will attempt to create a pointer that
;	is appropriate for the VM's current execution mode.  Therefore, if
;	the VM is currently in V86 mode then it will return a segment:offset
;	to the address (if possible).  If the VM is in PM_Exec_Mode then
;	this service will return a selector:offset.
;
;	This service may create a new selector in the current VM's LDT.  It
;	will reuse a selector that it has previously allocated if the base and
;	limit match.  Therfore, you should NEVER free a selector that is
;	returned by this service.  Since these selectors can never be freed,
;	this service should be used sparingly.
;
;	Only linear addresses that are within the current VM's 1 meg V86
;	address space can be mapped using this service if the VM is in
;	V86_Exec_Mode.	When a VM is PM_Exec_Mode any address will be
;	mapped correctly unless there are no available LDT selectors.
;
;   ENTRY:
;	EAX = Linear address to convert
;	ECX = Segment limit in bytes (0 based.	ie 1 = 2 byte limit)
;
;   EXIT:
;	If carry set then
;	    Could not create VM pointer to linear address
;	else
;	    CX = Segment/Selector of pointer
;	    EDX = Offset of pointer (ALWAYS 0 if protected mode)
;
;   USES:
;	ECX, EDX, Flags
;
;==============================================================================
EndDoc

BeginProc Map_Lin_To_VM_Addr, Service

	push	eax
	push	ebx
	push	esi
	push	edi

	mov	ebx, [Cur_VM_Handle]

	test	[ebx.CB_VM_Status], VMStat_PM_Exec
	jnz	SHORT MLTVA_From_PMode

;
;   Return virtual mode pointer if possible
;
	cmp	eax, 110000h			; Q: Within V86 range?
	jb	SHORT MLTVA_Can_Map_V86 	;    Y: Return Seg:Offset
	sub	eax, [ebx.CB_High_Linear]	;    N: Q: At high linear?
	cmp	eax, 110000h
	jae	MLTVA_Failed

MLTVA_Can_Map_V86:
	shl	eax, 12 			; Move segment into high word
	shr	ax, 12				; Low 4 bits are the offset
	movzx	edx, ax 			; EDX = Offset of addr
	shr	eax, 16
	mov	ecx, eax			; ECX = V86 Segment of addr
	jmp	MLTVA_Success


;
;   Return protected mode pointer
;
MLTVA_From_PMode:
	mov	edi, eax			; EDI = Linear address

;
;   Scan the list of selectors looking for an appropriate one.
;
	mov	esi, [ebx.CB_VM_Map_Sel_List]	; ESI = List handle
	VMMcall List_Get_First			; EAX -> First node in list
	jz	SHORT MLTVA_Alloc_New_Node	; If empty then alloc new node

MLTVA_Find_Sel_Loop:
	cmp	[eax.MSN_Lin_Addr], edi 	; Q: Do the addresses match
	jne	SHORT MLTVA_Try_Next		;    N: Not this selector
	movzx	edx, [eax.MSN_Selector] 	; EDX = Selector to test
	lsl	edx, edx			; EDX = Limit of the selector
	cmp	edx, ecx			; Q: Limit large enough?
	jb	SHORT MLTVA_Try_Next		;    N: No good
	test	[ebx.CB_VM_Status], VMStat_VxD_Exec ;Y: Q: Called from VxD?
	jz	SHORT MLTVA_Found_Sel_In_List	;	   N: Return sel
	test	[eax.MSN_Flags], MSFlag_GDT	;	   Y: Q: GDT Selector?
	jz	SHORT MLTVA_Try_Next		;		 N: Try again

MLTVA_Found_Sel_In_List:
	movzx	ecx, [eax.MSN_Selector] 	; Value to return in ECX
	jmp	SHORT MLTVA_Sel_In_ECX		; We're done!

MLTVA_Try_Next:
	VMMcall List_Get_Next			; Q: Any more nodes in list?
	jnz	MLTVA_Find_Sel_Loop		;    Y: Keep looking
						;    N: Allocate a new selector

;
;   We did no find an appropriate selector in the list.  Allocate a new list
;   node and allocate a new selector.
;
MLTVA_Alloc_New_Node:
	VMMcall List_Allocate			; Q: Can we get a new node?
	jc	SHORT MLTVA_Failed		;    N: Failed!
	VMMcall List_Attach			;    Y: Attach node

	mov	esi, eax			; ESI -> List node
	mov	[esi.MSN_Lin_Addr], edi 	; Save linear address of sel
	mov	[esi.MSN_Flags], 0		; Set flags to zero

	VMMcall _BuildDescriptorDWORDs, <edi, ecx, App_RW_Data, D_GRAN_BYTE, 0>

	test	[ebx.CB_VM_Status], VMStat_VxD_Exec;Q: Called from a VxD?
	jnz	SHORT MLTVA_Alloc_GDT		;    Y: Must use GDT
						;    N: Get from LDT
	VMMcall _Allocate_LDT_Selector, <ebx, edx, eax, 1, 0>
	jmp	SHORT MLTVA_Have_New_Sel

MLTVA_Alloc_GDT:
	or	[esi.MSN_Flags], MSFlag_GDT	; Set node flag to indicate GDT
	VMMcall _Allocate_GDT_Selector, <edx, eax, 0>

MLTVA_Have_New_Sel:
	test	eax, eax			; Q: Did we get a selector?
	jz	SHORT MLTVA_Could_Not_Alloc_Sel ;    N: Return failure
	mov	[esi.MSN_Selector], ax		;    Y: Save selector
	movzx	ecx, ax 			;	and return in ECX

MLTVA_Sel_In_ECX:
	xor	edx, edx			; Offset = 0 for PM addresses

;
;   It worked!	Result in CX:EDX.
;
MLTVA_Success:
	clc

MLTVA_Exit:
	pop	edi
	pop	esi
	pop	ebx
	pop	eax

	ret

;
;   Could not allocate selector -- Remove new nodw from list and deallocate it.
;
MLTVA_Could_Not_Alloc_Sel:
	mov	eax, esi
	mov	esi, [ebx.CB_VM_Map_Sel_List]
	VMMcall List_Remove
	VMMcall List_Deallocate

;
;   For some reason we could not return the address.  Return with carry set,
;
MLTVA_Failed:
	Debug_Out "Map_Lin_To_VM_Addr failed!"
	stc
	jmp	MLTVA_Exit

EndProc Map_Lin_To_VM_Addr


VMM_CODE_ENDS

VMM_ICODE_SEG

;******************************************************************************
;
;   Map_Lin_Init
;
;   DESCRIPTION:
;	This procedure is called during system initialization.	It initializes
;	the system VM's state and will crash if unable to allocate memory
;	for the list.
;
;   ENTRY:
;	None
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Map_Lin_Init

	push	ebx
	mov	ebx, [Sys_VM_Handle]
	call	Map_Lin_Create_VM
	pop	ebx
	jc	SHORT MLI_Error
	ret

MLI_Error:
	VMMcall Fatal_Memory_Error

EndProc Map_Lin_Init

VMM_ICODE_ENDS

VMM_CODE_SEG

;******************************************************************************
;
;   Map_Lin_Create_VM
;
;   DESCRIPTION:
;	This procedure is called whenever a new VM is created.	It creates
;	a new list handle for mapping selectors and saves the handle in
;	the VM control block.
;
;   ENTRY:
;	EBX = Handle of VM begin created
;
;   EXIT:
;	Carry sets indicates error -- Can not create VM
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Map_Lin_Create_VM

	Assert_VM_Handle ebx

	pushad
	mov	eax, LF_Alloc_Error
	mov	ecx, SIZE Map_Sel_Node
	VMMcall List_Create
	jc	SHORT MLCV_Exit
	mov	[ebx.CB_VM_Map_Sel_List], esi
MLCV_Exit:
	popad
	ret

EndProc Map_Lin_Create_VM


;******************************************************************************
;
;   Map_Lin_Destroy_VM
;
;   DESCRIPTION:
;	This procedure is called when a VM is destroyed.  It frees any
;	allocated selectors and list data structures.
;
;   ENTRY:
;	EBX = Handle of VM beging destroyed
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Map_Lin_Destroy_VM

	Assert_VM_Handle ebx

	pushad

;
;   Deallocate all nodes for LDT selectors (should be none but there may
;   be some if we are crashing the VM).
;
	call	Map_Lin_End_PM_Exec

;
;   Free any GDT selectors that are allocated for this VM and free the
;   associated list nodes.
;
	mov	esi, [ebx.CB_VM_Map_Sel_List]
MLDV_Dealloc_Loop:
	VMMcall List_Remove_First
	jz	SHORT MLDV_All_Free
	movzx	edi, [eax.MSN_Selector]
	VMMcall List_Deallocate
	VMMcall _Free_GDT_Selector, <edi, 0>
	jmp	MLDV_Dealloc_Loop

;
;   All nodes deallocated.  Now free the list handle.
;
MLDV_All_Free:
	VMMcall List_Destroy

	popad
	ret

EndProc Map_Lin_Destroy_VM


;******************************************************************************
;
;   Map_Lin_End_PM_Exec
;
;   DESCRIPTION:
;	THE VM'S LDT HAS ALREADY BEEN FREED WHEN THIS PROCEDURE IS CALLED!
;	It therefore does not need to deallocate LDT selectors -- it only
;	frees the list nodes.  Note that the main procedure body just pushes
;	all registers, loads ESI with the list handle, and calls MLEPE_Recur.
;
;	The MLEPE_Recur procedure will remove every node from the list and
;	deallocate all nodes that contain LDT selectors.  All nodes for
;	GDT selectors will be saved on the stack, MLEPE_Recur will be called
;	recursively to free the remainder of the list, and the GDT node will
;	be re-attached to the list.
;
;   ENTRY:
;	EBX = VM handle
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================

BeginProc Map_Lin_End_PM_Exec

	Assert_VM_Handle ebx

	pushad					; Push 'em all
	mov	esi, [ebx.CB_VM_Map_Sel_List]	; ESI -> List of nodes to free
	call	MLEPE_Recur			; Recursively free LDT sels
	popad					; Restore world
	ret

;------------------------------------------------------------------------------

MLEPE_Recur:
	VMMcall List_Remove_First		; Remove first node from list
	jz	SHORT MLEPE_Done		; If empty then done
	test	[eax.MSN_Flags], MSFlag_GDT	; Q: Is this a GDT selector?
	jnz	SHORT MLEPE_Keep_Node		;    Y: Keep this one
	VMMcall List_Deallocate 		;    N: Throw this one away
	jmp	MLEPE_Recur			;	and loop

MLEPE_Keep_Node:
	push	eax				; Save node
	call	MLEPE_Recur			; Throw away rest of nodes
	pop	eax				; EAX -> GDT node
	VMMcall List_Attach			; Put it back on the list.

MLEPE_Done:
	ret

EndProc Map_Lin_End_PM_Exec


BeginDoc
;******************************************************************************
;
;   Get_Cur_VM_Handle
;
;   DESCRIPTION:
;	This service returns the handle to the currently running VM.  It
;	is valid to call this service at interrupt time.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EBX = Current VM handle
;
;   USES:
;	EBX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_Cur_VM_Handle, High_Freq, Async_Service

	mov	ebx, [Cur_VM_Handle]
	ret

EndProc Get_Cur_VM_Handle

BeginDoc
;******************************************************************************
;
;   Test_Cur_VM_Handle
;
;   DESCRIPTION:
;	This routine tests to see if the given VM handle is the handle of
;	the currently running VM.  This service can be called at interrupt
;	time.
;
;   ENTRY:
;	EBX = VM handle to test
;
;   EXIT:
;	Zero flag is set if VM handle passed in is current running VM's handle.
;	(je Is_Cur_VM)
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Test_Cur_VM_Handle, High_Freq, Async_Service

	Assert_VM_Handle ebx

	cmp	ebx, [Cur_VM_Handle]
	ret

EndProc Test_Cur_VM_Handle

BeginDoc
;******************************************************************************
;
;   Get_Sys_VM_Handle
;
;   DESCRIPTION:
;	This routine returns the System VM handle.  This service can be called
;	at interrupt time.
;
;   ENTRY:
;	None
;
;   EXIT:
;	EBX = System VM handle
;
;   USES:
;	EBX, Flags
;
;==============================================================================
EndDoc

BeginProc Get_Sys_VM_Handle, High_Freq, Async_Service

	mov	ebx, [Sys_VM_Handle]
	ret

EndProc Get_Sys_VM_Handle

BeginDoc
;******************************************************************************
;
;   Test_Sys_VM_Handle
;
;   DESCRIPTION:
;	This routine tests to see if the given VM handle is the handle of
;	the system VM.	This service can be called at interrupt time.
;
;   ENTRY:
;	EBX = VM handle to test
;
;   EXIT:
;	Zero flag is set if VM handle passed in is system VM's handle.
;	(je Is_Sys_VM)
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Test_Sys_VM_Handle, High_Freq, Async_Service

	cmp	ebx, [Sys_VM_Handle]
	ret

EndProc Test_Sys_VM_Handle


BeginDoc
;******************************************************************************
;
;   Validate_VM_Handle
;
;   DESCRIPTION:
;	This service is used to test the validity of a VM handle.  This
;	service can be called at interrupt time.
;
;   ENTRY:
;	EBX = VM handle to test
;
;   EXIT:
;	If carry flag set then
;	    ERROR:  VM handle is invalid
;	else
;	    Value in EBX is a valid VM handle
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Validate_VM_Handle, High_Freq, Async_Service

IFDEF DEBUG
	PUBLIC Validate_VM_Handle_Debug
Validate_VM_Handle_Debug LABEL NEAR
ENDIF
	push	ecx
	mov	ecx, [VM_List_Head]
VH_Loop:
	cmp	ecx, ebx
	je	SHORT VH_Valid_Handle
	mov	ecx, [ecx.CB_VM_List_Link]
	test	ecx, ecx
	jnz	VH_Loop
	pop	ecx
	stc
	ret

VH_Valid_Handle:
	pop	ecx
	clc
	ret

EndProc Validate_VM_Handle


BeginDoc
;******************************************************************************
;
;   Test_Debug_Installed
;
;   DESCRIPTION:
;	Tests internal flag that indicates whether a debugger exists or not.
;
;   ENTRY:
;	None
;
;   EXIT:
;	Zero flag = Debugger NOT insalled (ie. jz No_Debug_Installed)
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc Test_Debug_Installed, Async_Service, NO_LOG

	test	[Debug_Installed], 0FFh
	ret

EndProc Test_Debug_Installed


BeginDoc
;******************************************************************************
;
;   Test_DBCS_Lead_Byte
;
;   DESCRIPTION:
;	This service tests to see if the given value is in the legal range of
;	lead byte.
;	For non-DBCS version allways returns the Carry (not lead byte).
;
;   ENTRY:
;	EAX = value to test
;
;   EXIT:
;	If Carry set
;		value is NOT in the legal range
;	else
;		value is in the legal range
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc


BeginProc Test_DBCS_Lead_Byte, Service

IFDEF	DBCS

	push	esi

	lea	esi,DBCS_Table
Vector_defined:
	cmp	word ptr [esi],0
	jz	short not_lead
	cmp	al,[esi]
	jc	short skip_next
	cmp	al,[esi+1]
	ja	short skip_next
	jmp	short is_lead
skip_next:
	add	esi,2
	jmp	Vector_defined

not_lead:
	stc
	jmp	short test_done
is_lead:
	clc
test_done:
	pop	esi
	ret
ELSE
	stc
	ret
ENDIF	; DBCS

EndProc Test_DBCS_Lead_Byte


;******************************************************************************
;		       D E B U G G I N G   O N L Y
;******************************************************************************



IFDEF DEBUG
;******************************************************************************
;
;   Dump_V86_BP_Info
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Dump_V86_BP_Info

; first trace out the number of V86 faults hit and the number of free slots
; in the call-back & break point table.

	Trace_Out "  V86 CBs   V86 BPs   Num Free Slots"
	Trace_Out " "
	mov	eax,DB_Num_V86_CB_Faults  	;# of V86 Call Backs
	mov	edx,DB_Num_V86_BP_Faults	;# of V86 Break Points
	mov	ebx,Next_CBBP_Bot_Idx_From_Top	;1st free entry from end
	sub	ebx,Next_CBBP_Top_Idx_From_Top	;minus 1st free entry from start
	inc	ebx
	Trace_Out "  #EAX  #EDX  #EBX"
	Trace_Out " "
	Trace_Out " "

; now display the details of the break points.

	mov	edi,CBBP_Table_End		;end of table
	sub	edi,(SIZE VMBP_Node) - 4	;last node
	mov	ecx,Next_CBBP_Bot_Idx_From_Bot	;number of V86 break points
	xor	edx,edx				;number of lines displayed

DVBI_BP_Screen_Loop:

	Trace_Out "  CS:IP     Hit Count  Ref Data   Procedure"
	Trace_Out " "

DVBI_BP_Line_Loop:

; get the linear address and calculate the CS:IP from there.

	mov	eax,[edi.VMBPN_Lin_Addr]	;EAX = Linear address.
	mov	ebx,eax				;get a copy in EBX
	shl	eax,12				;get CS in hi word
	shr	ax,12				;EAX = CS:IP
	mov	bx,ax				;get IP in BX
	shr	eax,16				;get CS in AX

; get the index of the upper node.
	
	push	edx
	push	edi				
	push	ecx				
	push	ebx				;save

	movzx	ebx,[edi.VMBPN_Table_Off]	;EBX = offset of lower node
	.ERRNZ	SIZE VMBP_Node - 12
	shl	ebx,2				;mul by 4
	lea	edi,[ebx*2][ebx]		;points to lower node
	add	edi,CBBP_Table			;add in the start of the node
	mov	edx,[edi.CBBPN_Ref_Data]  	;get reference data
	mov	esi,[edi.CBBPN_Proc_Addr]	;get procedure address
	mov	ecx,[edi.CBBPN_Count_Type]	;get type and hot count
	and	ecx,0fffffffch			;isolate hit count
	shr	ecx,2				;throw away positions for type
	pop	ebx	

	Trace_Out "#AX:#BX   #ECX   #EDX   ?ESI"

	pop	ecx
	pop	edi
	pop	edx				;restore all
	sub	edi,SIZE VMBP_Node		;get to the prev element
	dec	ecx				;one more node done
	jz	SHORT DVBI_CB			;now call back information.

	inc	edx				;one more line done.
	test	edx, 1111b			;next page ?
	jnz	SHORT DVBI_BP_Line_Loop

	VMMcall In_Debug_Chr
	jz	DVBI_Exit
	Trace_Out " "
	Trace_Out " "
	jmp	DVBI_BP_Screen_Loop

DVBI_CB:

	VMMcall In_Debug_Chr
	jz	DVBI_Exit
	Trace_Out " "
	Trace_Out " "

; now display the details of the break points.

	mov	edi,CBBP_Table			;start of table
	mov	ecx,Next_CBBP_Top_Idx_From_Top	;number of upper nodes allocated
	mov	edx,1				;number of lines displayed
	mov	eax,V86_Initial_CB_Lin_Addr	;get the initial address
	mov	ebx,eax				;get a copy in EBX
	shl	eax,12				;get CS in hi word
	shr	ax,12				;EAX = CS:IP

; adjust the first break point back by the total number we can allocate.

	mov	ebx,Max_Num_BPs			;total number of BPs
	rol	ebx,16				;take it to hiword
	sub	eax,ebx				;decrement the segment
	rol	ebx,16				;bring it back to loword
	shl	ebx,4				;mul by 16
	add	ax,bx				;adjust IP

DVBI_CB_Screen_Loop:

	Trace_Out "  CS:IP     Hit Count  Ref Data   Procedure"
	Trace_Out " "

DVBI_CB_Line_Loop:

; if the current node is not a V86 CB Node then carry on.

	mov	ebx, [edi.CBBPN_Count_Type]	;get the type and hit count
	and	ebx, 00000003h			;get type bits
	cmp	ebx,DB_TY_V86CB 		;call back node ?
	jnz	SHORT DVBI_CB_Next_Node		;no.

	push	eax				;save current linear adress

	mov	bx,ax				;get IP in BX
	shr	eax,16				;get CS in AX

	push	edx
	push	ecx	     			;save

	mov	edx,[edi.CBBPN_Ref_Data]  	;get reference data
	mov	esi,[edi.CBBPN_Proc_Addr]	;get procedure address
	mov	ecx,[edi.CBBPN_Count_Type]	;get type and hit count
	and	ecx,0fffffffch			;isolate hit count
	shr	ecx,2				;throw away positions for type

	Trace_Out "#AX:#BX   #ECX   #EDX   ?ESI"

	pop	ecx
	pop	edx				;restore all
	pop	eax				;restore current lin address

DVBI_CB_Next_Node:

; advance the cs:ip, this was either be allocated or be skipped.

	add	eax,10000h			;next CS
	sub	eax,10h				;adjust IP
	inc	edx				;one more line done.


	add	edi,SIZE CBBP_Node		;get to the next element
	dec	ecx				;one more node done
	jz	SHORT DVBI_Exit			;done.

	test	edx, 1111b			;next page ?
	jnz	SHORT DVBI_CB_Line_Loop

	push	eax
	VMMcall In_Debug_Chr
	pop	eax
	jz	SHORT DVBI_Exit
	Trace_Out " "
	Trace_Out " "
	add	edx,1

	jmp	DVBI_CB_Screen_Loop

DVBI_Exit:
	ret

EndProc Dump_V86_BP_Info


;******************************************************************************
;
;   Dump_PM_BP_Info
;
;   DESCRIPTION:
;
;   ENTRY:
;
;   EXIT:
;
;   USES:
;
;==============================================================================

BeginProc Dump_PM_BP_Info

; first trace out the number of PMBP faults hit and the number of free slots
; in the call-back & break point table.

	Trace_Out "  PM BPs    Num Free Slots"
	Trace_Out " "
	mov	eax,DB_Num_PM_BP_Faults		;# of PM Break Points
	mov	ebx,Next_CBBP_Bot_Idx_From_Top	;1st free entry from end
	sub	ebx,Next_CBBP_Top_Idx_From_Top	;minus 1st free entry from start
	inc	ebx
	Trace_Out "  #EAX  #EBX"
	Trace_Out " "
	Trace_Out " "
	mov	ebx,200h			;first IP to be allocated

; now display the details of the break points.

	mov	edi,CBBP_Table			;add in the start of the table
	mov	ecx,Next_CBBP_Top_Idx_From_Top	;number of upper nodes allocated
	mov	edx,1				;number of lines displayed

DPBI_Screen_Loop:

	Trace_Out "  CS:IP     Hit Count  Ref Data   Procedure"
	Trace_Out " "

DPBI_Line_Loop:

; if the current node is not a V86 CB Node then carry on.

	mov	eax, [edi.CBBPN_Count_Type]	;get the type and hit count
	and	eax, 00000003h			;get type bits
	cmp	eax,DB_TY_PMBP 			;call back node ?
	jnz	SHORT DPBI_Next_Node		;no.

	push	ebx				;save current ip
	push	edx
	push	ecx				;save
	call	Debug_Get_PM_BP_Info		;get EDS,ESI
	mov	ax, PM_Call_Back_CS

	Trace_Out "#AX:#BX   #ECX   #EDX   ?ESI"

	pop	ecx
	pop	edx				;restore all
	pop	ebx				;restore current lin address
	inc	edx				;one more line done.

DPBI_Next_Node:

	add	ebx,2				;next IP (skipped/allocated)
	add	edi,SIZE CBBP_Node		;get to the next element
	dec	ecx				;one more node done
	jz	SHORT DPBI_Exit			;done.

	test	edx, 1111b			;next page ?
	jnz	SHORT DPBI_Line_Loop

	push	eax
	VMMcall In_Debug_Chr
	pop	eax
	jz	SHORT DPBI_Exit
	Trace_Out " "
	Trace_Out " "
	add	edx,1

	jmp	DPBI_Screen_Loop

DPBI_Exit:
	ret

EndProc Dump_PM_BP_Info
;******************************************************************************
;
;   Debug_Get_PM_BP_Info
;
;   DESCRIPTION:
;
;   ENTRY:
;	EDI = pointer to break point node
;
;   EXIT:
;	ESI = Offset of procedure
;	EDX = Reference data
;	ECX = Hit count
;
;   USES:
;
;==============================================================================

BeginProc Debug_Get_PM_BP_Info, Public

	mov	esi, [edi.CBBPN_Proc_Addr]
	mov	edx, [edi.CBBPN_Ref_Data]
	mov	ecx, [edi.CBBPN_Count_Type]
	and	ecx,0fffffffch			;isolate hit count
	shr	ecx,2				;throw away positions for type
	ret

EndProc Debug_Get_PM_BP_Info
;****************************************************************************;
ENDIF

VMM_CODE_ENDS

	END
