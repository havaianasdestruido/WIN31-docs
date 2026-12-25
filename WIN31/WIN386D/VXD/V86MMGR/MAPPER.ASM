PAGE 58,132
;******************************************************************************
TITLE MAPPER.ASM - API Page Table Mapping Services
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1989-1990
;
;   Title:	MAPPER.ASM - API Page Table Mapping Services
;
;   Version:	3.00
;
;   Date:	17-Jul-1989
;
;   Author:	RAL
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   17-Jul-1989 RAL Original (some services moved from APIBUFF.ASM)
;   02-Nov-1989 RAL Cleaned up init code and added some documentation
;   16-Aug-1990 RAL Fixed bug with remap of multiple pages
;
;==============================================================================


	.386p

;******************************************************************************
;			      I N C L U D E S
;******************************************************************************

.XLIST
	INCLUDE VMM.Inc
	INCLUDE opttest.Inc
	INCLUDE Debug.Inc
	INCLUDE V86MMGR.Inc
	INCLUDE V86LOC.Inc
.LIST

;******************************************************************************
;			       E Q U A T E S
;******************************************************************************

V86MMGR_Max_Search_Page EQU 0FFh	; Look from LastV86Page+1 to 0FF00h for mapping pages

InUsePage EQU V86_ROMPage OR V86_RAMPage OR V86_Exclude OR V86_EMMInUse OR V86_XMSInUse OR V86_GlobalPg


;******************************************************************************
;				  D A T A
;******************************************************************************

VxD_IDATA_SEG

	EXTRN	ForcePageFrame:BYTE

V86_Min_Buf_Pages   db	    1
V86_Max_Buf_Pages   db	    1
V86_Priv_Map_Pages  db	    0
V86_Min_Map_Pages   db	    0
V86_Max_Map_Pages   db	    0

V86_Desired_Max     dd	    ?

VxD_IDATA_ENDS



VxD_DATA_SEG
	EXTRN	V86_CB_Offset:DWORD
	EXTRN	VMPagesArr:WORD
	EXTRN	V86_Copy_Buff_Start:BYTE
	EXTRN	V86_Copy_Buff_Size:BYTE

IFDEF DEBUG
PUBLIC	V86MMGR_Update_Count, V86MMGR_Update_Table, V86MMGR_Map_Table
PUBLIC	V86MMGR_Min_Map_Page, V86MMGR_Max_Map_Page

IF 0
PUBLIC	V86MMGR_deb_Update_Table, V86MMGR_deb_Map_Table
V86MMGR_deb_Update_Table dd V86MMGR_Max_Search_Page+1 dup (0)
V86MMGR_deb_Map_Table	 dd V86MMGR_Max_Search_Page+1 dup (?)
ENDIF
ENDIF

V86MMGR_Update_Count dd 1

V86MMGR_Update_Table dd V86MMGR_Max_Search_Page+1 dup (0)
V86MMGR_Map_Table    dd V86MMGR_Max_Search_Page+1 dup (?)

V86MMGR_Min_Map_Page	dd  -1		; Variables used to minimize linear
V86MMGR_Max_Map_Page	dd  -1		; search for mapping buffer pages

V86_Num_Map_Pages   dd	    0
V86_Free_Map_Pages  dd	    ?

VxD_DATA_ENDS




;******************************************************************************
;			     I N I T   C O D E
;******************************************************************************

VxD_ICODE_SEG
	EXTRN	EMMGetPageFrameInfo:NEAR


BeginDoc
;******************************************************************************
;
;   V86MMGR_Set_Mapping_Info (Initialization only)
;
;   DESCRIPTION:
;	This service is used to tell the V86MMGR mapper services how much
;	space a VxD requires/desires for the mapper service calls it makes.
;	This call must be made during SYS_Critical_Init or Device_Init for
;	devices with an init order < V86MMGR_Init_Order as these settings
;	are used at V86MMGR Device_Init time.
;
;   ENTRY:
;	AL = Minimum number of pages (4K) required for copy buffer
;	AH = Maximum number of pages (4K) desired for copy buffer
;	BL = Minimum number of pages required for private global mapping region
;	BH = Minimum number of pages required for shared global mapping region
;	CL = Maximum number of pages desired for global page mapping region
;
;   EXIT:
;	None
;
;   USES:
;	Flags
;
;==============================================================================
EndDoc

BeginProc V86MMGR_Set_Mapping_Info, SERVICE

	cmp	al, [V86_Min_Buf_Pages]
	jbe	SHORT V86_SMI_Test_Max_Buff
	mov	[V86_Min_Buf_Pages], al
V86_SMI_Test_Max_Buff:
	cmp	ah, [V86_Max_Buf_Pages]
	jbe	SHORT V86_SMI_Test_Min_Map
	mov	[V86_Max_Buf_Pages], ah
V86_SMI_Test_Min_Map:
	add	[V86_Priv_Map_Pages], bl
	cmp	bh, [V86_Min_Map_Pages]
	jbe	SHORT V86_SMI_Test_Max_Map
	mov	[V86_Min_Map_Pages], bh
V86_SMI_Test_Max_Map:
	cmp	cl, [V86_Max_Map_Pages]
	jbe	SHORT V86_SMI_Exit
	mov	[V86_Max_Map_Pages], cl
V86_SMI_Exit:
	ret

EndProc V86MMGR_Set_Mapping_Info



;******************************************************************************
;
;   V86MMGR_Mapper_Init
;
;   DESCRIPTION:
;	This procedure is called at the Device_Init phase of initialization.
;	Since the V86MMGR mapper services can be called at Init_Complete, we
;	must claim the map buffer space now.  This procedure attempts to
;	locate mapping space in memory above 640K.  If it can not then it
;	resorts to using memory in the VM's 640K space.
;
;   ENTRY:
;	EBX = System VM Handle
;
;   EXIT:
;	Carry clear to indicate success
;	(If this procedure fails it is a fatal error)
;
;   USES:
;
;==============================================================================


BeginProc V86MMGR_Mapper_Init, PUBLIC

	pushad

;
;   Determine the number of pages desired and required for mapping
;
	movzx	esi, [V86_Min_Buf_Pages]
	movzx	eax, [V86_Min_Map_Pages]
	add	esi, eax
	mov	al, [V86_Priv_Map_Pages]
	add	esi, eax			; ESI = Minimum pages

	movzx	edi, [V86_Max_Buf_Pages]
	movzx	eax, [V86_Max_Map_Pages]
	add	edi, eax
	mov	al, [V86_Priv_Map_Pages]
	add	edi, eax			; EDI = Maximum pages
	cmp	edi, esi			; Q: Make sense?
	jae	SHORT V86MMGR_Set_Max_Desired	;    Y: Set it
	Trace_Out "Max desired map pages < Min required?  Setting max to min"
	mov	edi, esi
V86MMGR_Set_Max_Desired:
	mov	[V86_Desired_Max], edi		; Remember this for later

;
;   Call the EMS code to get information on where it would like to locate
;   an EMS page frame.
;
	call	EMMGetPageFrameInfo		; EAX = Starting page number
						; ECX = # pages to reserve
	jecxz	V86MMGR_Find_Free_Pages 	; If no page frame skip this
	jnc	SHORT V86MMGR_Find_Free_Pages	; All pages free then jump
;
;   The EMM driver has already marked the page frame as busy so it will not
;   be in our count of possible candidate pages anyway.  Just zero EAX and
;   ECX so we can ignore this problem.
;
	xor	ecx, ecx			; Set this to 0 since page frame
	xor	eax, eax			; won't be in our free count

;
;   Determine the number of available 4K pages in high memory
;
V86MMGR_Find_Free_Pages:
	push	eax				; Save page frame base

	VMMCall _GetLastV86Page

	inc	eax				; Start searching here
	xor	edx, edx			; Found 0 so far

V86MMGR_MI_Find_Pages:
	testmem <VMPagesArr[eax*SIZE VM_Page_Struc]>, InUsePage
	jnz	SHORT V86MMGR_MI_Next_Page	; If in use then try next
	inc	edx				; Else add one to find count
V86MMGR_MI_Next_Page:
	inc	eax				; EAX -> Next page
	cmp	eax, V86MMGR_Max_Search_Page	; Q: Past last page to search?
	jbe	SHORT V86MMGR_MI_Find_Pages	;    N: Keep looking
						;    Y: EDX = # pages we can get
	pop	eax				; Restore page frame base
	sub	edx, ecx			; EDX = # pages - page frame

;
;   Now see if we have enough pages in high memory to satisfy all requests
;
	cmp	edi, edx			; Q: Can we satisfy maximum?
	jbe	V86MMGR_MI_Found_Pages		;    Y: GREAT!
	cmp	esi, edx			;    N: Q: How about minimum?
	ja	SHORT V86MMGR_MI_Nuke_Pg_Frame	;	   N: Toss page frame
	mov	edi, edx			;	   Y: Get all we can
	jmp	DEBFAR V86MMGR_MI_Found_Pages

;
;   Well, perhaps we can shrink the page frame from something huge down to
;   the standard 64K
;
V86MMGR_MI_Nuke_Pg_Frame:
	cmp	ecx, 10h			; Q: Is page frame > 64K
	jbe	SHORT V86MMGR_MI_Must_Nuke_It	;    N: Gotta kill it!
						;    Y: Try to shrink to 64K
	lea	edi, [edx+ecx-10h]		; EDI = # avail with 64K pg fr
	cmp	edi, esi			; Q: Is this at least min?
	jb	SHORT V86MMGR_MI_Must_Nuke_It	;    N: Still not enough
	mov	ecx, 10h			;    Y: Shrink to 64K
	jmp	DEBFAR V86MMGR_MI_Found_Pages	;	and claim our pages

;
;   See if we'll have enough if we nuke the page frame.  However, we must
;   first check to make sure the user doesn't care if EMS is turned off.
;
V86MMGR_MI_Must_Nuke_It:
	mov	edi, edx			; EDI = Min high pages to grab

	pushad					; Save everything
	xor	eax, eax
	dec	eax				; Default to TRUE (-1)
	xor	esi, esi			; [386Enh] section
	mov	edi, OFFSET32 ForcePageFrame	; "RESERVEPAGEFRAME"
	VMMCall Get_Profile_Boolean		; Get answer from system.ini
	test	eax, eax			; Q: Does user want EMS?
	popad
	jnz	SHORT V86MMGR_MI_Grab_Low_Mem	;    Y: OK -- Get low pages

;
;   EDX = # pages we found with page frame excluded.  See if tossing out
;   the page frame would work.	If so, grab it.
;
	Trace_Out "Must trash page frame to use for mapping buffers!"

	add	edi, ecx			; EDI = # pages incl page frame
	xor	eax, eax			; Zero base page address
	xor	ecx, ecx			; and # pages in page frame
	cmp	edi, esi			; Q: Can we get enough?
	jae	SHORT V86MMGR_MI_Found_Pages	;    Y: Grab them
						;    N: Get 640K memory

;
;   Not enough room up high to put the buffers -- Grab them from low memory!
;   At this point, EAX = Base of page frame to reserve,
;		   ECX = # of pages to reserve for page frame
;		   EDI = Number of high pages we can grab for mapping
;		   ESI = Minimum pages required for mapping
;
V86MMGR_MI_Grab_Low_Mem:
	pushad
	sub	esi, edi			; # to get = Min - Cur #
	Trace_Out "Forcing #SI mapping pages into low 640K region of V86 address space"
	shl	esi, 12 			; Convert to bytes
	VMMcall _Allocate_Global_V86_Data_Area, <esi, <GVDAPageAlign OR GVDAReclaim>>
	test	eax, eax			; Q: Did it work?
	jz	V86MMGR_MI_Cant_Init		;    N: Game over man!
	shr	eax, 12 			; EAX = Page number
	mov	[V86MMGR_Min_Map_Page], eax	; This is the base page
	shr	esi, 12 			; Convert bytes -> pages
	mov	[V86_Num_Map_Pages], esi	; Save for later
V86MMGR_MI_GLM_Loop:
	setflag <VMPagesArr[eax*SIZE VM_Page_Struc]>, (V86_MapperInUse+V86_V86Owned)
	inc	eax				; EAX -> Next page
	dec	esi				; Q: Any more to claim
	jnz	V86MMGR_MI_GLM_Loop		;    Y: Keep going
	dec	eax				;    N: Set max page variable
	mov	[V86MMGR_Max_Map_Page], eax
	popad

	test	edi, edi			; Q: Any high pages to claim?
	jz	DEBFAR V86MMGR_Get_Copy_Buff	;    N: Got all buffers
						;    Y: Claim them now
;
;   Grab high address space.
;   At this point, EAX = Base of page frame to reserve,
;		   ECX = # of pages to reserve for page frame
;		   EDI = Number of high pages to grab for mapping
;
;   Reserve the EMM page frame area (if any)
;
V86MMGR_MI_Found_Pages:
	push	eax
	push	ecx

	jecxz	V86MMGR_Pg_Frame_Reserved
V86MMGR_MI_Reserve_Loop:
	setflag <VMPagesArr[eax*SIZE VM_Page_Struc]>, V86_EMMInUse
	inc	eax
	loopd	V86MMGR_MI_Reserve_Loop


;
;   Now grab the pages
;
V86MMGR_Pg_Frame_Reserved:

	VMMCall _GetLastV86Page
	inc	eax				    ; Start looking here
V86MMGR_MI_Claim_Pages:
	testmem <VMPagesArr[eax*SIZE VM_Page_Struc]>, InUsePage
	jnz	SHORT V86MMGR_MI_Claim_Next_Page
    ;
    ; The following check may cause you to ask:
    ;
    ;	How can a non inuse page be marked as owned?
    ;
    ; This happens via the XMS UMB import. These pages are owned because
    ;	they are part of the paging import. But their inuse has been reset
    ;	because it is desired to hand the pages over to the mapper.
    ;
	testmem <VMPagesArr[eax*SIZE VM_Page_Struc]>, V86_V86Owned
	jnz	short V86MMGR_MI_SkipClaim
	push	eax
	VMMcall _Assign_Device_V86_Pages, <eax, 1, 0, 0>
	test	eax, eax
IFDEF DEBUG
	jnz	SHORT V86MMGR_Got_Page
	Debug_Out "ERROR DURING MAPPER INIT:  Unable to allocate free page"
V86MMGR_Got_Page:
ENDIF
	pop	eax
	jz	SHORT V86MMGR_MI_Claim_Next_Page    ; If can't get page skip
						    ; else mark page as owned
V86MMGR_MI_SkipClaim:
	setflag <VMPagesArr[eax*SIZE VM_Page_Struc]>, (V86_MapperInUse+V86_V86Owned)
	inc	[V86_Num_Map_Pages]		    ; Got one more page
	mov	[V86MMGR_Max_Map_Page], eax	    ; Set new max page
	cmp	[V86MMGR_Min_Map_Page], -1	    ; Q: Any min set yet?
	jne	SHORT V86MMGR_MI_Dec_Count	    ;	 Y: Dec search count
	mov	[V86MMGR_Min_Map_Page], eax	    ;	 N: Set as min too
V86MMGR_MI_Dec_Count:
	dec	edi				    ; Q: Any more pages to get?
	jz	SHORT V86MMGR_MI_Pages_Claimed	    ;	 N: Done
V86MMGR_MI_Claim_Next_Page:
	inc	eax				    ; EAX -> Next page
	cmp	eax, V86MMGR_Max_Search_Page	    ; Q: Past end
	jbe	V86MMGR_MI_Claim_Pages		    ;	 N: I HOPE NOT!
						    ;	 Y: Something is wrong
	Debug_Out "Mapper Init:  Strange situation -- Loop should never fall-through!"

;
;   Free the page frame area (if any)
;
V86MMGR_MI_Pages_Claimed:
	pop	ecx				; ECX = Page frame size
	pop	eax				; EAX = Start of page frame

	jecxz	V86MMGR_Get_Copy_Buff
V86MMGR_MI_Free_Loop:
	clrflag <VMPagesArr[eax*SIZE VM_Page_Struc]>, V86_EMMInUse
	inc	eax
	loopd	V86MMGR_MI_Free_Loop


V86MMGR_Get_Copy_Buff:
	mov	ecx, [V86_Num_Map_Pages]
	mov	[V86_Free_Map_Pages], ecx

;
;   Reserve a region of pages for the copy buffer.  If we have allocated
;   fewer pages than the total desired then allocate the min copy buffer.
;
	movzx	ecx, [V86_Min_Buf_Pages]	; Assume we want minimum
	mov	edi, [V86_Desired_Max]		; EDI = # we really wanted
	cmp	edi, [V86_Num_Map_Pages]	; Q: Did we get that many?
	ja	SHORT V86MMGR_Have_Buff_Size	;    N: Get the min size
	movzx	ecx, [V86_Max_Buf_Pages]	;    Y: Go for max size

;
;   Try to allocate the desired buffer size (# pages in CL)
;
V86MMGR_Have_Buff_Size:
	mov	[V86_Copy_Buff_Size], cl	; Set the buffer size
	shl	ecx, 12 			; ECX = # bytes to reserve
	xor	esi, esi
	VxDcall V86MMGR_Map_Pages		; Grab our mapping region
	jnc	SHORT V86MMGR_Got_Copy_Buff	; If worked then save info
						; else try for min
;
;   We couldn't get the desired # pages so we'll try for minimum #.
;
	Trace_Out "WARNING:  Unable to allocate buffer of size #ECX for copy buffer"
	movzx	ecx, [V86_Min_Buf_Pages]
	mov	[V86_Copy_Buff_Size], cl	; Set the buffer size
	shl	ecx, 12 			; ECX = # bytes to reserve
	xor	esi, esi
	VxDcall V86MMGR_Map_Pages		; Grab our mapping region
	jnc	SHORT V86MMGR_Got_Copy_Buff	; If worked then save info
						; else STRANGE!!!!

;
;   STRANGE!  We were unable to find a buffer large enough for our copy buffer.
;   Try to allocate a global V86 data area from the memory manager.
;
	Debug_Out "WARNING:  Unable to allocate copy buffer from map pool.  Must use global alloc!"

	VMMcall _Allocate_Global_V86_Data_Area, <ecx, <GVDAPageAlign OR GVDAReclaim>>
	test	eax, eax			; Q: Did it work?
	jz	SHORT V86MMGR_MI_Cant_Init	;    N: Game over man!
	mov	edi, eax			;    Y: Put lin addr in EDI

;
;   Everything is OK.  EDI = Linear address to be used for copy buffer.
;
V86MMGR_Got_Copy_Buff:
	shr	edi, 12
	mov	eax, edi
	mov	[V86_Copy_Buff_Start], al

;
;   Initialize the system VM's state
;
	Assert_VM_Handle ebx
	call	V86MMGR_Mapper_Create_VM

;
;   Get called on every task switch so we can update the page tables in each VM.
;
	mov	esi, OFFSET32 V86MMGR_Task_Switch
	VMMcall Call_When_Task_Switched

	popad
	clc
	ret

;
;   Fatal Error.  Can't initialize for some reason.
;
V86MMGR_MI_Cant_Init:
	Debug_Out "Can not initialize API mapping services"
	VMMcall Fatal_Memory_Error

EndProc V86MMGR_Mapper_Init


VxD_ICODE_ENDS


VxD_CODE_SEG


;******************************************************************************
;
;   V86MMGR_Mapper_Create_VM
;
;   DESCRIPTION:
;
;   ENTRY:
;	EBX = VM handle for newly created VM
;
;   EXIT:
;
;   USES:
;	EAX, ECX,
;
;==============================================================================

BeginProc V86MMGR_Mapper_Create_VM

	Assert_VM_Handle ebx

	VMMcall _GetNulPageHandle
	mov	edi, eax
	mov	esi, [V86MMGR_Min_Map_Page]
V86MMGR_CV_Map_Nul_Loop:
	movzx	ecx, VMPagesArr[esi*SIZE VM_Page_Struc]
	testreg ecx, V86_MapperInUse
	jz	SHORT V86MMGR_CV_Next_Page
	testreg ecx, V86_BufNoMap
	jnz	SHORT V86MMGR_CV_Next_Page
	VMMcall _MapIntoV86, <edi, ebx, esi, 1, 0, 0>
V86MMGR_CV_Next_Page:
	inc	esi
	cmp	esi, [V86MMGR_Max_Map_Page]
	jbe	V86MMGR_CV_Map_Nul_Loop

	clc
	ret

EndProc V86MMGR_Mapper_Create_VM


;******************************************************************************
;
;   V86MMGR_Update_VM_Mapping, V86MMGR_Task_Switch
;
;   DESCRIPTION:
;	This procedure updates the page mapping for the current VM.
;
;   ENTRY:
;	EBX = Current VM handle
;
;   EXIT:
;	Page mapping updated.  No exit parameters.
;
;   USES:
;	May use EAX, EBX, ECX, EDX, ESI, EDI, and Flags
;
;==============================================================================

BeginProc V86MMGR_Update_VM_Mapping, High_Freq
V86MMGR_Task_Switch LABEL NEAR

	Assert_Cur_VM_Handle ebx

	mov	esi, [V86_CB_Offset]

	mov	edi, [V86MMGR_Update_Count]	; Get current update count
	cmp	edi,[ebx+esi.V86_CB_Update_Count];Q: Already updated?
	je	short V86MMGR_UVM_Exit		;    Y: Quick exit
						;    N: Set new count & map
V86MMGR_UVM_Update_Count:
	xchg	[ebx+esi.V86_CB_Update_Count], edi  ; Get old/set new

	mov	esi, [V86MMGR_Min_Map_Page]
V86MMGR_UVM_Update_Loop:
	cmp	V86MMGR_Update_Table[esi*4], edi
	jbe	SHORT V86MMGR_UVM_Next_Page
	mov	eax, V86MMGR_Map_Table[esi*4]
	and	eax, 0FFFFFFh
IFDEF DEBUG
	jnz	SHORT V86MMGR_UVM_Map_Valid
	Debug_Out "ERROR:  Attempt to map lin page 0 by V86MMGR_Task_Switch!"
V86MMGR_UVM_Map_Valid:
ENDIF
	VMMcall _LinMapIntoV86, <eax, ebx, esi, 1, 0>
V86MMGR_UVM_Next_Page:
	inc	esi
	cmp	esi, [V86MMGR_Max_Map_Page]
	jbe	V86MMGR_UVM_Update_Loop

V86MMGR_UVM_Exit:
	ret

EndProc V86MMGR_Update_VM_Mapping




BeginDoc
;******************************************************************************
;
;   V86MMGR_Map_Pages
;
;   DESCRIPTION:
;	 This service maps the specified buffer into every VM at
;	 the same  address using  page mapping.  If the contents
;	 of memory  are changed  in one  VM the  change will  be
;	 reflected in  the original  buffer as well in all other
;	 VMs.
;
;	 If the  address specified  in ESI  is 0  then no memory
;	 will be  mapped, but a global linear address range will
;	 be allocated.	 It  is then  up to  the caller  to  map
;	 appropriate pages  into VMs.	Use  the linear  address
;	 returned in EDI for the base page to map memory into.
;
;   ENTRY:
;	 ESI ->  Linear address  to map  (0 to	just reserve map
;		 region)
;	 ECX = Number of bytes to map
;
;   EXIT:
;	 If carry flag is set then
;	      ERROR:  Could not map memory
;	 else
;	      If entry ESI != 0 then Memory is mapped
;	      ESI = Map handle (used to free the map region)
;	      EDI = Linear address of map buffer (< 1 meg)
;
;   USES:
;	 ESI, EDI, Flags
;
;==============================================================================
EndDoc

BeginProc V86MMGR_Map_Pages, Service

	test	ecx, ecx			; Q: Anything to map?
	jnz	SHORT V86MMGR_MP_Really_Map_It	;    Y: Do it
	or	edi, -1 			; Linear addr = FFFFFFFF
	movzx	esi, di 			; Handle = 0 pages, -1 lin pg
	;;;;clc (Above OR cleared carry)	; But it worked!
	ret

V86MMGR_MP_Really_Map_It:
	pushad

	mov	eax, esi
	and	eax, 0FFFh
	lea	edi, [eax+ecx+0FFFh]
	shr	edi, 12 			; EDI = # pages to map

	mov	ecx, esi			; Q: Really mapping memory?
	jecxz	SHORT V86MMGR_MP_No_Lock	;    N: Nothing to lock

	shr	ecx, 12 			; Convert to page number
	VMMcall _LinPageLock, <ecx, edi, 0>	; and lock the pages
	test	eax, eax
IFDEF DEBUG
	jnz	SHORT V86_MP_Worked
	Debug_Out "V86 MAPPER ERROR:  Unable to lock memory"
	jmp	V86_MP_Error
V86_MP_Worked:
ELSE
	jz	V86_MP_Error
ENDIF

V86MMGR_MP_No_Lock:
	mov	ecx, edi			; ECX = # pages to map
;
;   Check to see if memory range is already mapped.  If so, just inc map
;   counts.  If ESI = 0 then always claim a new buffer region.
;
	test	esi, esi			; Q: Map nothing?
	jz	SHORT V86_MP_Not_Mapped 	;    Y: Find a new buffer
						;    N: Check for already mapped
	mov	ebx, [V86MMGR_Min_Map_Page]	; Start searching here

V86_MP_Wrong_Page:
	lea	edx, [ebx+ecx-1]		; EDX = Final page for range
	cmp	edx, [V86MMGR_Max_Map_Page]	; Q: Is this in range?
	ja	SHORT V86_MP_Not_Mapped 	;    N: Get out!  Not found!

	mov	edx, esi
	shr	edx, 12 			; EDX = Linear page
	mov	edi, ecx			; EDI = Total # pages to go
	mov	ebp, ebx			; EBP = Base of this search
V86_MP_Find_Map_Loop:
	mov	eax, V86MMGR_Map_Table[ebx*4]
	and	eax, 0FFFFFFh			; Mask off low bits
	cmp	eax, edx			; Q: Correct page?
	jne	SHORT V86_MP_Not_Here		;    N: Start search again
	inc	ebx				;    Y: Bump up to next page
	inc	edx				;	Look for next lin addr
	dec	edi				; Q: All pages found?
	jnz	V86_MP_Find_Map_Loop		;    N: Keep looking
						;    Y: Found it!  Inc counts
	mov	edi, ecx			; Used later to create handle
	mov	ebx, ebp			; EBX = Base page of mapping
V86_MP_Claim_2nd_Loop:
	inc	BYTE PTR V86MMGR_Map_Table[ebx*4][3]
	inc	ebx
	loopd	V86_MP_Claim_2nd_Loop
	mov	ebx, ebp			; EBX = Base page of mapping
	jmp	V86_MP_2nd_Inst 		; Return to caller

V86_MP_Not_Here:
	cmp	edi, ecx			; Q: Did it fail on first page?
	jb	V86_MP_Wrong_Page		;    N: Try page EBX again
	inc	ebx				;    Y: Bump page count
	cmp	ebx, [V86MMGR_Max_Map_Page]	; Q: End of list?
	jb	V86_MP_Wrong_Page

;
;   Locate a region of map space to map pages
;   At this point ESI = LInear address to map and ECX = # PAGES to map
;
V86_MP_Not_Mapped:
	mov	edi, ecx
	mov	eax, [V86MMGR_Max_Map_Page]
V86_MP_Search_Loop:
	movzx	ebx, VMPagesArr[eax*SIZE VM_Page_Struc]
	testreg ebx, V86_MapperInUse
	jz	SHORT V86_MP_Try_Again
	testreg ebx, V86_MapperBusy
	jnz	SHORT V86_MP_Try_Again
	dec	edi
	jz	SHORT V86_MP_Buffer_Found
	jmp	SHORT V86_MP_Next_Page
V86_MP_Try_Again:
	mov	edi, ecx
V86_MP_Next_Page:
	dec	eax
	cmp	eax, [V86MMGR_Min_Map_Page]
	jae	V86_MP_Search_Loop
	jmp	short V86_MP_Error

;
;   Located sufficiently large buffer.	Now claim the pages.
;
V86_MP_Buffer_Found:
	push	eax				; Save lin page number on stack
	mov	edi, ecx			; ECX will be trashed

	mov	bx, V86_MapperBusy		; Assume mapping pages
	test	esi, esi			; Q: Is pointer null?
	jnz	SHORT V86_MP_Map_Pages		;    N: Assumption correct
	or	bx, V86_BufNoMap		; Caller must map pages!
	xor	edx, edx			; Update count = 0!
	jmp	SHORT V86_MP_Claim_Loop
V86_MP_Map_Pages:
	shr	esi, 12 			; ESI = Linear page
	or	esi, 1000000h			; Set bit 0 of high byte of ESI
						; to indicate page mapped once
	mov	edx, [V86MMGR_Update_Count]
	inc	edx
	mov	[V86MMGR_Update_Count], edx
V86_MP_Claim_Loop:
	mov	V86MMGR_Update_Table[eax*4], edx
	mov	V86MMGR_Map_Table[eax*4], esi
IFDEF 0
	mov	V86MMGR_deb_Update_Table[eax*4], edx
	mov	V86MMGR_deb_Map_Table[eax*4], esi
	Queue_Out "mapped #eax @#bl", esi, eax
ENDIF
	or	VMPagesArr[eax*SIZE VM_Page_Struc], bx
	inc	eax
	inc	esi
	loopd	V86_MP_Claim_Loop

;
;   EDI = number of pages mapped, and
;   Page of map buffer is on the stack
;
	sub	[V86_Free_Map_Pages], edi	; Remove pages from free count
	pop	ebx				; EBX = Page of map buffer

;
;   Same as above except EBX = page of map buffer
;   Create a map handle and return in caller's ESI.
;
V86_MP_2nd_Inst:
	mov	eax, edi
	shl	eax, 16
	mov	ax, bx
	xchg	[esp.Pushad_ESI], eax		; Set buffer handle/get lin addr

;
;   Return the linear address of the buffer in EDI.
;
	and	eax, 0FFFh			; Get offset in page
	shl	ebx, 12 			; Shift page # high
	add	eax, ebx			; EAX = Lin addr of mapped mem
	mov	[esp.Pushad_EDI], eax		; Return it to caller

;
;   Update the current VM's page tables.
;
	VMMcall Get_Cur_VM_Handle
	call	V86MMGR_Update_VM_Mapping

;
;   It worked and is mapped.  ESI and EDI are already set in the PUSHAD frame.
;
	popad
	clc
	ret

V86_MP_Error:
	popad
	stc
	ret

EndProc V86MMGR_Map_Pages

BeginDoc
;******************************************************************************
;
;   V86MMGR_Free_Page_Map_Region
;
;   DESCRIPTION:
;	 This service will "unmap" pages that were mapped by the
;	 V86MMGR_Map_Pages service.
;
;   ENTRY:
;	 ESI = Map handle to free
;
;   EXIT:
;	 Old map buffer address contains null memory is invalid
;	 ESI is undefined
;
;   USES:
;	 ESI, Flags
;
;==============================================================================
EndDoc
;
;   Handle in ESI = Map page count in high word, Lin page number in low word
;
BeginProc V86MMGR_Free_Page_Map_Region, Service

	pushad

	movzx	edi, si 			; EDI = Linear page number
	shr	esi, 16 			; ESI = # pages to unmap
	jz	SHORT V86MMGR_FPMR_Exit 	; 0 pages = Easy!  Done!

	push	esi
	VMMcall _GetNulPageHandle
	mov	esi, eax			; ESI = Nul page handle
	pop	ecx				; ECX = # pages to unmap

V86MMGR_FPMR_Release_Loop:
	dec	BYTE PTR V86MMGR_Map_Table[edi*4][3]
	jnz	SHORT V86MMGR_FPMR_Next_Page

	push	ecx

	xor	eax, eax
	mov	V86MMGR_Update_Table[edi*4], eax
	xchg	V86MMGR_Map_Table[edi*4], eax	; Reset map / Get page
	ClrFlag <VMPagesArr[edi*SIZE VM_Page_Struc]>, V86_MapperBusy
	btr	VMPagesArr[edi*SIZE VM_Page_Struc], V86_BufNoMapBit
	jc	SHORT V86MMGR_FPMR_Dont_Unlock

	and	eax, 0FFFFFFh
	VMMcall _LinPageUnlock, <eax, 1, 0>

V86MMGR_FPMR_Dont_Unlock:
;
;   Map the null handle into every VM that it has been mapped into
;
	VMMcall Get_Cur_VM_Handle		; EBX = Current VM handle
V86MMGR_FPMR_Unmap_Loop:
	VMMcall _MapIntoV86, <esi, ebx, edi, 1, 0, 0>
	VMMcall Get_Next_VM_Handle
	VMMcall Test_Cur_VM_Handle
	jne	V86MMGR_FPMR_Unmap_Loop
	pop	ecx
	inc	[V86_Free_Map_Pages]		; One more free page

V86MMGR_FPMR_Next_Page:
	inc	edi
	loopd	V86MMGR_FPMR_Release_Loop

V86MMGR_FPMR_Exit:
	popad
	ret

EndProc V86MMGR_Free_Page_Map_Region

BeginDoc
;******************************************************************************
;
;   V86MMGR_Get_Mapping_Info
;
;   DESCRIPTION:
;	This service  will return information about the current
;	page mapping areas.
;
;   ENTRY:
;	None
;
;   EXIT:
;	CH =  Number  of  pages  reserved  for	global	mapping
;	      (total)
;	CL =  Number of pages available (not in use) for global
;	      mapping
;
;   USES:
;	FLAGS,ECX
;
;==============================================================================
EndDoc
BeginProc V86MMGR_Get_Mapping_Info, Service

	mov	ch, BYTE PTR [V86_Num_Map_Pages]
	mov	cl, BYTE PTR [V86_Free_Map_Pages]
	ret

EndProc V86MMGR_Get_Mapping_Info


IFDEF DEBUG
;******************************************************************************
;
;   V86MMGR_Mapper_Debug_Info
;
;   DESCRIPTION:
;	This procedure is called from V86MMGR.ASM to dump the mapper info to
;	the debugging terminal.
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

BeginProc V86MMGR_Mapper_Debug_Info

	pushad

	Trace_Out "Mapper info will go here when ralphie fixes it!"

	popad
	ret

EndProc V86MMGR_Mapper_Debug_Info
ENDIF

VxD_CODE_ENDS

	END
