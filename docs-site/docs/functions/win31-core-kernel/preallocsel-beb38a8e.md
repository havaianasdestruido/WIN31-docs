---
title: "PreallocSel (KERNEL)"
description: "PreallocSel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 894) that performs a specific step of the subsystem it belongs to."
keywords:
  - "PreallocSel"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/preallocsel-beb38a8e"
sidebar_label: "PreallocSel"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"PreallocSel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 894) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"PreallocSel (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"PreallocSel, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/preallocsel-beb38a8e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/preallocsel-beb38a8e\",\"name\":\"PreallocSel\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"PreallocSel\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# PreallocSel

PreallocSel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 894) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L894) |
| Lines | 894-910 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	PreallocSel,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	PreallocSel,<PUBLIC,NEAR>
cBegin nogen
	push	ds
	push	cx
	push	si
	mov	cx, 1
	call	get_sel
	call	SetKernelDSProc
	ReSetKernelDS
	mov	temp_sel, si
	or	si, si			; Set flags for caller
	pop	si
	pop	cx
	pop	ds
	UnSetKernelDS
	ret
cEnd nogen
```
## Description

- **Inferred:** 17 lines of masm-win assembly. The body contains 2 call/jump instructions and references 3 registers.
- Calls: get_sel, SetKernelDSProc.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | CX, DS, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 40 | import | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 224 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 346 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 56 | import | confirmed |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 279 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 57 | import | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 591 | call | confirmed |
| [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 818 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 40
externNP cmp_sel_address
externNP alloc_data_sel_above
externNP PreallocSel

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 224
	jz	short no_slide

	call	PreallocSel
	jz	no_slide
	push	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 346
	sub	cx,dx			; (found size - requested size)
	jcxz	no_sel_wanted
	call	PreallocSel		; Make sure we can splice
	jz	gs_failure		;  no selector
no_sel_wanted:
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 56
externNP alloc_data_sel_below
externNP free_sel
externNP PreallocSel
externNP AssociateSelector
externNP mark_sel_NP
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 279
no_hack:
	pop	es
	call	PreallocSel
	jz	gchmaxfree
	push	dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 57
externNP get_blotto
;externNP get_sel
externNP PreallocSel
externNP AssociateSelector
externNP GetAccessWord
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 591
	mov	ax,dx			; AX = allocation flags
	mov	bx,si			; BX = size of new block
	call	PreAllocSel		; for gmovebusy later
	jz	racantmove
	mov	cx,bx			; CX = owner (use size for now)
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 818
; Because it belongs with the 'gsplice'.

	call	PreallocSel		; Must be able to get selector
	jz	rashrunk
					; Yes, ES:DI = cur block, SI=new block
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_sel](/functions/win31-core-kernel/get-sel-ae779c5c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 900 | call | confirmed |
| [SetKernelDSProc](/functions/win31-core-kernel/setkerneldsproc-f1e75f25) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 901 | call | confirmed |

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
- [far_alloc_data_sel](/functions/win31-core-kernel/far-alloc-data-sel-3ba9010e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-7e5cf2ab) — WIN31/CORE/KERNEL/2PROTECT.ASM

There are 57 more functions in [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
