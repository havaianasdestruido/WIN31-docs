---
title: "gsearch (KERNEL)"
description: "gsearch is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 120) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gsearch"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gsearch-dcb2a2d8"
sidebar_label: "gsearch"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gsearch is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 120) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gsearch (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gsearch, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gsearch-dcb2a2d8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gsearch-dcb2a2d8\",\"name\":\"gsearch\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gsearch\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gsearch

gsearch is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 120) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L120) |
| Lines | 120-421 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gsearch,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gsearch,<PUBLIC,NEAR>
cBegin nogen

	SetKernelDS
	mov	gsearch_state_machine,codeOFFSET do_compact

	mov	ds,pGlobalHeap
	UnSetKernelDS

look_again:
	push	bx			; Save requested size
	push	cx			; Save owner
	push	ax			; Save flags
	add	bx,1			; Room for header (set flags for galign)
	call	galign			; Get requested size in DX
	push	dx			; Save adjusted requested size

	inc	dx			; Fail quickly if asking for
	jnz	@f			;   too much memory
	jmp	gsearch_fail
@@:
	dec	dx

; see if there is any one free space large enough for the request first

	mov	si,dx
	dec	si			; Room for header
	mov	cx,[di].gi_free_count
	jcxz	were_hosed_from_start
	mov	es,[di].hi_first
is_there_one:
	mov	es,es:[di].ga_freenext
	cmp	si,es:[di].ga_size
	jbe	short got_one
	loop	is_there_one
were_hosed_from_start:
	jmp	space_not_found

got_one:
	mov	bx,ga_prev		; search backwards
	test	al,GA_ALLOCHIGH
	jz	short alloc_low

;------ allocate disc code -------

	public	alloc_high
alloc_high:

	mov	cx,[di].gi_free_count
	mov	es,[di].hi_last		; Start with last entry.
alloc_high_loop:
	mov	es,es:[di].ga_freeprev
	cmp	si,es:[di].ga_size
	ja	short loop_it
	jmp	afound			; Yes, exit search loop
loop_it:
	loop	alloc_high_loop
were_hosed:
	jmps	space_not_found

;------ allocate moveable ---------

	public	alloc_low
alloc_low:
	mov	bl,ga_next		; Search forwards.
	test	al,GA_MOVEABLE
	jz	short alloc_fixed
	call	gcheckfree		; Room for requested size?
	jb	short were_hosed
	jmp	afound

;------ allocate fixed ------------

	public	alloc_fixed
alloc_fixed:
	mov	es,[di].hi_first	; Start with first entry.
	mov	cx,[di].hi_count
	mov	es,es:[bx]		; Skip first sentinel
alloc_fixed_loop:
	push	cx
	push	es
	call	is_there_theoretically_enough_space
	cmp	ax,dx
	jb	short nope
	pop	es
	pop	cx
	call	can_we_clear_this_space
	jz	short anext1
	call	gcheckfree		; Yes, room for requested size?
	jb	short anext1
					; Now we have enough free space,
					; slide it back as far as possible.
	push	ax			; This is to prevent us blocking
	push	dx			; the growth of moveable blocks.

keep_sliding:
	push	es
	mov	es,es:[di].ga_prev
	mov	ax,es
	mov	dx,es:[di].ga_size
	call	gmoveable		; Is previous block moveable?
	pop	es
	jz	short no_slide

	call	PreallocSel
	jz	no_slide
	push	bx
	mov	bx, ga_prev		; Sliding backwards
	push	es			; gslide will invalidate this block
	call	gslidecommon		; C - calling convention
	call	free_sel		; free the pushed selector
	pop	bx
	jmps	keep_sliding

no_slide:
	pop	dx			; requested size
	pop	ax			; block size
	pop	si			; adjusted requested size
	pop	cx			; flags

	push	cx			; these two expected on stack later
	push	si

	test	ch,GA_ALLOC_DOS 	    ;If this is a DOS land alloc
	jz	okey_dokey		    ;  make sure that the block
	push	ax			    ;  we found is below the 1 meg
	push	dx			    ;  boundry, or fail the request
	cCall	get_physical_address,<es>
	cmp	dx,0010h		    ;  (0010:0000 = 1024k = 1 meg)
	pop	dx
	pop	ax
	jae	space_not_found

okey_dokey:
	jmp	afound

nope:	or	ax,ax
	jz	short hosed_again
anext:	pop	si			; get rid of CX, ES on the stack
	pop	si
anext1: mov	es,es:[bx]
	loop	alloc_fixed_loop
	jmps	and_again

hosed_again:
	pop	es
	pop	cx
and_again:

; no one space big enough, try compacting

	public	space_not_found
space_not_found:
	pop	dx			; get size
	pop	ax			; get flags
	push	ax
	push	dx

	test	al,GA_ALLOCHIGH
	jnz	short ask_for_what_we_need
	add	dx,0400h		; ask for 16k more
	jnc	short ask_for_what_we_need	; no overflow
	mov	dx,-1

ask_for_what_we_need:
	SetKernelDS
	push	gsearch_state_machine
	mov	ds,pGlobalHeap
	UnSetKernelDS
	retn

;------------------------------

public	do_compact			; for debugging

do_compact:
	call	gcompact
	SetKernelDS
	mov	gsearch_state_machine,codeOFFSET gsearch_fail
	mov	ds,pGlobalHeap
	UnSetKernelDS

	pop	dx
	pop	ax
	pop	cx
	pop	bx
	jmp	look_again

;------------------------------

public	gsearch_fail			; for debugging

gsearch_fail:				; get size of largest free block
	xor	dx,dx
	mov	cx,[di].gi_free_count
	jcxz	gs_failure
	mov	es,[di].hi_first
largest_loop:
	mov	es,es:[di].ga_freenext
	mov	ax,es:[di].ga_size
	cmp	dx,ax
	jae	short new_smaller
	mov	dx,ax
new_smaller:
	loop	largest_loop
gs_failure:
	pop	ax			; adjusted requested size
	pop	ax			; AX = flags

	pop	cx			; CX = owner field
	pop	ax			; waste requested size
	xor	ax,ax			; Return zero, with ZF = 1
	ret

; Here when we have a block big enough.
;   ES:DI = address of block
;   AX = size of block, including header
;   DX = requested size, including header
;   BX = ga_prev if backwards search and ga_next if forwards search

afound:
	mov	ax,es:[di].ga_size	; Use actual size of free block
	inc	ax
	mov	cx,ax			; See how much extra space there is
	sub	cx,dx			; (found size - requested size)
	jcxz	no_sel_wanted
	call	PreallocSel		; Make sure we can splice
	jz	gs_failure		;  no selector
no_sel_wanted:
	mov	ax,es:[di].ga_freeprev
	xor	si,si			; Assume nothing extra to free
	call	gdel_free		; remove the alloc block from freelist
if KDEBUG
	push	ds
	SetKernelDS
	cmp	fCheckFree,0
	pop	ds
	UnSetKernelDS
	jnz	short not_during_boot
	call	check_this_space
not_during_boot:
endif
	jcxz	aexit			; No, continue
	cmp	bl,ga_prev		; Yes, scanning forwards or backwards?
	je	short abackward		; Backwards.
;	 mov	 si,es			 ; Forwards.   Put extra space at end of
	mov	si,dx			; free block
	call	gsplice			; ES:DI = block we are allocating
	jmps	aexit			; SI = block to mark as free
abackward:
	mov	si,es:[di].ga_size	; Scanning backwards.  Put extra space
	sub	si,dx			; at beginning of free block.
	inc	si
	call	gsplice
	mov	es,si			; ES:DI = block we are allocating
	mov	si,es:[di].ga_prev	; SI = block to mark as free

; Here with allocated block
;   AX = data address or zero if nothing allocated
;   ES:DI = address of block to mark as busy and zero init if requested
;   SI = address of block to mark as free

aexit:
	pop	dx			; waste adjusted requested size
	pop	dx			; Restore flags
	pop	es:[di].ga_owner	; Mark block as busy with owner field value
	pop	cx			; waste requested size
	mov	es:[di].ga_lruprev,di
	mov	es:[di].ga_lrunext,di
	push	ax			; previous free block
	mov	al,GA_SEGTYPE
	and	al,dl
	test	dh,GAH_NOTIFY
	jz	short no_notify
	or	al,GAH_NOTIFY
no_notify:
	mov	es:[di].ga_flags,al	; Store segment type bits

	mov	ax,es			; AX = address of client data

	test	dl,GA_ZEROINIT		; Want it zeroed?
	jz	short aexit1		; No, all done

	push	ax
	cCall	get_blotto
	mov	cx,es:[di].ga_size	; Yes, zero paragraphs
;	dec	cx			; to end of this block
	push	bx
	mov	bx,ax			; from beginning of client data
	call	gzero			; zero them
	pop	bx
	pop	ax
aexit1:
	mov	es,si			; Free any extra space
	pop	si			; previous free block
	dec	si			; make it RING 0 for gmarkfree
	call	gmarkfree

	or	ax,ax
	ret				; Return AX points to client portion
					; of block allocated.
cEnd nogen
```
## Description

- **Inferred:** 302 lines of masm-win assembly. The body contains 23 call/jump instructions and references 13 registers.
- Calls: galign, gsearch_fail, space_not_found, alloc_low, alloc_fixed, gcheckfree, is_there_theoretically_enough_space, can_we_clear_this_space, gmoveable, PreallocSel.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 36 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 36 conditional jumps and 5 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BL, BX, CH, CX, DH, DI, DL, DS, DX, ES, SI |
| Push / pop | 22 / 31 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [galign](/functions/win31-core-kernel/galign-811a11f1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 134 | call | confirmed |
| [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-092ab291) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 139 | tail-call | confirmed |
| [space_not_found](/functions/win31-core-kernel/space-not-found-a8be9448) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 156 | tail-call | confirmed |
| [alloc_low](/functions/win31-core-kernel/alloc-low-105dba69) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 161 | tail-call | confirmed |
| [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-600660ff) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 186 | tail-call | confirmed |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-4ea4b940) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 187 | call | confirmed |
| [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-2fca3f95) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 201 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 206 | call | confirmed |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-4ea4b940) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 208 | call | confirmed |
| [gmoveable](/functions/win31-core-kernel/gmoveable-9a70a868) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 220 | call | confirmed |
| [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 224 | call | confirmed |
| [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 229 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 230 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 247 | call | confirmed |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 296 | call | confirmed |
| [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 346 | call | confirmed |
| [gdel_free](/functions/win31-core-kernel/gdel-free-82cbc5bc) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 351 | call | confirmed |
| [check_this_space](/functions/win31-core-kernel/check-this-space-d7db3395) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 359 | call | confirmed |
| [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 367 | call | confirmed |
| [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 373 | call | confirmed |
| [get_blotto](/functions/win31-core-kernel/get-blotto-63d1302a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 404 | call | confirmed |
| [gzero](/functions/win31-core-kernel/gzero-34f1286a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 409 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 416 | call | confirmed |

## Related functions

- [alloc_high](/functions/win31-core-kernel/alloc-high-97f6e036) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_low](/functions/win31-core-kernel/alloc-low-105dba69) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-600660ff) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [space_not_found](/functions/win31-core-kernel/space-not-found-a8be9448) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [do_compact](/functions/win31-core-kernel/do-compact-3d0f5d33) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-092ab291) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-2fca3f95) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2ada17df) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [is_there_hope](/functions/win31-core-kernel/is-there-hope-55b1a2a7) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gfindfree](/functions/win31-core-kernel/gfindfree-a1521ce8) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gcheckfree](/functions/win31-core-kernel/gcheckfree-4ea4b940) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-34f1286a) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) — WIN31/CORE/KERNEL/2GALLOC.ASM

There are 8 more functions in [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
