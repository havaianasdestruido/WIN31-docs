---
title: "LRUDelete (KERNEL)"
description: "Entry: DI == 0 DS:SI.gi_lruchain -> head of list ES:0 -> arena header of object to insert Exit: BX,DX destroyed Signature, definition, callers and call sites…"
keywords:
  - "LRUDelete"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lrudelete-72aa0155"
sidebar_label: "LRUDelete"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Entry: DI == 0 DS:SI.gi_lruchain -\\u003e head of list ES:0 -\\u003e arena header of object to insert Exit: BX,DX destroyed Signature, definition, callers and call sites\\u2026\",\"headline\":\"LRUDelete (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LRUDelete, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lrudelete-72aa0155\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lrudelete-72aa0155\",\"name\":\"LRUDelete\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LRUDelete\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LRUDelete

Entry: DI == 0 DS:SI.gi_lruchain -&gt; head of list ES:0 -&gt; arena header of object to insert Exit: BX,DX destroyed

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GLRU.ASM#L192) |
| Lines | 192-232 |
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
	push	ax
	mov	ax,es:[di].ga_lrunext
	or	ax,es:[di].ga_lruprev
	pop	ax

	jz	lrudel_ret

	dec	ds:[si].gi_lrucount	; Decrement count of LRU entries
	jnz	lrudel0
	mov	ds:[si].gi_lruchain,di	; List empty, zero LRU chain.
	mov	es:[di].ga_lruprev,di	; Zero pointers in deleted object
	mov	es:[di].ga_lrunext,di
	ret
lrudel0:
	mov	dx,es
	cmp	ds:[si].gi_lruchain,dx	; Are we deleting the head?
	jne	lrudel1
	mov	dx,es:[di].ga_lrunext
	mov	ds:[si].gi_lruchain,dx	; Yes, make it point to the next one
lrudel1:
	xor	bx,bx			; Zero pointers in deleted object
	xchg	es:[di].ga_lrunext,bx

	xor	dx,dx
	xchg	es:[di].ga_lruprev,dx
	push	es
	mov	es,dx
	mov	es:[di].ga_lrunext,bx
	mov	es,bx
	mov	es:[di].ga_lruprev,dx
	pop	es
lrudel_ret:
	ret
cEnd	nogen
```
## Description

- Source comment: Entry: DI == 0 DS:SI.gi_lruchain -&gt; head of list ES:0  -&gt; arena header of object to insert Exit: BX,DX destroyed
- **Inferred:** 41 lines of masm-win assembly. The body contains 0 call/jump instructions and references 7 registers.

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
| Registers referenced | AX, BX, DI, DS, DX, ES, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrutop](/functions/win31-core-kernel/glrutop-809bc320) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 302 | call | confirmed |
| [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 354 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 463 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 302
	jz	glrutop1

	call	LRUDelete
	xor	dx,dx		    ; DX == 0 means insert at head
	call	LRUInsert
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 354
	jz	glrubot1

	call	LRUDelete
	mov	dx,sp		    ; DX != 0 means insert at tail
	call	LRUInsert
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 463
	jz	glrudel1

	call	LRUDelete
glrudel1:
	pop	si
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-2dab25a0) — WIN31/CORE/KERNEL/2GLRU.ASM
- [LRUInsert](/functions/win31-core-kernel/lruinsert-e4f3432f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-dd3d03ae) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-809bc320) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-5312482f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) — WIN31/CORE/KERNEL/2GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-83571eef) — WIN31/CORE/KERNEL/2GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
