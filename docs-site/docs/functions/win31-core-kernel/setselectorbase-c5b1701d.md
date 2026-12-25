---
title: "SetSelectorBase (KERNEL) (3PROTECT.ASM)"
description: "SetSelectorBase is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2383) that stores a value. Signature, definition, callers and call sites…"
keywords:
  - "SetSelectorBase"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/setselectorbase-c5b1701d"
sidebar_label: "SetSelectorBase"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetSelectorBase is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2383) that stores a value. Signature, definition, callers and call sites\\u2026\",\"headline\":\"SetSelectorBase (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SetSelectorBase, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setselectorbase-c5b1701d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setselectorbase-c5b1701d\",\"name\":\"SetSelectorBase\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SetSelectorBase\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SetSelectorBase

SetSelectorBase is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2383) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L2383) |
| Lines | 2383-2412 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	SetSelectorBase,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	SetSelectorBase,<PUBLIC,FAR>
	parmW	selector
	parmD	selbase
cBegin
	push	bx
	push	cx
	push	dx
	mov	cx, selbase.hi
	mov	dx, selbase.lo
	mov	bx, selector
	push	ds
if ROM
	SetKernelDS
	mov	ds, gdtdsc
	UnsetKernelDS
else
	mov	ds, gdtdsc
endif
	push	bx
	and	bl, not 7
	mov	ds:[bx].dsc_lbase, dx
	mov	ds:[bx].dsc_mbase, cl
	mov	ds:[bx].dsc_hbase, ch
	pop	bx
	pop	ds
	pop	dx
	pop	cx
	pop	bx
	mov	ax,selector
cEnd
```
## Description

- **Inferred:** 30 lines of masm-win assembly. The body contains 0 call/jump instructions and references 8 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |
| `selbase` | `DWORD` | **Inferred:** declared with `parmD	selbase`, a stack argument. |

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
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BL, BX, CH, CL, CX, DS, DX |
| Push / pop | 5 / 5 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 44 | import | confirmed (ambiguous name) |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 676 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 68 | import | confirmed (ambiguous name) |
| [DefROMResHandler](/functions/win31-core-kernel/defromreshandler-afd202d4) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 784 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 44
externFP ValidateFreeSpaces
endif
externFP SetSelectorBase

externNP get_arena_pointer
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 676
	push	dx
	SetKernelDS es
	cCall	SetSelectorBase,<kr2dsc,dx,ax>	; NOTE kr2dsc has SEG_RING set

				; While we have destination
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 68

if ROM
externFP <FreeSelector,GetSelectorBase,SetSelectorBase,SetSelectorLimit>
endif
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 784
	endif

	cCall	SetSelectorBase,<selTemp,dx,ax>

	; Pure uncompressed resources can be used as is in ROM.
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-a8d9f8a0) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-9c25f130) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-2cf2eb8a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [far_alloc_data_sel16](/functions/win31-core-kernel/far-alloc-data-sel16-bbae5508) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_data_sel16](/functions/win31-core-kernel/alloc-data-sel16-496116a9) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-95f0f998) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-d0cd36d9) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [IFreeSelector](/functions/win31-core-kernel/ifreeselector-3274c704) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-d1516c06) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [aka](/functions/win31-core-kernel/aka-f39e099a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) — WIN31/CORE/KERNEL/3PROTECT.ASM

There are 54 more functions in [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
