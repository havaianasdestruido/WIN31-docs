---
title: "check_lru_list (KERNEL)"
description: "check_lru_list is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 506) that validates its input. Signature, definition, callers and call sites…"
keywords:
  - "check_lru_list"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/check-lru-list-83571eef"
sidebar_label: "check_lru_list"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"check_lru_list is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 506) that validates its input. Signature, definition, callers and call sites\\u2026\",\"headline\":\"check_lru_list (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"check_lru_list, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-lru-list-83571eef\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-lru-list-83571eef\",\"name\":\"check_lru_list\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"check_lru_list\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# check_lru_list

check_lru_list is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 506) that validates its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GLRU.ASM#L506) |
| Lines | 506-571 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if KDEBUG |
| Parser | asm |

## Signature

```nasm
cProc	check_lru_list,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	check_lru_list,<PUBLIC,NEAR>

cBegin nogen

	push	ds
	SetKernelDS
	test	Kernel_flags,kf_check_free
	jnz	check_lru_too
	jmp	cll_ret
check_lru_too:
	push	ax
	push	bx
	push	cx
	push	dx
	push	es
	mov	ds,pGlobalHeap
	UnSetKernelDS
	xor	bx,bx
do_it_again:
	mov	ax,[bx].gi_lruchain
	mov	cx,[bx].gi_lrucount	; without ems gi_alt_count is 0
	or	cx,cx
	jnz	fuck_short_relative_jumps
	jmp	all_done
fuck_short_relative_jumps:
	push	ds
	push	bx
	mov	es,ax
check_chain_loop:
	mov	ds,es:[di].ga_lruprev
	mov	es,es:[di].ga_lrunext
	cmp	ds:[di].ga_lrunext,ax
	jz	prev_okay
	mov	bx, ax
	kerror	0FFh,<lru: prev bad>,ds,bx
	mov	ax, bx
prev_okay:
	cmp	es:[di].ga_lruprev,ax
	jz	next_okay
	mov	bx, ax
	kerror	0FFh,<lru: next bad>,bx,es
next_okay:
	mov	ax,es
	loop	check_chain_loop
	pop	bx
	pop	ds
	cmp	[bx].gi_lruchain,ax
	jz	all_done
	mov	cx, ax
	kerror	0FFh,<lru: count bad>,cx,[bx].gi_lrucount
all_done:
	or	bx,bx
	jnz	really_done
	mov	bx,gi_alt_lruchain - gi_lruchain
	jmp	do_it_again
really_done:
	pop	es
	pop	dx
	pop	cx
	pop	bx
	pop	ax
cll_ret:
	pop	ds
	ret

cEnd nogen
```
## Description

- **Inferred:** 66 lines of masm-win assembly. The body contains 0 call/jump instructions and references 7 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 9 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 9 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, DX, ES |
| Push / pop | 8 / 8 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrutop](/functions/win31-core-kernel/glrutop-809bc320) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 310 | call | confirmed |
| [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 362 | call | confirmed |
| [glruadd](/functions/win31-core-kernel/glruadd-5312482f) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 418 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 469 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GACHECK.ASM](/files/win31-core-kernel/3gacheck-asm-9f7aed65) | 22 | import | confirmed (ambiguous name) |
| [CheckGlobalHeap](/functions/win31-core-kernel/checkglobalheap-8a7c055f) | [WIN31/CORE/KERNEL/3GACHECK.ASM](/files/win31-core-kernel/3gacheck-asm-9f7aed65) | 168 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/GACHECK.ASM](/files/win31-core-kernel/gacheck-asm-c0f5c00a) | 21 | import | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 310
	pop	bx
if KDEBUG
	call	check_lru_list
endif
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 362
	pop	bx
if KDEBUG
	call	check_lru_list
endif
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 418
	pop	bx
if KDEBUG
	call	check_lru_list
endif
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 469
	pop	bx
if KDEBUG
	call	check_lru_list
endif
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/3GACHECK.ASM, line 22
if KDEBUG

externNP check_lru_list
externNP check_free_list
```

```nasm
; File: WIN31/CORE/KERNEL/3GACHECK.ASM, line 168

	xor	ax, ax
	call	check_lru_list
	call	check_free_list
;	push	cs
```

```nasm
; File: WIN31/CORE/KERNEL/GACHECK.ASM, line 21
externW  gdtdsc

externNP check_lru_list
externNP check_free_list
externNP get_physical_address
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-2dab25a0) — WIN31/CORE/KERNEL/2GLRU.ASM
- [LRUInsert](/functions/win31-core-kernel/lruinsert-e4f3432f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-72aa0155) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-dd3d03ae) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-809bc320) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-5312482f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) — WIN31/CORE/KERNEL/2GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
