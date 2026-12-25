---
title: "set_sel_limit (KERNEL) (3PROTECT.ASM)"
description: "set_sel_limit is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1633) that stores a value. Signature, definition, callers and call sites for…"
keywords:
  - "set_sel_limit"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/set-sel-limit-1d64b532"
sidebar_label: "set_sel_limit"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"set_sel_limit is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1633) that stores a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"set_sel_limit (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"set_sel_limit, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/set-sel-limit-1d64b532\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/set-sel-limit-1d64b532\",\"name\":\"set_sel_limit\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"set_sel_limit\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# set_sel_limit

set_sel_limit is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1633) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L1633) |
| Lines | 1633-1707 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	set_sel_limit,<PUBLIC,NEAR>,<ax,dx,si,di,es,ds>
```
## Full definition

```nasm
cProc	set_sel_limit,<PUBLIC,NEAR>,<ax,dx,si,di,es,ds>
	parmW	selector
	localV	DscBuf,DSC_LEN
cBegin
	push	ebx
	push	ecx

	push	bx			; Get existing descriptor
	smov	es, ss
	lea	di, DscBuf
	mov	bx, selector

	push	ds			; Get Descriptor
if ROM
	SetKernelDS
	mov	ds, gdtdsc
	assumes ds,nothing
else
	mov	ds, gdtdsc
endif
	push	si
	mov	si, bx
	and	si, not 7
	MovsDsc
	lea	di, [di-DSC_LEN]	; Restore DI
	pop	si
	pop	ds
	pop	bx
	mov	dx, word ptr [DscBuf.dsc_access]
	and	dh, 0F0h			; Zap hlimit bits
	test	dl, DSC_PRESENT
	jz	short ssl_set_limit1		; Not present, just one to set

	and	dh, NOT DSC_GRANULARITY		; Byte granularity
	shl	ecx, 16
	mov	cx, bx				; DWORD length
	mov	ebx, ecx
	cmp	ecx, 100000h			; More than 1Mb?
	jb	short ssl_byte

	add	ecx, 0FFFh			; Round to 4k pages
	and	cx, not 0FFFh
	mov	ebx, ecx
	shr	ebx, 12				; # 4k pages
	or	dh, DSC_GRANULARITY		; Set 4k granularity
ssl_byte:
	add	ecx, 0FFFFh
	shr	ecx, 16				; # selectors in array
	cmp	cx, 1
	je	short ssl_set_limit1

	dec	ebx				; length to limit
	mov	ax, bx				; low 16 bits of limit
	shr	ebx, 16
	or	dh, bl				; Bits 19:16 of limit

	mov	word ptr DscBuf.dsc_access, dx
	mov	DscBuf.dsc_limit, ax
	mov	bx, Selector

	call	fill_in_selector_array
	jmps	ssl_done

ssl_set_limit1:					; Fast out for one only
	dec	bx				; Came in as length
	mov	DscBuf.dsc_limit, bx		; and limit
	mov	word ptr DscBuf.dsc_access, dx	; Access, Discard and hlimit
	mov	bx, Selector
	DPMICALL 000Ch

ssl_done:
	smov	ss,ss				; It may be SS we're changing
	pop	ecx
	pop	ebx
cEnd
```
## Description

- **Inferred:** 75 lines of masm-win assembly. The body contains 1 call/jump instructions and references 14 registers.
- Calls: fill_in_selector_array.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |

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
| Registers referenced | AX, BL, BX, CX, DH, DI, DL, DS, DX, EBX, ECX, ES, SI, SS |
| Push / pop | 5 / 5 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [set_selector_limit32](/functions/win31-core-kernel/set-selector-limit32-1799c331) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1734 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1734
	mov	cx, sel_len.hi
	mov	bx, sel_len.lo
	cCall	set_sel_limit,<selector>
cEnd
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1693 | call | confirmed |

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
