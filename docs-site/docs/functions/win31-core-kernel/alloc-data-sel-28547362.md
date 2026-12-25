---
title: "alloc_data_sel (KERNEL)"
description: "alloc_data_sel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 963) that creates or allocates an object."
keywords:
  - "alloc_data_sel"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/alloc-data-sel-28547362"
sidebar_label: "alloc_data_sel"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"alloc_data_sel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 963) that creates or allocates an object.\",\"headline\":\"alloc_data_sel (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"alloc_data_sel, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/alloc-data-sel-28547362\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/alloc-data-sel-28547362\",\"name\":\"alloc_data_sel\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"alloc_data_sel\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# alloc_data_sel

alloc_data_sel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 963) that creates or allocates an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L963) |
| Lines | 963-969 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	alloc_data_sel,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	alloc_data_sel,<PUBLIC,NEAR>
;	parmD	Address
;	parmW	Limit
cBegin nogen
	mov	ax, DSC_DATA+DSC_PRESENT
	errn$	alloc_sel
cEnd nogen
```
## Description

- **Inferred:** 7 lines of masm-win assembly. The body contains 0 call/jump instructions and references 1 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 34 | import | confirmed (ambiguous name) |
| [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 968 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 86 | import | confirmed (ambiguous name) |
| [GlobalAllocHuge](/functions/win31-core-kernel/globalallochuge-1836e8aa) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1583 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 47 | import | confirmed (ambiguous name) |
| [Find_DPMI_block](/functions/win31-core-kernel/find-dpmi-block-e4fb5a7a) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 184 | call | confirmed (ambiguous name) |
| [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 489 | call | confirmed (ambiguous name) |
| [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 513 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 675 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 715 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 747 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 756 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 777 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 798 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 804 | call | confirmed (ambiguous name) |
| [far_alloc_data_sel](/functions/win31-core-kernel/far-alloc-data-sel-3ba9010e) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 955 | call | confirmed |
| [alloc_data_sel_below](/functions/win31-core-kernel/alloc-data-sel-below-ca0536f9) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1524 | call | confirmed |
| [alloc_data_sel_above](/functions/win31-core-kernel/alloc-data-sel-above-63e1f190) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1558 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 55 | import | confirmed (ambiguous name) |
| [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 856 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 33 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 252 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 553 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 555 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 993 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 996 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 34
externNP get_physical_address
externNP set_physical_address
externNP alloc_data_sel
externNP set_sel_limit
externNP free_sel
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 968
	add	ax,bx
	adc	dx,cx
	cCall	alloc_data_sel,<dx,ax,1>
	mov	si,ax
	pop	dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 86
externNP set_physical_address
externNP set_sel_limit
externNP alloc_data_sel
externFP FreeSelector
externNP GetAccessWord
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1583
@@:	shl	cx,12
	or	cx,0FFFh
	cCall	alloc_data_sel,<dx,ax,cx>
	or	ax,ax
	jz	gah_error_return
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 47
externNP set_physical_address
externNP set_sel_limit
externNP alloc_data_sel
externNP get_arena_pointer
externNP get_rover_2
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 184
	xchg	bx,[si].addr_hi
	xchg	cx,[si].addr_lo
	cCall	alloc_data_sel,<bx,cx,1>; Get selector for start of block
						; (return result)
	mov	cx,[si].blksize
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 489
	adc	dx,0
	and	ax,GA_MASK_BYTES
	cCall	alloc_data_sel,<dx,ax,1>
	mov	di,ax				;di -> free block arena
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 513
	push	dx

	cCall	alloc_data_sel,<dx,ax,1>

; Now fill in the arenas
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 675
	and	al, GA_MASK_BYTES
	push	ax
	cCall	alloc_data_sel,<dx,ax,1>	; Get arena for data seg
	mov	allocated_arena, ax
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 715
	and	al, GA_MASK_BYTES
	push	ax
	cCall	alloc_data_sel,<dx, ax, 1>	; Get arena for BurgerMaster
	mov	BurgerMaster_arena, ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 747
	add	ax, 10h
	adc	dx, 0
	cCall	alloc_data_sel, <dx, ax, bx>
	mov	BurgerMaster_sel, ax
	pop	dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 756
; DI = the third block address (initial free block)

	cCall	alloc_data_sel,<dx, ax, 1>
	mov	di, ax				; First free block
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 777
	mov	bx, ax			; Save end of allocated block
	mov	cx, dx
	cCall	alloc_data_sel, <dx, ax, 1>
	mov	new_last_sel, ax	; Save it away
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 798

	push	ax
	cCall	alloc_data_sel, <dx, ax, 1>
	mov	allocated_arena, ax
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 804
	adc	dx, 0
	push	ax
	cCall	alloc_data_sel, <dx, ax, 1000h>
	mov	allocated_sel, ax
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 955
	parmW	Limit
cBegin
	cCall	alloc_data_sel,<Address,Limit>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1524
	sub	ax, bx
	sbb	dx, cx
	cCall	alloc_data_sel,<dx, ax, 1>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1558
	add	ax, bx
	adc	dx, cx
	cCall	alloc_data_sel,<dx, ax, 1>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 55
externNP get_physical_address
externNP alloc_sel
externNP alloc_data_sel
externFP IAllocCStoDSAlias
externNP pdref
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 856
	call	can_we_clear_this_space
	jz	short ragx
	cCall	alloc_data_sel,<ds:[esi].pga_address, edx>

	or	ax, ax			; Did we get a selector?
```

<details>
<summary>6 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 33
externNP alloc_arena_header
externNP AssociateSelector32
externNP alloc_data_sel
externNP alloc_data_sel32
externNP GrowHeap
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 252

externNP LDT_Init
externNP alloc_data_sel
externNP get_physical_address
externNP set_physical_address
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 553
	BootTrace	'k'
    if PMODE32
	cCall	alloc_data_sel,<dx,ax,0,0FFFFh>
    else
	cCall	alloc_data_sel,<dx,ax,1000h>
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 555
	cCall	alloc_data_sel,<dx,ax,0,0FFFFh>
    else
	cCall	alloc_data_sel,<dx,ax,1000h>
    endif
	BootTrace	'l'
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 993
    if PMODE32
YAH_WELL =	(SIZE TDB+15) and NOT 15
	cCall	alloc_data_sel,<dx,ax,0,YAH_WELL>
    else
YAH_WELL =	(SIZE TDB+15)/16
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 996
    else
YAH_WELL =	(SIZE TDB+15)/16
	cCall	alloc_data_sel,<dx,ax,YAH_WELL>
    endif
	mov	es,ax
```

</details>

## Calls

No call to another indexed function was detected in the body.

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
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-7e5cf2ab) — WIN31/CORE/KERNEL/2PROTECT.ASM

There are 57 more functions in [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
