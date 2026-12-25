---
title: "LRUInsert (KERNEL)"
description: "Entry: DI == 0 DS:SI.gi_lruchain -> head of list ES:0 -> arena header of object to insert DX = 0 => insert at head of list !=0 => insert at tail of list Exit…"
keywords:
  - "LRUInsert"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lruinsert-e4f3432f"
sidebar_label: "LRUInsert"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Entry: DI == 0 DS:SI.gi_lruchain -\\u003e head of list ES:0 -\\u003e arena header of object to insert DX = 0 =\\u003e insert at head of list !=0 =\\u003e insert at tail of list Exit\\u2026\",\"headline\":\"LRUInsert (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LRUInsert, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lruinsert-e4f3432f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lruinsert-e4f3432f\",\"name\":\"LRUInsert\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LRUInsert\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LRUInsert

Entry: DI == 0 DS:SI.gi_lruchain -&gt; head of list ES:0 -&gt; arena header of object to insert DX = 0 =&gt; insert at head of list !=0 =&gt; insert at tail of list Exit: BX,DX destroyed

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GLRU.ASM#L150) |
| Lines | 150-177 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	LRUInsert,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	LRUInsert,<PUBLIC,NEAR>
cBegin	nogen
	inc	ds:[si].gi_lrucount	; Increment count of LRU entries
	mov	bx,ds:[si].gi_lruchain	; BX = head of list
	or	dx,dx			; Inserting at head of chain?
	jnz	lruins0 		; No, tail so dont update head
	mov	ds:[si].gi_lruchain,es	; Yes, make new one the new head
lruins0:
	or	bx,bx			; List empty?
	jnz	lruins1
	mov	es:[di].ga_lruprev,es	; Yes, make circular
	mov	es:[di].ga_lrunext,es
	mov	ds:[si].gi_lruchain,es
	ret
lruins1:
	push	es			; Save ES
	push	bx			; ES = insertion point
	mov	bx,es			; BX = new
	mov	dx,es			; DX = new
	pop	es
	xchg	es:[di].ga_lruprev,bx
	mov	es,bx
	xchg	es:[di].ga_lrunext,dx
	pop	es
	mov	es:[di].ga_lruprev,bx
	mov	es:[di].ga_lrunext,dx
	ret
cEnd	nogen
```
## Description

- Source comment: Entry: DI == 0 DS:SI.gi_lruchain -&gt; head of list ES:0  -&gt; arena header of object to insert DX = 0 =&gt; insert at head of list !=0 =&gt; insert at tail of list Exit: BX,DX destroyed
- **Inferred:** 28 lines of masm-win assembly. The body contains 0 call/jump instructions and references 6 registers.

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
| Registers referenced | BX, DI, DS, DX, ES, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrutop](/functions/win31-core-kernel/glrutop-809bc320) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 304 | call | confirmed |
| [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 356 | call | confirmed |
| [glruadd](/functions/win31-core-kernel/glruadd-5312482f) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 412 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 304
	call	LRUDelete
	xor	dx,dx		    ; DX == 0 means insert at head
	call	LRUInsert
glrutop1:
	pop	si
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 356
	call	LRUDelete
	mov	dx,sp		    ; DX != 0 means insert at tail
	call	LRUInsert
glrubot1:
	pop	si
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 412

	xor	dx,dx		    ; DX == 0 means insert at head
	call	LRUInsert
glruadd1:
	pop	si
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-2dab25a0) — WIN31/CORE/KERNEL/2GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-72aa0155) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-dd3d03ae) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-809bc320) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-5312482f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) — WIN31/CORE/KERNEL/2GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-83571eef) — WIN31/CORE/KERNEL/2GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
