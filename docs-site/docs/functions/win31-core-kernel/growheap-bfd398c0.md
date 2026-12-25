---
title: "GrowHeap (KERNEL)"
description: "GrowHeap is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 411) that performs a specific step of the subsystem it belongs to."
keywords:
  - "GrowHeap"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/growheap-bfd398c0"
sidebar_label: "GrowHeap"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GrowHeap is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 411) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"GrowHeap (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GrowHeap, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/growheap-bfd398c0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/growheap-bfd398c0\",\"name\":\"GrowHeap\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GrowHeap\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GrowHeap

GrowHeap is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 411) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GALLOC.ASM#L411) |
| Lines | 411-550 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GrowHeap,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	GrowHeap,<PUBLIC,NEAR>
cBegin nogen
	CheckKernelDS	FS
	ReSetKernelDS	fs
	cmp	FreeArenaCount, 4	; 3 for below, 1 for a gsplice later
	jb	short gh_fail

	pushad
	push	edx			; Save requested size
					; If they want more than 64k, assume they
					; want a big block and just allocate that amount.
	cmp	edx, 64*1024		; Want more than 64k?
	jae	short ask_for_it	;   yes, just round up
	mov	edx, 128*1024		;   no, try for 128k
ask_for_it:
	mov	ebx, edx
	add	ebx, 4096-1		; Round up to 4k multiple
	and	bx, NOT (4096-1)

	push	ebx			; Length we will ask for
	mov	cx, bx
	shr	ebx, 16
	mov	ax, 0501h		; Allocate Memory Block
	int	31h			; Get our memory
	jnc	short got_more_memory

	pop	ebx			; Toss length we asked for

					; Couldn't get our 1st choice, how
	call	GetDPMIFreeSpace	;   much is available
	mov	ebx, eax		;   ebx = largest available

	pop	edx			; Requested size
	cmp	ebx, edx		; Enough for request?
	jbe	SHORT gh_fail_pop

	push	edx			; Expected on stack below
	push	ebx			; Length we will ask for
	mov	cx, bx
	shr	ebx, 16
	mov	ax, 0501h		; Allocate Memory Block
	int	31h			; Get our memory
	jnc	short got_more_memory

	add	sp, 8			; Toss requested size & len asked for

gh_fail_pop:
	popad
gh_fail:
	stc				; No chance mate!
	ret
					; Now we have a new block
					; Sort it in to the heap
					; Create NOT THERE blocks to
got_more_memory:			; bracket the new block
	inc	Win386_Blocks
	pop	edx			; Length of block allocated
if KDEBUG
	mov	eax, edx
	shr	eax, 16
	krDebugOut <DEB_TRACE OR DEB_KrMemMan>, "GrowHeap: #ax#DX allocated"
endif
	shl	ebx, 16
	mov	bx, cx			; EBX has linear address
	pop	ecx			; Toss original length
	shl	esi, 16
	mov	si, di			; ESI has WIN386 handle
	xor	edi, edi
	cCall	alloc_arena_header,<ebx>
	mov	ecx, eax		; First not there arena
	mov	[ecx].pga_size, edi
	mov	[ecx].pga_sig, GA_SIGNATURE
	mov	[ecx].pga_owner, GA_NOT_THERE
	mov	[ecx].pga_handle, di
	mov	[ecx].pga_flags, di
	mov	[ecx].pga_lrunext, esi	; Save WIN386 handle here
	mov	[ecx].pga_lruprev, edi
	cCall	alloc_arena_header,<ebx>
	mov	[eax].pga_size, edx	; Free block
	push	ebx			; Save address
	add	edx, ebx		; Address of end of block
	mov	ebx, eax
	mov	[ecx].pga_next, ebx
	mov	[ebx].pga_prev, ecx
	mov	[ebx].pga_owner, di
	cCall	alloc_arena_header,<edx>
	mov	edx, eax
	mov	[ebx].pga_next, edx
	mov	[edx].pga_prev, ebx
	mov	[edx].pga_size, edi
	mov	[edx].pga_owner, GA_NOT_THERE
	mov	[edx].pga_handle, di
	mov	[edx].pga_flags, di
	mov	[edx].pga_sig, GA_SIGNATURE
	mov	[edx].pga_lrunext, edi
	mov	[edx].pga_lruprev, edi

	pop	eax			; Address of block
sort_it:
	mov	esi, [edi].phi_first
	cmp	eax, [esi].pga_address	; Below start of heap?
	ja	short sort_loop		;   no, sort it in
;	int	3			; [this code never reached]
	mov	[esi].pga_address, eax	;   yes, adjust sentinel
	jmps	link_it_in		; Sentinel now points to new block

sort_loop:
	mov	esi, [esi].pga_next
	cmp	[esi].pga_next, esi	; At end?
	je	short sort_found	;   yes, put here
	cmp	[esi].pga_owner, GA_NOT_THERE
	jne	short sort_loop
	mov	esi, [esi].pga_prev	; Will go after previous block.

sort_found:				; Block will go after ESI
	cmp	[esi].pga_next, esi	; This the sentinel?
	jne	short link_it_in	;   no, link it in
	mov	eax, [edx].pga_address	;   yes, adjust sentinel
	mov	[esi].pga_address, eax
	sub	eax, [di].gi_reserve	; Adjust fence
	mov	[di].gi_disfence_lo, ax
	shr	eax, 16
	mov	[di].gi_disfence_hi, ax
	mov	esi, [esi].pga_prev	; New block goes before sentinel

link_it_in:				; Link it in after ESI
	mov	[ecx].pga_prev, esi
	xchg	[esi].pga_next, ecx
	mov	[edx].pga_next, ecx
	mov	[ecx].pga_prev, edx

	add	[di].hi_count, 3	; Three more entries in heap
	mov	esi, ebx
	xor	edx, edx
	call	gmarkfree		; To be picked up next time around
	popad
	clc
	ret
	UnSetKernelDS	FS
cEnd nogen
```
## Description

- **Inferred:** 140 lines of masm-win assembly. The body contains 5 call/jump instructions and references 13 registers.
- Calls: GetDPMIFreeSpace, alloc_arena_header, gmarkfree.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 10 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 10 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DX, EAX, EBX, ECX, EDI, EDX, ESI, SI, SP |
| Push / pop | 6 / 7 |
| Stack adjustment | 8 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 277 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 285 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 35 | import | confirmed |
| [GlobalInit](/functions/win31-core-kernel/globalinit-2608d13e) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 191 | call | confirmed |
| [GlobalInit](/functions/win31-core-kernel/globalinit-2608d13e) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 194 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 41 | import | confirmed |
| [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 326 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 277

	push	edx			; can we get the space from DPMI?
	call	GrowHeap
	pop	edx
	jnc	short over_compact
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 285

	push	edx			; gave some back, try to get it again
	call	GrowHeap
	pop	edx
	jnc	over_compact
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 35
externNP alloc_data_sel
externNP alloc_data_sel32
externNP GrowHeap

GA_ALIGN_BYTES = (((GA_ALIGN+1) SHL 4) - 1)
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 191
	SetKernelDS fs
	mov	edx, 060000h			; Enough to boot quickly in
	call	GrowHeap
	jnc	short @F
	mov	edx, 020000h			; Insist on enough for fence
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 194
	jnc	short @F
	mov	edx, 020000h			; Insist on enough for fence
	call	GrowHeap
@@:
	UnSetKernelDS fs
```

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 41

externNP get_physical_address
externNP GrowHeap

externNP guncompact
```

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 326

	mov	edx, new_size
	call	GrowHeap
	jc	short try_compacting
	mov	eax, ds:[di].phi_last
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetDPMIFreeSpace](/functions/win31-core-kernel/getdpmifreespace-dcada56f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 440 | call | confirmed |
| [alloc_arena_header](/functions/win31-core-kernel/alloc-arena-header-60d8a037) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 479 | call | confirmed |
| [alloc_arena_header](/functions/win31-core-kernel/alloc-arena-header-60d8a037) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 488 | call | confirmed |
| [alloc_arena_header](/functions/win31-core-kernel/alloc-arena-header-60d8a037) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 496 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-b8972b33) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 545 | call | confirmed |

## Related functions

- [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_high](/functions/win31-core-kernel/alloc-high-11c1d4c3) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_low](/functions/win31-core-kernel/alloc-low-b8b0f822) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-6e4b581a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [space_not_found](/functions/win31-core-kernel/space-not-found-02e51628) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [do_compact](/functions/win31-core-kernel/do-compact-5b7cb5f8) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [grow_heap](/functions/win31-core-kernel/grow-heap-434e6444) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-2cd65686) — WIN31/CORE/KERNEL/3GALLOC.ASM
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
