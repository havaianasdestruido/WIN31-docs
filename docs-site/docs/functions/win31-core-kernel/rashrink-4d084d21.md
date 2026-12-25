---
title: "rashrink (KERNEL) (3GMEM.ASM)"
description: "Here to shrink a block DS:ESI = arena header of current block DS:EBX = arena header of next block EDX = new requested size Returns: Registers Preserved…"
keywords:
  - "rashrink"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/rashrink-4d084d21"
sidebar_label: "rashrink"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Here to shrink a block DS:ESI = arena header of current block DS:EBX = arena header of next block EDX = new requested size Returns: Registers Preserved\\u2026\",\"headline\":\"rashrink (KERNEL) (3GMEM.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"rashrink, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/rashrink-4d084d21\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/rashrink-4d084d21\",\"name\":\"rashrink\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"rashrink\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# rashrink

Here to shrink a block DS:ESI = arena header of current block DS:EBX = arena header of next block EDX = new requested size Returns: Registers Preserved: Registers Destroyed: ALL but DS, DI Calls: gsplice gmarkfree History:

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMEM.ASM#L753) |
| Lines | 753-798 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	rashrink,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	rashrink,<PUBLIC,NEAR>
cBegin nogen

	call	PreAllocArena		; Make sure we can do it
	jz	short rashrunk

	mov	ax,ds:[esi].pga_handle
	or	ax,ax
	jz	short ra_free
	Handle_To_Sel	al
	push	ecx
	push	edx
	lsl	ecx, eax
	Limit_To_Selectors	ecx	; Old # selectors
	dec	edx
	Limit_To_Selectors	edx	; New # selectors
	sub	cx, dx
	jbe	short none_to_free

	mov	ds:[esi].pga_selcount, dl
	push	ax
	.errnz	SIZE DscPtr-8
	shl	dx, 3
	add	ax, dx			; First selector to free
ras_loop:
	cCall	free_sel,<ax>
	add	ax, SIZE DscPtr
	loop	ras_loop
	pop	ax

none_to_free:
	pop	edx
	pop	ecx

	cCall	set_selector_limit32,<ax,edx>
ra_free:
	cmp	edx,ds:[esi].pga_size	; Enough room from for free block?
	jae	short rashrunk		; No, then no change to make

	call	gsplice			; splice new block into the arena
	mov	esi, edx
	xor	edx, edx
	call	gmarkfree		; Mark it as free
rashrunk:
	ret
cEnd nogen
```
## Description

- Source comment: Here to shrink a block						 DS:ESI = arena header of current block				 DS:EBX = arena header of next block				 EDX = new requested size					 Returns:								 Registers Preserved:							 Registers Destroyed:							 ALL but DS, DI							 Calls:								 gsplice								 gmarkfree							 History:
- **Inferred:** 46 lines of masm-win assembly. The body contains 5 call/jump instructions and references 10 registers.
- Calls: PreallocArena, free_sel, set_selector_limit32, gsplice, gmarkfree.

### Parameters

This definition takes no parameters.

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

**Inferred:** 4 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, CX, DL, DS, DX, EAX, ECX, EDX, ESI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 534 | call | confirmed |
| [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 889 | call | confirmed |
| [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 906 | call | confirmed |
| [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 626 | tail-call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 534
	ja	short raextend		; We are growing

	call	rashrink

	mov	bx, h
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 889
rag1:
	mov	ebx,ds:[esi].pga_next	; Pick up new next block address
	call	rashrink		; Now shrink block to correct size
	add	sp, 4
	clc
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 906
	pop	edx			; Shrink back to orignal size
	mov	ebx, ds:[esi].pga_next
	call	rashrink
	stc				; and fail
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 626
	call	lzero			; Yes, zero fill
ranz:
	jmp	rashrink		; Now shrink block to correct size

; Here to try to move the current block
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [PreallocArena](/functions/win31-core-kernel/preallocarena-86fd9e8d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 756 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 778 | call | confirmed |
| [set_selector_limit32](/functions/win31-core-kernel/set-selector-limit32-1799c331) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 787 | call | confirmed |
| [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 792 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 795 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-950da30e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-5d93d661) — WIN31/CORE/KERNEL/3GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) — WIN31/CORE/KERNEL/3GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-2846433f) — WIN31/CORE/KERNEL/3GMEM.ASM
- [object_discarded](/functions/win31-core-kernel/object-discarded-fc16c022) — WIN31/CORE/KERNEL/3GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-bcc1b142) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-6663ebd2) — WIN31/CORE/KERNEL/3GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-66f3f12e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-ca9c9b24) — WIN31/CORE/KERNEL/3GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
