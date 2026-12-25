---
title: "glruSetup (KERNEL)"
description: "glruSetup INPUT: ES -> arena header DI = 0 OUTPUT: ZF set: block is not on LRU list ZF clear: SI = 0 Signature, definition, callers and call sites for…"
keywords:
  - "glruSetup"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/glrusetup-dd3d03ae"
sidebar_label: "glruSetup"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"glruSetup INPUT: ES -\\u003e arena header DI = 0 OUTPUT: ZF set: block is not on LRU list ZF clear: SI = 0 Signature, definition, callers and call sites for\\u2026\",\"headline\":\"glruSetup (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"glruSetup, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glrusetup-dd3d03ae\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glrusetup-dd3d03ae\",\"name\":\"glruSetup\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"glruSetup\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# glruSetup

glruSetup INPUT: ES -&gt; arena header DI = 0 OUTPUT: ZF set: block is not on LRU list ZF clear: SI = 0

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GLRU.ASM#L245) |
| Lines | 245-259 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	glruSetup,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	glruSetup,<PUBLIC,NEAR>
cBegin	nogen
	mov	bx,es:[di].ga_handle
	or	bx,bx
	jz	gsdone
	push	ax
	cCall	GetAccessWord,<bx>
	test	ah, DSC_DISCARDABLE
	pop	ax
	jz	gsdone			; not a discardable object
	xor	si,si
	or	sp,sp
gsdone:
	ret
cEnd	nogen
```
## Description

- Source comment: glruSetup INPUT: ES -&gt; arena header DI = 0 OUTPUT: ZF set: block is not on LRU list ZF clear: SI = 0
- **Inferred:** 15 lines of masm-win assembly. The body contains 1 call/jump instructions and references 7 registers.
- Calls: GetAccessWord.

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

**Inferred:** 2 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AX, BX, DI, ES, SI, SP |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrutop](/functions/win31-core-kernel/glrutop-809bc320) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 299 | call | confirmed |
| [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 351 | call | confirmed |
| [glruadd](/functions/win31-core-kernel/glruadd-5312482f) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 408 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 460 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 299
	push	dx
	push	si
	call	glruSetup
	jz	glrutop1
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 351
	push	dx
	push	si
	call	glruSetup
	jz	glrubot1
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 408
	push	si

	call	glruSetup
	jz	glruadd1
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 460
	push	si

	call	glruSetup
	jz	glrudel1
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetAccessWord](/functions/win31-core-kernel/getaccessword-ed210cd2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 251 | call | confirmed |

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-2dab25a0) — WIN31/CORE/KERNEL/2GLRU.ASM
- [LRUInsert](/functions/win31-core-kernel/lruinsert-e4f3432f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-72aa0155) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-809bc320) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-5312482f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) — WIN31/CORE/KERNEL/2GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-83571eef) — WIN31/CORE/KERNEL/2GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
