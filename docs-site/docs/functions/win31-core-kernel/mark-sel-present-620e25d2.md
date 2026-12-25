---
title: "mark_sel_PRESENT (KERNEL) (3PROTECT.ASM)"
description: "mark_sel_PRESENT is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1818) that performs a specific step of the subsystem it belongs to."
keywords:
  - "mark_sel_PRESENT"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/mark-sel-present-620e25d2"
sidebar_label: "mark_sel_PRESENT"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"mark_sel_PRESENT is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1818) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"mark_sel_PRESENT (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"mark_sel_PRESENT, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/mark-sel-present-620e25d2\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/mark-sel-present-620e25d2\",\"name\":\"mark_sel_PRESENT\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"mark_sel_PRESENT\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# mark_sel_PRESENT

mark_sel_PRESENT is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1818) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L1818) |
| Lines | 1818-1909 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	mark_sel_PRESENT,<PUBLIC,NEAR>,<dx,di,es>
```
## Full definition

```nasm
cProc	mark_sel_PRESENT,<PUBLIC,NEAR>,<dx,di,es>
	parmD	arena_ptr
	parmW	selector
	localV	DscBuf,DSC_LEN
cBegin
	push	eax
	push	ebx
	push	ecx

	smov	es, ss
	lea	di, DscBuf
	mov	bx, selector
	DPMICALL 000Bh				; Get existing descriptor
	mov	ax, word ptr DscBuf.dsc_access	; Access and hlimit
	or	al, DSC_PRESENT			; Mark it present
	and	ah, NOT DSC_GRANULARITY		; Assume byte granular

	mov	esi, arena_ptr
	CheckDS
	mov	ecx, ds:[esi].pga_size
	mov	ebx, ecx
	cmp	ecx, 100000h			; New size more than 1Mb?
	jb	short msp_byte

	add	ebx, 0FFFh			; Round to 4k pages
	and	bx, not 0FFFh
	shr	ebx, 12				; # 4k pages
	or	ah, DSC_GRANULARITY 		; Set 4k granularity
msp_byte:
	dec	ebx
	mov	DscBuf.dsc_limit, bx		; Fill in new limit fields
	shr	ebx, 16
	and	bl, 0Fh
	and	ah, NOT 0Fh
	or	ah, bl
	mov	word ptr DscBuf.dsc_access, ax	; Fill in new hlimit and access

	dec	ecx
	Limit_To_Selectors ecx			; New number of selectors
	mov	ds:[esi].pga_selcount, cl
	mov	bl, DscBuf.dsc_hbase		; Old number of selectors
	sub	bl, cl
	je	short go_ahead   		; Same number, just fill in array
	jb	short get_big

; here to get small

	xor	bh, bh
	xchg	bx, cx
	shl	bx, 3			; Offset of first selector
	.errnz	DSC_LEN - 8
	add	bx, selector		; First selector to free
@@:	cCall	free_sel,<bx>
	lea	bx, [bx+DSC_LEN]
	loop	@B
	jmps	go_ahead		; And fill in remaining selectors

get_big:
	mov	ax, word ptr DscBuf.dsc_access	; Access bits in ax
	mov	ebx, ds:[esi].pga_address	; Get base address
	mov	ecx, ds:[esi].pga_size
	cCall	alloc_sel,<ebx,ecx>		; Access bits in ax
	mov	si, ax
	or	ax, ax			; did we get a set?
	jz	short return_new_handle
	or	si, SEG_RING		; Set ring bits like old selector
	test	selector, IS_SELECTOR
	jnz	short @F
	StoH	si
	HtoS	selector
@@:
	cCall	AssociateSelector32,<selector,0,0>
	cCall	FreeSelArray,<selector>		; Zap old handle
	jmps	return_new_handle

go_ahead:
	mov	ebx, ds:[esi].pga_address	; Fill in selector array with
	mov	DscBuf.dsc_lbase, bx		; new base and limit
	shr	ebx, 16
	mov	DscBuf.dsc_mbase, bl
	mov	DscBuf.dsc_hbase, bh
	mov	bx, selector
	movzx	cx, ds:[esi].pga_selcount

	call	fill_in_selector_array
	mov	si, selector			; return old selector in SI
return_new_handle:

	pop	ecx
	pop	ebx
	pop	eax
cEnd
```
## Description

- **Inferred:** 92 lines of masm-win assembly. The body contains 4 call/jump instructions and references 18 registers.
- Calls: alloc_sel, AssociateSelector32, FreeSelArray, fill_in_selector_array.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `arena_ptr` | `DWORD` | **Inferred:** declared with `parmD	arena_ptr`, a stack argument. |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 7 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 7 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BH, BL, BX, CL, CX, DI, DS, DX, EAX, EBX, ECX, ES, ESI, SI, SS |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 48 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 474 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 61 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 471 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 48
externNP pdref
externNP set_sel_limit
externNP mark_sel_PRESENT
externNP mark_sel_NP
externNP free_sel
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 474

	mov	bx,ax			; save new block
	cCall	mark_sel_PRESENT,<ax,si> ; sets a new set of sels if necessary
	or	si,si
	jz	racre_worst_case
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 61
externNP set_selector_limit32
externNP set_selector_address32
externNP mark_sel_PRESENT
externNP mark_sel_NP
externNP free_sel
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 471
	jz	rafailmem1

	cCall	mark_sel_PRESENT,<eax,si>
	or	si,si			; Might have failed to grow selector array
	jz	short racre_worst_case
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-d0cd36d9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1879 | call | confirmed |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1889 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1890 | call | confirmed |
| [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1902 | call | confirmed |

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
