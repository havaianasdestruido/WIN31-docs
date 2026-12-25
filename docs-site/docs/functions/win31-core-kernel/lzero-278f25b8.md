---
title: "lzero (KERNEL)"
description: "lzero is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 178) that performs a specific step of the subsystem it belongs to."
keywords:
  - "lzero"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lzero-278f25b8"
sidebar_label: "lzero"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"lzero is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 178) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"lzero (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"lzero, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lzero-278f25b8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lzero-278f25b8\",\"name\":\"lzero\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"lzero\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# lzero

lzero is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 178) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LALLOC.ASM#L178) |
| Lines | 178-193 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	lzero,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	lzero,<PUBLIC,NEAR>
cBegin nogen
	push	di
	mov	di,cx		; DI = destination
	sub	cx,bx		; CX = - #bytes
	jae	zero1		; Do nothing if BX less than or equal to CX
	push	ax
	neg	cx
	xor	ax,ax
	call	lrepsetup	; Setup for stosw
	rep	stosw		; Zero it out
	pop	ax
zero1:
	pop	di
	ret
cEnd nogen
```
## Description

- **Inferred:** 16 lines of masm-win assembly. The body contains 1 call/jump instructions and references 4 registers.
- Calls: lrepsetup.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [lalloc](/functions/win31-core-kernel/lalloc-8f916b0e) | [WIN31/CORE/KERNEL/LALLOC.ASM](/files/win31-core-kernel/lalloc-asm-35126cd8) | 465 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 50 | import | confirmed |
| [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 624 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LALLOC.ASM, line 465
	mov	cx,ax			; Yes, CX = 1st word to zero
	mov	bx,[bx].la_next		; BX = last word+1 to zero
	call	lzero			; Zero them
aexit2:
	pop	si
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 50

externNP <halloc,lhfree,lhdref,hthread>		; LHANDLE.ASM
externNP <ljoin,lrepsetup,lzero>		; LALLOC.ASM
externNP <lalloc,lfree,lfreeadd,lfreedelete>	; LALLOC.ASM
externNP <lcompact,lshrink>			; LCOMPACT.ASM
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 624
	test	rflags,LA_ZEROINIT	; Zero fill extension?
	jz	ranz			; No, continue
	call	lzero			; Yes, zero fill
ranz:
	jmp	rashrink		; Now shrink block to correct size
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [lrepsetup](/functions/win31-core-kernel/lrepsetup-c4b74dba) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 187 | call | confirmed |

## Related functions

- [ljoin](/functions/win31-core-kernel/ljoin-9a7c3f25) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lrepsetup](/functions/win31-core-kernel/lrepsetup-c4b74dba) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lallocfill](/functions/win31-core-kernel/lallocfill-8e3f4f9e) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lalloc](/functions/win31-core-kernel/lalloc-8f916b0e) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfree](/functions/win31-core-kernel/lfree-6860f777) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfreeadd](/functions/win31-core-kernel/lfreeadd-f9a0b943) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfreedelete](/functions/win31-core-kernel/lfreedelete-64ebbf6a) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lfillCC](/functions/win31-core-kernel/lfillcc-6a9632c1) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lcheckCC](/functions/win31-core-kernel/lcheckcc-9d535f3c) — WIN31/CORE/KERNEL/LALLOC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
