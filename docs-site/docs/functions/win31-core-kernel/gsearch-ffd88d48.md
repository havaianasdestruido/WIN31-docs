---
title: "gsearch (KERNEL) (3GALLOC.ASM)"
description: "gsearch is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 118) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gsearch"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gsearch-ffd88d48"
sidebar_label: "gsearch"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gsearch is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 118) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gsearch (KERNEL) (3GALLOC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gsearch, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gsearch-ffd88d48\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gsearch-ffd88d48\",\"name\":\"gsearch\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gsearch\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gsearch

gsearch is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 118) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GALLOC.ASM#L118) |
| Lines | 118-409 |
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

	CheckKernelDS	fs
	ReSetKernelDS	fs

	mov	gsearch_state_machine,codeOFFSET grow_heap

look_again:
	push	ebx			; Save requested size
	push	cx			; Save owner
	push	ax			; Save flags
	clc				; Instead of add
	call	galign			; Get requested size in EDX
	push	edx			; Save adjusted requested size

; see if there is any one free space large enough for the request first

	mov	cx,[di].gi_free_count
	jcxz	were_hosed_from_start
	mov	esi,[di].phi_first
is_there_one:
	mov	esi,ds:[esi].pga_freenext
	cmp	edx,ds:[esi].pga_size
	jbe	short got_one
	loop	is_there_one
were_hosed_from_start:
	jmp	space_not_found

got_one:
	mov	ebx,pga_prev		; search backwards
	test	al,GA_ALLOCHIGH
	jz	short alloc_low

;------ allocate disc code -------

	public	alloc_high
alloc_high:
	mov	cx,[di].gi_free_count
	mov	esi,[di].phi_last		; Start with last entry.
alloc_high_loop:
	mov	esi,ds:[esi].pga_freeprev
	cmp	edx,ds:[esi].pga_size
	jbe	afound			; Yes, exit search loop
	loop	alloc_high_loop
	jmp	space_not_found


;------ allocate moveable ---------

	public	alloc_low
alloc_low:
	mov	ebx,pga_next		; Search forwards.
	test	al,GA_MOVEABLE
	jz	short alloc_fixed
	call	gcheckfree		; Room for requested size?
	jb	short space_not_found
	jmp	afound

;------ allocate fixed ------------

	public	alloc_fixed
alloc_fixed:
	mov	esi,[di].phi_first	; Start with first entry.
	mov	cx,[di].hi_count
	mov	esi,ds:[esi+ebx]	; Skip first sentinel
alloc_fixed_loop:
	push	cx
	push	esi
	call	is_there_theoretically_enough_space
	cmp	eax,edx
	jb	short nope
	pop	esi
	pop	cx
	call	can_we_clear_this_space
	jz	short anext1
	call	gcheckfree		; Yes, room for requested size?
	jb	short anext1
					; Now we have enough free space,
					; slide it back as far as possible.
	push	eax			; This is to prevent us blocking
	push	edx			; the growth of moveable blocks.
	push	ebx			; AND to keep pagelocked code together
	call	PreallocArena
	jz	short no_sliding

	mov	ebx, pga_prev		; Sliding backwards
keep_sliding:
	call	gslide
	jnz	keep_sliding

no_sliding:
	pop	ebx
	pop	edx
	pop	eax

	pop	edx
	pop	cx
	test	ch, GA_ALLOC_DOS
	push	cx
	push	edx
	jz	afound
	cmp	ds:[esi].pga_address, 100000h	; > 1Mb?
	jb	afound
	jmps	gsearch_fail

nope:
	or	eax,eax
	jz	short hosed_again
anext:
	add	sp, 6			; get rid of CX, ESI on the stack
anext1:
	mov	esi,ds:[esi+ebx]
	loop	alloc_fixed_loop
	jmps	and_again

hosed_again:
	pop	esi
	pop	cx
and_again:

; no one space big enough, try compacting

	public	space_not_found
space_not_found:
	pop	edx			; get adjusted size
	pop	ax			; get flags
	push	ax
	push	edx
;	test	al,GA_ALLOCHIGH
;	jnz	short ask_for_what_we_need
;	add	edx,0400h		; ask for 1k more
;	jnc	short ask_for_what_we_need	; no overflow
;	mov	edx,-1
ask_for_what_we_need:

	jmp	gsearch_state_machine

;------------------------------

public	do_compact			; for debugging

do_compact:
	mov	gsearch_state_machine,codeOFFSET gsearch_fail
	call	gcompact

over_compact:
	pop	edx
	pop	ax
	pop	cx
	pop	ebx
	jmp	look_again

public	grow_heap			; for debugging

grow_heap:
	mov	gsearch_state_machine,codeOFFSET do_compact

	push	edx			; can we get the space from DPMI?
	call	GrowHeap
	pop	edx
	jnc	short over_compact

	call	InnerShrinkHeap 	; try to give back DPMI blocks so DPMI
	jz	short do_compact	;   mmgr can defragment its memory

	push	edx			; gave some back, try to get it again
	call	GrowHeap
	pop	edx
	jnc	over_compact
doomed:

;------------------------------

public	gsearch_fail			; for debugging

gsearch_fail:				; get size of largest free block
	.errnz	doomed-gsearch_fail
	xor	edx,edx
	mov	cx,[di].gi_free_count
	jcxz	gs_failure
	mov	esi,[di].phi_first
largest_loop:
	mov	esi,ds:[esi].pga_freenext
	mov	eax,ds:[esi].pga_size
	cmp	edx,eax
	jae	short new_smaller
	mov	edx,eax
new_smaller:
	loop	largest_loop
gs_failure:
	pop	eax			; adjusted requested size
	pop	ax			; AX = flags

	pop	cx			; CX = owner field
	pop	eax			; waste requested size
	xor	eax,eax			; Return zero, with ZF = 1
	ret

; Here when we have a block big enough.
;   ES:DI = address of block
;   AX = size of block, including header
;   DX = requested size, including header
;   BX = ga_prev if backwards search and ga_next if forwards search

afound:
	mov	ecx,ds:[esi].pga_size	; Use actual size of free block
	sub	ecx,edx			; (found size - requested size)
	jecxz	no_arena_needed
	call	PreallocArena
	jnz	short no_arena_needed

;
; Try to detect infinite loop here.  If we are out of arenas, and
; the compact failed once, then another one isn't going to do much
; good.
;
	cmp	gsearch_state_machine,codeOFFSET gsearch_fail
	je	gsearch_fail

	pop	edx			; get adjusted size
	pop	ax			; get flags
	push	ax
	push	edx
	and	ds:[di].gi_cmpflags, NOT (GA_NODISCARD+GA_NOCOMPACT)
	or	ds:[di].gi_cmpflags, COMPACT_ALLOC
	mov	edx, -1			; Discard the world!
	jmp	do_compact

no_arena_needed:
	mov	eax,ds:[esi].pga_freeprev
	call	gdel_free		; remove the alloc block from freelist
	jecxz	aexitx
	cmp	bl,pga_prev		; Yes, scanning forwards or backwards?
	je	short abackward		; Backwards.
	call	gsplice			; FS:ESI = block we are allocating
	jmps	aexit			; EDX = block to mark as free
abackward:
	neg	edx
	add	edx,ds:[esi].pga_size	; Scanning backwards.  Put extra space
	call	gsplice
	xchg	edx, esi
	jmps	aexit

; Here with allocated block
;   AX = data address or zero if nothing allocated
;   ES:DI = address of block to mark as busy and zero init if requested
;   EDX = address of block to mark as free

aexitx:
	xor	edx,edx			; Assume nothing extra to free
aexit:
	pop	ecx			; waste adjusted requested size
	pop	cx			; Restore flags
	pop	ds:[esi].pga_owner	; Mark block as busy with owner field value
	add	sp, 4			; waste requested size
	mov	ds:[esi].pga_lruprev,edi
	mov	ds:[esi].pga_lrunext,edi

	push	esi
	mov	esi, edx		; Free any extra space
	mov	edx, eax		; Previous free block
	call	gmarkfree
	pop	esi

	mov	dx, cx
	mov	al,GA_SEGTYPE
	and	al,dl
	test	dh,GAH_NOTIFY
	jz	short no_notify
	or	al,GAH_NOTIFY
no_notify:
	mov	ds:[esi].pga_flags,al	; Store segment type bits
	mov	eax,esi			; AX = address of client data

	test	cl,GA_ZEROINIT		; Want it zeroed?
	jz	short aexit1		; No, all done

	push	eax
	cCall	get_blotto
	mov	ecx,ds:[esi].pga_size	; Yes, zero paragraphs
	push	bx
	mov	bx,ax			; from beginning of client data
	call	gzero			; zero them
	pop	bx
	pop	eax
aexit1:

	or	eax,eax
	ret				; Return AX points to client portion
	UnSetKernelDS	FS		; of block allocated.
cEnd nogen
```
## Description

- **Inferred:** 292 lines of masm-win assembly. The body contains 25 call/jump instructions and references 20 registers.
- Calls: galign, space_not_found, alloc_low, alloc_fixed, gcheckfree, is_there_theoretically_enough_space, can_we_clear_this_space, PreallocArena, gslide, gcompact.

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

**Inferred:** 36 conditional jumps and 4 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BL, BX, CH, CL, CX, DH, DI, DL, DS, DX, EAX, EBX, ECX, EDI, EDX, ES, ESI, SP |
| Push / pop | 20 / 29 |
| Stack adjustment | 6, 4 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 69 | import | confirmed (ambiguous name) |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-2486a780) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 932 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 29 | import | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-17d84b8f) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 183 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 469 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 594 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 64 | import | confirmed (ambiguous name) |
| [gwire](/functions/win31-core-kernel/gwire-da64450f) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1024 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 36 | import | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-5d93d661) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 192 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 467 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 607 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 69
externNP gcompact
externNP gmovebusy
externNP gsearch
externNP genter
externNP gleave
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 932
	mov	bx,es:[di].ga_size
	mov	cx,es:[di].ga_owner
	call	gsearch 		; AX = segment
	pop	cx
	pop	bx			; Object handle.
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 29
externNP gjoin
externNP gzero
externNP gsearch
externNP gmarkfree
;externNP gcheckfree
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 183
	jz	allocate_zero_size

	call	gsearch 		; Search for block big enough
	jnz	bleech
	mov	cx, ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 469
	and	[di].gi_cmpflags,CMP_FLAGS
	push	si			; save handle
	call	gsearch			; Find block big enough
	pop	si			; restore existing handle
	jz	racre_fail1
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 594
	jz	racantmove
	mov	cx,bx			; CX = owner (use size for now)
	call	gsearch			; Find block big enough
	jz	racantmove		; Cant find one, grow in place now?
	mov	cx,hMem
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 64
externNP gcompact
externNP gmovebusy
externNP gsearch
externNP genter
externNP gleave
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1024
	mov	cx,ds:[esi].pga_owner

	call	gsearch 		; AX = segment
	pop	cx
	pop	bx			; Object handle.
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 36
externNP gjoin
externNP gzero
externNP gsearch
externNP gmarkfree
;externNP gdel_free
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 192
	jz	allocate_zero_size

	call	gsearch 		; Search for block big enough
	jz	ga_exit			; Done, if couldn't get enough
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 467
	and	[di].gi_cmpflags,CMP_FLAGS or GA_ALLOCHIGH
	push	si			; save handle
	call	gsearch			; Find block big enough
	pop	si			; restore existing handle
	jz	rafailmem1
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 607
;;;	mov	bx,si			; EBX = size of new block
	mov	cx,1			; CX = owner (use size for now)
	call	gsearch			; Find block big enough
	jz	short racantmove	; Cant find one, grow in place now?
	mov	esi, eax		; ESI = destination arena
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [galign](/functions/win31-core-kernel/galign-811a11f1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 131 | call | confirmed |
| [space_not_found](/functions/win31-core-kernel/space-not-found-02e51628) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 145 | tail-call | confirmed |
| [alloc_low](/functions/win31-core-kernel/alloc-low-b8b0f822) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 150 | tail-call | confirmed |
| [space_not_found](/functions/win31-core-kernel/space-not-found-02e51628) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 163 | tail-call | confirmed |
| [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-6e4b581a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 172 | tail-call | confirmed |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 173 | call | confirmed |
| [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-a785b261) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 187 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 192 | call | confirmed |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 194 | call | confirmed |
| [PreallocArena](/functions/win31-core-kernel/preallocarena-86fd9e8d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 201 | call | confirmed |
| [gslide](/functions/win31-core-kernel/gslide-cd9ad729) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 206 | call | confirmed |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 262 | call | confirmed |
| [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 277 | call | confirmed |
| [InnerShrinkHeap](/functions/win31-core-kernel/innershrinkheap-8ebda59a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 281 | call | confirmed |
| [do_compact](/functions/win31-core-kernel/do-compact-5b7cb5f8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 282 | tail-call | confirmed |
| [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 285 | call | confirmed |
| [PreallocArena](/functions/win31-core-kernel/preallocarena-86fd9e8d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 327 | call | confirmed |
| [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-2cd65686) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 336 | tail-call | confirmed |
| [do_compact](/functions/win31-core-kernel/do-compact-5b7cb5f8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 345 | tail-call | confirmed |
| [gdel_free](/functions/win31-core-kernel/gdel-free-c048adfa) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 349 | call | confirmed |
| [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 353 | call | confirmed |
| [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 358 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-b8972b33) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 380 | call | confirmed |
| [get_blotto](/functions/win31-core-kernel/get-blotto-63d1302a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 397 | call | confirmed |
| [gzero](/functions/win31-core-kernel/gzero-7a550878) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 401 | call | confirmed |

## Related functions

- [alloc_high](/functions/win31-core-kernel/alloc-high-11c1d4c3) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_low](/functions/win31-core-kernel/alloc-low-b8b0f822) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-6e4b581a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [space_not_found](/functions/win31-core-kernel/space-not-found-02e51628) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [do_compact](/functions/win31-core-kernel/do-compact-5b7cb5f8) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [grow_heap](/functions/win31-core-kernel/grow-heap-434e6444) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-2cd65686) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-a785b261) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2e27f732) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [is_there_hope](/functions/win31-core-kernel/is-there-hope-e79695f1) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-7a550878) — WIN31/CORE/KERNEL/3GALLOC.ASM

There are 5 more functions in [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
