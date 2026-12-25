---
title: "glrutop (KERNEL)"
description: "glrutop is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 294) that performs a specific step of the subsystem it belongs to."
keywords:
  - "glrutop"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/glrutop-809bc320"
sidebar_label: "glrutop"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"glrutop is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 294) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"glrutop (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"glrutop, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glrutop-809bc320\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glrutop-809bc320\",\"name\":\"glrutop\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"glrutop\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# glrutop

glrutop is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 294) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GLRU.ASM#L294) |
| Lines | 294-313 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	glrutop,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	glrutop,<PUBLIC,NEAR>
cBegin nogen
	push	bx
	push	dx
	push	si
	call	glruSetup
	jz	glrutop1

	call	LRUDelete
	xor	dx,dx		    ; DX == 0 means insert at head
	call	LRUInsert
glrutop1:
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

- **Inferred:** 20 lines of masm-win assembly. The body contains 4 call/jump instructions and references 3 registers.
- Calls: glruSetup, LRUDelete, LRUInsert, check_lru_list.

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
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 73 | import | confirmed (ambiguous name) |
| [IGlobalLRUNewest](/functions/win31-core-kernel/igloballrunewest-f4af5f82) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1226 | call | confirmed (ambiguous name) |
| [lrusweep](/functions/win31-core-kernel/lrusweep-2dab25a0) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 116 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 36 | import | confirmed (ambiguous name) |
| [gunlock](/functions/win31-core-kernel/gunlock-c69935fa) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 1244 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 68 | import | confirmed (ambiguous name) |
| [IGlobalLRUNewest](/functions/win31-core-kernel/igloballrunewest-fa291ee5) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1332 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 44 | import | confirmed (ambiguous name) |
| [gunlock](/functions/win31-core-kernel/gunlock-ca9c9b24) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 1261 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 73
externNP gleave
externNP gavail
externNP glrutop
externNP glrubot
externNP glrudel
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1226
	call	xhandle			; Call ghandle with handle in DX
	jz	xhandlex2
	call	glrutop
	jmp	xhandlex
cEnd	nogen
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 116

	pop	ds
	call	glrutop
	push	ds
	mov	ds, gdtdsc
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 36
externNP glruadd
externNP glrudel
externNP glrutop
externNP gnotify
externNP henum
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 1244
	test	cl,GA_DISCARDABLE	; Is this a discardable handle?
	jz	count_zero		; No, all done
	call	glrutop			; Yes, bring to top of LRU chain
count_zero:
	xor	cx,cx
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 68
externNP gleave
externNP gavail
externNP glrutop
externNP glrubot
externNP glrudel
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1332
	call	xhandle			; Call ghandle with handle in DX
	jz	short xhandlex2
	call	glrutop
	jmp	xhandlex
cEnd	nogen
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 44
externNP glruadd
externNP glrudel
externNP glrutop
externNP gnotify
externNP is_there_theoretically_enough_space
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 1261
	test	cl,GA_DISCARDABLE	; Is this a discardable handle?
	jz	short count_zero		; No, all done
	call	glrutop			; Yes, bring to top of LRU chain
count_zero:
	xor	cx,cx
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glruSetup](/functions/win31-core-kernel/glrusetup-dd3d03ae) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 299 | call | confirmed |
| [LRUDelete](/functions/win31-core-kernel/lrudelete-72aa0155) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 302 | call | confirmed |
| [LRUInsert](/functions/win31-core-kernel/lruinsert-e4f3432f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 304 | call | confirmed |
| [check_lru_list](/functions/win31-core-kernel/check-lru-list-83571eef) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 310 | call | confirmed |

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-2dab25a0) — WIN31/CORE/KERNEL/2GLRU.ASM
- [LRUInsert](/functions/win31-core-kernel/lruinsert-e4f3432f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-72aa0155) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-dd3d03ae) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-5312482f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) — WIN31/CORE/KERNEL/2GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-83571eef) — WIN31/CORE/KERNEL/2GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
