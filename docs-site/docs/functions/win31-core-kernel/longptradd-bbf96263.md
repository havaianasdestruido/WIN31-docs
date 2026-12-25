---
title: "LongPtrAdd (KERNEL) (3PROTECT.ASM)"
description: "LongPtrAdd is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2307) that performs a specific step of the subsystem it belongs to."
keywords:
  - "LongPtrAdd"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/longptradd-bbf96263"
sidebar_label: "LongPtrAdd"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LongPtrAdd is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2307) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"LongPtrAdd (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LongPtrAdd, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/longptradd-bbf96263\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/longptradd-bbf96263\",\"name\":\"LongPtrAdd\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LongPtrAdd\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LongPtrAdd

LongPtrAdd is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2307) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L2307) |
| Lines | 2307-2357 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	LongPtrAdd,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	LongPtrAdd,<PUBLIC,FAR>,<si,di>
	parmD	long_ptr
	parmD	delta
	localV	DscBuf,DSC_LEN
cBegin


	mov	bx,word ptr long_ptr[2]
	lea	di, DscBuf
	smov	es, ss
	DPMICALL 000Bh			; Pick up old descriptor
	mov	ax,word ptr long_ptr[0] ; get the pointer into SI:AX
	and	ax,0FFF0h

	mov	si, DscBuf.dsc_lbase	; DX:SI gets old base
	mov	dl, DscBuf.dsc_mbase
	mov	dh, DscBuf.dsc_hbase

	add	si, ax			; Add in old pointer offset
	adc	dx, 0

	mov	cx, word ptr delta[2]	; add the segment and MSW
	test	cx, 0FF00h		; bigger than 16Meg?
	jnz	short lpa_too_big

	add	si, word ptr delta[0]	; add the offset and LSW
	adc	dx, cx

	mov	cx, 1			; Calculate # selectors now in array
	lsl	ecx, dword ptr long_ptr[2]
	jnz	short trash
	Limit_to_Selectors	ecx
trash:

	mov	DscBuf.dsc_lbase, si	; Put new base back in descriptor
	mov	DscBuf.dsc_mbase, dl
	mov	DscBuf.dsc_hbase, dh

	call	fill_in_selector_array

	mov	dx,word ptr long_ptr[2]
	mov	ax,word ptr long_ptr[0]
	and	ax, 0Fh
	jnc	short lpa_exit

lpa_too_big:
	xor	ax,ax
	xor	dx,dx
lpa_exit:
	smov	es,0
cEnd
```
## Description

- **Inferred:** 51 lines of masm-win assembly. The body contains 1 call/jump instructions and references 11 registers.
- Calls: fill_in_selector_array.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `long_ptr` | `DWORD` | **Inferred:** declared with `parmD	long_ptr`, a stack argument. |
| `delta` | `DWORD` | **Inferred:** declared with `parmD	delta`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 3 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 3 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, CX, DH, DI, DL, DX, ECX, ES, SI, SS |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 89 | import | confirmed (ambiguous name) |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1729 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 28 | import | confirmed (ambiguous name) |
| [PreloadResources](/functions/win31-core-kernel/preloadresources-49b32d66) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 1665 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 47 | import | confirmed (ambiguous name) |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 503 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 89
externFP AllocSelector
externFP FreeSelector
externFP LongPtrAdd

if ROM
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1729
	push	ax
	push	es
	cCall	LongPtrAdd,<ax,cx,dx,bx>	; (cx is 0)
	pop	es
	dec	cx
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 28
externFP AllocSelector
externFP FreeSelector
externFP LongPtrAdd
if KDEBUG
externFP OutputDebugString
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 1665
	push	ax
	push	es
	cCall	LongPtrAdd,<ax,cx,dx,bx>	; (cx is 0)
	pop	es
	dec	cx
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 47
externFP GlobalDOSFree
externFP AllocSelector
externFP LongPtrAdd
externFP MyFarDebugCall
if PMODE32
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 503
ats_gotsel:
	xor	dx, dx
	cCall	LongPtrAdd,<ax,dx,dx,si>
	mov	si, dx			; SI = selector of new PDB
	pop	es
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2345 | call | confirmed |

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
