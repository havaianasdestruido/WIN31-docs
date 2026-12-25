	TITLE	Win386 Page Memory Manager PAGE table routines
;
;   (C) Copyright MICROSOFT Corp. 1986-1990
;
;   Module:   MEM_PHR.ASM - Page Memory Manager Free Phys region routines
;
;   Version:  0.00
;
;   Date:     6/26/90
;
;   Author:   ARR
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   04/21/88  0.00
;
.lfcond 				; list false conditionals
.386p

	include VMMSYS.inc
	include opttest.inc
	include debug.inc
	include pagemmgr.inc

VMM_DATA_SEG

Extrn	VMM_PD_Base:dword	; Linear addr of Page directory
Extrn	PhysToFTEMapPtr:dword	; Phys addr -> FTE index
Extrn	PhysToFTEMapPtrEnd:dword; End of PhysToFTEMapPtr
Extrn	SzPhysToFTE:dword	; Size of PhysToFTEMapPtr array
Extrn	Unlock_Count:dword	; Number of pages that are unlocked
Extrn	MMGR_InitComplete:byte	; Flag about init pages being released
Extrn	PagerType:byte		; Flag about pager type
Extrn	MMGRPgFlags:dword	; Paging flags
Extrn	PHYSLIN_PG_List:dword	; Pages used to build PDEs
Extrn	PageFTE_Base:dword	; Linear address of PageFTE array
Extrn	EndFTEs:dword		; Linear address of end of PageFTE array
Extrn	MMGR_BusyFTE:dword	; Busy FTE addr

	public	Free_List,Last_Free_Place,Free_Count,Real_Free_Count
Free_List	dd	0FFFFFFFFH	; Pointer to free list
Last_Free_Place dd	0FFFFFFFFH	; Locus Pointer to free list
Free_Count	dd	0		; Number of phys pages on free list
Real_Free_Count dd	0		; Number of phys pages actually on free list

;
; Note that the Free Physical region starts at the TOP of the Phys linear region
;   and grows DOWN. The Phys Linear region starts at the bottom and grows UP.
;
; NOTE also that since these pointers are PD pointers, the inherant
;	"granularity" of the Free Physical region is 4Meg
;
	public CurPhysRegPDStart,CurPhysRegPDEnd
	public CurPhysRegLPgStart,CurPhysRegLPgEnd,FreePhysATStart

CurPhysRegPDStart	dd	0	; Current pointer to PD of
					;   start of free physical region
CurPhysRegPDEnd 	dd	0	; Current pointer to PD of
					;   end of free physical region

FreePhysATStart 	dd	0	; Count of pages at the start
					;   of the CurPhysRegPDStart
					;   PDE page table that are
					;   free.

CurPhysRegLPgStart	dd	0	; CurPhysRegPDStart as a page # +
					;   FreePhysATStart = Lin Page # of
					;   first page of Free Physical Region
CurPhysRegLPgEnd	dd	0	; CurPhysRegPDEnd as a linear page #

;
; Free Phys call back structure
;
PPCBack 	STRUC
  CBNext	dd	?
  CBAddr	dd	?
PPCBack 	ENDS
;
; Call backs
;
CBGIVE		EQU	0
CBTAKE		EQU	1

PPCBGive		dd	0	; Give page call back head
PPCBTake		dd	0	; Take page call back head

IFDEF DEBUG
	PUBLIC	Free_Hold_Count
Free_Hold_Count 	dd	0
ENDIF

VMM_DATA_ENDS

VMM_CODE_SEG

IFDEF DEBUG
Extrn	SchedPageOut:near
ENDIF

;
; _MapFreePhysReg(LinPgNum,nPages,flags)
;
;
BeginProc _MapFreePhysReg, high_freq, SERVICE
	enter	0,0

MFPRLinPg  equ	 dword ptr [ebp+8]
MFPRnPgs   equ	 dword ptr [ebp+12]
MFPRflags  equ	 dword ptr [ebp+16]

	push	esi
	push	edi
	push	ebx

	debug_out "_MapFreePhysReg service disabled"

	jmp	short MFPRFail

;;;;IFDEF DEBUG
;;;;	    call    SchedPageOut
;;;;ENDIF
;;;;IFDEF DEBUG
;;;;	    test    MFPRflags,(NOT(PageFixed))
;;;;	    jz	    short MFPR10
;;;;	    debug_out "Invalid flags set _MapFreePhysReg"
;;;;MFPR10:
;;;;ENDIF
;;;;	;
;;;;	; Validate call being made at approp time.
;;;;	;
;;;;	    cmp     [MMGR_InitComplete],0   ; Is this allowed?
;;;;IFDEF DEBUG
;;;;	    jne     short MFPR001
;;;;	    debug_out "_MapFreePhysReg before INIT complete"
;;;;MFPR001:
;;;;ENDIF
;;;;	    je	    DEBFAR MFPRFail
;;;;	;
;;;;	; Validate that there are enough pages on the real free list
;;;;	;   to satisfy this request.
;;;;	;
;;;;	    mov     ecx,MFPRnPgs
;;;;	    cmp     ecx,[Real_Free_Count]
;;;;IFDEF DEBUG
;;;;	    jbe     short MFPR15
;;;;	    debug_out "Insufficient pages on free list _MapFreePhysReg"
;;;;MFPR15:
;;;;ENDIF
;;;;	    ja	    DEBFAR MFPRFail
;;;;	;
;;;;	; Validate that PageFixed locking down is OK if specified
;;;;	;
;;;;	    testmem MFPRflags,PageFixed
;;;;	    jnz     DEBFAR MFPRIsFixed
;;;;MFPRNotFixed:
;;;;	;
;;;;	; Validate the input range is a valid Free Physical region
;;;;	;
;;;;	    mov     edx,MFPRLinPg
;;;;
;;;;	    call    MapFPRPTE
;;;;IFDEF DEBUG
;;;;	    jnc     short MFPR20
;;;;	    debug_out "Invalid range _MapFreePhysReg"
;;;;MFPR20:
;;;;ENDIF
;;;;	    jc	    DEBFAR MFPRFail
;;;;	    xchg    edi,esi
;;;;MFPRDoPage:
;;;;IFDEF DEBUG
;;;;	    testmem [edi],P_PRES
;;;;	    jz	    short MFPR60
;;;;	    trace_out "WARNING: Free Physical Region state error in _MapFreePhysReg"
;;;;	    trace_out "         You are mapping over a region which is already mapped."
;;;;	    trace_out "         This will cause loss of free pages."
;;;;	    push    eax
;;;;	    push    edx
;;;;	    mov     eax,edi
;;;;	    and     eax,00000FFFh
;;;;	    shr     eax,2		    ; offset in PDE
;;;;	    mov     edx,esi
;;;;	    sub     edx,[VMM_PD_Base]
;;;;	    shr     edx,2		    ; PD index of first page in PDE
;;;;	    shl     edx,10		    ; PD index to Page #
;;;;	    add     edx,eax
;;;;	    debug_out "         Page at [#EDI], linear page number #EDX"
;;;;	    pop     edx
;;;;	    pop     eax
;;;;MFPR60:
;;;;ENDIF
;;;;	    call    GetFreePageNoCounts
;;;;IFDEF DEBUG
;;;;	    jnc     short MFPR70
;;;;	    debug_out "Unexpected failure of GetFreePageNoCounts in _MapFreePhysReg"
;;;;MFPR70:
;;;;ENDIF
;;;;	    mov     dword ptr [ebx],0FEED0000h
;;;;	    or	    eax,(P_AVAIL+PgT_SYS)
;;;;	    cld
;;;;	    stosd
;;;;	    dec     ecx
;;;;	    jnz     MFPRDoPage
;;;;	    or	    edx,edx
;;;;	    jnz     short MFPRNextPDE
;;;;MFPRDoneOK:
;;;;	    xor     eax,eax
;;;;	    dec     eax
MFPRDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

MFPRFail:
	xor	eax,eax
	jmp	short MFPRDone

;;;;MFPRIsFixed:
;;;;	;
;;;;	; ECX = MFPRnPgs which is count of pages to map fixed.
;;;;	;   Note that we have already checked for there being at least
;;;;	;   this many pages on the real free list.
;;;;	;
;;;;	    mov     eax,[Unlock_Count]
;;;;	    cmp     [PagerType],1	    ; Is this No Pager?
;;;;	    jne     short MFPRUsUnlkCnt     ; No, use Unlock_Count for check
;;;;	;
;;;;	; In no pager case this cmp is done against adjusted Free_Count
;;;;	;   instead of Unlock_Count (note that in this case we MUST still
;;;;	;   do the MMGR_UNLOCK_RESERVE adjustment because Alloc_Demand_Page
;;;;	;   maintains the MMGR_UNLOCK_RESERVE unlocked pool even if there
;;;;	;   isn't a pager).
;;;;	;
;;;;	    mov     eax,[Free_Count]
;;;;MFPRUsUnlkCnt:
;;;;	    sub     eax,MMGR_UNLOCK_RESERVE
;;;;	    jc	    short MFPRFail
;;;;	    cmp     ecx,eax
;;;;	    ja	    short MFPRFail
;;;;	;
;;;;	; Make the adjustment to Free_Count and Unlock_Count as this is
;;;;	;   basically a fixed allocation (don't expect to see these pages
;;;;	;   ever again).
;;;;	;
;;;;	    sub     [Free_Count],ecx
;;;;IFDEF DEBUG
;;;;	    jnc     short MFPRD100
;;;;	    debug_out "Unexpected Free_Count underflow _MapFreePhysReg"
;;;;MFPRD100:
;;;;ENDIF
;;;;	    sub     [Unlock_Count],ecx
;;;;	    jmp     MFPRNotFixed
;;;;
;;;;MFPRNextPDE:
;;;;	;
;;;;	; Note that ECX == 0 here
;;;;	;
;;;;	    add     esi,4
;;;;	    mov     edi,dword ptr [esi]
;;;;IFDEF DEBUG
;;;;	    testreg edi,P_PRES
;;;;	    jnz     short MFPR50
;;;;	    debug_out "Next PDE for region is not present _MapFreePhysReg"
;;;;MFPR50:
;;;;ENDIF
;;;;	    and     edi,0FFFFF000h	    ; Mask to address
;;;;	    add     edi,[PhysLinearBase]
;;;;	    cmp     edx,1024
;;;;	    ja	    short MFPRCntAdj
;;;;	    xchg    ecx,edx		    ; Cnt left to ECX, EDX = 0
;;;;	    jmp     MFPRDoPage
;;;;
;;;;MFPRCntAdj:
;;;;	    mov     ecx,1024
;;;;	    sub     edx,ecx
;;;;	    jmp     MFPRDoPage

EndProc _MapFreePhysReg

;
; _UnmapFreePhysReg(LinPgNum,nPages,flags)
;
;
BeginProc _UnmapFreePhysReg, high_freq, SERVICE
	enter	0,0

UMPRLinPg  equ	 dword ptr [ebp+8]
UMPRnPgs   equ	 dword ptr [ebp+12]
UMPRflags  equ	 dword ptr [ebp+16]

	push	esi
	push	edi
	push	ebx

	debug_out "_UnmapFreePhysReg service disabled"

	jmp	short UMPRFail

;;;;IFDEF DEBUG
;;;;	    call    SchedPageOut
;;;;ENDIF
;;;;IFDEF DEBUG
;;;;	    cmp     UMPRflags,0
;;;;	    jz	    short UMPR10
;;;;	    debug_out "Non-zero flags _UnmapFreePhysReg"
;;;;UMPR10:
;;;;ENDIF
;;;;	;
;;;;	; Validate call being made at approp time.
;;;;	;
;;;;	    cmp     [MMGR_InitComplete],0   ; Is this allowed?
;;;;IFDEF DEBUG
;;;;	    jne     short UMPR001
;;;;	    debug_out "_UnmapFreePhysReg before INIT complete"
;;;;UMPR001:
;;;;ENDIF
;;;;	    je	    DEBFAR UMPRFail
;;;;	;
;;;;	; Validate the input range is a valid Free Physical region
;;;;	;
;;;;	    mov     edx,UMPRLinPg
;;;;	    mov     ecx,UMPRnPgs
;;;;
;;;;	    call    MapFPRPTE
;;;;IFDEF DEBUG
;;;;	    jnc     short UMPR20
;;;;	    debug_out "Invalid range _UnmapFreePhysReg"
;;;;UMPR20:
;;;;ENDIF
;;;;	    jc	    DEBFAR UMPRFail
;;;;UMPRDoPage:
;;;;	    cld
;;;;	    lodsd
;;;;	    testreg eax,P_PRES
;;;;IFDEF DEBUG
;;;;	    jnz     short UMPR30
;;;;	    trace_out "WARNING: Free Physical Region state error in _UnmapFreePhysReg"
;;;;	    trace_out "         You are unmapping a region which isn't mapped."
;;;;	    push    eax
;;;;	    push    edx
;;;;	    lea     eax,[esi-4]
;;;;	    and     eax,00000FFFh
;;;;	    shr     eax,2		    ; offset in PDE
;;;;	    mov     edx,edi
;;;;	    sub     edx,[VMM_PD_Base]
;;;;	    shr     edx,2		    ; PD index of first page in PDE
;;;;	    shl     edx,10		    ; PD index to Page #
;;;;	    add     edx,eax
;;;;	    debug_out "         Page at [#ESI - 4], linear page number #EDX"
;;;;	    pop     edx
;;;;	    pop     eax
;;;;	    testreg eax,P_PRES
;;;;UMPR30:
;;;;ENDIF
;;;;	    jz	    short UMPRSkpPg
;;;;	    push    esi
;;;;	    push    edi
;;;;	    push    ecx
;;;;IFDEF DEBUG
;;;;	    mov     ebx,eax
;;;;	    shr     ebx,12
;;;;	    shl     ebx,2
;;;;	    add     ebx,[PhysToFTEMapPtr]
;;;;	    cmp     dword ptr [ebx],0FEED0000h
;;;;	    je	    short UMPR35
;;;;	    debug_out "Page does not have free phys mark _UnmapFreePhysReg"
;;;;UMPR35:
;;;;ENDIF
;;;;	    mov     edi,eax
;;;;	    call    PutOnFreeSortNoCounts
;;;;IFDEF DEBUG
;;;;	    jnz     short UMPR40
;;;;	    debug_out "Page already on free list _UnmapFreePhysReg"
;;;;UMPR40:
;;;;ENDIF
;;;;	    pop     ecx
;;;;	    pop     edi
;;;;	    pop     esi
;;;;UMPRSkpPg:
;;;;	    dec     ecx
;;;;	    jnz     UMPRDoPage
;;;;	    or	    edx,edx
;;;;	    jnz     short UMPRNextPDE
;;;;UMPRDoneOK:
;;;;	    xor     eax,eax
;;;;	    dec     eax
UMPRDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

UMPRFail:
	xor	eax,eax
	jmp	short UMPRDone

;;;;UMPRNextPDE:
;;;;	;
;;;;	; Note that ECX == 0 here
;;;;	;
;;;;	    add     edi,4
;;;;	    mov     esi,dword ptr [edi]
;;;;IFDEF DEBUG
;;;;	    testreg esi,P_PRES
;;;;	    jnz     short UMPR50
;;;;	    debug_out "Next PDE for region is not present _UnmapFreePhysReg"
;;;;UMPR50:
;;;;ENDIF
;;;;	    and     esi,0FFFFF000h	    ; Mask to address
;;;;	    add     esi,[PhysLinearBase]
;;;;	    cmp     edx,1024
;;;;	    ja	    short UMPRCntAdj
;;;;	    xchg    ecx,edx		    ; Cnt left to ECX, EDX = 0
;;;;	    jmp     UMPRDoPage
;;;;
;;;;UMPRCntAdj:
;;;;	    mov     ecx,1024
;;;;	    sub     edx,ecx
;;;;	    jmp     UMPRDoPage

EndProc _UnmapFreePhysReg

;
; _XchgFreePhysReg(LinPgNum,PhysAddr,flags)
;
;
BeginProc _XchgFreePhysReg, high_freq, Async_Service
	enter	0,0

XPRLinPg   equ	 dword ptr [ebp+8]
XPRPhysAdd equ	 dword ptr [ebp+12]
XPRflags   equ	 dword ptr [ebp+16]

	push	esi
	push	edi
	push	ebx

	debug_out "_XchgFreePhysReg service disabled"

	jmp	short XPRFail

;;;;IFDEF DEBUG
;;;;	    cmp     XPRflags,0
;;;;	    jz	    short XPR10
;;;;	    debug_out "Non-zero flags _XchgFreePhysReg"
;;;;XPR10:
;;;;ENDIF
;;;;	;
;;;;	; Validate call being made at approp time.
;;;;	;
;;;;	    cmp     [MMGR_InitComplete],0   ; Is this allowed?
;;;;IFDEF DEBUG
;;;;	    jne     short XPR001
;;;;	    debug_out "_XchgFreePhysReg before INIT complete"
;;;;XPR001:
;;;;ENDIF
;;;;	    je	    DEBFAR XPRFail
;;;;	;
;;;;	; Validate the input range is a valid Free Physical region
;;;;	;
;;;;	    mov     edx,XPRLinPg
;;;;	    xor     ecx,ecx
;;;;	    inc     ecx
;;;;	    call    MapFPRPTE
;;;;IFDEF DEBUG
;;;;	    jnc     short XPR20
;;;;	    debug_out "Invalid LinPg _XchgFreePhysReg"
;;;;XPR20:
;;;;ENDIF
;;;;	    jc	    DEBFAR XPRFail
;;;;	    mov     eax,XPRPhysAdd
;;;;	    mov     ecx,0FEED0000h	    ; The magic Free Phys PhysToFTE map val
;;;;	    mov     ebx,eax
;;;;	    or	    eax,eax
;;;;IFDEF DEBUG
;;;;	    jnz     short XPR30
;;;;	    testmem [esi],P_PRES
;;;;	    jnz     short XPR30a
;;;;	    debug_out "Page is already not present _XchgFreePhysReg"
;;;;XPR30a:
;;;;	    or	    eax,eax
;;;;XPR30:
;;;;ENDIF
;;;;	    jz	    short XPRSetLink
;;;;	;
;;;;	; This is PhysAddrToFTEPtr pulled apart
;;;;	;
;;;;	    shr     ebx,12
;;;;	    cmp     ebx,[SzPhysToFTE]
;;;;	    jae     DEBFAR XPRFail1
;;;;	    shl     ebx,2
;;;;	    add     ebx,[PhysToFTEMapPtr]
;;;;	    mov     edx,dword ptr [ebx]
;;;;	;
;;;;	; There are two valid things for edx to be:
;;;;	;
;;;;	;   o A FTE back link, in this case the FTE better be busy
;;;;	;	(this is a change phys addr call from PageSwap)
;;;;	;
;;;;	;   o The magic Free Phys mark, 0FEED0000h, which indicates that the
;;;;	;	page is currently part of Free Phys regions.
;;;;	;
;;;;	    cmp     edx,ecx
;;;;	    je	    short XPRDoXchgSetPrs
;;;;
;;;;	    Assert_PFT_Entry edx
;;;;
;;;;	    jc	    short XPRFail1
;;;;	    cmp     edx,[MMGR_BusyFTE]
;;;;	    jne     short XPRFail1
;;;;	    xchg    ecx,dword ptr [ebx]
;;;;XPRDoXchgSetPrs:
;;;;	    and     eax,0FFFFF000h
;;;;	    or	    eax,(P_AVAIL+PgT_SYS)
;;;;XPRSetLink:
;;;;	    mov     ebx,dword ptr [esi]
;;;;	    shr     ebx,12
;;;;	    shl     ebx,2
;;;;	    add     ebx,[PhysToFTEMapPtr]
;;;;IFDEF DEBUG
;;;;	    or	    eax,eax
;;;;	    jnz     short XPR70
;;;;	    cmp     dword ptr [ebx],ecx
;;;;	    je	    short XPR70
;;;;	    debug_out "For PhysAddr == 0 call, Phys To FTE map entry is not #ECX _XchgFreePhysReg"
;;;;XPR70:
;;;;ENDIF
;;;;	    mov     dword ptr [ebx],ecx
;;;;XPRDoXchg:
;;;;	    xchg    eax,dword ptr [esi]
;;;;IFDEF DEBUG
;;;;	    testreg eax,P_PRES
;;;;	    jnz     short XPR40
;;;;	    or	    eax,eax
;;;;	    jz	    short XPR40
;;;;	    debug_out "Prev not present page does not have value 0 _XchgFreePhysReg"
;;;;XPR40:
;;;;ENDIF
XPRDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

;;;;XPRFail1:
;;;;	    debug_out "PhysAddr argument #EAX is bad _XchgFreePhysReg"
XPRFail:
	xor	eax,eax
	dec	eax
	jmp	short XPRDone


EndProc _XchgFreePhysReg

;;;;;**
;;;;;
;;;;; MapFPRPTE
;;;;;
;;;;; ENTRY:
;;;;;	    EDX = Starting linear page number
;;;;;	    ECX = Count of pages
;;;;;
;;;;; EXIT:
;;;;;	    Carry Set
;;;;;		Bad range
;;;;;	    Carry Clear
;;;;;		ESI -> PTE for page EDX
;;;;;		EDI -> PDE for page EDX
;;;;;		ECX = Count of PTEs to examine at ESI
;;;;;		EDX = Count of PTEs "left" after ECX pages (these PTEs start
;;;;;		       at the beginning of the page table pointed to by the
;;;;;		       next PDE.
;;;;;
;;;;; USES:
;;;;;	    ALL but SEGS,EBP,EBX
;;;;;
;;;;BeginProc MapFPRPTE, high_freq
;;;;
;;;;	    or	    ecx,ecx
;;;;IFDEF DEBUG
;;;;	    jnz     short MFP20
;;;;	    debug_out "0 pages MapFPRPTE"
;;;;MFP20:
;;;;ENDIF
;;;;	    jz	    DEBFAR MFPFail
;;;;	    mov     eax,edx
;;;;	    add     eax,ecx
;;;;	    cmp     edx,[CurPhysRegLPgStart]
;;;;IFDEF DEBUG
;;;;	    jae     short MFP30
;;;;	    debug_out "Start of range, #EDX -> #EAX, is out of bounds MapFPRPTE"
;;;;MFP30:
;;;;ENDIF
;;;;	    jb	    DEBFAR MFPFail
;;;;	    cmp     eax,[CurPhysRegLPgEnd]
;;;;IFDEF DEBUG
;;;;	    jae     short MFP40
;;;;	    debug_out "End of range, #EDX -> #EAX, is out of bounds MapFPRPTE"
;;;;MFP40:
;;;;ENDIF
;;;;	    ja	    short MFPFail
;;;;	    mov     eax,edx
;;;;	    shr     eax,10		    ; Page # to PD index
;;;;	    mov     edi,[VMM_PD_Base]
;;;;	    lea     edi,[edi][eax*4]
;;;;	    mov     esi,dword ptr [edi]
;;;;IFDEF DEBUG
;;;;	    testreg esi,P_PRES
;;;;	    jnz     short MFP50
;;;;	    debug_out "PDE for page #EDX is not present MapFPRPTE"
;;;;MFP50:
;;;;ENDIF
;;;;	    and     esi,0FFFFF000h	    ; Mask to address
;;;;	    add     esi,[PhysLinearBase]
;;;;	    and     edx,000003FFh	    ; Mask to Page Table index for page
;;;;	    lea     esi,[esi][edx*4]	    ; Point to first PTE
;;;;	    sub     edx,1024
;;;;	    neg     edx 		    ; Number of PTEs at ESI
;;;;	    cmp     edx,ecx
;;;;	    jae     short MFPNoLeft
;;;;	    sub     ecx,edx		    ; EDX is count at ESI
;;;;					    ;  ECX is count left for next PDE
;;;;					    ; KNOW this SUB clears carry
;;;;	    xchg    edx,ecx		    ; Flip counts to correct return
;;;;	    jmp     short MFPDone
;;;;
;;;;MFPNoLeft:
;;;;	    xor     edx,edx		    ; clears carry
;;;;MFPDone:
;;;;	    ret
;;;;
;;;;MFPFail:
;;;;	    stc
;;;;	    jmp     short MFPDone
;;;;
;;;;EndProc MapFPRPTE


;
; PutOnFreeSort - Put page onto free list in sorted order
;
; ENTRY:
;	edi -> Physical address of page to put on free list
;	edx == 0 if unlock Count is to be incremented (locked page put on
;						       free list)
;	edx != 0 if unlock Count is NOT to be incremented (unlocked page put
;						       on free list)
; EXIT:
;	Page on free list
;	Free_Count adjusted
;	Unlock_Count adjusted
; USES:
;	Flags
;
BeginProc PutOnFreeSort,PUBLIC

	pushad

	call	PutOnFreeSortNoCounts

IFDEF DEBUG
	jnz	short POFSD10
	debug_out "Page #EDI already on free list PutOnFreeSort"
POFSD10:
ENDIF
	jz	short POFSPp
	inc	[Free_Count]
	or	edx,edx 		; Increment unlock count?
	jnz	short POFSPp		; no
	inc	[Unlock_Count]
   ;
   ; Give to free phys if approp
   ;
POFSPp:
	cmp	[MMGR_InitComplete],0	; Time yet?
	je	short POFSDone		; No
	mov	esi,[PPCBGive]		; Start doing call backs here
	or	esi,esi 		; Anyone to call?
	jz	short POFSDone		; No
POFSPPLp:
	mov	ecx,[Real_Free_Count]	; Anything left on list to give?
	jecxz	POFSetNext		; No
	push	esi
	mov	eax,CBGIVE
	call	[esi.CBAddr]
	pop	esi
	mov	esi,[esi.CBNext]	; Next
	jc	short POFSetNext
	cmp	esi,[PPCBGive]		; Gone all the way around?
	jne	short POFSPPLp		; No, keep going
    ;
    ; In case where we have gone all the way around list, set start
    ;	to next guy so that next time we start at a different guy.
    ;
	mov	esi,[esi.CBNext]
POFSetNext:
	mov	[PPCBGive],esi
POFSDone:
	popad
	ret

EndProc PutOnFreeSort

;
; PutOnFreeSortNoCounts - Put page onto free list in sorted order
;
; ENTRY:
;	edi -> Physical address of page to put on free list
;
; EXIT:
;	Page on free list
;	Zero Set
;	    Page was ALREADY on free list
;	Zero ReSet
;	    Page was added to free list
;
; USES:
;	ALL but SEGS,EBP,EDI,EDX
;
BeginProc PutOnFreeSortNoCounts

	xor	ebx,ebx
	dec	ebx			; EBX = -1
	mov	ecx,edi
	shr	ecx,12
IFDEF DEBUG
	cmp	ecx,[SzPhysToFTE]
	jb	short POFSDX10
	debug_out "PhysToFTEMap overflow page # #ECX to big PutOnFreeSortNoCounts"
POFSDX10:
ENDIF
	shl	ecx,2
	add	ecx,[PhysToFTEMapPtr]
	mov	esi,[Free_List]
	mov	eax,[Last_Free_Place]
	inc	eax
	jz	DEBFAR POFSStart
	dec	eax
IFDEF DEBUG
	cmp	eax,[PhysToFTEMapPtr]
	jb	short POFS00
	cmp	eax,[PhysToFTEMapPtrEnd]
	jb	short POFS05
POFS00:
	debug_out "Last_Free_Place #eax garbled PutOnFreeSortNoCounts"
POFS05:
ENDIF
	cmp	ecx,eax
IFDEF DEBUG
	jne	short POFS08
	debug_out "YIPE 3 already on free list #edi = Last Place PutOnFreeSortNoCounts"
POFS08:
ENDIF
	je	DEBFAR POFSDoneNC	; ALREADY ON LIST! Zero set if jmp
	jb	short POFSStart 	; Scan list from start
	mov	ebx,eax
	mov	esi,[eax]
	cmp	esi,0FFFFFFFFh
	je	DEBFAR POFSInsertHere
IFDEF DEBUG
	cmp	esi,[PhysToFTEMapPtr]
	jb	short POFS100
	cmp	esi,[PhysToFTEMapPtrEnd]
	jb	short POFS200
POFS100:
	debug_out "Free list garbled 1 PutOnFreeSortNoCounts"
POFS200:
ENDIF
	cmp	ecx,esi
	ja	short POFSSortLp	; Scan starting at Last_Free_Place
IFDEF DEBUG
	jne	short POFS300
	debug_out "YIPE 4 already on free list #edi PutOnFreeSortNoCounts"
POFS300:
ENDIF
	je	DEBFAR POFSDoneNC	; ALREADY ON LIST! Zero set if jmp
	jmp	short POFSInsertHere

POFSSortLp:
	mov	ebx,esi
	mov	esi,[esi]
POFSStart:
	cmp	esi,0FFFFFFFFh
	je	short POFSInsertHere
IFDEF DEBUG
	cmp	esi,[PhysToFTEMapPtr]
	jb	short POFS10
	cmp	esi,[PhysToFTEMapPtrEnd]
	jb	short POFS20
POFS10:
	debug_out "Free list garbled 2 PutOnFreeSortNoCounts"
POFS20:
ENDIF
	cmp	ecx,esi
	ja	short POFSSortLp
IFDEF DEBUG
	jne	short POFS30
	debug_out "YIPE 1 already on free list #edi PutOnFreeSortNoCounts"
POFS30:
ENDIF
	je	short POFSDoneNC	; ALREADY ON LIST! Zero set if jmp
POFSInsertHere:
	inc	ebx
	jz	short POFSNewHead
	dec	ebx
	mov	[ebx],ecx
	mov	[ecx],esi
	mov	[Last_Free_Place],ecx
	jmp	short POFSDoCnt

POFSNewHead:
	cmp	esi,ecx
IFDEF DEBUG
	jne	short POFS40
	debug_out "YIPE 2 already on free list #edi PutOnFreeSortNoCounts"
POFS40:
ENDIF
	je	short POFSDoneNC	; ALREADY ON LIST! Zero set if jmp
	mov	[ecx],esi
	mov	[Free_list],ecx
	mov	[Last_Free_Place],0FFFFFFFFh
POFSDoCnt:
	inc	[Real_Free_Count]	; This RESETs zero
POFSDoneNC:
	ret

EndProc PutOnFreeSortNoCounts

;
; Get_Free_page - Get page off free list
;
; ENTRY:
;	edx == 0 if page will be locked  (check unlock reserve count)
;	edx != 0 if page will not be locked
; EXIT:
;	Carry Set
;	    Error
;	Carry Clear
;	    Page off free list
;	    Free_Count adjusted
;	    Unlock_Count adjusted
;	    EAX is phys address of page low 12 bits are 0
;	    EBX -> PhysToFTEMapPtr entry for page
; USES:
;	EAX,EBX,FLAGS
;
BeginProc Get_Free_Page,PUBLIC

	cmp	[Free_Count],1
	jb	DEBFAR GFPDone		; Carry set if jump
	or	edx,edx
	jnz	short GFPNoLock
	cmp	[Unlock_Count],MMGR_UNLOCK_RESERVE+1
	jb	DEBFAR GFPDone		; Carry set if jump
	dec	[Unlock_Count]
GFPNoLock:
	dec	[Free_Count]
IFDEF DEBUG
	btr	[MMGRPgFlags],MMGRPF_GFPRecallBit
ENDIF
GFPTkPg:
	call	GetFreePageNoCounts
	jnc	short GFPDone
    ;
    ; Take page from free phys guys
    ;
	cmp	[MMGR_InitComplete],0	; Time yet?
	stc
	je	short GFPDone		; No
	mov	ebx,[PPCBTake]		; Start doing call backs here
	or	ebx,ebx 		; Anyone to call?
	stc
	je	short GFPDone		; No
GFPPPLp:
	pushad
	mov	ecx,1
	mov	eax,CBTAKE
	call	[ebx.CBAddr]
	popad
	jnc	short ChkDn
    ;
    ; This guy says he gave us a page. Set next up and grab the page
    ;
	mov	ebx,[ebx.CBNext]
	mov	[PPCBTake],ebx
IFDEF DEBUG
	bts	[MMGRPgFlags],MMGRPF_GFPRecallBit
	jnc	short GFPTkPg
	debug_out "Doing second Free Phys call back in Get_Free_Page"
ENDIF
	jmp	short GFPTkPg

ChkDn:
	mov	ebx,[ebx.CBNext]	; Next
	cmp	ebx,[PPCBTake]		; Gone all the way around?
	jne	short GFPPPLp		; No, keep going
    ;
    ; In case where we have gone all the way around list, set start
    ;	to next guy so that next time we start at a different guy.
    ;
	mov	ebx,[ebx.CBNext]
	mov	[PPCBTake],ebx
	stc
GFPDone:
	ret

EndProc Get_Free_Page


;
; GetFreePageNoCounts - Get page off free list
;
; ENTRY:
;	None
; EXIT:
;	Carry Set
;	    Error (free list empty)
;	Carry Clear
;	    Page off free list
;	    EAX is phys address of page low 12 bits are 0
;	    EBX -> PhysToFTEMapPtr entry for page
; USES:
;	EAX,EBX,FLAGS
;
BeginProc GetFreePageNoCounts

	mov	ebx,[Free_List]
	inc	ebx
	stc				; Assume error
	jz	short GFPNCDone
	dec	ebx
IFDEF DEBUG
	cmp	[Real_Free_Count],0
	jne	short GFP01
	debug_out "Free list has entries but Real_Free_Count == 0 GetFreePageNoCounts"
GFP01:
	cmp	ebx,[PhysToFTEMapPtr]
	jb	short GFP05
	cmp	ebx,[PhysToFTEMapPtrEnd]
	jb	short GFP10
GFP05:
	debug_out "Free list garbled GetFreePageNoCounts"
GFP10:
ENDIF
	mov	eax,[ebx]
	mov	[Free_List],eax
	mov	[Last_Free_Place],0FFFFFFFFH
	mov	eax,ebx
	sub	eax,[PhysToFTEMapPtr]
;;;;	    shr     eax,2		    ; Page #
;;;;	    shl     eax,12		    ; Address
;;;; Combine above instructions
	shl	eax,10
	dec	[Real_Free_Count]
	clc
GFPNCDone:
	ret

EndProc GetFreePageNoCounts


IFDEF DEBUG

;
; Validate_Free_List - Validate integrity of free list
;
; ENTRY:
;	None
; EXIT:
;	None
; USES:
;	FLAGS
;
BeginProc Validate_Free_List,PUBLIC

	pushad
	xor	esi,esi
	mov	ebx,[Last_Free_Place]
	xor	ecx,ecx
	mov	edx,ecx
	dec	edx
	mov	eax,[Free_List]
VFL_ChkLp:
	inc	eax
	jz	VFLChkCnt
	dec	eax
	cmp	eax,[PhysToFTEMapPtr]
	jae	short VFLOK1
	debug_out "Bad Free list 1 link after #ecx links [#edx] = #eax Validate_Free_List"
VFLOK1:
	cmp	eax,[PhysToFTEMapPtrEnd]
	jb	short VFLOK2
	debug_out "Bad Free list 2 link after #ecx links [#edx] = #eax Validate_Free_List"
VFLOK2:
	inc	ecx
	mov	edx,eax
	cmp	edx,ebx
	jnz	short VFLNotSp
	or	esi,esi
	jz	short VFLSetSp
	debug_out "Bad Free list Last_Place #ebx found #edx and #esi Validate_Free_List"
VFLSetSp:
	mov	esi,ebx
VFLNotSp:
	mov	eax,[eax]
	cmp	ecx,[SzPhysToFTE]
	jb	short VFL_ChkLp
	debug_out "Free list has circular link #ecx >= SzPhysToFTE Validate_Free_List"
	jmp	VFL_ChkLp

VFLChkCnt:
	or	esi,esi
	jnz	short VFLSptOk
	inc	ebx
	jz	short VFLSptOk
	dec	ebx
	debug_out "Did not find Last_Place #ebx on free list Validate_Free_List"
VFLSptOk:
	mov	edx,[Unlock_Count]
	cmp	ecx,edx
	jbe	short VFLUnlOK
	debug_out "Free list of length #ecx, Unlock_Count = #edx Validate_Free_List"
VFLUnlOK:
	mov	edx,[Real_Free_Count]
	cmp	ecx,edx
	jz	short VFLChkPP
	debug_out "Free list of length #ecx, Real_Free_Count = #edx Validate_Free_List"
VFLChkPP:
	xor	ebx,ebx
	mov	edx,[CurPhysRegLPgStart]
	cmp	edx,[CurPhysRegLPgEnd]
	jae	short VFLPPDone

	mov	edi,[CurPhysRegPDStart]
	mov	ecx,[FreePhysATStart]
VFLExamPD:
	mov	esi,dword ptr [edi]
IFDEF DEBUG
	testreg esi,P_PRES
	jnz	short VFL50
	debug_out "PDE is not present for free phys region Validate_Free_List"
VFL50:
ENDIF
	and	esi,0FFFFF000h		; Mask to address
	add	esi,[PhysLinearBase]
	lea	esi,[esi][ecx*4]	; Point to first PTE
	sub	ecx,1024
	neg	ecx			; Number of PTEs at ESI
VFLExamPT:
	cld
	lodsd
	testreg eax,P_PRES
	jz	short VFLSkipPg
	inc	ebx
VFLSkipPg:
	inc	edx
	loop	VFLExamPT
	cmp	edx,[CurPhysRegLPgEnd]
	jae	short VFLPPDone
	add	edi,4
	jmp	short VFLExamPD 	; ECX is 0

VFLPPDone:
	add	ebx,[Real_Free_Count]
	mov	edx,[Free_Count]
	cmp	ebx,edx
	jz	short VFLDone
	debug_out "(Free list + Free phys) of length #ebx, Free_Count = #edx Validate_Free_List"
VFLDone:
	popad
	ret

EndProc Validate_Free_List

ENDIF

VMM_CODE_ENDS

VMM_ICODE_SEG

;
; _SetFreePhysRegCalBk(CbAddr,flags)
;
;
BeginProc _SetFreePhysRegCalBk,SERVICE

	enter	0,0

SFPRCbAddr equ	 dword ptr [ebp+8]
SFPRflags  equ	 dword ptr [ebp+12]

	push	esi
	push	edi
	push	ebx

	debug_out "_SetFreePhysRegCalBk service disabled"

	jmp	short SFPRFail

;;;;IFDEF DEBUG
;;;;	    call    SchedPageOut
;;;;ENDIF
;;;;IFDEF DEBUG
;;;;	    cmp     SFPRflags,0
;;;;	    jz	    short SFPR10
;;;;	    debug_out "Non-zero flags _SetFreePhysRegCalBk"
;;;;SFPR10:
;;;;	    mov     eax,[PPCBGive]
;;;;	    cmp     eax,[PPCBTake]
;;;;	    je	    short SFPR15
;;;;	    debug_out "PPCBGive != PPCBTake _SetFreePhysRegCalBk"
;;;;SFPR15:
;;;;ENDIF
;;;;
;;;;	    cCall   _AllocateBytes,<<SIZE PPCBack>,0>
;;;;
;;;;	    or	    eax,eax
;;;;IFDEF DEBUG
;;;;	    jnz     short SFPR20
;;;;	    debug_out "AllocateBytes failed _SetFreePhysRegCalBk"
;;;;SFPR20:
;;;;ENDIF
;;;;	    jz	    short SFPRFail
;;;;	    mov     edx,SFPRCbAddr
;;;;	    mov     [eax.CBAddr],edx
;;;;	    mov     edx,[PPCBGive]
;;;;	    or	    edx,edx
;;;;	    jz	    short SFPRFirst
;;;;	    mov     ecx,edx
;;;;SFPRFndPnt:
;;;;	    cmp     [ecx.CBNext],edx
;;;;	    je	    short SFPRLinkHere
;;;;	    mov     ecx,[ecx.CBNext]
;;;;	    jmp     short SFPRFndPnt
;;;;
;;;;SFPRLinkHere:
;;;;	    mov     [eax.CBNext],edx
;;;;	    mov     [ecx.CBNext],eax
;;;;	    jmp     short SFPRDoneOK
;;;;
;;;;SFPRFirst:
;;;;	    mov     [eax.CBNext],eax
;;;;	    mov     [PPCBGive],eax
;;;;	    cmp     [PPCBTake],eax
;;;;SFPRDoneOK:
;;;;	    xor     eax,eax
;;;;	    inc     eax
SFPRDone:
	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

SFPRFail:
	xor	eax,eax
	jmp	short SFPRDone

EndProc _SetFreePhysRegCalBk


;
; _PageAllocatePHR - Do a Free Physical Region Allocation
;
;   _PageAllocatePHR(nPages,pType,VMHandle,AlignMask,minPhys,maxPhys,PhysaddrPtr,flags)
;
;
BeginProc _PageAllocatePHR, PUBLIC

	enter	0,0

PAPnPages equ	dword ptr [ebp+8]
PAPpTyp   equ	dword ptr [ebp+12]
PAPVMHand equ	dword ptr [ebp+16]
PAPAlignM equ	dword ptr [ebp+20]
PAPmnPhy  equ	dword ptr [ebp+24]
PAPmxPhy  equ	dword ptr [ebp+28]
PAPPhyPTR equ	dword ptr [ebp+32]
PAPflags  equ	dword ptr [ebp+36]

	push	esi
	push	edi
	push	ebx

	debug_out "_PageAllocatePHR is disabled"

	jmp	short PAPFail

;;;;	    mov     ecx, (Block_Svc_If_Ints_Locked OR Block_Enable_Ints)
;;;;	    VMMCall Begin_Critical_Section
;;;;
;;;;IFDEF DEBUG
;;;;	    test    PAPflags,(NOT(PageMapFreePhysReg))
;;;;	    jz	    short PAP10
;;;;	    debug_out "Bad flags _PageAllocatePHR"
;;;;PAP10:
;;;;	    cmp     PAPpTyp,PG_SYS
;;;;	    je	    short PAP20
;;;;	    debug_out "Bad pType parm _PageAllocatePHR"
;;;;PAP20:
;;;;	    mov     eax,PAPVMHand
;;;;	    or	    eax,PAPAlignM
;;;;	    or	    eax,PAPmnPhy
;;;;	    or	    eax,PAPmxPhy
;;;;	    or	    eax,PAPPhyPTR
;;;;	    jz	    short PAP30
;;;;	    debug_out "Supposed to be Zero parms are not zero _PageAllocatePHR"
;;;;PAP30:
;;;;ENDIF
;;;;	;
;;;;	; Check count
;;;;	;
;;;;	    mov     ecx,PAPnPages
;;;;	    or	    ecx,ecx
;;;;IFDEF DEBUG
;;;;	    jnz     short PAP40
;;;;	    debug_out "Zero count _PageAllocatePHR"
;;;;PAP40:
;;;;ENDIF
;;;;	    jz	    PAPFail
;;;;	;
;;;;	; Can we allocate this from the "left over" PT from a previous call?
;;;;	;
;;;;	    sub     ecx,[FreePhysATStart]
;;;;	    jbe     PAPTkFrFre
;;;;	;
;;;;	; We need to grow the Free Phys region by allocating new Page Tables
;;;;	;   ECX = number of additional PTEs we need over what we currently have
;;;;	;
;;;;	;   round ECX up to the next mult of 1024 (1024 PTEs per PDE)
;;;;	;
;;;;	    add     ecx,1024 - 1
;;;;	    shr     ecx,10		    ; Number of new PDEs to create
;;;;	    mov     ebx,ecx
;;;;	    mov     edx,ecx
;;;;	    shl     edx,2		    ; 4 bytes per PDE
;;;;	    mov     esi,[CurPhysRegPDStart]
;;;;	    sub     esi,edx
;;;;	    cmp     esi,[VMM_PD_Base]
;;;;	    jbe     PAPFail
;;;;	;
;;;;	; Need to be ECX free PDEs starting at ESI
;;;;	;
;;;;	    mov     edi,esi		    ; Save Ptr
;;;;PAPChkPDGrw:
;;;;	    cld
;;;;	    lodsd
;;;;	    testreg eax,P_PRES
;;;;	    jnz     PAPFail
;;;;	    loop    PAPChkPDGrw
;;;;	;
;;;;	; Since we are at "before Init_Complete" we don't need to worry
;;;;	;   about Free Phys regions holding free pages yet. All we need to
;;;;	;   do is make sure there EBX pages on the Real_Free_List which
;;;;	;   are lockable (this is basically a PageFixed allocation).
;;;;	;
;;;;	    cmp     ebx,[Real_Free_Count]
;;;;	    ja	    PAPFail
;;;;	    mov     ecx,[Unlock_Count]
;;;;	    cmp     [PagerType],1	    ; Is this No Pager?
;;;;	    jne     short PAPUsUnlkCnt	    ; No, use Unlock_Count for check
;;;;	;
;;;;	; In no pager case this cmp is done against adjusted Free_Count
;;;;	;   instead of Unlock_Count (note that in this case we MUST still
;;;;	;   do the MMGR_UNLOCK_RESERVE adjustment because Alloc_Demand_Page
;;;;	;   maintains the MMGR_UNLOCK_RESERVE unlocked pool even if there
;;;;	;   isn't a pager).
;;;;	;
;;;;	    mov     ecx,[Free_Count]
;;;;PAPUsUnlkCnt:
;;;;	    sub     ecx,MMGR_UNLOCK_RESERVE
;;;;	    jc	    PAPFail
;;;;	    cmp     ecx,ebx
;;;;	    jb	    PAPFail
;;;;	    mov     ecx,ebx
;;;;	    shl     ebx,10		    ; Count of PDEs to count of PTEs
;;;;	    add     [FreePhysATStart],ebx
;;;;	    mov     [CurPhysRegPDStart],edi
;;;;PAPPDALp:
;;;;	    xor     edx,edx		    ; Page will be locked
;;;;	    call    Get_Free_Page
;;;;IFDEF DEBUG
;;;;	    jnc     short PAP60
;;;;	    debug_out "Unexpected failure of Get_Free_Page _PageAllocatePHR"
;;;;PAP60:
;;;;ENDIF
;;;;	    jc	    DEBFAR PAPFail
;;;;	;
;;;;	; Zero init this new page table page
;;;;	;
;;;;	    push    edi
;;;;	    push    ecx
;;;;	    push    eax
;;;;	    mov     edi,eax
;;;;	    add     edi,[PhysLinearBase]
;;;;	    xor     eax,eax
;;;;	    mov     ecx,1024
;;;;	    cld
;;;;	    rep     stosd
;;;;	    pop     eax
;;;;	    pop     ecx
;;;;	    pop     edi
;;;;	;
;;;;	; Store new page table in PD
;;;;	;
;;;;	    or	    eax,(P_AVAIL+PgT_SYS)
;;;;	    stosd
;;;;	;
;;;;	; This page goes on the PHYSLIN_PG_List
;;;;	;
;;;;	    mov     eax,[PHYSLIN_PG_List]
;;;;	    mov     dword ptr [ebx],eax
;;;;	    mov     [PHYSLIN_PG_List],ebx
;;;;	    loop    PAPPDALp
;;;;PAPTkFrFre:
;;;;	    mov     ecx,PAPnPages
;;;;	    mov     edx,[FreePhysATStart]
;;;;	;
;;;;	; Compute the lin addr of the byte after the last byte of the region
;;;;	;   defined by FreePhysATStart and CurPhysRegPDStart
;;;;	;
;;;;	    mov     eax,[CurPhysRegPDStart]
;;;;	    sub     eax,[VMM_PD_Base]
;;;;;;;;	shr	eax,2			; PD offset to PD index
;;;;;;;;	shl	eax,22			; PD index to linear address
;;;;;;;; Combine above
;;;;	    shl     eax,20
;;;;	    mov     ebx,edx
;;;;	    shl     ebx,12		    ; Size in pages to size in bytes
;;;;	    add     eax,ebx		    ; Laddr of end of reg
;;;;	    sub     edx,ecx
;;;;IFDEF DEBUG
;;;;	    jc	    short PAP45
;;;;	    cmp     edx,1024
;;;;	    jb	    short PAP50
;;;;PAP45:
;;;;	    debug_out "Count under/overflow error _PageAllocatePHR"
;;;;PAP50:
;;;;ENDIF
;;;;	    mov     [FreePhysATStart],edx
;;;;	    shl     ecx,12		    ; Reg size in PGS to reg size in bytes
;;;;	    sub     eax,ecx		; Address of region
;;;;	    mov     edx,eax		; Linear address == handle for Free Phys Reg
;;;;	    mov     [CurPhysRegLPgStart],edx
;;;;	    shr     [CurPhysRegLPgStart],12 ; To page #
PAPDone:

;;;;	    VMMCall End_Critical_Section

	pop	ebx
	pop	edi
	pop	esi
	leave
	ret

PAPFail:
	xor	eax,eax
	mov	edx,eax
	jmp	short PAPDone

EndProc _PageAllocatePHR

;
; PassOutFreePhysMem - Pass out free list to Free Phys region guys
;
; ENTRY:
;	None
; EXIT:
;	None
; USES:
;	FLAGS
;
BeginProc PassOutFreePhysMem, PUBLIC

	pushad

;;;;	;
;;;;	; Count number of registered call backs
;;;;	;
;;;;	    mov     ebx,[PPCBGive]
;;;;	    or	    ebx,ebx
;;;;	    jz	    short POFPMDone	    ; No call backs, done
;;;;	    xor     ecx,ecx
;;;;	    inc     ecx
;;;;	    mov     eax,ebx
;;;;POFPMCnt:
;;;;	    cmp     [eax.CBNext],ebx
;;;;	    je	    short POFPMCntDn
;;;;	    inc     ecx
;;;;	    mov     eax,[eax.CBNext]
;;;;	    jmp     short POFPMCnt
;;;;
;;;;POFPMCntDn:
;;;;	;
;;;;	; Take the number of pages on free list and divide by number of call backs.
;;;;	;   Then call each call back to give him this many pages (fairness).
;;;;	;
;;;;	    mov     eax,[Real_Free_Count]
;;;;	    xor     edx,edx
;;;;	    div     ecx 		    ; EAX = count to give out on each call
;;;;	    or	    eax,eax
;;;;	    jz	    short POFPMSkipGv1
;;;;POFPMGive1:
;;;;	    cmp     eax,[Real_Free_Count]
;;;;IFDEF DEBUG
;;;;	    jbe     short POFPM10
;;;;	    debug_out "Initial give out state error, someone pigged, PassOutFreePhysMem"
;;;;POFPM10:
;;;;ENDIF
;;;;	    ja	    short POFPMSkipGv1
;;;;	    pushad
;;;;	    mov     ecx,eax
;;;;	    mov     eax,CBGIVE
;;;;	    call    [ebx.CBAddr]
;;;;	    popad
;;;;	    mov     ebx,[ebx.CBNext]
;;;;	    loop    POFPMGive1
;;;;POFPMSkipGv1:
;;;;	;
;;;;	; Now make one more pass through call backs trying to get Real_Free_Count
;;;;	;   to 0. This takes care of the remainder from the DIV, and accounts
;;;;	;   for those call backs that didn't take all that was offered on the
;;;;	;   first pass.
;;;;	;
;;;;	    mov     ebx,[PPCBGive]
;;;;POFPMGive2:
;;;;	    mov     ecx,[Real_Free_Count]
;;;;	    jecxz   POFPMDoneSet
;;;;	    pushad
;;;;	    mov     eax,CBGIVE
;;;;	    call    [ebx.CBAddr]
;;;;	    popad
;;;;	    mov     ebx,[ebx.CBNext]
;;;;	    cmp     ebx,[PPCBGive]
;;;;	    jne     short POFPMGive2
;;;;POFPMDoneSet:
;;;;	    mov     [PPCBGive],ebx
POFPMDone:
	popad
	ret

EndProc PassOutFreePhysMem

;
; PutOnFreeSortInit - Special form of put on free sort used at MMGR init
;
; DESCRIPTION:
;	This routine is a speed enhancement tuned to the initial free list
;	build case. On machines with LARGE amounts of memory, using
;	PutOnFreeSort one page at a time is too slow.
;
; ENTRY:
;	ESI = First page number to place
;	EDI = Last page number to place
;	EAX -> IMPhysLinBits array of _InitializeMemoryManager
;	NOTE that ESI and EDI form an INCLUSIVE range!
;
; EXIT:
;	Carry clear - OK
;	Carry set - Very bad error (fatal)
;	NOTE that after the last call to this routine Last_Free_Place should be
;	     reset to 0FFFFFFFFh
;
; USES:
;	FLAGS
;
BeginProc PutOnFreeSortInit

	pushad
    ;
    ; Basic range checking on the input.
    ;
	cmp	esi,WRAP_MAX_V86_PAGE
IFDEF DEBUG
	jae	short POFID10
	debug_out "Region list is garbled Start #ESI to low in value, ignoring region."
POFID10:
ENDIF
	jb	POFIDoneOK
	cmp	edi,WRAP_MAX_V86_PAGE
IFDEF DEBUG
	jae	short POFID20
	debug_out "Region list is garbled End #EDI to low in value, ignoring region."
POFID20:
ENDIF
	jb	POFIDoneOK
	cmp	edi,[SzPhysToFTE]
	jb	short POFIRngOK
	trace_out "Range #ESI -> #EDI ends above SzPhysToFTE, adjusting end."
	mov	edi,[SzPhysToFTE]
	dec	edi
POFIRngOK:
	cmp	esi,edi
IFDEF DEBUG
	jbe	short POFID30
	trace_out "Region list is garbled, or SzPhysToFTE range check reduced"
	debug_out "  range to nothing #ESI -> #EDI order backwards, ignoring region."
POFID30:
ENDIF
	ja	POFIDoneOK
    ;
    ; Set the Base PhysLinear address mapping bits for these pages
    ;
	mov	eax,esi 		; Page #
	mov	ecx,edi 		; Page #
;;;;	    shl     eax,12		    ; Lin Address
;;;;	    shr     eax,22		    ; Lin addr to page dir index
;;;; Combine above instructions
	shr	eax,10
	cmp	eax,PHYSLINBITARRSZ
IFDEF DEBUG
	jb	short POFID40
	debug_out "PD index #EAX for page #ESI exceeds PHYSLINBITARRSZ, ignoring region"
POFID40:
ENDIF
	jae	POFIDoneOK
;;;;	    shl     ecx,12		    ; Lin Address
;;;;	    shr     ecx,22		    ; Lin addr to page dir index
;;;; Combine above instructions
	shr	ecx,10
	cmp	ecx,PHYSLINBITARRSZ
IFDEF DEBUG
	jb	short POFID50
	debug_out "PD index #ECX for page #EDI exceeds PHYSLINBITARRSZ, ignoring region"
POFID50:
ENDIF
	jae	POFIDoneOK
	sub	ecx,eax
	inc	ecx			; Number of sequential bits to set
	mov	edx,[esp.Pushad_EAX]
POFISetPhysLin:
	bts	dword ptr [edx],eax
	inc	eax
	loop	POFISetPhysLin
	mov	ecx,edi
	sub	ecx,esi
	inc	ecx			; Count of pages
	add	[Free_Count],ecx
	add	[Real_Free_Count],ecx
	add	[Unlock_Count],ecx
	shl	esi,2
	add	esi,[PhysToFTEMapPtr]
	shl	edi,2
	add	edi,[PhysToFTEMapPtr]
	mov	ebx,[Free_List]
	mov	edx,[Last_Free_Place]
	cmp	ebx,0FFFFFFFFh
	je	short POFIPutOnFront
IFDEF DEBUG
	cmp	edx,0FFFFFFFFh
	jne	short POFID60
	debug_out "Free list set but last free place not set PutOnFreeSortInit"
POFID60:
ENDIF
	cmp	esi,ebx
	jbe	short POFIPutOnFront
IFDEF DEBUG
	cmp	esi,edx
	ja	short POFID70
	debug_out "Range going on end overlaps current list PutOnFreeSortInit"
POFID70:
ENDIF
	mov	dword ptr [edx],esi
	mov	[Last_Free_Place],edi
	mov	dword ptr [edi],0FFFFFFFFh
	jmp	short POFIPlaceIt

POFIPutOnFront:
IFDEF DEBUG
	cmp	edi,ebx
	jb	short POFID80
	debug_out "Range going on front overlaps current list PutOnFreeSortInit"
POFID80:
ENDIF
	mov	[Free_List],esi
	cmp	edx,0FFFFFFFFh
	je	short POFISetEnd
	mov	dword ptr [edi],ebx
	jmp	short POFIPlaceIt

POFISetEnd:
	mov	[Last_Free_Place],edi
	mov	dword ptr [edi],edx
POFIPlaceIt:
	dec	ecx			; Have done last at [edi] above
	jecxz	POFIDoneOK
POFISetFreeLnk:
	lea	ebx,[esi+4]
	mov	dword ptr [esi],ebx
	mov	esi,ebx
	loop	POFISetFreeLnk
POFIDoneOK:
	clc
POFIDone:
	popad
	ret

POFIError:
	stc
	jmp	short POFIDone

EndProc PutOnFreeSortInit


VMM_ICODE_ENDS

END
