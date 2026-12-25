---
title: "GrowSelArray (KERNEL) (3PROTECT.ASM)"
description: "GrowSelArray is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1112) that performs a specific step of the subsystem it belongs to."
keywords:
  - "GrowSelArray"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/growselarray-15c66fef"
sidebar_label: "GrowSelArray"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GrowSelArray is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1112) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"GrowSelArray (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GrowSelArray, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/growselarray-15c66fef\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/growselarray-15c66fef\",\"name\":\"GrowSelArray\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GrowSelArray\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GrowSelArray

GrowSelArray is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1112) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L1112) |
| Lines | 1112-1195 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GrowSelArray,<PUBLIC,NEAR>,<bx,di>
```
## Full definition

```nasm
cProc	GrowSelArray,<PUBLIC,NEAR>,<bx,di>
	localV	DscBuf,DSC_LEN
cBegin
	push	ecx
	mov	di, ds:[esi].pga_handle
	mov	bx, di
	Handle_To_Sel		di
	lsl	eax, edi
	Limit_To_Selectors	eax
if KDEBUG
	cmp	al, ds:[esi].pga_selcount
	je	short gsa_count_ok
	int 3
	int 3
gsa_count_ok:
endif
	mov	ecx, edx		; New size
	add	ecx, 0FFFFh
	shr	ecx, 16			; new # selectors
	cmp	ax, cx			; Same # of selectors required?
	je	short gsa_done		;  yes, just return!

	push	si
	push	es
	push	ds
	push	di			; Argument to FreeSelArray

	cmp	cx, 255			; Max array is 255.
	jae	short gsa_nosels

	call	get_sel			; get a new selector array
	jz	short gsa_nosels

	push	bx
	mov	bx, di			; DI had original selector

	push	ds
if ROM
	SetKernelDS
	mov	es,gdtdsc
	mov	ds,gdtdsc
	assumes ds,nothing
else
	mov	ds,gdtdsc
	mov	es,gdtdsc
endif
	push	si
	mov	di,si
	and	di, not 7
	mov	si,bx
	and	si, not 7
	MovsDsc
	pop	si
	pop	ds

	mov	di, si			; New selector in DI
	pop	bx
	pop	si
	pop	ds
	cCall	AssociateSelector32,<si,0,0>
	pop	es
	pop	si
	mov	ax, bx
	and	ax, SEG_RING_MASK	; Ring bits
	or	ax, di			; New handle
	mov	ds:[esi].pga_handle, ax
	mov	ds:[esi].pga_selcount, cl
	cCall	AssociateSelector32,<ax,esi>
	jmps	gsa_done

gsa_nosels:
	pop	di
	pop	ds
	pop	es
	pop	si
	xor	ax, ax			; Indicate failure
	jmps	gsa_ret

gsa_done:
	mov	ax, ds:[esi].pga_handle
	or	ax, ax			; Success
gsa_ret:
	pop	ecx
cEnd
```
## Description

- **Inferred:** 84 lines of masm-win assembly. The body contains 3 call/jump instructions and references 14 registers.
- Calls: get_sel, AssociateSelector32.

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
| Registers referenced | AL, AX, BX, CL, CX, DI, DS, EAX, ECX, EDI, EDX, ES, ESI, SI |
| Push / pop | 8 / 12 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 52 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 546 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 65 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 563 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 52
externNP free_sel
externNP FreeSelArray
externNP GrowSelArray
externNP get_arena_pointer
externNP get_temp_sel
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 546
endif
	push	ax
	call	GrowSelArray
	mov	numsels, cx		; Save how many to free just in case
	mov	cx, ax
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 65
externNP free_sel
externNP FreeSelArray
externNP GrowSelArray
externNP get_arena_pointer32
externNP get_temp_sel
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 563
endif
	push	ax
	call	GrowSelArray
	mov	cx, ax
	pop	ax			; Did we get the selectors?
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1142 | call | confirmed |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1171 | call | confirmed |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1179 | call | confirmed |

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
- [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-d1516c06) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [aka](/functions/win31-core-kernel/aka-f39e099a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) — WIN31/CORE/KERNEL/3PROTECT.ASM

There are 54 more functions in [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
