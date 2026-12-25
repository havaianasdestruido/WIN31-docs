---
title: "check_lru_list (KERNEL) (3GLRU.ASM)"
description: "check_lru_list is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 539) that validates its input. Signature, definition, callers and call sites…"
keywords:
  - "check_lru_list"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/check-lru-list-89cb344c"
sidebar_label: "check_lru_list"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"check_lru_list is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 539) that validates its input. Signature, definition, callers and call sites\\u2026\",\"headline\":\"check_lru_list (KERNEL) (3GLRU.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"check_lru_list, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-lru-list-89cb344c\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-lru-list-89cb344c\",\"name\":\"check_lru_list\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"check_lru_list\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# check_lru_list

check_lru_list is an assembly entry point in WIN31/CORE/KERNEL/3GLRU.ASM (line 539) that validates its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GLRU.ASM#L539) |
| Lines | 539-585 |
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
	jz	cll_ret

	push	ax
	push	ebx
	push	cx
	push	edx
	push	esi
	mov	ds,pGlobalHeap
	UnSetKernelDS
do_it_again:
	mov	ebx,[di].gi_lruchain
	mov	cx,[di].gi_lrucount	; without ems gi_alt_count is 0
	or	cx,cx
	jz	all_done

	mov	esi,ebx
check_chain_loop:
	mov	edx,ds:[esi].pga_lruprev
	mov	esi,ds:[esi].pga_lrunext
	cmp	ds:[edx].pga_lrunext,ebx
	jz	short prev_okay
	kerror	0FFh,<lru: prev bad>,dx,bx
prev_okay:
	cmp	ds:[esi].pga_lruprev,ebx
	jz	short next_okay
	kerror	0FFh,<lru: next bad>,bx,si
next_okay:
	mov	ebx,esi
	loop	check_chain_loop
	cmp	[di].gi_lruchain,ebx
	jz	short all_done
	kerror	0FFh,<lru: count bad>,bx,[di].gi_lrucount
all_done:
	pop	esi
	pop	edx
	pop	cx
	pop	ebx
	pop	ax
cll_ret:
	pop	ds
	ret
cEnd nogen
```
## Description

- **Inferred:** 47 lines of masm-win assembly. The body contains 0 call/jump instructions and references 10 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 5 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 5 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, DX, EBX, EDX, ESI, SI |
| Push / pop | 6 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 343 | call | confirmed |
| [glrubot](/functions/win31-core-kernel/glrubot-07528d95) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 395 | call | confirmed |
| [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 451 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | [WIN31/CORE/KERNEL/3GLRU.ASM](/files/win31-core-kernel/3glru-asm-d0a6b95e) | 502 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 343
	pop	ebx
if KDEBUG
	call	check_lru_list
endif
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 395
	pop	bx
if KDEBUG
	call	check_lru_list
endif
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 451
	pop	bx
if KDEBUG
	call	check_lru_list
endif
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/3GLRU.ASM, line 502
	pop	bx
if KDEBUG
	call	check_lru_list
endif
	ret
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [lrusweep](/functions/win31-core-kernel/lrusweep-c293e7a7) — WIN31/CORE/KERNEL/3GLRU.ASM
- [LRUInsert](/functions/win31-core-kernel/lruinsert-fe90b993) — WIN31/CORE/KERNEL/3GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-465ccd0f) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-b651c382) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-7c6294db) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-07528d95) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-47fd9155) — WIN31/CORE/KERNEL/3GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) — WIN31/CORE/KERNEL/3GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
