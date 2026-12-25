---
title: "gfreeall (KERNEL)"
description: "gfreeall is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 1095) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gfreeall"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gfreeall-570352a9"
sidebar_label: "gfreeall"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gfreeall is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 1095) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gfreeall (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gfreeall, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gfreeall-570352a9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gfreeall-570352a9\",\"name\":\"gfreeall\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gfreeall\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gfreeall

gfreeall is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 1095) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEM.ASM#L1095) |
| Lines | 1095-1156 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gfreeall,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gfreeall,<PUBLIC,NEAR>
cBegin	nogen

	mov	es,[di].hi_first	; ES:DI points to first arena entry
	mov	cx,[di].hi_count	; CX = #entries in the arena
free_all_objects:
	push	cx
	call	free_object		; Free object if matches owner
	pop	cx
	mov	es,es:[di].ga_next	; Move to next block
	loop	free_all_objects

; may go extra times, as CX does not track coalescing done by gfree,
;  but no big whoop


	push	ax
	push	bx
	push	di
	SetKernelDS es
	mov	si, SelTableStart
	mov	cx, SelTableLen
	shr	cx, 1
	mov	di, si
	smov	es, ds
	UnSetKernelDS es

free_all_handles_loop:
	mov	ax, dx
	repne scas	word ptr es:[di]	; Isn't this easy?
	jne	short we_be_done
	lea	bx, [di-2]
	sub	bx, si
	shl	bx, 2
	or	bl, SEG_RING

if KDEBUG
	lsl	ax, bx
	cmp	ax, dx
	je	@F
	INT3_ANCIENT
@@:
endif

	cCall	GetAccessWord,<bx>
	test	al,DSC_PRESENT			; segment present?
	jnz	short free_all_handles_loop	; yes, not a handle
	test	ah,DSC_DISCARDABLE		; discardable?
	jz	short free_all_handles_loop	; no, nothing to free
	cCall	free_sel,<bx>
	mov	word ptr [di-2], 0		; Remove owner from table
	jcxz	we_be_done
	jmps	free_all_handles_loop
we_be_done:
	pop	di
	pop	bx
	pop	ax


gfreeall_done:
	ret
cEnd	nogen
```
## Description

- **Inferred:** 62 lines of masm-win assembly. The body contains 3 call/jump instructions and references 11 registers.
- Calls: free_object, GetAccessWord, free_sel.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 6 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 6 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BL, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 4 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 65 | import | confirmed (ambiguous name) |
| [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 548 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 60 | import | confirmed (ambiguous name) |
| [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-9df1f0e0) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 561 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 65
externNP glock
externNP gunlock
externNP gfreeall
externNP galign
externNP gcompact
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 548
				; because of coalescing, but no great whoop)
endif
	call	gfreeall
	pop	cx
	CheckHeap   GlobalFreeAll
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 60
externNP glock
externNP gunlock
externNP gfreeall
externNP galign
externNP gcompact
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 561
				; because of coalescing, but no great whoop)
endif
	call	gfreeall
gf_done:
	CheckHeap   GlobalFreeAll
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [free_object](/functions/win31-core-kernel/free-object-41200a70) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1102 | call | confirmed |
| [GetAccessWord](/functions/win31-core-kernel/getaccessword-ed210cd2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1139 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1144 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-811a11f1) — WIN31/CORE/KERNEL/2GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-17d84b8f) — WIN31/CORE/KERNEL/2GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) — WIN31/CORE/KERNEL/2GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) — WIN31/CORE/KERNEL/2GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-d004a345) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-831df788) — WIN31/CORE/KERNEL/2GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-41200a70) — WIN31/CORE/KERNEL/2GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-64c935d4) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-c69935fa) — WIN31/CORE/KERNEL/2GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
