---
title: "get_arena_pointer (KERNEL)"
description: "get_arena_pointer is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1620) that retrieves a value. Signature, definition, callers and call…"
keywords:
  - "get_arena_pointer"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/get-arena-pointer-89736660"
sidebar_label: "get_arena_pointer"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"get_arena_pointer is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1620) that retrieves a value. Signature, definition, callers and call\\u2026\",\"headline\":\"get_arena_pointer (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"get_arena_pointer, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-arena-pointer-89736660\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-arena-pointer-89736660\",\"name\":\"get_arena_pointer\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"get_arena_pointer\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# get_arena_pointer

get_arena_pointer is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1620) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L1620) |
| Lines | 1620-1666 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	get_arena_pointer,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	get_arena_pointer,<PUBLIC,NEAR>
	parmW	selector
cBegin
	push	bx
	push	ds
	push	es

	mov	bx, selector
	cCall	get_selector_association
	ReSetKernelDS es

if ROM
	test	al,1			; If the low bit isn't set
	jnz	@f			;   then it's either 0 or the
	xor	ax,ax			;   special ROM owner selector
	jmps	gap_exit		;   (see Get/SetROMOwner)
@@:
endif

if KDEBUG
	or	ax, ax
	jz	gap_exit
	mov	ds, ax			; Sanity checks:

	cmp	ds:[ne_magic], NEMAGIC
	je	gap_exit
	cmp	ds:[0], 020CDh		; PSP - not a very good check,
	je	gap_exit		;	but OK for DEBUG
	push	si
	mov	si, ds:[ga_handle]	; Make sure handle matches
	sel_check si
	or	si, si
	jz	short gap_match		; Boot time...
	sub	bx, word ptr SelTableStart
	shl	bx, 2
	cmp	bx, si
	je	short gap_match
	xor	ax, ax			; put back in 5 feb 90, alias avoided
;;;	xor	ax, ax			; Removed - may be an alias!
gap_match:
	pop	si
endif ; KDEBUG
gap_exit:
	pop	es
	pop	ds
	pop	bx
cEnd
```
## Description

- **Inferred:** 47 lines of masm-win assembly. The body contains 1 call/jump instructions and references 6 registers.
- Calls: get_selector_association.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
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

**Inferred:** 7 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BX, DS, ES, SI |
| Push / pop | 4 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 46 | import | confirmed |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 699 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 80 | import | confirmed |
| [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 176 | call | confirmed |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 662 | call | confirmed |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-9ba27c9f) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 807 | call | confirmed |
| [IGlobalUnlock](/functions/win31-core-kernel/iglobalunlock-06dac6e1) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 850 | call | confirmed |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-2486a780) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 936 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 53 | import | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 599 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 653 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 697 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 48 | import | confirmed |
| [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 290 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 45 | import | confirmed |
| [gnotify](/functions/win31-core-kernel/gnotify-0ee4d18a) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 676 | call | confirmed |
| [far_get_arena_pointer](/functions/win31-core-kernel/far-get-arena-pointer-9bd71807) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1617 | call | confirmed |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1865 | call | confirmed |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1874 | call | confirmed |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-78f8970e) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2737 | call | confirmed |
| [GetOwner](/functions/win31-core-kernel/getowner-2f077880) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2908 | call | confirmed |
| [SetOwner](/functions/win31-core-kernel/setowner-14ee9178) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2941 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 49 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 52 | import | confirmed |
| [Shrink](/functions/win31-core-kernel/shrink-ddd60417) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 113 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 46
externFP SetSelectorBase

externNP get_arena_pointer
externNP get_physical_address
externNP set_physical_address
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 699

if KDEBUG
	cCall	get_arena_pointer,<bx>
	cmp	ax, si
	je	@F
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 80
;externNP gdiscard

externNP get_arena_pointer
externNP pdref
externNP cmp_sel_address
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 176
	mov	es,ax			; ES has owner exe hdr selector
else
	cCall	get_arena_pointer,<[bp].savedCS>
	mov	es,ax			; ES has arena of calling CS (if known)
endif
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 662
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	get_arena_pointer,<ss:[bx+2]>

        ;** Fix for bugs #9106 and (I think) #9102
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 807
	jz	GL_exit			;   no, Lock is a nop

	cCall	get_arena_pointer,<dx>	; Discardable, get its arena
	or	ax, ax
	jz	GL_exit			; No arena, assume an alias
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 850
	jz	GU_exit			;   no, Lock is a nop

	cCall	get_arena_pointer,<handle>	; Discardable, get its arena
	or	ax, ax
	jz	GU_exit			; No arena, assume an alias
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 936
	pop	bx			; Object handle.
	push	ax			; Return from gsearch
	cCall	get_arena_pointer,<bx>	; Get arena header, gsearch may
	mov	es,ax			; have moved the global object!
	test	cl,GA_DISCARDABLE
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 53
externNP FreeSelArray
externNP GrowSelArray
externNP get_arena_pointer
externNP get_temp_sel
externNP get_blotto
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 599

	push	ax
	cCall	get_arena_pointer,<cx>
;;;	mov	es,ax
;;;	mov	es,es:[di].ga_next	; get real arena header
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 653

rafailmem:
	cCall	get_arena_pointer,<hMem>
	mov	es,ax
	mov	ax,es:[di].ga_size	; AX = size of current block
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 697
ra_ra:	cCall	get_physical_address,<bx>
	cCall	set_physical_address,<oldhMem>
	cCall	get_arena_pointer,<hMem>
	INT3_ANCIENT
	cCall	AssociateSelector,<cx,es>
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 48
externNP set_sel_limit
externNP alloc_data_sel
externNP get_arena_pointer
externNP get_rover_2
externNP AssociateSelector
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 290
	SetKernelDS es
	mov	hGlobalHeap,bx
	cCall	get_arena_pointer,<ds>

	mov	es,ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 45
externNP gcompact
externNP get_physical_address
externNP get_arena_pointer
externNP GetAccessWord
externFP CVWBreak
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 676
dont_bother_asking:

	cCall	get_arena_pointer,<si>
	mov	es,ax
	mov	es,es:[ga_owner]
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1617
	parmW	selector
cBegin
	cCall	get_arena_pointer,<selector>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1865
	or	si, SEG_RING-1			; Handles are RING 2
endif
	cCall	get_arena_pointer,<si>		; get the owner
	mov	bx, ax
	xor	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1874
	or	si, SEG_RING			; For the sel_check later
endif
	cCall	get_arena_pointer,<si>
	or	ax, ax
	jz	pd_nomatch
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2737
cBegin
	mov	bx,hOld 		; Get arena pointer for old handle
	cCall	get_arena_pointer,<bx>
	or	ax,ax
if KDEBUG
```

<details>
<summary>5 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2908
	parmW	Selector
cBegin
	cCall	get_arena_pointer,<Selector>
if ROM
	or	ax,ax				; get_arena_pointer fails on
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2941
	parmW	owner
cBegin
	cCall	get_arena_pointer,<Selector>
	mov	es, ax
	push	owner
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 49
externNP get_arena_pointer32
else
externNP get_arena_pointer
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 52
externNP get_arena_pointer32
else
externNP get_arena_pointer
endif
externNP get_physical_address
```

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 113
	SetKernelDS
else
	cCall	get_arena_pointer,<ax>
	mov	es,ax
	mov	dx,es:[ga_size]		; get size of whole block
```

</details>

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_selector_association](/functions/win31-core-kernel/get-selector-association-e8287abf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1628 | call | confirmed |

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
