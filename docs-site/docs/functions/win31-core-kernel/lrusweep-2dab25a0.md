---
title: "lrusweep (KERNEL)"
description: "lrusweep is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 70) that performs a specific step of the subsystem it belongs to."
keywords:
  - "lrusweep"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lrusweep-2dab25a0"
sidebar_label: "lrusweep"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"lrusweep is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 70) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"lrusweep (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"lrusweep, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lrusweep-2dab25a0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lrusweep-2dab25a0\",\"name\":\"lrusweep\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"lrusweep\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# lrusweep

lrusweep is an assembly entry point in WIN31/CORE/KERNEL/2GLRU.ASM (line 70) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GLRU.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GLRU.ASM#L70) |
| Lines | 70-134 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	lrusweep,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	lrusweep,<PUBLIC,FAR>
cBegin nogen

	push	dx
	push	di
	push	si
	push	ds
	xor	di,di
	SetKernelDS
	cmp	kernel_InDOS,0		; SMARTDrive and EMS may be present
	jnz	dont_do_it		;  => disk buffers over the code segs
	cmp	di,loadTDB		; Ignore interrupt if loading task
	jnz	dont_do_it
	mov	ds,pGlobalHeap
	UnSetKernelDS
	cmp	di,ds:[di].gi_lrulock	; Ignore interrupt if inside memory
	jz	do_it			;  manager
dont_do_it:
	jmp	sweepdone
do_it:

	mov	cx, ds:[di].gi_lrucount
	jcxz	stuff_it
	mov	si, ds:[di].gi_lruchain

	push	bx
	push	ds
	mov	ds, gdtdsc			; Go grab it out of the LDT
sweep_loop:
	mov	es, si
	mov	si, es:[di].ga_lrunext
	mov	bx, es:[di].ga_handle

	sel_check bl

if KDEBUG
	test	ds:[bx].dsc_hlimit, DSC_DISCARDABLE
	jnz	sweep_ok
	INT3_WARN
sweep_ok:
endif
	test	ds:[bx].dsc_access, DSC_ACCESSED ; Segment accessed?
	jz	sweep_next
	and	ds:[bx].dsc_access, not DSC_ACCESSED

	pop	ds
	call	glrutop
	push	ds
	mov	ds, gdtdsc
sweep_next:
	loop	sweep_loop
	pop	ds
	pop	bx

stuff_it:



sweepdone:
	pop	ds
	pop	si
	pop	di
	pop	dx
	ret
cEnd nogen
```
## Description

- **Inferred:** 65 lines of masm-win assembly. The body contains 1 call/jump instructions and references 8 registers.
- Calls: glrutop.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 7 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 7 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | BL, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 7 / 7 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrutop](/functions/win31-core-kernel/glrutop-809bc320) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 116 | call | confirmed |

## Related functions

- [LRUInsert](/functions/win31-core-kernel/lruinsert-e4f3432f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [LRUDelete](/functions/win31-core-kernel/lrudelete-72aa0155) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruSetup](/functions/win31-core-kernel/glrusetup-dd3d03ae) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrutop](/functions/win31-core-kernel/glrutop-809bc320) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrubot](/functions/win31-core-kernel/glrubot-8b287d3b) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glruadd](/functions/win31-core-kernel/glruadd-5312482f) — WIN31/CORE/KERNEL/2GLRU.ASM
- [glrudel](/functions/win31-core-kernel/glrudel-2abe5b61) — WIN31/CORE/KERNEL/2GLRU.ASM
- [check_lru_list](/functions/win31-core-kernel/check-lru-list-83571eef) — WIN31/CORE/KERNEL/2GLRU.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
