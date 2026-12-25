---
title: "ChangeROMHandle (KERNEL)"
description: "ChangeROMHandle is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 2731) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ChangeROMHandle"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/changeromhandle-78f8970e"
sidebar_label: "ChangeROMHandle"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ChangeROMHandle is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 2731) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ChangeROMHandle (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ChangeROMHandle, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/changeromhandle-78f8970e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/changeromhandle-78f8970e\",\"name\":\"ChangeROMHandle\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ChangeROMHandle\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ChangeROMHandle

ChangeROMHandle is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 2731) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L2731) |
| Lines | 2731-2774 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if ROM |
| Parser | asm |

## Signature

```nasm
cProc ChangeROMHandle,<PUBLIC,FAR>,<bx,si,di,ds,es>
```
## Full definition

```nasm
cProc ChangeROMHandle,<PUBLIC,FAR>,<bx,si,di,ds,es>
	parmW	hOld
	parmW	hNew
	localV	DscBuf,DSC_LEN
cBegin
	mov	bx,hOld 		; Get arena pointer for old handle
	cCall	get_arena_pointer,<bx>
	or	ax,ax
if KDEBUG
	jnz	@f
	INT3_WARN
	jmps	ch_ret
@@:
else
	jz	ch_ret
endif
	push	ax
	mov	si, bx
	and	bx, SEG_RING_MASK	; Ring bits
	or	bx, hNew		; New handle
	smov	es, ss
	lea	di, DscBuf
	xchg	bx ,si
	DPMICALL 000Bh			; Get old descriptor
	xchg	bx, si
	DPMICALL 000Ch			; Set new descriptor
	pop	es			; es -> arena (or owner)

	SetKernelDS
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector,<si,0>	; Old sel has not association

	test	DscBuf.dsc_access,DSC_PRESENT	; Change handle in arena
	jz	crh_np				;   if selector is present
	mov	es:[ga_handle], bx
crh_np:
	cCall	AssociateSelector,<bx,es>	; New sel associated with this
						;   arena or owner
	cCall	FreeSelArray,<hOld>		; Free old selector

	mov	ax,bx
ch_ret:
cEnd
```
## Description

- **Inferred:** 44 lines of masm-win assembly. The body contains 4 call/jump instructions and references 7 registers.
- Calls: get_arena_pointer, AssociateSelector, FreeSelArray.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hOld` | `WORD` | **Inferred:** declared with `parmW	hOld`, a stack argument. |
| `hNew` | `WORD` | **Inferred:** declared with `parmW	hNew`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 4 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, DI, DS, ES, SI, SS |
| Push / pop | 1 / 1 |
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
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2737 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2762 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2768 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-21c9733c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2770 | call | confirmed |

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
