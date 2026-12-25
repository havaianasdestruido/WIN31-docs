---
title: "gsplice (KERNEL) (3GALLOC.ASM)"
description: "gsplice is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 966) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gsplice"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gsplice-4696bc2a"
sidebar_label: "gsplice"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gsplice is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 966) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gsplice (KERNEL) (3GALLOC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gsplice, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gsplice-4696bc2a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gsplice-4696bc2a\",\"name\":\"gsplice\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gsplice\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gsplice

gsplice is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 966) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GALLOC.ASM#L966) |
| Lines | 966-993 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gsplice,<PUBLIC,NEAR>,<EAX,EBX>
```
## Full definition

```nasm
cProc	gsplice,<PUBLIC,NEAR>,<EAX,EBX>
cBegin

	mov	ebx,ds:[esi].pga_size
	sub	ebx,edx			; get size of 2nd new block made
	mov	eax, ds:[esi].pga_address
	add	eax, edx
	cCall	alloc_arena_header,<eax>

	inc	[di].hi_count		; Adding new arena entry
	mov	ecx, eax
	xchg	ds:[esi].pga_next,ecx	; and old.next = new
	mov	ds:[ecx].pga_prev,eax	; [old old.next].prev = new

	mov	ds:[eax].pga_next,ecx	; new.next = old old.next
	mov	ds:[eax].pga_prev,esi

	mov	ds:[eax].pga_size,ebx
	mov	ds:[eax].pga_sig,GA_SIGNATURE
	mov	ds:[eax].pga_owner,di	; Zero owner & handle fields
	mov	ds:[eax].pga_flags,0	; For good measure.
	mov	ds:[eax].pga_handle,di

	mov	ds:[esi].pga_size,edx

	mov	edx, eax
gsplice_ret:
cEnd
```
## Description

- **Inferred:** 28 lines of masm-win assembly. The body contains 1 call/jump instructions and references 7 registers.
- Calls: alloc_arena_header.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | DI, DS, EAX, EBX, ECX, EDX, ESI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 353 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 358 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 799 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 353
	cmp	bl,pga_prev		; Yes, scanning forwards or backwards?
	je	short abackward		; Backwards.
	call	gsplice			; FS:ESI = block we are allocating
	jmps	aexit			; EDX = block to mark as free
abackward:
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 358
	neg	edx
	add	edx,ds:[esi].pga_size	; Scanning backwards.  Put extra space
	call	gsplice
	xchg	edx, esi
	jmps	aexit
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 799
	push	ds:[esi].pga_freeprev
	call	gdel_free
	call	gsplice

; DS:ESI = addr of block to mark as busy, FS:EDX = addr of block to mark as free
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [alloc_arena_header](/functions/win31-core-kernel/alloc-arena-header-60d8a037) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 973 | call | confirmed |

## Related functions

- [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) — WIN31/CORE/KERNEL/3GALLOC.ASM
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
- [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-7a550878) — WIN31/CORE/KERNEL/3GALLOC.ASM

There are 5 more functions in [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
