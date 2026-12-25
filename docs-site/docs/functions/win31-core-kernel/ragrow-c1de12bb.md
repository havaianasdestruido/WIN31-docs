---
title: "ragrow (KERNEL) (3GMEM.ASM)"
description: "Registers Destroyed: ALL but DS, DI Calls: is_there_theoretically_enough_space can_we_clear_this_space gjoin gzero…, in WIN31/CORE/KERNEL/3GMEM.ASM line 837."
keywords:
  - "ragrow"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/ragrow-c1de12bb"
sidebar_label: "ragrow"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Registers Destroyed: ALL but DS, DI Calls: is_there_theoretically_enough_space can_we_clear_this_space gjoin gzero\\u2026, in WIN31/CORE/KERNEL/3GMEM.ASM line 837.\",\"headline\":\"ragrow (KERNEL) (3GMEM.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ragrow, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ragrow-c1de12bb\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ragrow-c1de12bb\",\"name\":\"ragrow\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ragrow\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ragrow

Registers Destroyed: ALL but DS, DI Calls: is_there_theoretically_enough_space can_we_clear_this_space gjoin gzero rashrink History: Mon 05-Sep-1988 20:10:15 -by- David N.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMEM.ASM#L837) |
| Lines | 837-910 |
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

	push	ds:[esi].pga_size	; Save in case we have to back out
	push	edx
	push	esi			; Save current block address
	sub	edx, ds:[esi].pga_size	; compute amount of free space wanted
	xchg	esi,ebx			; ESI = next block address
	mov	cx,[di].hi_count
	push	ax
	push	cx
	push	esi
	call	is_there_theoretically_enough_space
	pop	esi
	pop	cx
	cmp	eax,edx
	jb	short ragx
	call	can_we_clear_this_space
	jz	short ragx
	cCall	alloc_data_sel,<ds:[esi].pga_address, edx>

	or	ax, ax			; Did we get a selector?
	jnz	short okk		;  yes, continue
	jmps	ragx
okk:
	mov	cx, ax
	pop	ax
	push	cx			; Parameter to free_sel (below)
	push	edx
	call	gjoin			; and attach to end of current block
	pop	edx
	test	byte ptr rflags,GA_ZEROINIT ; Zero fill extension?
	jz	short ranz			; No, continue
	mov	bx,cx			; Yes, BX = first paragraph to fill
	mov	ecx,edx			; compute last paragraph to fill
	call	gzero			; zero fill extension
ranz:
	call	FreeSelArray
	pop	edx			; clear the stack
	pop	edx			; New length of block
	mov	bx, ds:[esi].pga_handle
	Handle_To_Sel	bl
	cCall	set_selector_limit32,<bx,edx>
	cmp	ds:[esi].pga_pglock, 0
	je	short rag1

	mov	ax, 4			; Page lock the whole thing
	int	31h
	mov	ax, bx
	jc	short rag2
rag1:
	mov	ebx,ds:[esi].pga_next	; Pick up new next block address
	call	rashrink		; Now shrink block to correct size
	add	sp, 4
	clc
	ret
ragx:
	pop	ax
	pop	esi			; Recover current block address
	pop	edx
	add	sp, 4			; toss original size
	stc
	ret
rag2:
if KDEBUG
int 3
endif
	pop	edx			; Shrink back to orignal size
	mov	ebx, ds:[esi].pga_next
	call	rashrink
	stc				; and fail
	ret

cEnd nogen
```
## Description

- Source comment: Registers Destroyed:							 ALL but DS, DI							 Calls:								 is_there_theoretically_enough_space				 can_we_clear_this_space						 gjoin								 gzero								 rashrink							 History:								 Mon 05-Sep-1988 20:10:15  -by-  David N. Weise  [davidw]		 Made ragrow be more intelligent by trying to extend into moveable	 blocks.
- **Inferred:** 74 lines of masm-win assembly. The body contains 9 call/jump instructions and references 12 registers.
- Calls: is_there_theoretically_enough_space, can_we_clear_this_space, alloc_data_sel, gjoin, gzero, FreeSelArray, set_selector_limit32, rashrink.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 7 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 7 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, CX, DI, DS, EAX, EBX, ECX, EDX, ESI, SP |
| Push / pop | 8 / 10 |
| Stack adjustment | 4, 4 |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 568 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 640 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 568
	jcxz	rafail1			;  no, fail
	mov	h, cx			; Update handle
	call	ragrow
	jnc	short rasame_pglock	; Success
	test	mflags,GA_DISCARDABLE	; if discardable, just stop now
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 640

	mov	ebx,ds:[esi].pga_next	; Get address of current next header
	call	ragrow
	jc	short racmove3
	jmp	rasame_pglock
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-a785b261) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 849 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 854 | call | confirmed |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 856 | call | confirmed |
| [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 866 | call | confirmed |
| [gzero](/functions/win31-core-kernel/gzero-7a550878) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 872 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 874 | call | confirmed |
| [set_selector_limit32](/functions/win31-core-kernel/set-selector-limit32-1799c331) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 879 | call | confirmed |
| [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 889 | call | confirmed |
| [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 906 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-950da30e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-5d93d661) — WIN31/CORE/KERNEL/3GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) — WIN31/CORE/KERNEL/3GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-2846433f) — WIN31/CORE/KERNEL/3GMEM.ASM
- [object_discarded](/functions/win31-core-kernel/object-discarded-fc16c022) — WIN31/CORE/KERNEL/3GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-bcc1b142) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-6663ebd2) — WIN31/CORE/KERNEL/3GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-66f3f12e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-ca9c9b24) — WIN31/CORE/KERNEL/3GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
