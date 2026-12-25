---
title: "init_free_to_CCCC (KERNEL)"
description: "init_free_to_CCCC is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1540) that initialises state. Signature, definition, callers and call…"
keywords:
  - "init_free_to_CCCC"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/init-free-to-cccc-5c3c631f"
sidebar_label: "init_free_to_CCCC"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"init_free_to_CCCC is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1540) that initialises state. Signature, definition, callers and call\\u2026\",\"headline\":\"init_free_to_CCCC (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"init_free_to_CCCC, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/init-free-to-cccc-5c3c631f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/init-free-to-cccc-5c3c631f\",\"name\":\"init_free_to_CCCC\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"init_free_to_CCCC\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# init_free_to_CCCC

init_free_to_CCCC is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1540) that initialises state.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L1540) |
| Lines | 1540-1577 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if KDEBUG |
| Parser | asm |

## Signature

```nasm
cProc	init_free_to_CCCC,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	init_free_to_CCCC,<PUBLIC,NEAR>
cBegin nogen
	push	ds
	SetKernelDS
	test	Kernel_flags,kf_check_free
	jz	short dont_init
	push	cx
	push	di
	push	es
	xor	di,di
	mov	ds,pGlobalHeap
	UnSetKernelDS
	mov	cx,[di].gi_free_count
	mov	es,[di].hi_first
	mov	es,es:[di].ga_freenext
CCCC_all_loop:
	call	CCCC
	mov	es,es:[di].ga_freenext
	loop	CCCC_all_loop

; get EMS land if there

	mov	cx,[di].gi_alt_free_count
	jcxz	no_alts
	mov	es,[di].gi_alt_first
	mov	es,es:[di].ga_freenext
CCCC_alt_loop:
	call	CCCC
	mov	es,es:[di].ga_freenext
	loop	CCCC_alt_loop
no_alts:
	pop	es
	pop	di
	pop	cx
dont_init:
	pop	ds
	ret
cEnd nogen
```
## Description

- **Inferred:** 38 lines of masm-win assembly. The body contains 2 call/jump instructions and references 4 registers.
- Calls: CCCC.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 2 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 2 conditional jumps and 2 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | CX, DI, DS, ES |
| Push / pop | 4 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 273 | import | confirmed |
| [BootDone](/functions/win31-core-kernel/bootdone-6a749c8a) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2335 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 273
if KDEBUG
ife PMODE32
externNP init_free_to_CCCC
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2335

ife PMODE32
	call	init_free_to_CCCC
endif
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [CCCC](/functions/win31-core-kernel/cccc-0a13cd10) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1556 | call | confirmed |
| [CCCC](/functions/win31-core-kernel/cccc-0a13cd10) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1567 | call | confirmed |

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
