---
title: "LRUDelete (KERNEL) (3GLRU.ASM)"
description: "Entry: DI == 0 DS:DI.gi_lruchain -> head of list DS_ESI -> arena header of object to delete Exit: EBX,EDX destroyed Signature, definition, callers and call…"
keywords:
  - "LRUDelete"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lrudelete-465ccd0f"
sidebar_label: "LRUDelete"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Entry: DI == 0 DS:DI.gi_lruchain -\\u003e head of list DS_ESI -\\u003e arena header of object to delete Exit: EBX,EDX destroyed Signature, definition, callers and call\\u2026\",\"headline\":\"LRUDelete (KERNEL) (3GLRU.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LRUDelete, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lrudelete-465ccd0f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lrudelete-465ccd0f\",\"name\":\"LRUDelete\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LRUDelete\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LRUDelete

Entry: DI == 0 DS:DI.gi_lruchain -&gt; head of list DS_ESI -&gt; arena header of object to delete Exit: EBX,EDX destroyed

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GLRU.ASM#L235) |
| Lines | 235-270 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	LRUDelete,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	LRUDelete,<PUBLIC,NEAR>
cBegin	nogen

;
; This is basically a consistency check, in case we don't fix
; GlobalRealloc() for 3.1.
;
	push	eax
	mov	eax,ds:[esi].pga_lrunext
	or	eax,ds:[esi].pga_lruprev
	pop	eax
	jz	lrudel_ret

	dec	ds:[di].gi_lrucount	; Decrement count of LRU entries
	jnz	short lrudel0
	mov	ds:[di].gi_lruchain,edi	; List empty, zero LRU chain.
	mov	ds:[esi].pga_lruprev,edi; Zero pointers in deleted object
	mov	ds:[esi].pga_lrunext,edi
	ret
lrudel0:
	mov	edx,esi
	cmp	ds:[di].gi_lruchain,edx	; Are we deleting the head?
	jne	short lrudel1
	mov	edx,ds:[esi].pga_lrunext
	mov	ds:[di].gi_lruchain,edx	; Yes, make it point to the next one
lrudel1:
	xor	ebx,ebx			; Zero pointers in deleted object
	xchg	ds:[esi].pga_lrunext,ebx

	xor	edx,edx
	xchg	ds:[esi].pga_lruprev,edx
	mov	ds:[edx].pga_lrunext,ebx
	mov	ds:[ebx].pga_lruprev,edx
lrudel_ret:
	ret
cEnd	nogen
```
## Description

- Source comment: Entry: DI == 0 DS:DI.gi_lruchain -&gt; head of list DS_ESI  -&gt; arena header of object to delete Exit: EBX,EDX destroyed
- **Inferred:** 36 lines of masm-win assembly. The body contains 0 call/jump instructions and references 7 registers.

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
| Registers referenced | DI, DS, EAX, EBX, EDI, EDX, ESI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 335 | call | confirmed |
| [glrubot](/functions/win31-core-kernel/glrubot-07528d95) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 387 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 496 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 335
	jz	short glrutop1

	call	LRUDelete
	xor	dx,dx		    ; DX == 0 means insert at head
	call	LRUInsert
```

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 387
	jz	short glrubot1

	call	LRUDelete
	mov	dx,sp		    ; DX != 0 means insert at tail
	call	LRUInsert
```

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 496
	jz	short glrudel1

	call	LRUDelete
glrudel1:
	pop	si
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-c293e7a7) — WIN31/CORE/KERNEL/3GLRU.ASM
- [LRUInsert](/functions/win31-core-kernel/lruinsert-fe90b993) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-b651c382) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-07528d95) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) — WIN31/CORE/KERNEL/3GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-89cb344c) — WIN31/CORE/KERNEL/3GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
