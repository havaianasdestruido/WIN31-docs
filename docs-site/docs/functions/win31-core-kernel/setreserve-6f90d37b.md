---
title: "SetReserve (KERNEL)"
description: "SetReserve is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 891) that stores a value. Signature, definition, callers and call sites for…"
keywords:
  - "SetReserve"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/setreserve-6f90d37b"
sidebar_label: "SetReserve"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetReserve is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 891) that stores a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"SetReserve (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SetReserve, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setreserve-6f90d37b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setreserve-6f90d37b\",\"name\":\"SetReserve\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SetReserve\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SetReserve

SetReserve is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 891) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMOREME.ASM#L891) |
| Lines | 891-906 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	SetReserve,<PUBLIC,FAR>,<di>
```
## Full definition

```nasm
cProc	SetReserve,<PUBLIC,FAR>,<di>
	parmW	paras
cBegin
	SetKernelDS
	mov	ds, pGlobalHeap
	UnSetKernelDS
	xor	di,di
	mov	bx, paras
	mov	ds:[di].gi_reserve, bx
	shl	bx, 4
	cCall	get_physical_address,<ds:[di].hi_last>
	sub	ax, bx
	sbb	dx, di
	mov	ds:[di].gi_disfence_lo, ax
	mov	ds:[di].gi_disfence_hi, dx
cEnd
```
## Description

- **Inferred:** 16 lines of masm-win assembly. The body contains 1 call/jump instructions and references 5 registers.
- Calls: get_physical_address.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `paras` | `WORD` | **Inferred:** declared with `parmW	paras`, a stack argument. |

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
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, DI, DS, DX |
| Push / pop | 0 / 0 |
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
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 901 | call | confirmed |

## Related functions

- [genter](/functions/win31-core-kernel/genter-570fa173) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gleave](/functions/win31-core-kernel/gleave-3493ee9c) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gavail](/functions/win31-core-kernel/gavail-6d559557) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [greserve](/functions/win31-core-kernel/greserve-f88cbfb6) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-29116ce5) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gnotify](/functions/win31-core-kernel/gnotify-0ee4d18a) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [MemoryFreed](/functions/win31-core-kernel/memoryfreed-d10487cf) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-b3d16ef7) — WIN31/CORE/KERNEL/2GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
