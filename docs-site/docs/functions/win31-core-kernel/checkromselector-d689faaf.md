---
title: "CheckROMSelector (KERNEL)"
description: "CheckROMSelector is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 3359) that validates its input. Signature, definition, callers and call…"
keywords:
  - "CheckROMSelector"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/checkromselector-d689faaf"
sidebar_label: "CheckROMSelector"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CheckROMSelector is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 3359) that validates its input. Signature, definition, callers and call\\u2026\",\"headline\":\"CheckROMSelector (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CheckROMSelector, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/checkromselector-d689faaf\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/checkromselector-d689faaf\",\"name\":\"CheckROMSelector\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CheckROMSelector\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CheckROMSelector

CheckROMSelector is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 3359) that validates its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L3359) |
| Lines | 3359-3390 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if 0 |
| Parser | asm |

## Signature

```nasm
cProc	CheckROMSelector,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	CheckROMSelector,<PUBLIC,NEAR>
cBegin	nogen

	test	ds:[bx].dsc_access,DSC_CODEDATA 	; code or data dsc?
	jz	crs_exit				;   no, skip it

	test	ds:[bx].dsc_access,DSC_CODE_BIT 	; code?
	jnz	crs_exit				;   yes, skip it

	push	ax
	push	dx
	mov	dh,ds:[bx].dsc_hbase		; is descriptor base at or
	mov	dl,ds:[bx].dsc_mbase		;   above start of ROM?
	mov	ax,ds:[bx].dsc_lbase
	sub	ax,lmaHiROM.off
	sbb	dx,lmaHiROM.sel
	jc	crs_exit1

	sub	ax,cbHiROM.off			; make sure it's not above
	sbb	dx,cbHiROM.sel			;   the end of the ROM
	jnc	crs_exit1

	and	ds:[bx].dsc_access,NOT DSC_RW_BIT	; make it read only

crs_exit1:
	pop	dx
	pop	ax

crs_exit:
	ret

cEnd	nogen
```
## Description

- **Inferred:** 32 lines of masm-win assembly. The body contains 0 call/jump instructions and references 6 registers.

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
| Registers referenced | AX, BX, DH, DL, DS, DX |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-6e0989f5) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 650 | call | confirmed |
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1023 | call | confirmed |
| [set_sel_limit](/functions/win31-core-kernel/set-sel-limit-86e99525) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1309 | call | confirmed |
| [get_rover_2](/functions/win31-core-kernel/get-rover-2-96a4508b) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1990 | call | confirmed |
| [get_blotto](/functions/win31-core-kernel/get-blotto-63d1302a) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2059 | call | confirmed |
| [get_temp_sel](/functions/win31-core-kernel/get-temp-sel-6d9d17a4) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2133 | call | confirmed |
| [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-3311907a) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2200 | call | confirmed |
| [DPMIProc](/functions/win31-core-kernel/dpmiproc-c9c1521f) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 3284 | call | confirmed |
| [DPMIProc](/functions/win31-core-kernel/dpmiproc-c9c1521f) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 3319 | call | confirmed |
| [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-2cf2eb8a) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 571 | call | confirmed |
| [SegReloc](/functions/win31-core-kernel/segreloc-238b6df8) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 166 | call | confirmed |
| [SegReloc](/functions/win31-core-kernel/segreloc-238b6df8) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 588 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 650
	mov	word ptr ds:[bx].dsc_access, cx
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	lea	bx, [bx+DSC_LEN]
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1023
	mov	ds:[bx][6], ax
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1309
	mov	ds:[bx][6], ax
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1990
	mov	ds:[bx][6], ax
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2059
	mov	ds:[bx][6], ax
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2133
	mov	ds:[bx][6], ax
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2200
	mov	ds:[bx][6], ax
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 3284
	mov	ds:[bx][6], ax
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 3319
	mov	word ptr ds:[bx].dsc_access, cx
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 571
	mov	word ptr ds:[bx].dsc_access, cx
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	lea	bx, [bx+DSC_LEN]
```

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 166
	mov	word ptr ds:[bx].dsc_access, ax
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	ds
```

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 588
	mov	word ptr ds:[bx].dsc_access, cx
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	ds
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
