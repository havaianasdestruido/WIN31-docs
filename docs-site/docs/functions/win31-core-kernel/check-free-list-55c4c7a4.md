---
title: "check_free_list (KERNEL) (3GALLOC.ASM)"
description: "check_free_list is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 1343) that validates its input. Signature, definition, callers and call…"
keywords:
  - "check_free_list"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/check-free-list-55c4c7a4"
sidebar_label: "check_free_list"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"check_free_list is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 1343) that validates its input. Signature, definition, callers and call\\u2026\",\"headline\":\"check_free_list (KERNEL) (3GALLOC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"check_free_list, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-free-list-55c4c7a4\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-free-list-55c4c7a4\",\"name\":\"check_free_list\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"check_free_list\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# check_free_list

check_free_list is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 1343) that validates its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GALLOC.ASM#L1343) |
| Lines | 1343-1402 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if KDEBUG |
| Parser | asm |

## Signature

```nasm
cProc	check_free_list,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	check_free_list,<PUBLIC,NEAR>
cBegin nogen
	push	eax
	push	ebx
	push	cx
	push	esi
	push	ds
	SetKernelDS
	cmp	fCheckFree,0
	jnz	short cfl_outta_here
	test	Kernel_flags,kf_check_free
	jnz	short cfl_check_it_out
cfl_outta_here:
	jmp	all_done
cfl_check_it_out:
	mov	ds,pGlobalHeap
	UnSetKernelDS
	mov	esi,[di].phi_first
	mov	cx,[di].gi_free_count
	or	cx,cx
	jz	all_done
	mov	eax, ds:[esi].pga_freenext
	mov	esi, eax
check_chain_loop:
	mov	ebx,ds:[esi].pga_freeprev
	mov	esi,ds:[esi].pga_freenext
	cmp	ds:[ebx].pga_freenext,eax
	jz	short prev_okay
prev_bad:
	push	esi
	mov	esi, eax
	kerror	0FFh,<free_list: prev bad>,bx,si
	mov	eax, esi
	pop	esi
prev_okay:
	cmp	ds:[esi].pga_freeprev,eax
	jnz	short next_bad
	mov	ebx,esi
	jmps	next_okay
next_bad:
	mov	bx, ax
	kerror	0FFh,<free_list: next bad>,bx,es
next_okay:
	mov	eax,esi
	loop	check_chain_loop
	SetKernelDS
	mov	ds,pGlobalHeap
	UnSetKernelDS
	cmp	[di].phi_last,eax
	jz	short all_done
	mov	bx, ax
	kerror	0FFh,<free_list: count bad>,[di].phi_last,bx
all_done:
	pop	ds
	pop	esi
	pop	cx
	pop	ebx
	pop	eax
	ret
cEnd nogen
```
## Description

- **Inferred:** 60 lines of masm-win assembly. The body contains 0 call/jump instructions and references 10 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 8 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 8 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, EAX, EBX, ES, ESI, SI |
| Push / pop | 6 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GACHECK.ASM](/files/win31-core-kernel/3gacheck-asm-9f7aed65) | 23 | import | confirmed (ambiguous name) |
| [CheckGlobalHeap](/functions/win31-core-kernel/checkglobalheap-8a7c055f) | [WIN31/CORE/KERNEL/3GACHECK.ASM](/files/win31-core-kernel/3gacheck-asm-9f7aed65) | 169 | call | confirmed (ambiguous name) |
| [gadd_free](/functions/win31-core-kernel/gadd-free-408464a0) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 1259 | call | confirmed |
| [gdel_free](/functions/win31-core-kernel/gdel-free-c048adfa) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 1310 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/GACHECK.ASM](/files/win31-core-kernel/gacheck-asm-c0f5c00a) | 22 | import | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GACHECK.ASM, line 23

externNP check_lru_list
externNP check_free_list

externFP ValidateFreeSpaces
```

```nasm
; File: WIN31/CORE/KERNEL/3GACHECK.ASM, line 169
	xor	ax, ax
	call	check_lru_list
	call	check_free_list
;	push	cs
;	call	near ptr ValidateFreeSpaces
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 1259

if KDEBUG
	call	check_free_list
endif
gaf_exit:
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 1310
	dec	[di].gi_free_count
if KDEBUG
	call	check_free_list
endif
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/GACHECK.ASM, line 22

externNP check_lru_list
externNP check_free_list
externNP get_physical_address
```

## Calls

No call to another indexed function was detected in the body.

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
- [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) — WIN31/CORE/KERNEL/3GALLOC.ASM

There are 5 more functions in [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
