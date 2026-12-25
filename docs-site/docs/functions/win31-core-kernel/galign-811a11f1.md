---
title: "galign (KERNEL)"
description: "galign is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 98) that performs a specific step of the subsystem it belongs to."
keywords:
  - "galign"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/galign-811a11f1"
sidebar_label: "galign"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"galign is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 98) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"galign (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"galign, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/galign-811a11f1\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/galign-811a11f1\",\"name\":\"galign\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"galign\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# galign

galign is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 98) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEM.ASM#L98) |
| Lines | 98-110 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	galign,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	galign,<PUBLIC,NEAR>
cBegin	nogen

	jc	align_error		; Overflow occur?
	lea	dx,[bx+GA_ALIGN]	; No, add alignment amount
	and	dl,GA_MASK		; ...modulo alignment boundary
	cmp	dx,bx			; Test for overflow
	jnb	align_exit		; Yes, continue
align_error:
	mov	dx,0FFFFh		; Return impossible size
align_exit:
	ret
cEnd	nogen
```
## Description

- **Inferred:** 13 lines of masm-win assembly. The body contains 0 call/jump instructions and references 3 registers.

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
| Registers referenced | BX, DL, DX |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 30 | import | confirmed (ambiguous name) |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 134 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 66 | import | confirmed (ambiguous name) |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-cceba647) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1097 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 519 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 638 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 30 | import | confirmed (ambiguous name) |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 131 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 61 | import | confirmed (ambiguous name) |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-95506ad2) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1173 | call | confirmed (ambiguous name) |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-95506ad2) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1196 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 30
externNP gmoveable
externNP gslidecommon
externNP galign

externNP get_physical_address
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 134
	push	ax			; Save flags
	add	bx,1			; Room for header (set flags for galign)
	call	galign			; Get requested size in DX
	push	dx			; Save adjusted requested size
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 66
externNP gunlock
externNP gfreeall
externNP galign
externNP gcompact
externNP gmovebusy
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1097
	assumes	es, nothing
	clc				; galign should be called with CF = 0
	call	galign
	call	gavail			; Returns paragraphs in DX:AX
	mov	cx,4			; Convert paragraphs to bytes
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 519
	add	bx,1			; add room for header, set carry bit
	jc	ra_s_g_fail
	call	galign			; assuming there is room.
	dec	dx			; Exclude header again
	mov	si,dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 638
	mov	bx,rsize
	add	bx,1			; add room for header, set carry bit
	call	galign			; assuming there is room.
	dec	dx			; Exclude header again
	mov	si,dx
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 30
externNP gmovebusy
externNP gslide
externNP galign
externNP gwin386discard
externNP GetDPMIFreeSpace
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 131
	push	ax			; Save flags
	clc				; Instead of add
	call	galign			; Get requested size in EDX
	push	edx			; Save adjusted requested size
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 61
externNP gunlock
externNP gfreeall
externNP galign
externNP gcompact
externNP gmovebusy
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1173
	mov	ebx, eax
	clc
	call	galign			; align size
	mov	eax, edx		; EAX = aligned DPMI block
	mov	DPMIbytes, eax
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1196
	assumes	es, nothing
	clc				; galign should be called with CF = 0
	call	galign
	call	gavail			; Returns paragraphs in DX:AX
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [galloc](/functions/win31-core-kernel/galloc-17d84b8f) — WIN31/CORE/KERNEL/2GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) — WIN31/CORE/KERNEL/2GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) — WIN31/CORE/KERNEL/2GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-d004a345) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-831df788) — WIN31/CORE/KERNEL/2GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-41200a70) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) — WIN31/CORE/KERNEL/2GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-64c935d4) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-c69935fa) — WIN31/CORE/KERNEL/2GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
