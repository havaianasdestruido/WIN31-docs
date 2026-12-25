---
title: "ljoin (KERNEL)"
description: "ljoin is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 59) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ljoin"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/ljoin-9a7c3f25"
sidebar_label: "ljoin"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ljoin is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 59) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ljoin (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ljoin, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ljoin-9a7c3f25\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ljoin-9a7c3f25\",\"name\":\"ljoin\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ljoin\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ljoin

ljoin is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 59) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LALLOC.ASM#L59) |
| Lines | 59-106 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	ljoin,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	ljoin,<PUBLIC,NEAR>
cBegin nogen

    IncLocalStat    ls_ljoin

	push	di
	dec	[di].hi_count		; remove free block from arena
	mov	di,bx			; save ptr to block removing
	mov	bx,[bx].la_next		; Get address of block after
	and	[bx].la_prev,LA_ALIGN	; one we are removing.
	or	[bx].la_prev,si		; Change it's back link
	mov	[si].la_next,bx		; and change the forward link

; If it is free, remove the block at [DI] from the free list

	test	[di].la_prev,LA_BUSY
	jnz	join1
	xchg	bx,di
	call	lfreedelete		; delete from free list
	xchg	bx,di
join1:

; if the block at [SI] is free, set its new larger free block
; size.  If not free, then block at [DI] is about to become part
; of the previous busy block.

	test	[si].la_prev,LA_BUSY	; is it busy?
	jnz	joinexit		; yes

	push	ax
	mov	ax,bx
	sub	ax,si			; length of new free block
	mov	[si].la_size,ax
	pop	ax

if KDEBUG

; Fill new free block with DBGFILL_ALLOC

	xchg	si,bx
	call	lfillCC
	xchg	si,bx
endif

joinexit:
	pop	di
	ret
cEnd nogen
```
## Description

- **Inferred:** 48 lines of masm-win assembly. The body contains 2 call/jump instructions and references 4 registers.
- Calls: lfreedelete, lfillCC.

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

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, DI, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [lfree](/functions/win31-core-kernel/lfree-6860f777) | [WIN31/CORE/KERNEL/LALLOC.ASM](/files/win31-core-kernel/lalloc-asm-35126cd8) | 539 | call | confirmed |
| [lfree](/functions/win31-core-kernel/lfree-6860f777) | [WIN31/CORE/KERNEL/LALLOC.ASM](/files/win31-core-kernel/lalloc-asm-35126cd8) | 545 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 13 | import | confirmed |
| [lcompact](/functions/win31-core-kernel/lcompact-bf5edf90) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 337 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 50 | import | confirmed |
| [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 621 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LALLOC.ASM, line 539
	jnz	free2			; No, continue
	xchg	bx,si
	call	ljoin			; Yes, coelesce with block in BX
	mov	bx,si
free2:
```

```nasm
; File: WIN31/CORE/KERNEL/LALLOC.ASM, line 545
	test	byte ptr [si].la_prev,LA_BUSY	; Is it free?
	jnz	free3			; No, continue
	call	ljoin			; Yes, coelesce with block in BX
free3:
	mov	si,dx			; Return 0 or handle in BX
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
; File: WIN31/CORE/KERNEL/LCOMPACT.ASM, line 337
	test	byte ptr [si].la_prev,LA_BUSY	; Is it free?
	jnz	cffnext		    ; No, continue
	call	ljoin		    ; Yes, coelesce with block in BX
;;; DO NOT change cx, ljoin leaves BX pointing after the free block
;;;	dec	cx		    ; ...keep CX in sync
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 50

externNP <halloc,lhfree,lhdref,hthread>		; LHANDLE.ASM
externNP <ljoin,lrepsetup,lzero>		; LALLOC.ASM
externNP <lalloc,lfree,lfreeadd,lfreedelete>	; LALLOC.ASM
externNP <lcompact,lshrink>			; LCOMPACT.ASM
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 621
	ja	ramove			; No, try to move the current block
	mov	cx,bx			; Yes, save free block address in CX
	call	ljoin			; and attach to end of current block
	test	rflags,LA_ZEROINIT	; Zero fill extension?
	jz	ranz			; No, continue
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [lfreedelete](/functions/win31-core-kernel/lfreedelete-64ebbf6a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 77 | call | confirmed |
| [lfillCC](/functions/win31-core-kernel/lfillcc-6a9632c1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 99 | call | confirmed |

## Related functions

- [lrepsetup](/functions/win31-core-kernel/lrepsetup-c4b74dba) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lzero](/functions/win31-core-kernel/lzero-278f25b8) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lallocfill](/functions/win31-core-kernel/lallocfill-8e3f4f9e) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lalloc](/functions/win31-core-kernel/lalloc-8f916b0e) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfree](/functions/win31-core-kernel/lfree-6860f777) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfreeadd](/functions/win31-core-kernel/lfreeadd-f9a0b943) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfreedelete](/functions/win31-core-kernel/lfreedelete-64ebbf6a) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfillCC](/functions/win31-core-kernel/lfillcc-6a9632c1) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lcheckCC](/functions/win31-core-kernel/lcheckcc-9d535f3c) — WIN31/CORE/KERNEL/LALLOC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
