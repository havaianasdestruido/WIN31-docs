---
title: "get_rover_2 (KERNEL)"
description: "get_rover_2 is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1952) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "get_rover_2"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/get-rover-2-96a4508b"
sidebar_label: "get_rover_2"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"get_rover_2 is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1952) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"get_rover_2 (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"get_rover_2, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-rover-2-96a4508b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-rover-2-96a4508b\",\"name\":\"get_rover_2\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"get_rover_2\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# get_rover_2

get_rover_2 is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1952) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L1952) |
| Lines | 1952-1995 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	get_rover_2,<PUBLIC,NEAR>,<ax,bx,di>
```
## Full definition

```nasm
cProc	get_rover_2,<PUBLIC,NEAR>,<ax,bx,di>
	localV	DscBuf,DSC_LEN
cBegin
	mov	bx, es
	lea	di, DscBuf
	smov	es, ss

	push	ds			; Get Descriptor
	mov	ds, gdtdsc
	push	si
	mov	si, bx
	and	si, not 7
	MovsDsc
	lea	di, [di-DSC_LEN]	; Restore DI
	pop	si
	pop	ds

	SetKernelDS es
	mov	bx, kr2dsc		; Will set kr2 to point there
	or	bl, SEG_RING
	mov	word ptr DscBuf.dsc_access, DSC_PRESENT+DSC_DATA
	mov	DscBuf.dsc_limit, 0FFFFh
	smov	es, ss
	UnSetKernelDS es

	push	ds
	mov	ds, gdtdsc
	push	bx			; Set Descriptor
	and	bl, not 7
	mov	ax, es:[di]		; This looks slow but it isn't...
	mov	ds:[bx], ax
	mov	ax, es:[di][2]
	mov	ds:[bx][2], ax
	mov	ax, es:[di][4]
	mov	ds:[bx][4], ax
	mov	ax, es:[di][6]
	mov	ds:[bx][6], ax
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	bx
	pop	ds
	mov	es, bx
cEnd
```
## Description

- **Inferred:** 44 lines of masm-win assembly. The body contains 1 call/jump instructions and references 8 registers.
- Calls: CheckROMSelector.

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
| Registers referenced | AX, BL, BX, DI, DS, ES, SI, SS |
| Push / pop | 4 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 50 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 49 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 56 | import | confirmed (ambiguous name) |
| [Shrink](/functions/win31-core-kernel/shrink-ddd60417) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 150 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 82 | import | confirmed (ambiguous name) |
| [SegLoad](/functions/win31-core-kernel/segload-918fd39e) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 793 | call | confirmed (ambiguous name) |
| [SegLoad](/functions/win31-core-kernel/segload-918fd39e) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 824 | call | confirmed (ambiguous name) |
| [SegLoad](/functions/win31-core-kernel/segload-918fd39e) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 945 | call | confirmed (ambiguous name) |
| [SegLoad](/functions/win31-core-kernel/segload-918fd39e) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 967 | call | confirmed (ambiguous name) |
| [PatchCodeHandle](/functions/win31-core-kernel/patchcodehandle-9b493458) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1267 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 50
externNP set_physical_address
externNP set_sel_limit
externNP get_rover_2
externNP cmp_sel_address
externNP get_temp_sel
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 49
externNP alloc_data_sel
externNP get_arena_pointer
externNP get_rover_2
externNP AssociateSelector
```

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 56
externNP get_physical_address
externNP set_physical_address
externNP get_rover_2

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 150
	adc	dx,cx
	push	es
	call	get_rover_2
	smov	ds,es
	assumes	ds, nothing
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 82
externNP get_selector_length16

externNP get_rover_2
externNP DiscardTheWorld
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 793
	xor	di, di
	mov	es, pseg		; start at pseg:0000
	call	get_rover_2
	rep	stosw
	adc	cx, cx
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 824
	mov	ds,bx
	mov	es,pseg			; Writing to pseg
	call	get_rover_2
	xor	si,si
	xor	di,di
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 945
	xor	si,si
	mov	es,pseg
	call	get_rover_2

	cCall	LZDecode,<es,bx,si,si>
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 967
	jz	sa_after_read		; No, continue
	mov	es,psegdest		; Yes, set it to zero
	call	get_rover_2
	mov	cx,ax
	xor	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1267
sa6a:					; DI:0 points to data segment (or 0)
	mov	es,pseg			; ES:0 points to code segment
	call	get_rover_2
	mov	ds,hexe 		; DS:SI points to entry table
	assumes ds,nothing
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [CheckROMSelector](/functions/win31-core-kernel/checkromselector-d689faaf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1990 | call | confirmed |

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
