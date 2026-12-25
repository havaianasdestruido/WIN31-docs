---
title: "MemoryFreed (KERNEL) (3GMOREME.ASM)"
description: "MemoryFreed is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 629) that performs a specific step of the subsystem it belongs to."
keywords:
  - "MemoryFreed"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/memoryfreed-fd80bf71"
sidebar_label: "MemoryFreed"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"MemoryFreed is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 629) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"MemoryFreed (KERNEL) (3GMOREME.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MemoryFreed, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/memoryfreed-fd80bf71\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/memoryfreed-fd80bf71\",\"name\":\"MemoryFreed\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MemoryFreed\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MemoryFreed

MemoryFreed is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 629) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMOREME.ASM#L629) |
| Lines | 629-651 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	MemoryFreed,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	MemoryFreed,<PUBLIC,FAR>

	parmW	memory_freed
cBegin
	xor	ax,ax
	SetKernelDS
	test	Kernel_Flags[1],kf1_GLOBALNOTIFY
	jz	short mf_done
	mov	ds,pGlobalHeap
	UnSetKernelDS
	mov	ax,memory_freed
	or	ax,ax
	jz	short mf_inquire
	or	ds:[hi_ncompact],1	; Remember we discarded something
	sub	ds:[hi_distotal],ax	; Have we discarded enough yet?
	ja	short mf_inquire
	or	ds:[hi_ncompact],10h	; To tell gdiscard that we're done.
mf_inquire:
	mov	ax,ds:[hi_distotal]	; Have we discarded enough yet?
mf_done:
	xor	dx,dx

cEnd
```
## Description

- **Inferred:** 23 lines of masm-win assembly. The body contains 0 call/jump instructions and references 3 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `memory_freed` | `WORD` | **Inferred:** declared with `parmW	memory_freed`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 3 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 3 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, DS, DX |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [genter](/functions/win31-core-kernel/genter-fd4a2bd4) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gleave](/functions/win31-core-kernel/gleave-b0c9eb10) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gavail](/functions/win31-core-kernel/gavail-79947fae) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gnotify](/functions/win31-core-kernel/gnotify-66132465) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-19349741) — WIN31/CORE/KERNEL/3GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
