---
title: "inner_alloc_selector (KERNEL)"
description: "inner_alloc_selector is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 546) that performs a specific step of the subsystem it belongs to."
keywords:
  - "inner_alloc_selector"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/inner-alloc-selector-fefd707e"
sidebar_label: "inner_alloc_selector"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"inner_alloc_selector is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 546) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"inner_alloc_selector (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"inner_alloc_selector, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/inner-alloc-selector-fefd707e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/inner-alloc-selector-fefd707e\",\"name\":\"inner_alloc_selector\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"inner_alloc_selector\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# inner_alloc_selector

inner_alloc_selector is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 546) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L546) |
| Lines | 546-601 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	inner_alloc_selector,<PUBLIC,NEAR>,<di,si>
```
## Full definition

```nasm
cProc	inner_alloc_selector,<PUBLIC,NEAR>,<di,si>

	parmW	selector
	parmW	sel_type
	localV	DscBuf,DSC_LEN
cBegin
	mov	cx, 1
	mov	di, selector
	and	di, not SEG_RING_MASK
	jnz	as1

	call	get_sel
	jnz	short as_exit		; We got it
	jmps	as_exit1

as1:
	mov	bx, selector
	lea	di, DscBuf
	smov	es, ss

	push	ds
	mov	ds, gdtdsc
	push	si			; Get Descriptor
	mov	si, bx
	and	si, not 7
	MovsDsc
	lea	di, [di-DSC_LEN]	; Restore DI
	pop	si
	pop	ds
	mov	cl, DscBuf.dsc_hlimit
	and	cl, 0Fh
	inc	cl			; # selectors

	call	get_sel
	jz	short as_exit1

	cmp	sel_type,0		; called from AllocSelector?
	jz	as_fill 		;  done if so
	mov	al,DSC_PRESENT+DSC_DATA
	cmp	sel_type,1		; called from AllocAlias?
	jz	@F
	or	al,DSC_CODE_BIT		; called from AllocDStoCSAlias
@@:
	mov	DscBuf.dsc_access,al
as_fill:
	mov	bx, si
	or	bl, SEG_RING

	call	fill_in_selector_array

as_exit:
	or	si, SEG_RING
as_exit1:
	mov	ax,si
	smov	es, 0
cEnd
```
## Description

- **Inferred:** 56 lines of masm-win assembly. The body contains 3 call/jump instructions and references 11 registers.
- Calls: get_sel, fill_in_selector_array.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |
| `sel_type` | `WORD` | **Inferred:** declared with `parmW	sel_type`, a stack argument. |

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

**Inferred:** 6 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BL, BX, CL, CX, DI, DS, ES, SI, SS |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 405 | call | confirmed |
| [AllocAlias](/functions/win31-core-kernel/allocalias-fa837440) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 442 | call | confirmed |
| [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 512 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 405
	parmW	selector
cBegin
	cCall	inner_alloc_selector,<selector,0>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 442
	parmW	selector
cBegin
	cCall	inner_alloc_selector,<selector,1>
	; WhiteWater Resource Toolkit (shipped with Borland's Turbo
	; Pascal) depends on dx being the data selector which was true
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 512
ADCA_Already_Fixed:

	cCall	inner_alloc_selector,<data_selector,2>
if ALIASES
	or	ax,ax
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_sel](/functions/win31-core-kernel/get-sel-ae779c5c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 557 | call | confirmed |
| [get_sel](/functions/win31-core-kernel/get-sel-ae779c5c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 579 | call | confirmed |
| [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-7e5cf2ab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 594 | call | confirmed |

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-ee29a05a) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-fa837440) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) — WIN31/CORE/KERNEL/2PROTECT.ASM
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
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-7e5cf2ab) — WIN31/CORE/KERNEL/2PROTECT.ASM

There are 57 more functions in [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
