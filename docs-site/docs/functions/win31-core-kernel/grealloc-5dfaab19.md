---
title: "grealloc (KERNEL) (3GMEM.ASM)"
description: "grealloc is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 306) that performs a specific step of the subsystem it belongs to."
keywords:
  - "grealloc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/grealloc-5dfaab19"
sidebar_label: "grealloc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"grealloc is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 306) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"grealloc (KERNEL) (3GMEM.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"grealloc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/grealloc-5dfaab19\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/grealloc-5dfaab19\",\"name\":\"grealloc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"grealloc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# grealloc

grealloc is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 306) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMEM.ASM#L306) |
| Lines | 306-726 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	grealloc,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	grealloc,<PUBLIC,NEAR>
cBegin	nogen

	push	bp
	mov	bp,sp
	push	ax
rflags	EQU	word ptr [bp-2]
	push	dx
h	EQU	word ptr [bp-4]
	push	cx
owner	EQU	word ptr [bp-6]
	push	ebx
rsize	EQU	dword ptr [bp-10]
	sub	sp, 6
canmove EQU	byte ptr [bp-12]
locked	EQU	byte ptr [bp-13]
mflags	EQU	byte ptr [bp-14]
pgLockSel EQU	word ptr [bp-16]
	push	dx
oldh	EQU	word ptr [bp-18]

	mov	pgLockSel, 0		; No selector to free yet

	call	pdref
	mov	dx, bx			; save owner if discarded
	mov	word ptr (mflags), cx
	mov	ebx,rsize
	jz	racreate		; Do nothing with 0, free or discarded  handles
handle_ok:
	test	byte ptr rflags,GA_MODIFY  ; Want to modify table flags?
	jnz	short ramodify		; Yes go do it
	or	ebx,ebx			; Are we reallocing to zero length?
	jz	short to_0
	jmp	raokay			; No, continue
to_0:	or	ch,ch			; Is handle locked?
	jz	short radiscard
rafail:
        KernelLogError  DBF_WARNING,ERR_GREALLOC,"GlobalReAlloc failed"
	xor	ax,ax			; Yes, return failure
	xor	dx,dx
	jmp	raexit

radiscard:				; No, then try to discard the object

; Here to discard object, when reallocating to zero size.  This
; feature is only enabled if the caller passes the moveable flag

	test	byte ptr rflags,GA_MOVEABLE ; Did they want to discard?
	jz	short rafail			; No, then return failure.

	mov	al,GN_DISCARD		; AL = discard message code
	xor	cx,cx			; CX = means realloc
	mov	bx, ds:[esi].pga_handle	; BX = handle
	push	es
	call	gnotify			; See if okay to discard
	pop	es
	jz	short rafail		; No, do nothing
	call	glrudel			; Yes, Delete handle from LRU chain

	cCall	mark_sel_NP,<ds:[esi].pga_handle,ds:[esi].pga_owner>
	xor	edx,edx
	call	gmarkfree		; Free client data
	jz	short rafixed		; Return NULL if freed a fixed block
	jmp	rasame			; Return original handle, except
					; GlobalLock will now return null.
rafixed:
	xor	ax,ax
	jmp	raexit

ramodify:
if ROM
	cCall	IsROMObject, <h>
	or	ax, ax
	jnz	rasame1
endif
	mov	ax,rflags		; Get new flags
	mov	dx,owner		; Get new owner field value
	mov	bx, ds:[esi].pga_handle
	test	bl, GA_FIXED		; Moveable object?
	jz	short is_moveable
	test	al,GA_MOVEABLE		; Make fixed into moveable?
	jz	short ramod2		; No, change owner only

	StoH	bx			; Turn selector into handle
	mov	ds:[esi].pga_handle, bx
	mov	ds:[esi].pga_count, 0	; 0 lock count for new movable obj

is_moveable:
	call	glrudel			; Yes, remove from lru chain
	push	ax
	push	ecx
	lar	ecx, ebx		; Get existing access rights
	shr	ecx, 8
	test	ah, GA_DISCARDABLE	; Do we want it to be discardable?
	jnz	short ra_want_discardable
.errnz DSC_DISCARDABLE-10h
	btr	cx, 12			; Ensure DSC_DISCARDABLE is off
	jnc	short ra_ok_disc_bit	;  it was
	jmps	ra_set_access	    	;  nope, must reset it
ra_want_discardable:
	bts	cx, 12			; Ensure DSC_DISCARDABLE is on
	jc	short ra_ok_disc_bit
ra_set_access:
	DPMICALL 0009h
ra_ok_disc_bit:
	pop	ecx
	pop	ax
ra_notdiscardable:
	test	cl,HE_DISCARDED		; Is this a discarded handle?
	jz	short ramod1		; No, continue
	test	ah,GA_SHAREABLE		; Only change owner if making shared
	jz	short rasame1
int 3
	push	ax
	push	ecx
	lsl	ecx, ebx		; Use existing high limit bits
	shr	ecx, 16
	DPMICALL 0008h			; Set segment limit (to CX:DX)
	pop	ecx
	pop	ax
	jmps	rasame1
ramod1:
	call	glruadd			; Add to lru chain if now discardable
ramod2:
	test	ah,GA_SHAREABLE		; Only change owner if making shared
	jz	short rasame1
	mov	ds:[esi].pga_owner,dx	; Set new owner value
rasame1:
	jmp	rasame

rafail0:
	jmp	rafail
racreate:
	test	cl,HE_DISCARDED		; Is this a discarded handle?
	jz	short rafail0		; No, return error
 	or	ebx,ebx			; Are we reallocing to zero length?
	jz	short rasame1 		; Yes, return handle as is.

if KDEBUG
        test    cl,GA_DISCCODE          ; if discardable code, allow realloc
        jnz     @F
        call    CheckGAllocBreak
        jc      rafail0
@@:
endif
	mov	ax,GA_MOVEABLE		; Reallocating a moveable object
	or	ax,rflags		; ...plus any flags from the caller
					; DO NOT CHANGE: flag conflict
					; GA_DISCARDABLE == GA_ALLOCHIGH.
	and	cl,not (HE_DISCARDED + GA_ALLOCHIGH)
	or	al,cl
	mov	cx,dx			; get owner

	test	al,GA_DISCCODE		; Discardable code segment?
	jz	short ranotcode
	or	al,GA_ALLOCHIGH 	; Yes, allocate high
ranotcode:
	or	al, COMPACT_ALLOC	; Allow discarding
	mov	[di].gi_cmpflags,al	; Save flags for gcompact
	and	[di].gi_cmpflags,CMP_FLAGS or GA_ALLOCHIGH
	push	si			; save handle
	call	gsearch			; Find block big enough
	pop	si			; restore existing handle
	jz	rafailmem1

	cCall	mark_sel_PRESENT,<eax,si>
	or	si,si			; Might have failed to grow selector array
	jz	short racre_worst_case

	xchg	eax,esi			; Return original handle
					; Set back link to handle in new block
	cCall	AssociateSelector32,<ax,esi>
	mov	ds:[esi].pga_handle,ax
	mov	ds:[esi].pga_count,0
;	and	ch,GA_SEGTYPE		; OPTIMIZE superfluous??
;	and	es:[di].ga_flags,GAH_NOTIFY
;	or	es:[di].ga_flags,ch	; Copy segment type flags to ga_flags
	call	glruadd			; Add to LRU chain
	jmp	raexit

racre_worst_case:
	mov	esi, eax		; Free block if selectors not available
	xor	edx, edx
	call	gmarkfree

        KernelLogError  DBF_WARNING,ERR_GREALLOC,"GlobalReAlloc failed"

  	xor	dx, dx
	xor	ax, ax
	jmp	raexit

raokay:

if KDEBUG
	test	ds:[esi].pga_flags,GA_DISCCODE
	jz	short ok
	Debug_Out "GlobalReAlloc of Discardable Code"
ok:
endif
	cmp	ebx,ds:[esi].pga_size
	jz	short rasame

	clc
	call	galign			; assuming there is room.

; Here if not trying to realloc this block to zero
; FS:ESI = arena header of current block
; AX:0 = client address of current block
; CH = lock count of current block
; EDX = new requested size

	cmp	ds:[esi].pga_pglock, 0	; Are we page locked?
	je	short ranolock
	push	ax
	push	dx
	push	es
	cCall	IAllocCStoDSAlias,<h>	; Get an alias selector	(type doesn't
	pop	es
	pop	dx
	mov	pgLockSel, ax		; matter)
	or	ax, ax			; Got selector?
	pop	ax
	jz	rafail			;   no, goodbye
ranolock:
	mov	ebx,ds:[esi].pga_next	; Get address of current next header
	cmp	edx,ds:[esi].pga_size	; Are we growing or shrinking?
	ja	short raextend		; We are growing

	call	rashrink

	mov	bx, h
	mov	ax, pgLockSel		; Were we page locked?
	or	ax, ax
	jz	short rasame		;  no, nothing to do
	Handle_To_Sel	bl
	mov	ax, 4
	int	31h			; Lock the shrunken block (cannot fail!)

rasame_pglock:
	mov	bx, pgLockSel		; Were we page locked?
	or	bx, bx
	jz	short rasame
	mov	ax, 5
	int	31h			; Unlock the orignal block

rasame:
	mov	ax,h			; Return the same handle
	jmp	raexit			; All done

raextend:
	test	rflags,GA_DISCCODE	; Not allowed to grow a disccode seg
	jnz	short rafail1
if KDEBUG
        call    CheckGAllocBreak
        jc      rafail1
endif
	push	ax
	call	GrowSelArray
	mov	cx, ax
	pop	ax			; Did we get the selectors?
	jcxz	rafail1			;  no, fail
	mov	h, cx			; Update handle
	call	ragrow
	jnc	short rasame_pglock	; Success
	test	mflags,GA_DISCARDABLE	; if discardable, just stop now
	jz	short ramove		;  since it might get discarded!
rafail1:
	jmp	rafail

; Here to try to move the current block
; AX = client address of current block
; ES:0 = arena header of current block
; CH = lock count of current block
; EDX = new requested size of block

ramove:
	mov	ebx, edx		; Size now in EBX
	mov	canmove, 1
	mov	dx,rflags		; get the passed in flags
	test	dx,GA_MOVEABLE		; Did they say OK to move
	jnz	short ramove1		; Yes, try to move even iflocked or fixed
	cmp	locked, 0		; Locked?
					; Continue if this handle not locked
	jnz	short racompact		; yes, try to find space to grow in place
	or	dx,GA_MOVEABLE		; If moveable, make sure bit set.
	test	h,GA_FIXED		; Is this a moveable handle?
	jz	short ramove2		; Yes, okay to move

racompact:
	xor	dx,dx			; No, get size of largest free block
	call	gcompact
	jmps	racantmove

ramove1:
	test	h, GA_FIXED
	jz	short ramove2
	and	dx, NOT GA_MOVEABLE
ramove2:
	mov	ax,dx			; AX = allocation flags
;;;	mov	bx,si			; EBX = size of new block
	mov	cx,1			; CX = owner (use size for now)
	call	gsearch			; Find block big enough
	jz	short racantmove	; Cant find one, grow in place now?
	mov	esi, eax		; ESI = destination arena
	call	PreAllocArena		; Required for gmovebusy
	jz	short ramove2a
	mov	cx, pgLockSel		; Do we have to page lock it?
	jcxz	ramove3
	cCall	PageLockLinear,<ds:[esi].pga_address,ds:[esi].pga_size>
	jnc	short ramove3			; Locked it?
ramove2a:
	xor	edx, edx		;  no, free memory block
	call	gmarkfree
	jmps	racantmove
ramove3:
	mov	cx,h

	cCall	get_arena_pointer32,<cx>
	mov	edx,eax

	call	gmovebusy		; Call common code to move busy block
					; (AX destroyed)
	cCall	set_selector_limit32,<ds:[esi].pga_handle,ds:[esi].pga_size>
	jmp	rasame_pglock

racantmove:
	mov	dx, h
	call	pdref

	mov	ebx,rsize
	clc
	call	galign			; assuming there is room.

	mov	ebx,ds:[esi].pga_next	; Get address of current next header
	call	ragrow
	jc	short racmove3
	jmp	rasame_pglock

racmove3:
	xor	dx,dx			; No, get size of largest free block
	call	gcompact
	mov	dx,ax			; DX = size of largest free block

rafailmem:

	mov	eax,ds:[esi].pga_size	; AX = size of current block
	mov	esi,ds:[esi].pga_next	; Check following block
	cmp	ds:[esi].pga_owner,di	; Is it free?
	jne	short rafailmem0	; No, continue
	add	eax,ds:[esi].pga_size	; Yes, then include it as well
;;;	inc	ax
rafailmem0:
	cmp	ax,dx			; Choose the larger of the two
	jbe	short rafailmem1
	mov	dx,ax
rafailmem1:
	push	dx			; Save DX
        KernelLogError  DBF_WARNING,ERR_GREALLOC,"GlobalReAlloc failed"
	pop	dx			; Restore DX

	xor	ax,ax

raexit:
	push	ax
	push	bx
	push	dx

	mov	bx, pgLockSel
	or	bx, bx			; Have alias selector?
	jz	short noSel		;  nope, all ok
	cCall	free_sel,<bx>
noSel:
	mov	bx, h
;;;	inc	bl
	and	bl, NOT 1
	mov	cx, oldh
;;;	inc	cl
	and	cl, NOT 1
	cmp	bx, cx			; Did we get new selector array?
	je	short no_new_handle	;  nope.
	or	ax, ax			; Did we succeed?
	jz	short free_new
	HtoS	cl
	cCall	FreeSelArray,<cx>	; Free old selector array
	jmps	no_new_handle
					; Update old selector array
free_new:
	HtoS	bl
	cCall	get_arena_pointer32,<bx>	; Get new arena (may have moved)
	mov	esi,eax
	HtoS	cl
	cCall	AssociateSelector32,<cx,esi>	; Set up old sel array
	cCall	set_selector_address32,<cx,ds:[esi].pga_address>
	lsl	ecx, ecx			; Get old length
if KDEBUG
	jz	short @F
	int 3
@@:
endif
	add	ecx, 10000h
	shr	ecx, 16				; CL has old # selectors
	xchg	ds:[esi].pga_selcount, cl
	mov	ax, oldh
	xchg	ds:[esi].pga_handle, ax	; Reset handle
	cCall	AssociateSelector32,<ax,0,0>	; Disassociate new array
fsloop:
	cCall	free_sel,<ax>			; Free new selector array
	add	ax, 8
	loop	fsloop

no_new_handle:
	pop	dx
	pop	bx
	pop	ax
	mov	cx, ax

	mov	sp,bp
	pop	bp
	ret

cEnd	nogen
```
## Description

- **Inferred:** 421 lines of masm-win assembly. The body contains 36 call/jump instructions and references 20 registers.
- Calls: pdref, gnotify, glrudel, mark_sel_NP, gmarkfree, IsROMObject, glruadd, gsearch, mark_sel_PRESENT, AssociateSelector32.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 67 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 67 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BL, BP, BX, CH, CL, CX, DI, DS, DX, EAX, EBX, ECX, EDX, ES, ESI, SI, SP |
| Push / pop | 20 / 15 |
| Stack adjustment | 6 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 329 | call | confirmed |
| [gnotify](/functions/win31-core-kernel/gnotify-0ee4d18a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 360 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 363 | call | confirmed |
| [mark_sel_NP](/functions/win31-core-kernel/mark-sel-np-e53b657c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 365 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 367 | call | confirmed |
| [IsROMObject](/functions/win31-core-kernel/isromobject-4e0aea93) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 377 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 394 | call | confirmed |
| [glruadd](/functions/win31-core-kernel/glruadd-5312482f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 428 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 467 | call | confirmed |
| [mark_sel_PRESENT](/functions/win31-core-kernel/mark-sel-present-620e25d2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 471 | call | confirmed |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 477 | call | confirmed |
| [glruadd](/functions/win31-core-kernel/glruadd-5312482f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 483 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 489 | call | confirmed |
| [galign](/functions/win31-core-kernel/galign-950da30e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 509 | call | confirmed |
| [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 534 | call | confirmed |
| [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 563 | call | confirmed |
| [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 568 | call | confirmed |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 596 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 607 | call | confirmed |
| [PreallocArena](/functions/win31-core-kernel/preallocarena-86fd9e8d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 610 | call | confirmed |
| [PageLockLinear](/functions/win31-core-kernel/pagelocklinear-8ce26bf9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 614 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 618 | call | confirmed |
| [get_arena_pointer32](/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 623 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 626 | call | confirmed |
| [set_selector_limit32](/functions/win31-core-kernel/set-selector-limit32-1799c331) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 628 | call | confirmed |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 633 | call | confirmed |
| [galign](/functions/win31-core-kernel/galign-950da30e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 637 | call | confirmed |
| [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 640 | call | confirmed |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 646 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 676 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 689 | call | confirmed |
| [get_arena_pointer32](/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 694 | call | confirmed |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 697 | call | confirmed |
| [set_selector_address32](/functions/win31-core-kernel/set-selector-address32-d67782ac) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 698 | call | confirmed |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 710 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 712 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-950da30e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-5d93d661) — WIN31/CORE/KERNEL/3GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) — WIN31/CORE/KERNEL/3GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-2846433f) — WIN31/CORE/KERNEL/3GMEM.ASM
- [object_discarded](/functions/win31-core-kernel/object-discarded-fc16c022) — WIN31/CORE/KERNEL/3GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-bcc1b142) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-6663ebd2) — WIN31/CORE/KERNEL/3GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-66f3f12e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-ca9c9b24) — WIN31/CORE/KERNEL/3GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
