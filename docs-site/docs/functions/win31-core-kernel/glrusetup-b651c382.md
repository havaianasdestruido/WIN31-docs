---
title: "glruSetup (KERNEL) (3GLRU.ASM)"
description: "glruSetup is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 276) that performs a specific step of the subsystem it belongs to."
keywords:
  - "glruSetup"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/glrusetup-b651c382"
sidebar_label: "glruSetup"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"glruSetup is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 276) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"glruSetup (KERNEL) (3GLRU.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"glruSetup, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glrusetup-b651c382\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glrusetup-b651c382\",\"name\":\"glruSetup\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"glruSetup\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# glruSetup

glruSetup is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 276) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GLRU.ASM#L276) |
| Lines | 276-292 |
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
	mov	bx,ds:[esi].pga_handle
	test	bl, GA_FIXED
	jz	short gsmoveable
	xor	bx, bx			; Set ZF
	jmps	gsdone
gsmoveable:
	push	ebx
	lar	ebx, ebx
	test	ebx, DSC_DISCARDABLE SHL 16
	pop	ebx
	jz	short gsdone
	or	sp,sp
gsdone:
	ret
cEnd	nogen
```
## Description

- **Inferred:** 17 lines of masm-win assembly. The body contains 0 call/jump instructions and references 6 registers.

### Parameters

This definition takes no parameters.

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | BL, BX, DS, EBX, ESI, SP |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 332 | call | confirmed |
| [glrubot](/functions/win31-core-kernel/glrubot-07528d95) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 384 | call | confirmed |
| [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 441 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 493 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 332
	push	edx
	push	esi
	call	glruSetup
	jz	short glrutop1
```

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 384
	push	dx
	push	si
	call	glruSetup
	jz	short glrubot1
```

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 441
	push	si

	call	glruSetup
	jz	short glruadd1
```

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 493
	push	si

	call	glruSetup
	jz	short glrudel1
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-c293e7a7) — WIN31/CORE/KERNEL/3GLRU.ASM
- [LRUInsert](/functions/win31-core-kernel/lruinsert-fe90b993) — WIN31/CORE/KERNEL/3GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-465ccd0f) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-07528d95) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) — WIN31/CORE/KERNEL/3GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-89cb344c) — WIN31/CORE/KERNEL/3GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
