---
title: "rashrink (KERNEL)"
description: "rashrink is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 754) that performs a specific step of the subsystem it belongs to."
keywords:
  - "rashrink"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/rashrink-1db5ab12"
sidebar_label: "rashrink"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"rashrink is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 754) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"rashrink (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"rashrink, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/rashrink-1db5ab12\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/rashrink-1db5ab12\",\"name\":\"rashrink\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"rashrink\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# rashrink

rashrink is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 754) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEM.ASM#L754) |
| Lines | 754-828 |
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

	mov	bx,si
	xor	cx,cx
	REPT	4
	shl	bx,1
	rcl	cx,1
	ENDM
	mov	ax,es:[di].ga_handle
	or	ax,ax
	jz	ra_free

; !! the following shit was added Tue 06-Feb-1990 01:47:12
;  it doesn't belong here really but it is the only way to
;  prevent selector leak.

	push	bx
	push	cx
	push	si

	mov	si,ax
	cCall	GetAccessWord,<si>
	mov	bl, ah
	mov	ax, si
	and	bl, 0Fh			; Current hlimit
	inc	bl			; number of selectors there now
	mov	cx,dx

	add	cx, 0FFFh
	rcr	cx, 1			; 17 bitdom
	shr	cx, 11
	sub	bl, cl
	jbe	ignore_this_shit

	xor	bh,bh			; BX = number of selectors to free
	shl	cx,3
	.errnz	SIZE DscPtr - 8
	add	cx,si			; CX = selector to start to free
	xchg	bx,cx
@@:	cCall	free_sel,<bx>
	add	bx,SIZE DscPtr
	loop	@B

ignore_this_shit:
	pop	si
	pop	cx
	pop	bx

; end of shit

	Handle_To_Sel	al
	cCall	set_sel_limit,<ax>
ra_free:
	inc	dx			; Test for small shrinkage
	inc	dx
	.errnz	GA_ALIGN - 1

	cmp	dx,es:[di].ga_size	; Enough room from for free block?
	ja	rashrunk		; No, then no change to make

; !! why isn't the PreAllocSel done before the set_sel_limit?
; Because it belongs with the 'gsplice'.

	call	PreallocSel		; Must be able to get selector
	jz	rashrunk
					; Yes, ES:DI = cur block, SI=new block
	inc	si			; Include header in size of block
	call	gsplice			; splice new block into the arena
	mov	es,si			; ES:DI = new free block
	xor	si,si
	call	gmarkfree		; Mark it as free
rashrunk:
	ret
cEnd nogen
```
## Description

- **Inferred:** 75 lines of masm-win assembly. The body contains 5 call/jump instructions and references 12 registers.
- Calls: GetAccessWord, set_sel_limit, PreallocSel, gsplice, gmarkfree.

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
| Registers referenced | AH, AL, AX, BH, BL, BX, CL, CX, DI, DX, ES, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 534 | call | confirmed |
| [ragrow](/functions/win31-core-kernel/ragrow-d004a345) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 910 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 534
	ja	raextend		; We are growing

	call	rashrink
rasame: mov	ax,hMem 		; Return the same handle
	jmp	raexit			; All done
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 910
	mov	dx, si
	mov	bx,es:[di].ga_next	; Pick up new next block address
	call	rashrink		; Now shrink block to correct size
	clc
	ret
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetAccessWord](/functions/win31-core-kernel/getaccessword-ed210cd2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 776 | call | confirmed |
| [set_sel_limit](/functions/win31-core-kernel/set-sel-limit-86e99525) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 806 | call | confirmed |
| [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 818 | call | confirmed |
| [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 822 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 825 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-811a11f1) — WIN31/CORE/KERNEL/2GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-17d84b8f) — WIN31/CORE/KERNEL/2GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) — WIN31/CORE/KERNEL/2GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-d004a345) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-831df788) — WIN31/CORE/KERNEL/2GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-41200a70) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) — WIN31/CORE/KERNEL/2GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-64c935d4) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-c69935fa) — WIN31/CORE/KERNEL/2GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
