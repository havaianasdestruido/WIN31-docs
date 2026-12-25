---
title: "alloc_sel (KERNEL)"
description: "alloc_sel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 972) that creates or allocates an object. Signature, definition, callers and call…"
keywords:
  - "alloc_sel"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/alloc-sel-60addac0"
sidebar_label: "alloc_sel"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"alloc_sel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 972) that creates or allocates an object. Signature, definition, callers and call\\u2026\",\"headline\":\"alloc_sel (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"alloc_sel, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/alloc-sel-60addac0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/alloc-sel-60addac0\",\"name\":\"alloc_sel\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"alloc_sel\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# alloc_sel

alloc_sel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 972) that creates or allocates an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L972) |
| Lines | 972-1046 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	alloc_sel,<PUBLIC,NEAR>,<bx,cx,dx,si,di,ds,es>
```
## Full definition

```nasm
cProc	alloc_sel,<PUBLIC,NEAR>,<bx,cx,dx,si,di,ds,es>
	parmD	Address
	parmW	Limit
	localV	DscBuf,DSC_LEN
cBegin
	mov	cx, 1
	test	al, DSC_PRESENT
	jz	as_oneonly

	mov	cx, Limit		; Calculate how many selectors required
	add	cx, 0FFFh
	rcr	cx, 1			; 17 bitdom
	shr	cx, 11

as_oneonly:
	call	get_sel
	jz	short a_s_exit

	mov	bx, si			; Selector in bx for DPMI
	or	bl, SEL_LDT
	lea	di, DscBuf
	smov	es, ss			; es:di points to descriptor buffer
	push	ax			; Save access word

	mov	ax, Address.lo		; Set descriptor base
	mov	DscBuf.dsc_lbase, ax
	mov	ax, Address.hi
	mov	DscBuf.dsc_mbase, al
	mov	DscBuf.dsc_hbase, ah

	pop	ax			; Access word
	test	al, DSC_PRESENT		; If selector not present, limit is
	jnz	short set_everything	; as passed, not a paragraph count

	mov	word ptr DscBuf.dsc_access, ax
	mov	ax, word ptr Limit
	mov	DscBuf.dsc_limit, ax

	push	ds
	push	bx			; Set Descriptor
	mov	ds, gdtdsc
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
	jmps	as_done

set_everything:
	dec	cl
	and	ah, not 0Fh		; Zero limit 19:16
	or	ah, cl			; Fill in limit 19:16
	inc	cl
	mov	word ptr DscBuf.dsc_access, ax
	mov	ax, Limit
	shl	ax, 4			; Convert paragraphs to byte limit
	dec	ax
	mov	DscBuf.dsc_limit, ax

	call	fill_in_selector_array

as_done:
	or	si, SEG_RING
a_s_exit:
	mov	ax, si
cEnd
```
## Description

- **Inferred:** 75 lines of masm-win assembly. The body contains 3 call/jump instructions and references 13 registers.
- Calls: get_sel, CheckROMSelector, fill_in_selector_array.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `Address` | `DWORD` | **Inferred:** declared with `parmD	Address`, a stack argument. |
| `Limit` | `WORD` | **Inferred:** declared with `parmW	Limit`, a stack argument. |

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
| Registers referenced | AH, AL, AX, BL, BX, CL, CX, DI, DS, DX, ES, SI, SS |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 44 | import | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-17d84b8f) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 201 | call | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-17d84b8f) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 241 | call | confirmed (ambiguous name) |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 370 | call | confirmed |
| [mark_sel_PRESENT](/functions/win31-core-kernel/mark-sel-present-879c0dc3) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1455 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 54 | import | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-5d93d661) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 206 | call | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-5d93d661) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 251 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 44
externNP get_physical_address
externNP set_physical_address
externNP alloc_sel
externNP alloc_data_sel_above
externNP pdref
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 201
	shl	bx, 1
	mov	ax, cs:AccessWord[bx]	; Pick up access rights for selector
	cCall	alloc_sel,<dx,cx,es:[di].ga_size>

got_sel:
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 241
	and	al, NOT DSC_PRESENT	; These are NOT present
	xor	dx, dx			; Base of zero for now
	cCall	alloc_sel,<dx,dx,cx>
	or	ax, ax
	jz	gaerr
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 370

	mov	ax, DSC_DATA+DSC_PRESENT; Get an array of 16 selectors
	cCall	alloc_sel,<0000h,0BADh,0FFFFh>	; This covers 1Mb.
	mov	kr2dsc, ax
	smov	ds, es
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1455
	pop	bx			; # paragraphs
	mov	ax, word ptr DscBuf.dsc_access	; Access bits in ax
	cCall	alloc_sel,<cx,dx,bx>
	mov	si, ax
	or	ax,ax			; did we get a set?
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 54

externNP get_physical_address
externNP alloc_sel
externNP alloc_data_sel
externFP IAllocCStoDSAlias
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 206
	shl	bx, 1
	mov	ax, cs:AccessWord[bx]	; Pick up access rights for selector
	cCall	alloc_sel,<edx,ecx>
	pop	dx
	or	ax, ax			; Did we get the selectors?
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 251
	and	al, NOT DSC_PRESENT	; These are NOT present
	xor	edx, edx		; Base of zero for now
	cCall	alloc_sel,<edx,dx,cx>
	or	ax, ax
	jz	short gaerr
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_sel](/functions/win31-core-kernel/get-sel-ae779c5c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 987 | call | confirmed |
| [CheckROMSelector](/functions/win31-core-kernel/checkromselector-d689faaf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1023 | call | confirmed |
| [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-7e5cf2ab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1040 | call | confirmed |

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
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-7e5cf2ab) — WIN31/CORE/KERNEL/2PROTECT.ASM

There are 57 more functions in [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
