---
title: "lfillCC (KERNEL)"
description: "lfillCC is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 732) that performs a specific step of the subsystem it belongs to."
keywords:
  - "lfillCC"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lfillcc-6a9632c1"
sidebar_label: "lfillCC"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"lfillCC is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 732) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"lfillCC (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"lfillCC, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lfillcc-6a9632c1\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lfillcc-6a9632c1\",\"name\":\"lfillCC\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"lfillCC\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# lfillCC

lfillCC is an assembly entry point in WIN31/CORE/KERNEL/LALLOC.ASM (line 732) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LALLOC.ASM#L732) |
| Lines | 732-760 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if KDEBUG |
| Parser | asm |

## Signature

```nasm
cProc	lfillCC,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	lfillCC,<PUBLIC,NEAR>
cBegin nogen
	push	di
	push	cx
	push	ax

; if heap free checking is off, don't fill the block.

	mov	di,pLocalHeap
        cmp     [di].hi_check,2         ; 2 -> checkfree
        jb      fillexit

	lea	di,[bx].la_freefixedsize
	mov	cx,[bx].la_next
	cmp	cx,bx			    ; marker block ?
	jz	fillexit
	sub	cx,di
        mov     al,DBGFILL_FREE
	push	ds
	pop	es
	cld
	rep	stosb

fillexit:
	pop	ax
	pop	cx
	pop	di
	ret
cEnd nogen
```
## Description

- **Inferred:** 29 lines of masm-win assembly. The body contains 0 call/jump instructions and references 7 registers.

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
| Registers referenced | AL, AX, BX, CX, DI, DS, ES |
| Push / pop | 4 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ljoin](/functions/win31-core-kernel/ljoin-9a7c3f25) | [WIN31/CORE/KERNEL/LALLOC.ASM](/files/win31-core-kernel/lalloc-asm-35126cd8) | 99 | call | confirmed |
| [lfreeadd](/functions/win31-core-kernel/lfreeadd-f9a0b943) | [WIN31/CORE/KERNEL/LALLOC.ASM](/files/win31-core-kernel/lalloc-asm-35126cd8) | 643 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 183 | import | confirmed |
| [Far_lfillCC](/functions/win31-core-kernel/far-lfillcc-e03f6f49) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 186 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LALLOC.ASM, line 99

	xchg	si,bx
	call	lfillCC
	xchg	si,bx
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LALLOC.ASM, line 643
; now fill the new free block with DBGFILL_ALLOC

	call	lfillCC
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 183
if KDEBUG

externNP lfillCC
cProc	Far_lfillCC,<PUBLIC,FAR,NODATA,ATOMIC>
cBegin
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 186
cProc	Far_lfillCC,<PUBLIC,FAR,NODATA,ATOMIC>
cBegin
	cCall	 lfillCC
cEnd
endif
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
- [lfreedelete](/functions/win31-core-kernel/lfreedelete-64ebbf6a) — WIN31/CORE/KERNEL/LALLOC.ASM
- [lcheckCC](/functions/win31-core-kernel/lcheckcc-9d535f3c) — WIN31/CORE/KERNEL/LALLOC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
