---
title: "lfreedelete (KERNEL)"
description: "lfreedelete is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 684) that performs a specific step of the subsystem it belongs to."
keywords:
  - "lfreedelete"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lfreedelete-64ebbf6a"
sidebar_label: "lfreedelete"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"lfreedelete is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 684) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"lfreedelete (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"lfreedelete, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lfreedelete-64ebbf6a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lfreedelete-64ebbf6a\",\"name\":\"lfreedelete\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"lfreedelete\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# lfreedelete

lfreedelete is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 684) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LALLOC.ASM#L684) |
| Lines | 684-698 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	lfreedelete,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	lfreedelete,<PUBLIC,NEAR>
cBegin nogen
	push	di
	push	si

	mov	di,[bx].la_free_prev
	mov	si,[bx].la_free_next

	mov	[di].la_free_next,si
	mov	[si].la_free_prev,di

	pop	si
	pop	di
	ret
cEnd nogen
```
## Description

- **Inferred:** 15 lines of masm-win assembly. The body contains 0 call/jump instructions and references 3 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | BX, DI, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ljoin](/functions/win31-core-kernel/ljoin-9a7c3f25) | [WIN31/CORE/KERNEL/LALLOC.ASM](/files/win31-core-kernel/lalloc-asm-35126cd8) | 77 | call | confirmed |
| [lalloc](/functions/win31-core-kernel/lalloc-8f916b0e) | [WIN31/CORE/KERNEL/LALLOC.ASM](/files/win31-core-kernel/lalloc-asm-35126cd8) | 447 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 13 | import | confirmed |
| [lcompact](/functions/win31-core-kernel/lcompact-bf5edf90) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 302 | call | confirmed |
| [lcompact](/functions/win31-core-kernel/lcompact-bf5edf90) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 378 | call | confirmed |
| [lshrink](/functions/win31-core-kernel/lshrink-546e9644) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 553 | call | confirmed |
| [lshrink](/functions/win31-core-kernel/lshrink-546e9644) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 563 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 51 | import | confirmed |
| [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 589 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LALLOC.ASM, line 77
	jnz	join1
	xchg	bx,di
	call	lfreedelete		; delete from free list
	xchg	bx,di
join1:
```

```nasm
; File: WIN31/CORE/KERNEL/LALLOC.ASM, line 447

aexit1:
	call	lfreedelete		; remove this block from free list
	add	ax,bx
	or	byte ptr [bx].la_prev,LA_BUSY	; Mark block as busy
```

```nasm
; File: WIN31/CORE/KERNEL/LCOMPACT.ASM, line 13
;
externNP    <henum>		; HANDLE.ASM
externNP    <ljoin,lfree,lfreeadd,lfreedelete>	; LALLOC.ASM
externNP    <lnotify,lalign>	; LINTERF.ASM
externFP    <GlobalHandle, GlobalRealloc>
```

```nasm
; File: WIN31/CORE/KERNEL/LCOMPACT.ASM, line 302
	push	di
	mov	si,ax		    ; SI = busy block before free block
	call	lfreedelete	    ; remove [BX] from free list
	call	lmove		    ; Move busy block down
	mov	[di].la_prev,si	    ; Link in new busy block
```

```nasm
; File: WIN31/CORE/KERNEL/LCOMPACT.ASM, line 378
	push	di
	push	[bx].la_prev	    ; Save busy block before free block
	call	lfreedelete	    ; remove [BX] from free list
	call	lmove		    ; Move it down
	; SI = old busy address (new free block)
```

```nasm
; File: WIN31/CORE/KERNEL/LCOMPACT.ASM, line 553
    ; it a busy.
	mov	bx,si
	call	lfreedelete
	or	[bx].la_prev,LA_BUSY
	jmps	lshr_shiftup
```

```nasm
; File: WIN31/CORE/KERNEL/LCOMPACT.ASM, line 563
    ;	CX - Size of block to move

	call	lfreedelete		; remove it from the free list
	xchg	di,bx
	mov	ax,[di].la_next
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 51
externNP <halloc,lhfree,lhdref,hthread>		; LHANDLE.ASM
externNP <ljoin,lrepsetup,lzero>		; LALLOC.ASM
externNP <lalloc,lfree,lfreeadd,lfreedelete>	; LALLOC.ASM
externNP <lcompact,lshrink>			; LCOMPACT.ASM
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 589

	xchg	bx,si
	call	lfreedelete
	xchg	bx,si
	mov	si,[si].la_next
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [ljoin](/functions/win31-core-kernel/ljoin-9a7c3f25) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lrepsetup](/functions/win31-core-kernel/lrepsetup-c4b74dba) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lzero](/functions/win31-core-kernel/lzero-278f25b8) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lallocfill](/functions/win31-core-kernel/lallocfill-8e3f4f9e) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lalloc](/functions/win31-core-kernel/lalloc-8f916b0e) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfree](/functions/win31-core-kernel/lfree-6860f777) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfreeadd](/functions/win31-core-kernel/lfreeadd-f9a0b943) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfillCC](/functions/win31-core-kernel/lfillcc-6a9632c1) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lcheckCC](/functions/win31-core-kernel/lcheckcc-9d535f3c) — WIN31/CORE/KERNEL/LALLOC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
