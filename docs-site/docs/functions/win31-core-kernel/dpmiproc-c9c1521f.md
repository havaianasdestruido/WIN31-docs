---
title: "DPMIProc (KERNEL)"
description: "DPMIProc Called NEAR by the DPMICALL macro this is better than intercepting int 31h By sheer fluke, all intercepts return with Carry clear ie no error."
keywords:
  - "DPMIProc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/dpmiproc-c9c1521f"
sidebar_label: "DPMIProc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DPMIProc Called NEAR by the DPMICALL macro this is better than intercepting int 31h By sheer fluke, all intercepts return with Carry clear ie no error.\",\"headline\":\"DPMIProc (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DPMIProc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/dpmiproc-c9c1521f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/dpmiproc-c9c1521f\",\"name\":\"DPMIProc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DPMIProc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DPMIProc

DPMIProc Called NEAR by the DPMICALL macro this is better than intercepting int 31h By sheer fluke, all intercepts return with Carry clear ie no error.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L3234) |
| Lines | 3234-3327 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	DPMIProc,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	DPMIProc,<PUBLIC,NEAR>
cBegin nogen
	or	ah, ah
	jz	@F
CallServer:
	int	31h			; Nope, call DPMI server
	ret
@@:
if ROM
	cmp	al, 01h 		; Free selector?
	jne	@f
	push	ds
	SetKernelDS
	cmp	bx,sel1stAvail		; Yes, don't free selectors in
	pop	ds			;   the preallocated ROM range
	UnSetKernelDS
	jae	CallServer
	ret
@@:
endif ;ROM

	push	ds
	mov	ds, gdtdsc

	cmp	al, 0Bh
	jne	@F

	push	si			; Get Descriptor - used very often!
	mov	si, bx
	and	si, not 7
	MovsDsc
	lea	di, [di-DSC_LEN]	; Restore DI
	pop	si
	pop	ds
	ret
@@:
	cmp	al, 0Ch
	jne	@F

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
	ret

@@:
	cmp	al, 07h		; Set Segment Base Address
	jne	@F
	push	bx
	and	bl, not 7
	mov	ds:[bx].dsc_lbase, dx
	mov	ds:[bx].dsc_mbase, cl
	mov	ds:[bx].dsc_hbase, ch
	pop	bx
	pop	ds
	ret
@@:
	cmp	al, 06h			; Get Segment Base Address
	jne	@F
	push	bx
	and	bl, not 7
	mov	dx, ds:[bx].dsc_lbase
	mov	cl, ds:[bx].dsc_mbase
	mov	ch, ds:[bx].dsc_hbase
	pop	bx
	pop	ds
	ret
@@:
	cmp	al, 09h			; Set Descriptor Access Rights
	jne	@F
	push	bx
	and	bl, not 7
	mov	word ptr ds:[bx].dsc_access, cx
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	bx
	pop	ds
	ret
@@:
	pop	ds
	jmp	CallServer
cEnd nogen
```
## Description

- Source comment: DPMIProc Called NEAR by the DPMICALL macro this is better than intercepting int 31h By sheer fluke, all intercepts return with Carry clear ie no error.
- **Inferred:** 94 lines of masm-win assembly. The body contains 2 call/jump instructions and references 13 registers.
- Calls: CheckROMSelector.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 9 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 9 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BL, BX, CH, CL, CX, DI, DS, DX, ES, SI |
| Push / pop | 7 / 12 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [CheckROMSelector](/functions/win31-core-kernel/checkromselector-d689faaf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 3284 | call | confirmed |
| [CheckROMSelector](/functions/win31-core-kernel/checkromselector-d689faaf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 3319 | call | confirmed |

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
