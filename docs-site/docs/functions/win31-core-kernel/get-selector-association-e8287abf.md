---
title: "get_selector_association (KERNEL)"
description: "get_selector_association is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1755) that retrieves a value."
keywords:
  - "get_selector_association"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/get-selector-association-e8287abf"
sidebar_label: "get_selector_association"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"get_selector_association is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1755) that retrieves a value.\",\"headline\":\"get_selector_association (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"get_selector_association, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-selector-association-e8287abf\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-selector-association-e8287abf\",\"name\":\"get_selector_association\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"get_selector_association\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# get_selector_association

get_selector_association is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1755) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L1755) |
| Lines | 1755-1789 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	get_selector_association,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	get_selector_association,<PUBLIC,NEAR>
cBegin	nogen

	SetKernelDS es
	mov	ds, pGlobalHeap

	and	bl, NOT SEG_RING_MASK
	shr	bx, 2			; 2 bytes per selector: divide by 4

if ROM	;-------------------------------

	cmp	bx, SelTableLen 	; Selector in range?  Make this check
	jb	gsa_in_range		;   even if not debug kernel.
	xor	ax,ax			; No, just fail
	jmps	gsa_exit
gsa_in_range:

else ;ROM	------------------------

if KDEBUG
	cmp	bx, SelTableLen		; Selector in range?
	jb	@F
	INT3_WARN
	xor	ax, ax			; No, just fail
	jmps	gsa_exit
@@:
endif
endif ;ROM	------------------------

	add	bx, word ptr SelTableStart
	mov	ax, ds:[bx]		; Get associated value

gsa_exit:
	ret
cEnd	nogen
```
## Description

- **Inferred:** 35 lines of masm-win assembly. The body contains 0 call/jump instructions and references 5 registers.

### Parameters

This definition takes no parameters.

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, DS, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1628 | call | confirmed |
| [GetROMOwner](/functions/win31-core-kernel/getromowner-89b7a270) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2991 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1628

	mov	bx, selector
	cCall	get_selector_association
	ReSetKernelDS es
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2991
cBegin
	mov	bx,Selector
	cCall	get_selector_association
	or	ax,ax
	jz	gro_exit
```

## Calls

No call to another indexed function was detected in the body.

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
