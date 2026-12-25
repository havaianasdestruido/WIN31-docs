---
title: "ragrow (KERNEL)"
description: "Registers Destroyed: ALL but DS, DI Calls: is_there_theoretically_enough_space can_we_clear_this_space gjoin gzero rashrink History: Mon 05-Sep-1988 20:10:15…"
keywords:
  - "ragrow"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/ragrow-d004a345"
sidebar_label: "ragrow"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Registers Destroyed: ALL but DS, DI Calls: is_there_theoretically_enough_space can_we_clear_this_space gjoin gzero rashrink History: Mon 05-Sep-1988 20:10:15\\u2026\",\"headline\":\"ragrow (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ragrow, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ragrow-d004a345\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ragrow-d004a345\",\"name\":\"ragrow\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ragrow\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ragrow

Registers Destroyed: ALL but DS, DI Calls: is_there_theoretically_enough_space can_we_clear_this_space gjoin gzero rashrink History: Mon 05-Sep-1988 20:10:15 -by- David N.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEM.ASM#L867) |
| Lines | 867-918 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	ragrow,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	ragrow,<PUBLIC,NEAR>
cBegin nogen

	push	si
	push	es			; Save current block address
	sub	dx, es:[di].ga_size	; compute amount of free space wanted
	mov	es,bx			; ES = next block address
	mov	cx,[di].hi_count
	push	cx
	push	es
	call	is_there_theoretically_enough_space
	pop	es
	pop	cx
	cmp	ax,dx
	jb	ragx
	call	can_we_clear_this_space
	jz	ragx
	pop	cx			; clear the stack
	pop	si
	push	si
	call	gjoin			; and attach to end of current block
	pop	si			; (will free a selector)
	test	byte ptr rflags,GA_ZEROINIT ; Zero fill extension?
	jz	ranz			; No, continue

	mov	bx, dx			; number of paragraphs to fill
	mov	dx, si			; New size of block
	sub	dx, bx			; Old size of block
	inc	dx			; Paragraph offset of where to zero
	cCall	alloc_data_sel_above,<es,dx>
	push	bx
	push	ax			; set the limit really big
	push	es
	cCall	SetSelectorLimit,<ax,0Fh,0FFFFh>
	pop	es
	pop	ax
	pop	cx			; Number of paragraphs to zero
	mov	bx, ax			; Selector to fill
	call	gzero			; zero fill extension
	cCall	free_sel,<bx>
ranz:
	mov	dx, si
	mov	bx,es:[di].ga_next	; Pick up new next block address
	call	rashrink		; Now shrink block to correct size
	clc
	ret
ragx:
	pop	es			; Recover current block address
	pop	si
	stc
	ret
cEnd nogen
```
## Description

- Source comment: Registers Destroyed:							 ALL but DS, DI							 Calls:								 is_there_theoretically_enough_space				 can_we_clear_this_space						 gjoin								 gzero								 rashrink							 History:								 Mon 05-Sep-1988 20:10:15  -by-  David N. Weise  [davidw]		 Made ragrow be more intelligent by trying to extend into moveable	 blocks.
- **Inferred:** 52 lines of masm-win assembly. The body contains 8 call/jump instructions and references 7 registers.
- Calls: is_there_theoretically_enough_space, can_we_clear_this_space, gjoin, alloc_data_sel_above, SetSelectorLimit, gzero, free_sel, rashrink.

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
| Registers referenced | AX, BX, CX, DI, DX, ES, SI |
| Push / pop | 8 / 10 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 552 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 643 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 552
	jcxz	ra_s_g_fail		; Didn't get selectors
	mov	hMem, cx		; We have a new handle
	call	ragrow
	jnc	rasame
	test	mflags,GA_DISCARDABLE	; if discardable, just stop now
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 643

	mov	bx,es:[di].ga_next	; Get address of current next header
	call	ragrow
	jc	racmove3
	jmp	rasame
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-a785b261) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 877 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 882 | call | confirmed |
| [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 887 | call | confirmed |
| [alloc_data_sel_above](/functions/win31-core-kernel/alloc-data-sel-above-63e1f190) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 896 | call | confirmed |
| [SetSelectorLimit](/functions/win31-core-kernel/setselectorlimit-b32f5f68) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 900 | call | confirmed |
| [gzero](/functions/win31-core-kernel/gzero-7a550878) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 905 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 906 | call | confirmed |
| [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 910 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-811a11f1) — WIN31/CORE/KERNEL/2GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-17d84b8f) — WIN31/CORE/KERNEL/2GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) — WIN31/CORE/KERNEL/2GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-831df788) — WIN31/CORE/KERNEL/2GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-41200a70) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) — WIN31/CORE/KERNEL/2GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-64c935d4) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-c69935fa) — WIN31/CORE/KERNEL/2GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
