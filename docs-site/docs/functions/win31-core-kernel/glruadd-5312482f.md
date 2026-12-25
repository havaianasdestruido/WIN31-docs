---
title: "glruadd (KERNEL)"
description: "glruadd is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 402) that performs a specific step of the subsystem it belongs to."
keywords:
  - "glruadd"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/glruadd-5312482f"
sidebar_label: "glruadd"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"glruadd is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 402) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"glruadd (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"glruadd, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glruadd-5312482f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glruadd-5312482f\",\"name\":\"glruadd\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"glruadd\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# glruadd

glruadd is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 402) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GLRU.ASM#L402) |
| Lines | 402-421 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	glruadd,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	glruadd,<PUBLIC,NEAR>
cBegin nogen
	push	bx
	push	dx
	push	si

	call	glruSetup
	jz	glruadd1

	xor	dx,dx		    ; DX == 0 means insert at head
	call	LRUInsert
glruadd1:
	pop	si
	pop	dx
	pop	bx
if KDEBUG
	call	check_lru_list
endif
	ret
cEnd nogen
```
## Description

- **Inferred:** 20 lines of masm-win assembly. The body contains 3 call/jump instructions and references 3 registers.
- Calls: glruSetup, LRUInsert, check_lru_list.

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
| Registers referenced | BX, DX, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 76 | import | confirmed (ambiguous name) |
| [IGlobalUnWire](/functions/win31-core-kernel/iglobalunwire-5528c6a6) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1020 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 34 | import | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-17d84b8f) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 225 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 483 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 71 | import | confirmed (ambiguous name) |
| [IGlobalUnWire](/functions/win31-core-kernel/iglobalunwire-57a27bf7) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1110 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 42 | import | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-5d93d661) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 235 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 428 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 483 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 76
externNP glrubot
externNP glrudel
externNP glruadd
externNP gmarkfree
;externNP gdiscard
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1020
	jz	guw_not_disccode
	or	es:[di].ga_flags,GA_DISCCODE
	call	glruadd
guw_not_disccode:
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 34
externNP gmovebusy
externNP gcompact
externNP glruadd
externNP glrudel
externNP glrutop
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 225
	mov	bx, ax			; AX and BX handle

	call	glruadd			; Yes, Add to LRU chain
	mov	cx, ax
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 483
	mov	es:[di].ga_handle,ax
	mov	es:[di].ga_count,0
	call	glruadd			; Add to LRU chain
	jmps	racre_done
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 71
externNP glrubot
externNP glrudel
externNP glruadd
externNP gmarkfree
externNP ShrinkHeap
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1110
endif
	or	ds:[esi].pga_flags,GA_DISCCODE
	call	glruadd
guw_not_disccode:
if KDEBUG
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 42
externNP gmovebusy
externNP gcompact
externNP glruadd
externNP glrudel
externNP glrutop
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 235
	mov	bx, ax			; AX and BX handle

	call	glruadd			; Yes, Add to LRU chain
	mov	cx,ax
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 428
	jmps	rasame1
ramod1:
	call	glruadd			; Add to lru chain if now discardable
ramod2:
	test	ah,GA_SHAREABLE		; Only change owner if making shared
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 483
;	and	es:[di].ga_flags,GAH_NOTIFY
;	or	es:[di].ga_flags,ch	; Copy segment type flags to ga_flags
	call	glruadd			; Add to LRU chain
	jmp	raexit
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glruSetup](/functions/win31-core-kernel/glrusetup-dd3d03ae) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 408 | call | confirmed |
| [LRUInsert](/functions/win31-core-kernel/lruinsert-e4f3432f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 412 | call | confirmed |
| [check_lru_list](/functions/win31-core-kernel/check-lru-list-83571eef) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 418 | call | confirmed |

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-2dab25a0) — WIN31/CORE/KERNEL/2GLRU.ASM
- [LRUInsert](/functions/win31-core-kernel/lruinsert-e4f3432f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-72aa0155) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-dd3d03ae) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-809bc320) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) — WIN31/CORE/KERNEL/2GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-83571eef) — WIN31/CORE/KERNEL/2GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
