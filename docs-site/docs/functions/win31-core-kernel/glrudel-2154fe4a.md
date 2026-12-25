---
title: "glrudel (KERNEL) (3GLRU.ASM)"
description: "glrudel is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 487) that performs a specific step of the subsystem it belongs to."
keywords:
  - "glrudel"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/glrudel-2154fe4a"
sidebar_label: "glrudel"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"glrudel is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 487) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"glrudel (KERNEL) (3GLRU.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"glrudel, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glrudel-2154fe4a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glrudel-2154fe4a\",\"name\":\"glrudel\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"glrudel\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# glrudel

glrudel is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 487) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GLRU.ASM#L487) |
| Lines | 487-505 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	glrudel,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	glrudel,<PUBLIC,NEAR>
cBegin nogen
	push	bx
	push	dx
	push	si

	call	glruSetup
	jz	short glrudel1

	call	LRUDelete
glrudel1:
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

- **Inferred:** 19 lines of masm-win assembly. The body contains 3 call/jump instructions and references 3 registers.
- Calls: glruSetup, LRUDelete, check_lru_list.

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
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 33 | import | confirmed (ambiguous name) |
| [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 1291 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 75 | import | confirmed (ambiguous name) |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-2486a780) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 962 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 35 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 343 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 394 | call | confirmed (ambiguous name) |
| [free_object](/functions/win31-core-kernel/free-object-41200a70) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 1013 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 36 | import | confirmed (ambiguous name) |
| [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc0910c7) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 1070 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 70 | import | confirmed (ambiguous name) |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-daa6fd39) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 998 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 43 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 363 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 394 | call | confirmed (ambiguous name) |
| [free_object](/functions/win31-core-kernel/free-object-bcc1b142) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 1009 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 33
;externW  gdtdsc

externNP glrudel
externNP gmarkfree
externNP gcheckfree
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 1291
	pop	es
	jz	cant_discard		; Skip this handle if not discardable
	call	glrudel			; Delete handle from LRU chain
	push	es:[di].ga_owner	; Save owner field
	mov	ax,es:[di].ga_size	; Save size
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 75
externNP glrutop
externNP glrubot
externNP glrudel
externNP glruadd
externNP gmarkfree
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 962
	test	es:[di].ga_flags,GA_DISCCODE
	jz	not_disccode
	call	glrudel
	and	es:[di].ga_flags,NOT GA_DISCCODE
not_disccode:
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 35
externNP gcompact
externNP glruadd
externNP glrudel
externNP glrutop
externNP gnotify
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 343
	pop	es
	jz	radiscard_fail		; No, do nothing
	call	glrudel			; Yes, Delete handle from LRU chain

	cCall	mark_sel_NP,<si,es:[di].ga_owner>
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 394

is_moveable:
	call	glrudel 		; Remove from lru chain, even though
	push	bx
	mov	bx, ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 1013
	jmps	free_object_exit
free_it:
	call	glrudel		; delete object from LRU chain
	xor	si,si
	call	gmarkfree	; free the object
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 36
assumes	fs, nothing

externNP glrudel
externNP gmarkfree
externNP gcheckfree
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 1070
	call	gnotify
	jz	short cant_discard		; Skip this handle if not discardable
	call	glrudel			; Delete handle from LRU chain
	push	ds:[esi].pga_owner	; Save owner field
	mov	eax,ds:[esi].pga_size	; Save size
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 70
externNP glrutop
externNP glrubot
externNP glrudel
externNP glruadd
externNP gmarkfree
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 998
	test	ds:[esi].pga_flags,GA_DISCCODE
	jz	short not_disccode
	call	glrudel
	and	ds:[esi].pga_flags,NOT GA_DISCCODE
not_disccode:
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 43
externNP gcompact
externNP glruadd
externNP glrudel
externNP glrutop
externNP gnotify
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 363
	pop	es
	jz	short rafail		; No, do nothing
	call	glrudel			; Yes, Delete handle from LRU chain

	cCall	mark_sel_NP,<ds:[esi].pga_handle,ds:[esi].pga_owner>
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 394

is_moveable:
	call	glrudel			; Yes, remove from lru chain
	push	ax
	push	ecx
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 1009
	jmps	free_object_exit
free_it:
	call	glrudel				; delete object from LRU chain
	movzx	cx, ds:[esi].pga_pglock
	jcxz	fo_notpglocked
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glruSetup](/functions/win31-core-kernel/glrusetup-b651c382) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 493 | call | confirmed |
| [LRUDelete](/functions/win31-core-kernel/lrudelete-465ccd0f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 496 | call | confirmed |
| [check_lru_list](/functions/win31-core-kernel/check-lru-list-89cb344c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 502 | call | confirmed |

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-c293e7a7) — WIN31/CORE/KERNEL/3GLRU.ASM
- [LRUInsert](/functions/win31-core-kernel/lruinsert-fe90b993) — WIN31/CORE/KERNEL/3GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-465ccd0f) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-b651c382) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-07528d95) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) — WIN31/CORE/KERNEL/3GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-89cb344c) — WIN31/CORE/KERNEL/3GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
