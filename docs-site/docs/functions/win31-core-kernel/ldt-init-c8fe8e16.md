---
title: "LDT_Init (KERNEL) (3PROTECT.ASM)"
description: "LDT_Init is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 361) that performs a specific step of the subsystem it belongs to."
keywords:
  - "LDT_Init"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/ldt-init-c8fe8e16"
sidebar_label: "LDT_Init"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LDT_Init is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 361) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"LDT_Init (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LDT_Init, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ldt-init-c8fe8e16\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ldt-init-c8fe8e16\",\"name\":\"LDT_Init\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LDT_Init\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LDT_Init

LDT_Init is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 361) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L361) |
| Lines | 361-427 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	LDT_Init,<PUBLIC,NEAR>,<ax,bx,cx,di,es>
```
## Full definition

```nasm
cProc	LDT_Init,<PUBLIC,NEAR>,<ax,bx,cx,di,es>
cBegin
	ReSetKernelDS

	cmp	gdtdsc, 0
	jz	short SlowAllocation
;
; Scan LDT for free selectors and
; put on a linked list
;
	mov	es, gdtdsc
	mov	cx, 1
	xor	ax, ax
	int	31h				; Get selector from win386
	and	al, NOT SEG_RING_MASK
	mov	FirstFreeSel, ax		; Set up header
	mov	si, ax
	mov	word ptr es:[si], -1
	mov	word ptr es:[si].dsc_access, MY_SEL	; MINE!

	mov	cx, es
	lsl	ecx, ecx			; limit of LDT
	xor	eax, eax

steal_sels:
	mov	di, si				; prev selector in list
not_this_one:
	add	si, DSC_LEN			; use add for flags
	jz	short end_ldt
	cmp	si, cx
	ja	short end_ldt

	cmp	dword ptr es:[si], eax
	jne	not_this_one
	cmp	dword ptr es:[si][4], eax
	jne	not_this_one

	mov	word ptr es:[di], si	; Link into list
	mov	word ptr es:[si].dsc_access, MY_SEL	; MINE!
	inc	CountFreeSel
	jmps	steal_sels

end_ldt:
	mov	word ptr es:[di], -1
SlowAllocation:

	push	es			; Get random selectors
	smov	es, ds
	ReSetKernelDS es
	UnSetKernelDS
				; Could get 3 selectors at once here,
				; but get_sel is more efficient for just 1
	mov	cx, 1		; Argument to get_sel
	call	get_sel
	or	si, SEG_RING
	mov	kr1dsc, si
	call	get_sel
	mov	kr2dsc, si
	call	get_sel
	mov	blotdsc, si
	call	get_sel
	or	si, SEG_RING
	mov	DemandLoadSel, si	; for demand loading segments
	smov	ds, es
	pop	es
	UnSetKernelDS es
cEnd
```
## Description

- **Inferred:** 67 lines of masm-win assembly. The body contains 4 call/jump instructions and references 10 registers.
- Calls: get_sel.

### Parameters

This definition takes no parameters.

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
| Registers referenced | AL, AX, BX, CX, DI, DS, EAX, ECX, ES, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 251 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 437 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 251
externNP SegmentNotPresentFault

externNP LDT_Init
externNP alloc_data_sel
externNP get_physical_address
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 437

	mov	BaseDsc,si
	call	LDT_Init
	BootTrace	'd'
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 414 | call | confirmed |
| [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 417 | call | confirmed |
| [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 419 | call | confirmed |
| [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 421 | call | confirmed |

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-a8d9f8a0) — WIN31/CORE/KERNEL/3PROTECT.ASM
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
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) — WIN31/CORE/KERNEL/3PROTECT.ASM

There are 54 more functions in [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
