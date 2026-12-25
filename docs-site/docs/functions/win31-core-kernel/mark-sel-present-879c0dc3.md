---
title: "mark_sel_PRESENT (KERNEL)"
description: "mark_sel_PRESENT is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1395) that performs a specific step of the subsystem it belongs to."
keywords:
  - "mark_sel_PRESENT"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/mark-sel-present-879c0dc3"
sidebar_label: "mark_sel_PRESENT"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"mark_sel_PRESENT is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1395) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"mark_sel_PRESENT (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"mark_sel_PRESENT, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/mark-sel-present-879c0dc3\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/mark-sel-present-879c0dc3\",\"name\":\"mark_sel_PRESENT\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"mark_sel_PRESENT\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# mark_sel_PRESENT

mark_sel_PRESENT is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1395) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L1395) |
| Lines | 1395-1491 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	mark_sel_PRESENT,<PUBLIC,NEAR>,<ax,bx,cx,dx,di,ds>
```
## Full definition

```nasm
cProc	mark_sel_PRESENT,<PUBLIC,NEAR>,<ax,bx,cx,dx,di,ds>
	parmW	arena_sel
	parmW	selector
	localV	DscBuf,DSC_LEN
cBegin
	push	es
	smov	es, ss
	lea	di, DscBuf		; ES:DI -> descriptor buffer
	mov	bx, selector

	push	ds			; Get Descriptor
	mov	ds, gdtdsc
	push	si
	mov	si, bx
	and	si, not 7
	MovsDsc
	lea	di, [di-DSC_LEN]	; Restore DI
	pop	si
	pop	ds
	or	DscBuf.dsc_access, DSC_PRESENT

	mov	ds, arena_sel
	mov	bl, DscBuf.dsc_hlimit
	and	bl, 0Fh			; Current number of selectors - 1
	inc	bl
	mov	ax, ds:[ga_size]
	mov	cx, ax
	dec	cx
	shr	cx, 12			; New number of selectors - 1
	inc	cl
	sub	bl, cl
	jz	go_ahead		; Same number, just fill in array
	jb	get_big			; More, must get more

; here to get small

	and	DscBuf.dsc_hlimit, NOT 0Fh
	dec	cl
	or	DscBuf.dsc_hlimit, cl	; Put new number of selectors in limit
	inc	cl
	push	cx
	xor	bh,bh			; BX = number of selectors to free
	shl	cx,3
	.errnz	DSC_LEN - 8
	add	cx,selector		; CX = selector to start to free
	xchg	bx,cx
@@:	cCall	free_sel,<bx>
	lea	bx, [bx+DSC_LEN]
	loop	@B
	pop	cx
	jmps	go_ahead		; And fill in remaining selectors

get_big:
	push	ax			; # paragraphs
	mov	bx, ds
	DPMICALL 0006h			; Get base address of arena
	add	dx, 10h			; Move on to block
	adc	cx, 0
	pop	bx			; # paragraphs
	mov	ax, word ptr DscBuf.dsc_access	; Access bits in ax
	cCall	alloc_sel,<cx,dx,bx>
	mov	si, ax
	or	ax,ax			; did we get a set?
	jz	return_new_handle
	or	si, SEG_RING
	test	selector, IS_SELECTOR
	jnz	@F
	StoH	si
	HtoS	selector
@@:
	SetKernelDS
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector,<selector,0>
	cCall	FreeSelArray,<selector> ; Zap old handle
	jmps	return_new_handle

go_ahead:
	shl	ax, 4			; AX had length in paras
	dec	ax			; now limit in bytes
	mov	DscBuf.dsc_limit, ax	; Put in descriptor
	push	cx
	mov	bx, ds
	DPMICALL 0006h			; Get base address of arena
	add	dx, 10h			; Move on to block
	adc	cx, 0
	mov	DscBuf.dsc_lbase, dx
	mov	DscBuf.dsc_mbase, cl
	mov	DscBuf.dsc_hbase, ch
	pop	cx			; # selectors
	mov	bx, selector

	call	fill_in_selector_array
	mov	si, selector		; return old selector in SI
return_new_handle:
	pop	es
cEnd
```
## Description

- **Inferred:** 97 lines of masm-win assembly. The body contains 4 call/jump instructions and references 13 registers.
- Calls: alloc_sel, AssociateSelector, FreeSelArray, fill_in_selector_array.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `arena_sel` | `WORD` | **Inferred:** declared with `parmW	arena_sel`, a stack argument. |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |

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
| Registers referenced | AX, BH, BL, BX, CH, CL, CX, DI, DS, DX, ES, SI, SS |
| Push / pop | 6 / 6 |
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
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1455 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1468 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-21c9733c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1469 | call | confirmed |
| [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-7e5cf2ab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1487 | call | confirmed |

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-ee29a05a) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-fa837440) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [inner_alloc_selector](/functions/win31-core-kernel/inner-alloc-selector-fefd707e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-6e0989f5) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [get_sel](/functions/win31-core-kernel/get-sel-ae779c5c) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IFreeSelector](/functions/win31-core-kernel/ifreeselector-e5875439) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [free_sel](/functions/win31-core-kernel/free-sel-1b7b5a92) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [FreeSelArray](/functions/win31-core-kernel/freeselarray-21c9733c) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [GrowSelArray](/functions/win31-core-kernel/growselarray-b31b6990) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [far_alloc_data_sel](/functions/win31-core-kernel/far-alloc-data-sel-3ba9010e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) — WIN31/CORE/KERNEL/2PROTECT.ASM

There are 57 more functions in [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
