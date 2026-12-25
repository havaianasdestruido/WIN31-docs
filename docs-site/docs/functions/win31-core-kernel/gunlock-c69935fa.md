---
title: "gunlock (KERNEL)"
description: "gunlock is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 1233) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gunlock"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gunlock-c69935fa"
sidebar_label: "gunlock"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gunlock is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 1233) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gunlock (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gunlock, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gunlock-c69935fa\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gunlock-c69935fa\",\"name\":\"gunlock\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gunlock\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gunlock

gunlock is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 1233) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEM.ASM#L1233) |
| Lines | 1233-1250 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gunlock,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gunlock,<PUBLIC,NEAR>
cBegin	nogen
	push	ax
	mov	ax,bx
	dec	ch			; Decrement usage count
	cmp	ch,0FFh-1		; ff -> fe, 0 -> ff
	jae	count_zero		; Return if pinned, or was already 0
	dec	es:[di].ga_count	; Non-zero update lock count
	jnz	count_positive		; All done if still non-zero
	test	cl,GA_DISCARDABLE	; Is this a discardable handle?
	jz	count_zero		; No, all done
	call	glrutop			; Yes, bring to top of LRU chain
count_zero:
	xor	cx,cx
count_positive:
	pop	ax
	ret
cEnd	nogen
```
## Description

- **Inferred:** 18 lines of masm-win assembly. The body contains 1 call/jump instructions and references 7 registers.
- Calls: glrutop.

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
| Registers referenced | AX, BX, CH, CL, CX, DI, ES |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 64 | import | confirmed (ambiguous name) |
| [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-9ff1d17e) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 732 | call | confirmed (ambiguous name) |
| [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-68372b0e) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 743 | call | confirmed (ambiguous name) |
| [IGlobalUnWire](/functions/win31-core-kernel/iglobalunwire-5528c6a6) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1036 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 59 | import | confirmed (ambiguous name) |
| [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-039ba09c) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 746 | call | confirmed (ambiguous name) |
| [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-2fcb9ae5) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 755 | call | confirmed (ambiguous name) |
| [IGlobalUnWire](/functions/win31-core-kernel/iglobalunwire-57a27bf7) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1125 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 64
externNP gfree
externNP glock
externNP gunlock
externNP gfreeall
externNP galign
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 732
	test	cl,GA_DISCARDABLE
	jz	xhandlex
	call	gunlock
	jmps	xhandlex
cEnd	nogen
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 743
	PROFILE	GLOBALUNFIX
	jz	xhandlex		; Ignore invalid or discarded objects
	call	gunlock
	jmps	xhandlex
cEnd	nogen
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1036
unlock1:
endif
	call	gunlock
	mov	ax, 0FFFFh	; TRUE
	jcxz	guw_done
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 59
externNP gfree
externNP glock
externNP gunlock
externNP gfreeall
externNP galign
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 746
	test	cl,GA_DISCARDABLE
	jz	short xhandlex
	call	gunlock
	jmps	xhandlex
cEnd	nogen
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 755
	call	xhandle			; Get handle
	jz	short xhandlex		; Ignore invalid or discarded objects
	call	gunlock
	jmps	xhandlex
cEnd	nogen
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1125
unlock1:
endif
	call	gunlock
	mov	ax, 0FFFFh	; TRUE
	jcxz	guw_done
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrutop](/functions/win31-core-kernel/glrutop-809bc320) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1244 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-811a11f1) — WIN31/CORE/KERNEL/2GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-17d84b8f) — WIN31/CORE/KERNEL/2GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) — WIN31/CORE/KERNEL/2GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) — WIN31/CORE/KERNEL/2GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-d004a345) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-831df788) — WIN31/CORE/KERNEL/2GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-41200a70) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) — WIN31/CORE/KERNEL/2GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-64c935d4) — WIN31/CORE/KERNEL/2GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
