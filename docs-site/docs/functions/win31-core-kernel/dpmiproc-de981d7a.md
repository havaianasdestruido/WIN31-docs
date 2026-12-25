---
title: "DPMIProc (KERNEL) (3PROTECT.ASM)"
description: "DPMIProc Called NEAR by the DPMICALL macro this is better than intercepting int 31h By sheer fluke, all…, in WIN31/CORE/KERNEL/3PROTECT.ASM line 3082."
keywords:
  - "DPMIProc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/dpmiproc-de981d7a"
sidebar_label: "DPMIProc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DPMIProc Called NEAR by the DPMICALL macro this is better than intercepting int 31h By sheer fluke, all\\u2026, in WIN31/CORE/KERNEL/3PROTECT.ASM line 3082.\",\"headline\":\"DPMIProc (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DPMIProc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/dpmiproc-de981d7a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/dpmiproc-de981d7a\",\"name\":\"DPMIProc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DPMIProc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DPMIProc

DPMIProc Called NEAR by the DPMICALL macro this is better than intercepting int 31h By sheer fluke, all intercepts return with Carry clear ie no error.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L3082) |
| Lines | 3082-3174 |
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
	push	ds
if ROM
	SetKernelDS
endif
	mov	ds, gdtdsc
if ROM
	UnSetKernelDS
endif
	cmp	al, 0Bh
	jne	short @F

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
	jne	short @F

	push	bx			; Set Descriptor
	push	eax
	and	bl, not 7
	mov	eax, es:[di]
	mov	ds:[bx], eax
	mov	eax, es:[di][4]
	mov	ds:[bx][4], eax
	pop	eax
	pop	bx
	pop	ds
	ret

@@:
	cmp	al, 07h		; Set Segment Base Address
	jne	short @F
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
	jne	short @F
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
	jne	short @F
	push	bx
	and	bl, not 7
	mov	word ptr ds:[bx].dsc_access, cx
	pop	bx
	pop	ds
	ret

if ROM
@@:
	cmp	al, 01h 		; Free Descriptor
	jne	short @F		; don't free prealloced ROM
	push	ds			; selectors...
	SetKernelDS
	cmp	bx, sel1stAvail
	pop	ds
	UnsetKernelDS
	jae	short @F
	pop	ds
	ret
endif
@@:
	pop	ds
	jmp	CallServer
cEnd nogen
```
## Description

- Source comment: DPMIProc Called NEAR by the DPMICALL macro this is better than intercepting int 31h By sheer fluke, all intercepts return with Carry clear ie no error.
- **Inferred:** 93 lines of masm-win assembly. The body contains 0 call/jump instructions and references 13 registers.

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
| Registers referenced | AH, AL, BL, BX, CH, CL, CX, DI, DS, DX, EAX, ES, SI |
| Push / pop | 8 / 14 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 44 | import | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 44

externNP GetAccessWord
externNP DPMIProc

DPMICALL	MACRO	callno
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
