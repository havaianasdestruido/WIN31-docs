---
title: "gfree (KERNEL)"
description: "gfree is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 954) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gfree"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gfree-831df788"
sidebar_label: "gfree"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gfree is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 954) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gfree (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gfree, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gfree-831df788\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gfree-831df788\",\"name\":\"gfree\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gfree\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gfree

gfree is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 954) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEM.ASM#L954) |
| Lines | 954-973 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gfree,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gfree,<PUBLIC,NEAR>
cBegin	nogen

	push	cx
	call	pdref

	pop	dx
	jz	object_discarded
	call	free_object
	jmps	gfree_exit
object_discarded:

	cCall	AssociateSelector,<si,di>
	cCall	FreeSelArray,<si>
	xor	ax,ax			;!!! just for now force success

gfree_exit:
	mov	cx,ax
	ret
cEnd	nogen
```
## Description

- **Inferred:** 20 lines of masm-win assembly. The body contains 5 call/jump instructions and references 5 registers.
- Calls: pdref, object_discarded, free_object, AssociateSelector, FreeSelArray.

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
| Registers referenced | AX, CX, DI, DX, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 62 | import | confirmed (ambiguous name) |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 480 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 57 | import | confirmed (ambiguous name) |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 496 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 62
externNP galloc
externNP grealloc
externNP gfree
externNP glock
externNP gunlock
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 480

	xor	cx,cx			; Dont check owner field
	call	gfree

nothing_to_free:
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 57
externNP galloc
externNP grealloc
externNP gfree
externNP glock
externNP gunlock
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 496

	xor	cx,cx			; Dont check owner field
	call	gfree

nothing_to_free:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 958 | call | confirmed |
| [object_discarded](/functions/win31-core-kernel/object-discarded-fc16c022) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 961 | tail-call | confirmed |
| [free_object](/functions/win31-core-kernel/free-object-41200a70) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 962 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 966 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 967 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-811a11f1) — WIN31/CORE/KERNEL/2GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-17d84b8f) — WIN31/CORE/KERNEL/2GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) — WIN31/CORE/KERNEL/2GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) — WIN31/CORE/KERNEL/2GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-d004a345) — WIN31/CORE/KERNEL/2GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-41200a70) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) — WIN31/CORE/KERNEL/2GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-64c935d4) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-c69935fa) — WIN31/CORE/KERNEL/2GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
