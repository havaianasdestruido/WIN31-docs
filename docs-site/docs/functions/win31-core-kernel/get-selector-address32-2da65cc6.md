---
title: "get_selector_address32 (KERNEL)"
description: "get_selector_address32 Function to translate return of get_physical_address (DX:AX) into EAX Signature, definition, callers and call sites for…"
keywords:
  - "get_selector_address32"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/get-selector-address32-2da65cc6"
sidebar_label: "get_selector_address32"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"get_selector_address32 Function to translate return of get_physical_address (DX:AX) into EAX Signature, definition, callers and call sites for\\u2026\",\"headline\":\"get_selector_address32 (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"get_selector_address32, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-selector-address32-2da65cc6\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-selector-address32-2da65cc6\",\"name\":\"get_selector_address32\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"get_selector_address32\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# get_selector_address32

get_selector_address32 Function to translate return of get_physical_address (DX:AX) into EAX

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMEMINI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMEMINI.ASM#L46) |
| Lines | 46-55 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	get_selector_address32,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	get_selector_address32,<PUBLIC,NEAR>
	parmW	selector
cBegin
	push	dx
	cCall	get_physical_address,<selector>
	shl	eax, 16
	mov	ax, dx
	ror	eax, 16
	pop	dx
cEnd
```
## Description

- Source comment: get_selector_address32						 Function to translate return of get_physical_address (DX:AX) into EAX
- **Inferred:** 10 lines of masm-win assembly. The body contains 1 call/jump instructions and references 3 registers.
- Calls: get_physical_address.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |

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
| Registers referenced | AX, DX, EAX |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 266 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 420 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 439 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 449 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 485 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 266
	push	ax

	cCall	get_selector_address32,<bx>	; Start of our memory
	add	eax, GA_ALIGN_BYTES		; Align our start
	and	al, GA_MASK_BYTES
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 420
	shl	eax, 4
else
	cCall	get_selector_address32, <dx>
endif
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 439
	;
	CheckKernelDS ES
	cCall	get_selector_address32, <es>
	and	al, GA_MASK_BYTES
	xor	ebx, ebx		; clear hi word of length
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 449
else
	pop	ax			; Allocated Block
	cCall	get_selector_address32, <ax>
	and	al, GA_MASK_BYTES	; "Align" it
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 485
	mov	edi, eax

	cCall	get_selector_address32, <dx>
	mov	ebx, eax
else
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 50 | call | confirmed |

## Related functions

- [GlobalInit](/functions/win31-core-kernel/globalinit-2608d13e) — WIN31/CORE/KERNEL/3GMEMINI.ASM
- [ginit](/functions/win31-core-kernel/ginit-58a660b8) — WIN31/CORE/KERNEL/3GMEMINI.ASM
- [InitialiseArenas](/functions/win31-core-kernel/initialisearenas-05725012) — WIN31/CORE/KERNEL/3GMEMINI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
