---
title: "SetSwapAreaSize (KERNEL) (3GMOREME.ASM)"
description: "SetSwapAreaSize is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 688) that stores a value. Signature, definition, callers and call sites for…"
keywords:
  - "SetSwapAreaSize"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/setswapareasize-19349741"
sidebar_label: "SetSwapAreaSize"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetSwapAreaSize is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 688) that stores a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"SetSwapAreaSize (KERNEL) (3GMOREME.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SetSwapAreaSize, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setswapareasize-19349741\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setswapareasize-19349741\",\"name\":\"SetSwapAreaSize\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SetSwapAreaSize\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SetSwapAreaSize

SetSwapAreaSize is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 688) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMOREME.ASM#L688) |
| Lines | 688-719 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   SetSwapAreaSize,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc   SetSwapAreaSize,<PUBLIC,FAR>
	parmW   nParas
	localW	MxCodeSwapArea
cBegin
	SetKernelDS
	mov	ax,nParas
	mov	cx,MaxCodeSwapArea
	mov	MxCodeSwapArea,cx	; avoid a segment load later
	cmp	ax,cx
	jbe	short requested_size_OK
	mov	ax,cx
requested_size_OK:
	mov	ds,CurTDB
	UnSetKernelDS
	mov	ds,ds:[TDB_pModule]	; Get exe header address
	or	ax,ax			; just a query request?
	jz	short got_it			; yes
	xchg	ds:[ne_swaparea],ax
	push	ax
	call	CalcMaxNRSeg
	pop	dx
	or	ax,ax
	jnz	short got_it
	mov	ds:[ne_swaparea],dx
got_it:
	mov	ax,ds:[ne_swaparea]
	mov	dx,MxCodeSwapArea
	cmp	cx,dx
	ja	short cant_get_that_much
	mov	dx,cx
cant_get_that_much:
cEnd
```
## Description

- **Inferred:** 32 lines of masm-win assembly. The body contains 1 call/jump instructions and references 4 registers.
- Calls: CalcMaxNRSeg.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `nParas` | `WORD` | **Inferred:** declared with `parmW   nParas`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 4 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, CX, DS, DX |
| Push / pop | 1 / 1 |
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
| [CalcMaxNRSeg](/functions/win31-core-kernel/calcmaxnrseg-efc596db) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 707 | call | confirmed |

## Related functions

- [genter](/functions/win31-core-kernel/genter-fd4a2bd4) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gleave](/functions/win31-core-kernel/gleave-b0c9eb10) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gavail](/functions/win31-core-kernel/gavail-79947fae) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gnotify](/functions/win31-core-kernel/gnotify-66132465) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [MemoryFreed](/functions/win31-core-kernel/memoryfreed-fd80bf71) — WIN31/CORE/KERNEL/3GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
