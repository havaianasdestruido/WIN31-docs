---
title: "grealloc (KERNEL)"
description: "grealloc is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 296) that performs a specific step of the subsystem it belongs to."
keywords:
  - "grealloc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/grealloc-d4b578b8"
sidebar_label: "grealloc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"grealloc is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 296) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"grealloc (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"grealloc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/grealloc-d4b578b8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/grealloc-d4b578b8\",\"name\":\"grealloc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"grealloc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# grealloc

grealloc is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 296) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEM.ASM#L296) |
| Lines | 296-720 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	grealloc,<PUBLIC,NEAR>,<si>
```
## Full definition

```nasm
cProc	grealloc,<PUBLIC,NEAR>,<si>

	localW	rflags
	localW	hMem
	localW	oldhMem
	localW	owner
	localW	rsize
	localW	canmove
	localB	locked
	localB	mflags
	localW	numsels
cBegin
	mov	rflags,ax
	mov	hMem,dx
	mov	oldhMem,dx
	mov	owner,cx
	mov	rsize,bx
	call	pdref
	mov	dx,bx			; save owner if discarded
	mov	word ptr mflags,cx
	mov	bx,rsize
	jnz	handle_ok
	jmp	racreate		; Do nothing with 0, free or discarded  handles
handle_ok:
	test	byte ptr rflags,GA_MODIFY  ; Want to modify table flags?
	jnz	ramodify		; Yes go do it
	or	bx,bx			; Are we reallocing to zero length?
	jz	radiscard
	jmp	ra_shrink_grow		; No, continue

;-----------------------------------------------------------------------;
; Here to discard object, when reallocating to zero size.  This 	;
; feature is only enabled if the caller passes the moveable flag	;
;-----------------------------------------------------------------------;

radiscard:
	or	ch,ch			; Is handle locked?
	jnz	radiscard_fail
	test	byte ptr rflags,GA_MOVEABLE ; Did they want to discard?
	jz	radiscard_fail		; No, then return failure.
	mov	al,GN_DISCARD		; AL = discard message code
	xor	cx,cx			; CX = means realloc
	mov	bx,hMem 		; BX = handle
	push	es
	call	gnotify			; See if okay to discard
	pop	es
	jz	radiscard_fail		; No, do nothing
	call	glrudel			; Yes, Delete handle from LRU chain

	cCall	mark_sel_NP,<si,es:[di].ga_owner>

	xor	si,si
	call	gmarkfree		; Free client data
	mov	ax,0			; don't change flags
	jz	@F			; Return NULL if freed a fixed block
	mov	bx, si
	mov	ax,hMem 		; Return original handle, except
@@:	jmp	raexit			; GlobalLock will now return null.

radiscard_fail:
        KernelLogError  DBF_WARNING,ERR_GREALLOC,"GlobalReAlloc failed"
	xor	dx,dx
	xor	ax,ax
	jmp	raexit

;-----------------------------------------------------------------------;
; There are 2 attributes that can change:				;
;  1) Fixed -> moveable - added in 2.x, probably not used by many	;
;  2) nondiscardable <-> discardable					;
;  3) non-shared -> shared, i.e., the owner changes			;
;-----------------------------------------------------------------------;

ramodify:
if ROM
	cCall	IsROMObject,<hMem>	; If someone is trying to modify a
	jc	ramod_done		;   ROM object, just pretend it worked
endif
	mov	ax,rflags		; Get new flags
	mov	dx,owner		; Get new owner field value
	or	si,si			; Moveable object?
	jnz	is_moveable		;  yes, change discardability/owner
	test	al,GA_MOVEABLE		; Make fixed into moveable?
	jz	ra_mod_owner		; Fixed, can ONLY change owner

	push	ax
	push	cx
	mov	ax, es:[di].ga_handle	; Turn selector into handle
	StoH	al
	mov	bx, ax
	mov	es:[di].ga_handle, ax
	mov	es:[di].ga_count, 0	; 0 lock count for new movable obj
	pop	cx
	pop	ax
	mov	si,bx

; fall through to code that makes [non]discardable and may change owner

is_moveable:
	call	glrudel 		; Remove from lru chain, even though
	push	bx
	mov	bx, ax
	cCall	GetAccessWord,<si>
	and	ah, not DSC_DISCARDABLE ; Clear discard bit
	test	bh, GA_DISCARDABLE
	jz	ra_notdiscardable
	or	ah, DSC_DISCARDABLE
ra_notdiscardable:
	cCall	SetAccessWord,<si,ax>
	mov	ax, bx
	pop	bx
	test	cl,HE_DISCARDED		; Is this a discarded handle?
	jz	ramod1			; No, continue
	test	ah,GA_SHAREABLE		; Only change owner if making shared
	jz	ramod_done

	push	bx
	push	es
	mov	bx, si
	mov	es, dx
	call	set_discarded_sel_owner
	pop	es
	pop	bx
	jmps	ramod_done

ramod1: call	glruadd 		; only adds to list IF object is disc

ra_mod_owner:
	test	ah,GA_SHAREABLE		; Only change owner if making shared
	jz	ramod_done
	mov	es:[di].ga_owner,dx	; Set new owner value
ramod_done:
	mov	ax,hMem 		; Return the same handle
	jmp	raexit			; All done

;-----------------------------------------------------------------------;
; We are here to grow a 0 sized object up big.				;
;-----------------------------------------------------------------------;

racreate:
	test	cl,HE_DISCARDED		; Is this a discarded handle?
	jz	racre_fail		; No, return error
 	or	bx,bx			; Are we reallocing to zero length?
	mov	ax,hMem
	jz	racre_done		; Yes, return handle as is.
if KDEBUG
        test    cl,GA_DISCCODE          ; if discardable code, allow realloc
        jnz     @F
        call    CheckGAllocBreak
        jc      racre_fail
@@:
endif
	mov	ax,GA_MOVEABLE		; Reallocating a moveable object
	or	ax,rflags		; ...plus any flags from the caller

	and	cl,GA_SEGTYPE
	or	al,cl
	mov	cx,dx			; get owner
	push	ds
	SetKernelDS
ife ROM
	cmp	fBooting, 1		; Allocate high while booting
	je	@F
endif
	test	al,GA_DISCCODE		; Discardable code segment?
	jz	ranotcode
@@:
	or	al,GA_ALLOCHIGH		; Yes, allocate high
ranotcode:
	pop	ds
	UnSetKernelDS
	mov	[di].gi_cmpflags,al	; Save flags for gcompact
	and	[di].gi_cmpflags,CMP_FLAGS
	push	si			; save handle
	call	gsearch			; Find block big enough
	pop	si			; restore existing handle
	jz	racre_fail1

	mov	bx,ax			; save new block
	cCall	mark_sel_PRESENT,<ax,si> ; sets a new set of sels if necessary
	or	si,si
	jz	racre_worst_case
	xchg	ax,si			; Return original/new handle
					; Set back link to handle in new block
	cCall	AssociateSelector,<ax,si>
	mov	es,si
	mov	es:[di].ga_handle,ax
	mov	es:[di].ga_count,0
	call	glruadd			; Add to LRU chain
	jmps	racre_done

racre_worst_case:
	mov	es,bx			; Free block if no handles available.
	xor	si,si
	call	gmarkfree

racre_fail:
	xor	dx,dx
racre_fail1:
	push	dx
        KernelLogError  DBF_WARNING,ERR_GREALLOC,"GlobalReAlloc failed"
	pop	dx
	xor	ax,ax			; Yes, return failure
racre_done:
	jmp	raexit


;-----------------------------------------------------------------------;
; This is what most would have thought is the guts of GlobalRealloc.	;
;-----------------------------------------------------------------------;

ra_shrink_grow:

if KDEBUG
	test	es:[di].ga_flags,GA_DISCCODE
	jz	ok
	INT3_WARN			; GlobalRealloc of discardable code!
ok:
endif
	cmp	bx,es:[di].ga_size
	jz	rasame

	add	bx,1			; add room for header, set carry bit
	jc	ra_s_g_fail
	call	galign			; assuming there is room.
	dec	dx			; Exclude header again
	mov	si,dx

; Here if not trying to realloc this block to zero
; ES:0 = arena header of current block
; AX:0 = client address of current block
; CH = lock count of current block
; DX = new requested size of block
; SI = new requested size of block

	mov	bx,es:[di].ga_next	; Get address of current next header
	cmp	si,es:[di].ga_size	; Are we growing or shrinking?
	ja	raextend		; We are growing

	call	rashrink
rasame: mov	ax,hMem 		; Return the same handle
	jmp	raexit			; All done

raextend:
	test	rflags,GA_DISCCODE	; Not allowed to grow a disccode seg
	jnz	ra_s_g_fail
if KDEBUG
        call    CheckGAllocBreak
        jc      ra_s_g_fail
endif
	push	ax
	call	GrowSelArray
	mov	numsels, cx		; Save how many to free just in case
	mov	cx, ax
	pop	ax
	jcxz	ra_s_g_fail		; Didn't get selectors
	mov	hMem, cx		; We have a new handle
	call	ragrow
	jnc	rasame
	test	mflags,GA_DISCARDABLE	; if discardable, just stop now
	jz	ramove			;  since it might get discarded!
ra_s_g_fail:
        KernelLogError  DBF_WARNING,ERR_GREALLOC,"GlobalReAlloc failed"
	xor	ax,ax			; Yes, return failure
	xor	dx,dx
	jmp	raexit


; Here to try to move the current block
; AX = client address of current block
; ES:0 = arena header of current block
; CH = lock count of current block
; SI = new requested size of block

ramove: mov	canmove, 1
	mov	dx,rflags		; get the passed in flags
	test	dx,GA_MOVEABLE		; Did they say OK to move
	jnz	ramove1 		; Yes, try to move even iflocked or fixed
	cmp	locked, 0		; Locked?
	jnz	racompact		; Continue if this handle not locked
					; yes, try to find space to grow in place
	or	dx,GA_MOVEABLE		; If moveable, make sure bit set.
	test	hMem,GA_FIXED		; Is this a moveable handle?
	jz	ramove2 		; Yes, okay to move
racompact:
	xor	dx,dx			; No, get size of largest free block
	call	gcompact
	jmps	racantmove

ramove1:
	test	hMem, GA_FIXED
	jz	ramove2
	and	dx, NOT GA_MOVEABLE
ramove2:
	mov	ax,dx			; AX = allocation flags
	mov	bx,si			; BX = size of new block
	call	PreAllocSel		; for gmovebusy later
	jz	racantmove
	mov	cx,bx			; CX = owner (use size for now)
	call	gsearch			; Find block big enough
	jz	racantmove		; Cant find one, grow in place now?
	mov	cx,hMem

	push	ax
	cCall	get_arena_pointer,<cx>
;;;	mov	es,ax
;;;	mov	es,es:[di].ga_next	; get real arena header
;;;	mov	si,es:[di].ga_prev
	mov	si, ax			; SI = source arena
	pop	es			; ES = destination arena

	call	gmovebusy		; Call common code to move busy block
					; (AX destroyed)
	push	bx
	push	cx
	mov	bx, es:[di].ga_size
	xor	cx,cx
REPT	4
	shl	bx,1
	rcl	cx,1
ENDM
	cCall	set_sel_limit, <es:[di].ga_handle>

	pop	cx
	pop	bx
	mov	ax,cx			; Return new handle
raexit:
	mov	cx,ax
	jcxz	ra_done
	test	hMem,GA_FIXED		; Is this a moveable object?
	jz	ra_done 		;  no, don't lock
	mov	bx, ax
	mov	ax, 4			; Lock the WIN386 pages
	int	31h
	mov	ax, bx
	jmps	ra_done

racantmove:
	mov	dx, hMem
	call	pdref

	mov	bx,rsize
	add	bx,1			; add room for header, set carry bit
	call	galign			; assuming there is room.
	dec	dx			; Exclude header again
	mov	si,dx

	mov	bx,es:[di].ga_next	; Get address of current next header
	call	ragrow
	jc	racmove3
	jmp	rasame

racmove3:
	xor	dx,dx			; No, get size of largest free block
	call	gcompact
	mov	dx,ax			; DX = size of largest free block

rafailmem:
	cCall	get_arena_pointer,<hMem>
	mov	es,ax
	mov	ax,es:[di].ga_size	; AX = size of current block
	mov	es,es:[di].ga_next	; Check following block
	cmp	es:[di].ga_owner,di	; Is it free?
	jne	rafailmem0		; No, continue
	add	ax,es:[di].ga_size	; Yes, then include it as well
	inc	ax
rafailmem0:
	cmp	ax,dx			; Choose the larger of the two
	jbe	rafailmem1
	mov	dx,ax
rafailmem1:
	push	dx			; Save DX
        KernelLogError  DBF_WARNING,ERR_GREALLOC,"GlobalReAlloc failed"
	pop	dx			; RestoreDX
	xor	ax,ax
	jmps	raexit

ra_done:				; 3 feb 1990, shit!!+!! this
	push	ax			;  is a last minute hack
	push	bx
	push	cx
	push	dx
	mov	bx,hMem
	mov	cx,oldhMem
ife RING-1
	inc	bx
	and	bl,NOT 1
	inc	cx
	and	cl,NOT 1
else
	or	bl, 1
	or	cl, 1
endif
	cmp	bx,cx			; was a new selector allocated?
	jz	ra_really_done		;
	or	ax,ax			; figure out if we suceeded
	jz	ra_ra
	cCall	FreeSelArray,<cx>	; free the original selector
	jmps	ra_really_done

ra_ra:	cCall	get_physical_address,<bx>
	cCall	set_physical_address,<oldhMem>
	cCall	get_arena_pointer,<hMem>
	INT3_ANCIENT
	cCall	AssociateSelector,<cx,es>
	push	ax

	mov	cx, numsels
	mov	ax, hMem
fsloop:
	cCall	free_sel,<ax>
	add	ax, 8
	loop	fsloop

	pop	es
	mov	ax,oldhMem
	mov	es:[ga_handle],ax
	cCall	AssociateSelector,<ax,es>

ra_really_done:
	pop	dx
	pop	cx
	pop	bx
	pop	ax

cEnd
```
## Description

- **Inferred:** 425 lines of masm-win assembly. The body contains 36 call/jump instructions and references 14 registers.
- Calls: pdref, gnotify, glrudel, mark_sel_NP, gmarkfree, IsROMObject, GetAccessWord, SetAccessWord, set_discarded_sel_owner, gsearch.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 58 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 58 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BH, BL, BX, CH, CL, CX, DI, DS, DX, ES, SI |
| Push / pop | 19 / 19 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 61 | import | confirmed (ambiguous name) |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 349 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 56 | import | confirmed (ambiguous name) |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 370 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 61

externNP galloc
externNP grealloc
externNP gfree
externNP glock
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 349
	lea	bx,nbytes	; Convert requested bytes to paragraphs
	call	gbtop		; ... into BX
	call	grealloc
gr_done:
	CheckHeap   GlobalReAlloc
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 56

externNP galloc
externNP grealloc
externNP gfree
externNP glock
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 370
	call	gbtop		; ... into BX

	call	grealloc
gr_done:
	CheckHeap   GlobalReAlloc
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 313 | call | confirmed |
| [gnotify](/functions/win31-core-kernel/gnotify-0ee4d18a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 340 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 343 | call | confirmed |
| [mark_sel_NP](/functions/win31-core-kernel/mark-sel-np-e53b657c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 345 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 348 | call | confirmed |
| [IsROMObject](/functions/win31-core-kernel/isromobject-4e0aea93) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 370 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 394 | call | confirmed |
| [GetAccessWord](/functions/win31-core-kernel/getaccessword-ed210cd2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 397 | call | confirmed |
| [SetAccessWord](/functions/win31-core-kernel/setaccessword-4ee81977) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 403 | call | confirmed |
| [set_discarded_sel_owner](/functions/win31-core-kernel/set-discarded-sel-owner-2fb43639) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 415 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 469 | call | confirmed |
| [mark_sel_PRESENT](/functions/win31-core-kernel/mark-sel-present-620e25d2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 474 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 479 | call | confirmed |
| [glruadd](/functions/win31-core-kernel/glruadd-5312482f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 483 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 489 | call | confirmed |
| [galign](/functions/win31-core-kernel/galign-811a11f1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 519 | call | confirmed |
| [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 534 | call | confirmed |
| [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 546 | call | confirmed |
| [ragrow](/functions/win31-core-kernel/ragrow-d004a345) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 552 | call | confirmed |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 581 | call | confirmed |
| [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 591 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 594 | call | confirmed |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 599 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 606 | call | confirmed |
| [set_sel_limit](/functions/win31-core-kernel/set-sel-limit-86e99525) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 616 | call | confirmed |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 634 | call | confirmed |
| [galign](/functions/win31-core-kernel/galign-811a11f1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 638 | call | confirmed |
| [ragrow](/functions/win31-core-kernel/ragrow-d004a345) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 643 | call | confirmed |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 649 | call | confirmed |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 653 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 692 | call | confirmed |
| [set_physical_address](/functions/win31-core-kernel/set-physical-address-4f0e9f7a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 696 | call | confirmed |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 697 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 699 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 705 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 712 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-811a11f1) — WIN31/CORE/KERNEL/2GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-17d84b8f) — WIN31/CORE/KERNEL/2GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) — WIN31/CORE/KERNEL/2GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-d004a345) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-831df788) — WIN31/CORE/KERNEL/2GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-41200a70) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) — WIN31/CORE/KERNEL/2GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-64c935d4) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-c69935fa) — WIN31/CORE/KERNEL/2GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
