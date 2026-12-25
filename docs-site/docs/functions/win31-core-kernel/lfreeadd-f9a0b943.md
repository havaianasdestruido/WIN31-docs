---
title: "lfreeadd (KERNEL)"
description: "lfreeadd is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 589) that performs a specific step of the subsystem it belongs to."
keywords:
  - "lfreeadd"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lfreeadd-f9a0b943"
sidebar_label: "lfreeadd"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"lfreeadd is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 589) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"lfreeadd (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"lfreeadd, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lfreeadd-f9a0b943\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lfreeadd-f9a0b943\",\"name\":\"lfreeadd\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"lfreeadd\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# lfreeadd

lfreeadd is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 589) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LALLOC.ASM#L589) |
| Lines | 589-651 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	lfreeadd,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	lfreeadd,<PUBLIC,NEAR>
cBegin nogen
	push	si
	push	di
	push	ax
	push	cx

	or	si,si			; need to search for insertion point?
	jnz	lfa1			; no

; We first need to find the previous free block so that we can insert this
; block into the proper place.

	mov	si,ds:pLocalHeap	; get local arena info block address

if KDEBUG

; Range check the insertion point

	cmp	bx,[si].hi_first
	jb	lfadie
	cmp	bx,[si].hi_last
	jb	lfaok
lfadie:
	kerror	ERR_LMEM,<lfreeadd : Invalid local heap>
lfaok:
endif

	mov	si,[si].hi_first    ; get first block address (free list header)
lfaloop:
	mov	ax,[si].la_free_next ; get address of next free block
	cmp	bx,ax		    ; will next block be past new block?
	jb	lfa1		    ; yes, DI contains block to insert AFTER
	mov	si,ax
	jmp	lfaloop 	    ; loop on next block

; At this point, BX = block to insert, SI = block to insert after

lfa1:
	mov	di,[si].la_free_next	; get next free block
	mov	[bx].la_free_next,di	;
	mov	[si].la_free_next,bx	; set new next block

	mov	[bx].la_free_prev,si	; set new previous block
	mov	[di].la_free_prev,bx	; ditto

	mov	ax,[bx].la_next 	; next block (not necessarily free)
	sub	ax,bx
	mov	[bx].la_size,ax 	; set the size of this block

if KDEBUG

; now fill the new free block with DBGFILL_ALLOC

	call	lfillCC
endif

	pop	cx
	pop	ax
	pop	di
	pop	si
	ret
cEnd nogen
```
## Description

- **Inferred:** 63 lines of masm-win assembly. The body contains 1 call/jump instructions and references 6 registers.
- Calls: lfillCC.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 5 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 5 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, SI |
| Push / pop | 4 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [lalloc](/functions/win31-core-kernel/lalloc-8f916b0e) | [WIN31/CORE/KERNEL/LALLOC.ASM](/files/win31-core-kernel/lalloc-asm-35126cd8) | 441 | call | confirmed |
| [lfree](/functions/win31-core-kernel/lfree-6860f777) | [WIN31/CORE/KERNEL/LALLOC.ASM](/files/win31-core-kernel/lalloc-asm-35126cd8) | 522 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 13 | import | confirmed |
| [lcompact](/functions/win31-core-kernel/lcompact-bf5edf90) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 318 | call | confirmed |
| [lcompact](/functions/win31-core-kernel/lcompact-bf5edf90) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 404 | call | confirmed |
| [lshrink](/functions/win31-core-kernel/lshrink-546e9644) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 584 | call | confirmed |
| [slide_sentenal](/functions/win31-core-kernel/slide-sentenal-0b30b9a2) | [WIN31/CORE/KERNEL/LCOMPACT.ASM](/files/win31-core-kernel/lcompact-asm-b448146b) | 817 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 51 | import | confirmed |
| [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 600 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LALLOC.ASM, line 441
	mov	si,bx			; SI = previous free block
	mov	bx,cx			; BX = new block after found block
	call	lfreeadd		; add this new block to free list
	sub	bx,si
	mov	[si].la_size,bx 	; set new free block size
```

```nasm
; File: WIN31/CORE/KERNEL/LALLOC.ASM, line 522
	push	si
	xor	si,si
	call	lfreeadd		; add this block to free list
	pop	si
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
; File: WIN31/CORE/KERNEL/LCOMPACT.ASM, line 318
	mov	bx,si
	xor	si,si
	call	lfreeadd	    ; add new free block to free list
	pop	bx
	pop	si
```

```nasm
; File: WIN31/CORE/KERNEL/LCOMPACT.ASM, line 404
	push	si
	xor	si,si
	call	lfreeadd	    ; Add [BX] to free list
	pop	si
cffff:
```

```nasm
; File: WIN31/CORE/KERNEL/LCOMPACT.ASM, line 584
	mov	bx,ax
	mov	si,[di].la_free_prev	; previous free block
	call	lfreeadd		; add the new smaller free block
	pop	si
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/LCOMPACT.ASM, line 817
	xor	bx,bx
	xchg	si,bx		    ; bx = block to add, si = 0
	call	lfreeadd	    ; preserves ax
	inc	[di].hi_count	    ; bump block count
	mov	si,ax		    ; and bump si to "next" block
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 51
externNP <halloc,lhfree,lhdref,hthread>		; LHANDLE.ASM
externNP <ljoin,lrepsetup,lzero>		; LALLOC.ASM
externNP <lalloc,lfree,lfreeadd,lfreedelete>	; LALLOC.ASM
externNP <lcompact,lshrink>			; LCOMPACT.ASM
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 600
	mov	bx,si			; BX = new block
	xor	si,si			; don't know where to insert
	call	lfreeadd		; add to free list
rasame:
	mov	ax,h			; Return the same handle
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [lfillCC](/functions/win31-core-kernel/lfillcc-6a9632c1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 643 | call | confirmed |

## Related functions

- [ljoin](/functions/win31-core-kernel/ljoin-9a7c3f25) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lrepsetup](/functions/win31-core-kernel/lrepsetup-c4b74dba) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lzero](/functions/win31-core-kernel/lzero-278f25b8) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lallocfill](/functions/win31-core-kernel/lallocfill-8e3f4f9e) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lalloc](/functions/win31-core-kernel/lalloc-8f916b0e) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfree](/functions/win31-core-kernel/lfree-6860f777) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfreedelete](/functions/win31-core-kernel/lfreedelete-64ebbf6a) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfillCC](/functions/win31-core-kernel/lfillcc-6a9632c1) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lcheckCC](/functions/win31-core-kernel/lcheckcc-9d535f3c) — WIN31/CORE/KERNEL/LALLOC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
