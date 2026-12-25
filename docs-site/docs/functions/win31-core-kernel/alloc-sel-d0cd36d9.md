---
title: "alloc_sel (KERNEL) (3PROTECT.ASM)"
description: "alloc_sel is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 866) that creates or allocates an object. Signature, definition, callers and call…"
keywords:
  - "alloc_sel"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/alloc-sel-d0cd36d9"
sidebar_label: "alloc_sel"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"alloc_sel is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 866) that creates or allocates an object. Signature, definition, callers and call\\u2026\",\"headline\":\"alloc_sel (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"alloc_sel, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/alloc-sel-d0cd36d9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/alloc-sel-d0cd36d9\",\"name\":\"alloc_sel\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"alloc_sel\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# alloc_sel

alloc_sel is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 866) that creates or allocates an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L866) |
| Lines | 866-937 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	alloc_sel,<PUBLIC,NEAR>,<bx,dx,si,di,ds,es>
```
## Full definition

```nasm
cProc	alloc_sel,<PUBLIC,NEAR>,<bx,dx,si,di,ds,es>
	parmD	Address
	parmD	Limit
	localV	DscBuf,DSC_LEN
cBegin
	push	ecx
	mov	cx, 1
	test	al, DSC_PRESENT
	jz	short as_oneonly

	mov	ecx, Limit		; Calculate how many selectors required
	cmp	ecx, 100000h		; More than 1Mb?
	jb	short as_byte

	add	ecx, 0FFFh		; Round to 4K pages
	and	cx, not 0FFFh
	mov	Limit, ecx
	shr	Limit, 12		; # 4K pages
	or	ah, DSC_GRANULARITY	; 4K granularity!
as_byte:
	dec	Limit			; Came in as length, now limit
	add	ecx, 0FFFFh
	shr	ecx, 16			; # selectors in array

as_oneonly:
	call	get_sel
	jz	short a_s_exit		; No selectors left


	mov	bx, si			; Selector in bx for DPMI
	or	bl, SEL_LDT
	lea	di, DscBuf
	smov	es, ss			; es:di points to descriptor buffer
	test	al, DSC_PRESENT
	jnz	short set_everything

	push	ax

if ROM
	SetKernelDS
	mov	ds, gdtdsc
	assumes ds,nothing
else
	mov	ds, gdtdsc
endif
	and	bl, not 7
	pop	word ptr [bx].dsc_access
	mov	ax, word ptr Limit
	mov	[bx].dsc_limit, ax
	mov	[bx].dsc_hbase, cl    ; Number of selectors here
	jmps	as_done

set_everything:
	and	ah, not 0Fh		; Zero limit 19:16
	or	ah, byte ptr Limit+2	; Fill in limit 19:16
	mov	word ptr DscBuf.dsc_access, ax
	mov	ax, Limit.lo
	mov	DscBuf.dsc_limit, ax
	mov	ax, Address.lo
	mov	DscBuf.dsc_lbase, ax
	mov	ax, Address.hi
	mov	DscBuf.dsc_mbase, al
	mov	DscBuf.dsc_hbase, ah

	call	fill_in_selector_array

as_done:
	or	si, SEG_RING
a_s_exit:
	mov	ax, si
	pop	ecx
cEnd
```
## Description

- **Inferred:** 72 lines of masm-win assembly. The body contains 2 call/jump instructions and references 14 registers.
- Calls: get_sel, fill_in_selector_array.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `Address` | `DWORD` | **Inferred:** declared with `parmD	Address`, a stack argument. |
| `Limit` | `DWORD` | **Inferred:** declared with `parmD	Limit`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 5 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 5 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BL, BX, CL, CX, DI, DS, DX, ECX, ES, SI, SS |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [mark_sel_PRESENT](/functions/win31-core-kernel/mark-sel-present-620e25d2) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1879 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1879
	mov	ebx, ds:[esi].pga_address	; Get base address
	mov	ecx, ds:[esi].pga_size
	cCall	alloc_sel,<ebx,ecx>		; Access bits in ax
	mov	si, ax
	or	ax, ax			; did we get a set?
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 891 | call | confirmed |
| [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 930 | call | confirmed |

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-a8d9f8a0) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-9c25f130) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-2cf2eb8a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [far_alloc_data_sel16](/functions/win31-core-kernel/far-alloc-data-sel16-bbae5508) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_data_sel16](/functions/win31-core-kernel/alloc-data-sel16-496116a9) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-95f0f998) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [IFreeSelector](/functions/win31-core-kernel/ifreeselector-3274c704) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-d1516c06) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [aka](/functions/win31-core-kernel/aka-f39e099a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) — WIN31/CORE/KERNEL/3PROTECT.ASM

There are 54 more functions in [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
