---
title: "glrubot (KERNEL) (3GLRU.ASM)"
description: "glrubot is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 379) that performs a specific step of the subsystem it belongs to."
keywords:
  - "glrubot"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/glrubot-07528d95"
sidebar_label: "glrubot"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"glrubot is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 379) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"glrubot (KERNEL) (3GLRU.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"glrubot, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glrubot-07528d95\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glrubot-07528d95\",\"name\":\"glrubot\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"glrubot\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# glrubot

glrubot is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 379) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GLRU.ASM#L379) |
| Lines | 379-398 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	glrubot,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	glrubot,<PUBLIC,NEAR>
cBegin nogen
	push	bx
	push	dx
	push	si
	call	glruSetup
	jz	short glrubot1

	call	LRUDelete
	mov	dx,sp		    ; DX != 0 means insert at tail
	call	LRUInsert
glrubot1:
	pop	si
	pop	dx
	pop	bx
if KDEBUG
	call	check_lru_list
endif
	ret
cEnd nogen
```
## Description

- **Inferred:** 20 lines of masm-win assembly. The body contains 4 call/jump instructions and references 4 registers.
- Calls: glruSetup, LRUDelete, LRUInsert, check_lru_list.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | BX, DX, SI, SP |
| Push / pop | 3 / 3 |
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
| [glruSetup](/functions/win31-core-kernel/glrusetup-b651c382) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 384 | call | confirmed |
| [LRUDelete](/functions/win31-core-kernel/lrudelete-465ccd0f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 387 | call | confirmed |
| [LRUInsert](/functions/win31-core-kernel/lruinsert-fe90b993) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 389 | call | confirmed |
| [check_lru_list](/functions/win31-core-kernel/check-lru-list-89cb344c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 395 | call | confirmed |

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-c293e7a7) — WIN31/CORE/KERNEL/3GLRU.ASM
- [LRUInsert](/functions/win31-core-kernel/lruinsert-fe90b993) — WIN31/CORE/KERNEL/3GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-465ccd0f) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-b651c382) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) — WIN31/CORE/KERNEL/3GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-89cb344c) — WIN31/CORE/KERNEL/3GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
