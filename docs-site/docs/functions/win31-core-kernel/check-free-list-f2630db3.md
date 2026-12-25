---
title: "check_free_list (KERNEL)"
description: "check_free_list is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1690) that validates its input. Signature, definition, callers and call…"
keywords:
  - "check_free_list"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/check-free-list-f2630db3"
sidebar_label: "check_free_list"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"check_free_list is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1690) that validates its input. Signature, definition, callers and call\\u2026\",\"headline\":\"check_free_list (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"check_free_list, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-free-list-f2630db3\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-free-list-f2630db3\",\"name\":\"check_free_list\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"check_free_list\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# check_free_list

check_free_list is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1690) that validates its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L1690) |
| Lines | 1690-1754 |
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
	push	ax
	push	bx
	push	cx
	push	ds
	push	es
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
	mov	es,[di].hi_first
	mov	cx,[di].gi_free_count
	or	cx,cx
	jnz	short fuck_short_relative_jumps
	jmp	all_done
fuck_short_relative_jumps:
	mov	ax,es:[di].ga_freenext
	mov	es,ax
check_chain_loop:
	mov	ds,es:[di].ga_freeprev
	mov	es,es:[di].ga_freenext
	cmp	ds:[di].ga_freenext,ax
	jnz	short prev_bad
	mov	bx,ds
	cmp	ax,bx
	jmps	prev_okay
prev_bad:
	mov	bx, ax
	kerror	0FFh,<free_list: prev bad>,ds,bx
	mov	ax, bx
prev_okay:
	cmp	es:[di].ga_freeprev,ax
	jnz	short next_bad
	mov	bx,es
	cmp	ax,bx
	jmps	next_okay

next_bad:
	mov	bx, ax
	kerror	0FFh,<free_list: next bad>,bx,es
next_okay:
	mov	ax,es
	loop	check_chain_loop
	SetKernelDS
	mov	ds,pGlobalHeap
	UnSetKernelDS
	cmp	[di].hi_last,ax
	jz	short all_done
	mov	bx, ax
	kerror	0FFh,<free_list: count bad>,[di].hi_last,bx
all_done:
	pop	es
	pop	ds
	pop	cx
	pop	bx
	pop	ax
	ret
cEnd nogen
```
## Description

- **Inferred:** 65 lines of masm-win assembly. The body contains 0 call/jump instructions and references 6 registers.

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

**Inferred:** 10 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, ES |
| Push / pop | 5 / 5 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gadd_free](/functions/win31-core-kernel/gadd-free-b7f55528) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1347 | call | confirmed |
| [gdel_free](/functions/win31-core-kernel/gdel-free-82cbc5bc) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1404 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1347

if KDEBUG
	call	check_free_list
endif
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1404

if KDEBUG
	call	check_free_list
endif
	ret
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) — WIN31/CORE/KERNEL/2GALLOC.ASM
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

There are 8 more functions in [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
