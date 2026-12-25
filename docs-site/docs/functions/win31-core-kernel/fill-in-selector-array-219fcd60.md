---
title: "fill_in_selector_array (KERNEL) (3PROTECT.ASM)"
description: "fill_in_selector_array is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1417) that draws or renders output."
keywords:
  - "fill_in_selector_array"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/fill-in-selector-array-219fcd60"
sidebar_label: "fill_in_selector_array"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"fill_in_selector_array is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1417) that draws or renders output.\",\"headline\":\"fill_in_selector_array (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"fill_in_selector_array, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/fill-in-selector-array-219fcd60\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/fill-in-selector-array-219fcd60\",\"name\":\"fill_in_selector_array\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"fill_in_selector_array\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# fill_in_selector_array

fill_in_selector_array is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1417) that draws or renders output.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L1417) |
| Lines | 1417-1442 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	fill_in_selector_array,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	fill_in_selector_array,<PUBLIC,NEAR>
cBegin	nogen

	mov	dh, es:[di].dsc_hlimit		; For granularity
next_sel:
	DPMICALL 000Ch				; Set this descriptor
	lea	bx, [bx+DSC_LEN]		; On to next selector
	add	es:[di].dsc_mbase, 1		; Add 64kb to address
	adc	es:[di].dsc_hbase, 0

	test	dh, DSC_GRANULARITY		; Page granular?
	jz	short byte_granular

	sub	es:[di].dsc_limit, 16		; 64K is 16 4K pages
	sbb	es:[di].dsc_hlimit, 0		; Carry into hlimit
	loop	next_sel

	ret

byte_granular:
	dec	es:[di].dsc_hlimit		; subtract 64kb from limit
	loop	next_sel

	ret

cEnd	nogen
```
## Description

- **Inferred:** 26 lines of masm-win assembly. The body contains 0 call/jump instructions and references 4 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 2 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | BX, DH, DI, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [AllocSelector](/functions/win31-core-kernel/allocselector-9c25f130) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 502 | call | confirmed |
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-d0cd36d9) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 930 | call | confirmed |
| [set_sel_limit](/functions/win31-core-kernel/set-sel-limit-1d64b532) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1693 | call | confirmed |
| [mark_sel_PRESENT](/functions/win31-core-kernel/mark-sel-present-620e25d2) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1902 | call | confirmed |
| [LongPtrAdd](/functions/win31-core-kernel/longptradd-bbf96263) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 2345 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 502
	or	bl, SEG_RING

	call	fill_in_selector_array	; and set new array to match

as_exit:
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 930
	mov	DscBuf.dsc_hbase, ah

	call	fill_in_selector_array

as_done:
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1693
	mov	bx, Selector

	call	fill_in_selector_array
	jmps	ssl_done
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1902
	movzx	cx, ds:[esi].pga_selcount

	call	fill_in_selector_array
	mov	si, selector			; return old selector in SI
return_new_handle:
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 2345
	mov	DscBuf.dsc_hbase, dh

	call	fill_in_selector_array

	mov	dx,word ptr long_ptr[2]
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
