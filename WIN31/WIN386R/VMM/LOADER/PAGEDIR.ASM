PAGE 58,132
;******************************************************************************
TITLE pagedir.asm -
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	pagedir.asm -
;
;   Version:	1.00
;
;   Date:	21-Jul-1988
;
;   Author:	RAP
;
;------------------------------------------------------------------------------
;
;   Change log:
;
;      DATE	REV		    DESCRIPTION
;   ----------- --- -----------------------------------------------------------
;   21-Jul-1988 RAP
;
;==============================================================================
.386p

	Not_VxD EQU 1

	.xlist
	include vmm.inc
	include realseg.inc
	include loader.inc
	include ldebug.inc
	.list



_DATA	SEGMENT

EXTRN	initData:byte

Page_Info_Size	= P_SIZE * 3	; 3 pages are copied up to upper memory
				; in front of the image, they are:
				;   the page directory
				;   the first page table (mapping 0 - 4Mb)
				;   the VM's page table  (mapping the VM region)
				; (in order of occurance)

PT_ENTRIES  = P_SIZE / 4    ; # of entries in a table

page_table_buf	dd  0
page_table_cur	dd  0
entries 	dw  0

_DATA	ENDS


_TEXT	SEGMENT

ASSUME	CS:_TEXT, DS:DGROUP, ES:DGROUP


;******************************************************************************
;
;   SetPageEntry - set up entry in Page Directory or Page Table
;
;   ENTRY   EAX = 32 bit physical address of page
;	    ES:[DI] = page directory or table entry to set
;	    BX = access/status bits ( bits 0 - 11 )
;
;   EXIT    ES:[DI] = next page directory or table entry
;   USES    Flags, other regs preserved
;
;==============================================================================

PUBLIC SetPageEntry
SetPageEntry PROC NEAR

	push	ax
	push	bx

	and	bx, 0FFFh	; turn off any bits in address range
	or	ax, bx		; mov status bits into AX
	cld			; strings foward
	stosd			; store status and addr bits 12 - 31

	pop	bx
	pop	ax
	ret
SetPageEntry ENDP


;******************************************************************************
;
;   InitPageTable
;
;   DESCRIPTION:    zero a page table
;
;   ENTRY:	    [ES:DI] points to buffer that can hold at least 4Kb
;		    of page table info
;
;   EXIT:	    NONE
;
;   USES:	    flags,DI
;
;==============================================================================
PUBLIC	InitPageTable
InitPageTable PROC NEAR

	push	eax
	push	ecx
	mov	ecx, PT_ENTRIES
zero_pt:
	xor	eax, eax
	cld
	rep	stosd
	pop	ecx
	pop	eax
	ret

InitPageTable ENDP


;******************************************************************************
;
;   MapVMMPage
;
;   DESCRIPTION:    map a physical page into the VMM linear address space
;
;   ENTRY:	    EBX is physical page #
;		    ECX is linear offset within VMM region
;		    ES:DI points to VMM page table buffer
;
;   EXIT:	    nothing
;
;   USES:	    flags
;
;==============================================================================
PUBLIC	MapVMMPage
MapVMMPage PROC NEAR

	push	eax
	push	ecx
	push	ebx
	push	di
	mov	eax, ebx
	shl	eax, 12 		; convert page # to physical address
	shr	ecx, 10 		; convert VMM offset to page entry offset
	add	di, cx
	mov	bh, PG_SYS SHL 1	; System page
	mov	bl, P_AVAIL		; make pages available to all
	call	SetPageEntry
	pop	di
	pop	ebx
	pop	ecx
	pop	eax
	ret

MapVMMPage ENDP


;******************************************************************************
;
;   InitFirstPageTable
;
;   DESCRIPTION:    create the first page table by
;		    mapping the first 4Mb of memory as:
;
;	Linear Addr		Physical Addr
;	00000000h - 000FFFFFh	00000000h - 000FFFFFh  (->1Meg VM)
;	00100000h - 0010FFFFh			       (->1meg+64k wraparound)
;	00110000h - 003FFFFFh			       (->4meg unused)
;
;   ENTRY:	    [ES:DI] points to buffer that can hold at least 4Kb
;		    of page table info
;
;   EXIT:	    page table has been created and is ready to be copied
;
;   USES:
;
;==============================================================================
PUBLIC	InitFirstPageTable
InitFirstPageTable PROC NEAR

	push	eax
	push	cx
	push	dx
	push	di
	push	si
	push	es

;------------------------------------------------------------------------------
; map first megabyte linear = physical

	mov	si, di
	xor	eax, eax
	mov	cx, PT_ENTRIES / 4	; set 1st megabyte

	xor	bh, bh
	mov	bl, P_AVAIL		; make pages available to all
set_1Mb:
	call	SetPageEntry
					; ES:[DI] pts to next page table entry
	add	eax, P_SIZE		; next physical page address in EAX
	loop	set_1Mb 		; Q: done with mapping

	push	di			; save current location
;;;;	    push    eax
;;;;
;;;;;------------------------------------------------------------------------------
;;;;; go back and mark unavailable memory pages as not present, by checking BIOS
;;;;; for actual memory installed in the system
;;;;
;;;;	    int     12h 		    ; get Kbytes of system memory in ax
;;;;	    mov     cx, 640
;;;;	    sub     cx, ax		    ;Q: do we have all of memory?
;;;;	    jle     short full_mem	    ;  Y:
;;;;					    ;  N: mark not present pages
;;;;	    shr     ax, 2		    ; get page # of first page not present
;;;;	    add     cx, 3
;;;;	    shr     cx, 2		    ; # of pages to mark
;;;;
;;;;	    shl     ax, 2		    ; offset to page's descriptor
;;;;	    mov     di, si
;;;;	    add     di, ax		    ; pointer to first entry to modify
;;;;
;;;;mark_not_pres:
;;;;	    and     word ptr es:[di], NOT P_PRES
;;;;	    add     di, 4		    ; next entry
;;;;	    loop    mark_not_pres
;;;;
;;;;full_mem:
;;;;	    pop     eax 		    ; restore current location
	pop	di

;------------------------------------------------------------------------------
; map 64kb wrap area linear = physical

	mov	cx, 16			; map wrap around area
	mov	bh, (PG_SYS SHL 1)	; System page
	mov	bl, P_AVAIL		; make pages available to all
set_wrap:
	call	SetPageEntry
					; ES:[DI] pts to next page table entry
	add	eax, P_SIZE		; next physical page address in EAX
	loop	set_wrap		; Q: done with mapping

;------------------------------------------------------------------------------
; zero the rest up to 4Mb

	mov	cx, PT_ENTRIES - (PT_ENTRIES / 4 + 16)
	xor	eax, eax
	xor	bx, bx
set_zero:
	call	SetPageEntry
					; ES:[DI] pts to next page table entry
	loop	set_zero		; Q: done with mapping

	pop	es
	pop	si
	pop	di
	pop	dx
	pop	cx
	pop	eax
	ret

InitFirstPageTable ENDP


;******************************************************************************
;
;   MarkPrivatePage
;
;   DESCRIPTION:    Mark a page in the first 1Mb of memory that is private and
;		    should be excluded from the VMM's mmgr use.
;		    (i.e. EBIOS or other page(s))
;
;   ENTRY:	    [ES:DI] points to first page table buffer (It should
;		    have been initialized with a call to InitFirstPageTable)
;		    AX = page to mark, NOTE MUST BE <= 100h
;
;   EXIT:	    PTE for page changed to present linear == physical page
;
;   USES:	    FLAGS,EAX
;
;==============================================================================
PUBLIC MarkPrivatePage
MarkPrivatePage PROC NEAR

	push	di
	movzx	eax,ax
	shl	ax, 2			; offset to page's descriptor
	add	di, ax			; pointer to entry to modify
	shl	eax, 10 		; Now << 12 to phys addr
	or	eax, PgT_PRIVATE + P_AVAIL  ; Set low 12 bits
	mov	dword ptr es:[di], eax
	pop	di
	ret

MarkPrivatePage ENDP


;*****************************************************************************
;
;   InitPageDir
;
;   DESCRIPTION:    create page directory with entries for the first page
;		    table and for the vmm page table
;
;	(the VMM code is mapped at the linear address specified as the
;	 relocation address in Win386.386 file	(i.e. 40000000h))
;
;   ENTRY:	    [ES:DI] points to buffer that can hold at least 4Kb
;		    of page table info
;		    EAX is physical address of first page table
;		    EBX is physical address of vmm page table
;
;   EXIT:
;
;   USES:	    anything   (saves SI & DI)
;
;==============================================================================
PUBLIC	InitPageDir
InitPageDir PROC NEAR

	push	si
	push	ebx
	mov	si, di
	call	InitPageTable
	mov	di, si

	mov	bh, (PG_SYS SHL 1)	; System page
	mov	bl, P_AVAIL		; make pages available to all
	call	SetPageEntry		; first entry points to first page table

	mov	di, si
	mov	ecx, [initData.vmm_linear]
	shr	ecx, 12 + 10		; isolate directory entry'
	pop	eax			; physical address of vmm pt
	shl	cx, 2			; make it a byte offset
	add	di, cx			; pointer to dir entry for VMM page

	call	SetPageEntry
	mov	di, si
	pop	si
	ret
InitPageDir ENDP

_TEXT	ENDS

END
