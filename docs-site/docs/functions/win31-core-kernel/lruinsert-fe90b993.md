---
title: "LRUInsert (KERNEL) (3GLRU.ASM)"
description: "Entry: DI == 0 DS:SI.gi_lruchain -> head of list ES:0 -> arena header of object to insert DX = 0 => insert at head…, in WIN31/CORE/KERNEL/3GLRU.ASM line 197."
keywords:
  - "LRUInsert"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lruinsert-fe90b993"
sidebar_label: "LRUInsert"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Entry: DI == 0 DS:SI.gi_lruchain -\\u003e head of list ES:0 -\\u003e arena header of object to insert DX = 0 =\\u003e insert at head\\u2026, in WIN31/CORE/KERNEL/3GLRU.ASM line 197.\",\"headline\":\"LRUInsert (KERNEL) (3GLRU.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LRUInsert, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lruinsert-fe90b993\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lruinsert-fe90b993\",\"name\":\"LRUInsert\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LRUInsert\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LRUInsert

Entry: DI == 0 DS:SI.gi_lruchain -&gt; head of list ES:0 -&gt; arena header of object to insert DX = 0 =&gt; insert at head of list !=0 =&gt; insert at tail of list Exit: BX,DX destroyed

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GLRU.ASM#L197) |
| Lines | 197-220 |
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
	inc	ds:[di].gi_lrucount	; Increment count of LRU entries
	mov	ebx,ds:[di].gi_lruchain	; BX = head of list
	or	dx,dx			; Inserting at head of chain?
	jnz	short lruins0 		; No, tail so dont update head
	mov	ds:[di].gi_lruchain,esi	; Yes, make new one the new head
lruins0:
	or	ebx,ebx			; List empty?
	jnz	short lruins1
	mov	ds:[esi].pga_lruprev,esi; Yes, make circular
	mov	ds:[esi].pga_lrunext,esi
	mov	ds:[di].gi_lruchain,esi
	ret
lruins1:
	mov	edx,esi			; DX = new
	xchg	ds:[ebx].pga_lruprev,edx
	mov	ds:[edx].pga_lrunext,esi

	mov	ds:[esi].pga_lruprev,edx
	mov	ds:[esi].pga_lrunext,ebx

	ret
cEnd	nogen
```
## Description

- Source comment: Entry: DI == 0 DS:SI.gi_lruchain -&gt; head of list ES:0  -&gt; arena header of object to insert DX = 0 =&gt; insert at head of list !=0 =&gt; insert at tail of list Exit: BX,DX destroyed
- **Inferred:** 24 lines of masm-win assembly. The body contains 0 call/jump instructions and references 7 registers.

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
| Registers referenced | BX, DI, DS, DX, EBX, EDX, ESI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 337 | call | confirmed |
| [glrubot](/functions/win31-core-kernel/glrubot-07528d95) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 389 | call | confirmed |
| [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 445 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 337
	call	LRUDelete
	xor	dx,dx		    ; DX == 0 means insert at head
	call	LRUInsert
glrutop1:
	pop	esi
```

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 389
	call	LRUDelete
	mov	dx,sp		    ; DX != 0 means insert at tail
	call	LRUInsert
glrubot1:
	pop	si
```

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 445

	xor	dx,dx		    ; DX == 0 means insert at head
	call	LRUInsert
glruadd1:
	pop	si
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-c293e7a7) — WIN31/CORE/KERNEL/3GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-465ccd0f) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-b651c382) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-07528d95) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) — WIN31/CORE/KERNEL/3GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-89cb344c) — WIN31/CORE/KERNEL/3GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
