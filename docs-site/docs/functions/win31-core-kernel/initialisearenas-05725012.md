---
title: "InitialiseArenas (KERNEL)"
description: "InitialiseArenas is an assembly entry point in WIN31/CORE/KERNEL/3GMEMINI.ASM (line 604) that initialises state. Signature, definition, callers and call sites…"
keywords:
  - "InitialiseArenas"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/initialisearenas-05725012"
sidebar_label: "InitialiseArenas"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"InitialiseArenas is an assembly entry point in WIN31/CORE/KERNEL/3GMEMINI.ASM (line 604) that initialises state. Signature, definition, callers and call sites\\u2026\",\"headline\":\"InitialiseArenas (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"InitialiseArenas, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/initialisearenas-05725012\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/initialisearenas-05725012\",\"name\":\"InitialiseArenas\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"InitialiseArenas\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# InitialiseArenas

InitialiseArenas is an assembly entry point in WIN31/CORE/KERNEL/3GMEMINI.ASM (line 604) that initialises state.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMEMINI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMEMINI.ASM#L604) |
| Lines | 604-632 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	InitialiseArenas,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	InitialiseArenas,<PUBLIC,NEAR>
	parmD	StartOffset
	parmD	BytesAllocated
cBegin
	push	ecx
	push	esi
	push	edi
	CheckKernelDS	es
	ReSetKernelDS	es
	mov	esi, StartOffset
	mov	ecx, BytesAllocated
	add	ecx, esi
	mov	FreeArenaList, esi		; Point to list
	lea	edi, [esi+size GlobalArena32]
IA_loop:
	cmp	edi, ecx
	jae	short IA_done
	mov	[esi.pga_next], edi
	add	esi, size GlobalArena32
	add	edi, size GlobalArena32
	inc	FreeArenaCount
	jmps	IA_loop
IA_done:
	mov	ds:[esi.pga_next], -1		; Terminate list
	UnSetKernelDS	es
	pop	edi
	pop	esi
	pop	ecx
cEnd
```
## Description

- **Inferred:** 29 lines of masm-win assembly. The body contains 0 call/jump instructions and references 5 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `StartOffset` | `DWORD` | **Inferred:** declared with `parmD	StartOffset`, a stack argument. |
| `BytesAllocated` | `DWORD` | **Inferred:** declared with `parmD	BytesAllocated`, a stack argument. |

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

**Inferred:** 2 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | DS, ECX, EDI, ES, ESI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 382 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 382
	mov	ds, si
	sub	ecx, ebx			; Subtract out BurgerMaster
	cCall	InitialiseArenas,<ebx,ecx>
	mov	ecx, eax
	pop	esi				; Sentinel address
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [get_selector_address32](/functions/win31-core-kernel/get-selector-address32-2da65cc6) — WIN31/CORE/KERNEL/3GMEMINI.ASM
- [GlobalInit](/functions/win31-core-kernel/globalinit-2608d13e) — WIN31/CORE/KERNEL/3GMEMINI.ASM
- [ginit](/functions/win31-core-kernel/ginit-58a660b8) — WIN31/CORE/KERNEL/3GMEMINI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
