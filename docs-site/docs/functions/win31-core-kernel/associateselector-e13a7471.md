---
title: "AssociateSelector (KERNEL)"
description: "AssociateSelector is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1697) that performs a specific step of the subsystem it belongs to."
keywords:
  - "AssociateSelector"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/associateselector-e13a7471"
sidebar_label: "AssociateSelector"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"AssociateSelector is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1697) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"AssociateSelector (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"AssociateSelector, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/associateselector-e13a7471\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/associateselector-e13a7471\",\"name\":\"AssociateSelector\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"AssociateSelector\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# AssociateSelector

AssociateSelector is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1697) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L1697) |
| Lines | 1697-1727 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	AssociateSelector,<PUBLIC,NEAR>,<ax,bx,es>
```
## Full definition

```nasm
cProc	AssociateSelector,<PUBLIC,NEAR>,<ax,bx,es>
	parmW	selector
	parmW	ArenaSel
cBegin
	SetKernelDS es

	CheckDS				; DS must bp pGlobalHeap
	mov	bx, selector
	and	bl, NOT SEG_RING_MASK
	shr	bx, 2			; 2 bytes per selector: divide by 4
if KDEBUG
	cmp	bx, SelTableLen		; More sanity
	jb	@F
	INT3_WARN
	jmps	bad
@@:
endif

	add	bx, word ptr SelTableStart
	mov	ax, ArenaSel

if KDEBUG
	or	ax, ax			; Zero means deleting entry
	jz	okay
	CheckLDT al			; Ensure we won't GP fault later
okay:
endif

	mov	ds:[bx], ax		; Finally fill in table entry
bad:
cEnd
```
## Description

- **Inferred:** 31 lines of masm-win assembly. The body contains 0 call/jump instructions and references 7 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |
| `ArenaSel` | `WORD` | **Inferred:** declared with `parmW	ArenaSel`, a stack argument. |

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BL, BP, BX, DS, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 57 | import | confirmed |
| [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 580 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 1048 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 58 | import | confirmed |
| [galloc](/functions/win31-core-kernel/galloc-17d84b8f) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 207 | call | confirmed |
| [galloc](/functions/win31-core-kernel/galloc-17d84b8f) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 245 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 479 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 699 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 712 | call | confirmed |
| [gfree](/functions/win31-core-kernel/gfree-831df788) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 966 | call | confirmed |
| [free_object](/functions/win31-core-kernel/free-object-41200a70) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 1016 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 50 | import | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 959 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 965 | call | confirmed |
| [GrowSelArray](/functions/win31-core-kernel/growselarray-b31b6990) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 877 | call | confirmed |
| [GrowSelArray](/functions/win31-core-kernel/growselarray-b31b6990) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 879 | call | confirmed |
| [mark_sel_NP](/functions/win31-core-kernel/mark-sel-np-e53b657c) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1362 | call | confirmed |
| [mark_sel_PRESENT](/functions/win31-core-kernel/mark-sel-present-879c0dc3) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1468 | call | confirmed |
| [FarAssociateSelector](/functions/win31-core-kernel/farassociateselector-477f237e) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1694 | call | confirmed |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-78f8970e) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2762 | call | confirmed |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-78f8970e) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2768 | call | confirmed |
| [CloneROMSelector](/functions/win31-core-kernel/cloneromselector-8ee5c07e) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2844 | call | confirmed |
| [SetROMOwner](/functions/win31-core-kernel/setromowner-2a067de0) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2983 | call | confirmed |
| [set_discarded_sel_owner](/functions/win31-core-kernel/set-discarded-sel-owner-2fb43639) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 3162 | call | confirmed |
| [SetResourceOwner](/functions/win31-core-kernel/setresourceowner-c140676b) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 3210 | call | confirmed |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 644 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 57
externNP free_sel
externNP PreallocSel
externNP AssociateSelector
externNP mark_sel_NP
if ALIASES
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 580
	or	si,si
	jz	gslide2
	cCall	AssociateSelector,<si,es>
gslide2:
	mov	es,es:[bx]		; Move to new free block
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 1048
	jz	gmb1
	mov	es:[di].ga_handle,si	; Set back link to handle in new block
	cCall	AssociateSelector,<si,es> ; and associate with new arena
	xor	dx,dx			; Set Z flag
gmb1:
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 58
;externNP get_sel
externNP PreallocSel
externNP AssociateSelector
externNP GetAccessWord
externNP SetAccessWord
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 207
	or	ax, ax
	jz	short gaerr1
	cCall	AssociateSelector,<ax,es>
	test	dl,GA_MOVEABLE		; Is this a moveable object?
	jnz	moveable
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 245
	jz	gaerr

	cCall	AssociateSelector,<ax,cx>
	StoH	al			; Handles are RING 2
	mov	bx,ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 479
	xchg	ax,si			; Return original/new handle
					; Set back link to handle in new block
	cCall	AssociateSelector,<ax,si>
	mov	es,si
	mov	es:[di].ga_handle,ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 699
	cCall	get_arena_pointer,<hMem>
	INT3_ANCIENT
	cCall	AssociateSelector,<cx,es>
	push	ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 712
	mov	ax,oldhMem
	mov	es:[ga_handle],ax
	cCall	AssociateSelector,<ax,es>

ra_really_done:
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 966
object_discarded:

	cCall	AssociateSelector,<si,di>
	cCall	FreeSelArray,<si>
	xor	ax,ax			;!!! just for now force success
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 1016
	xor	si,si
	call	gmarkfree	; free the object
	cCall	AssociateSelector,<si,di>
	cCall	FreeSelArray,<si>
	xor	ax,ax			;!!! just for now force success
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 50
externNP get_arena_pointer
externNP get_rover_2
externNP AssociateSelector

externFP GlobalAlloc
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 959
	UnSetKernelDS

	cCall	AssociateSelector,<ds,BurgerMaster_arena>

	pop	cx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 965

	mov	ax, allocated_sel	; AX = address of allocated block
	cCall	AssociateSelector,<ax,allocated_arena>
	pop	dx			; DX = address of last block
	pop	bx			; BX = address of first block
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 877
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector,<si,0>
	mov	es:[ga_handle], bx
	cCall	AssociateSelector,<bx,es>
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 879
	cCall	AssociateSelector,<si,0>
	mov	es:[ga_handle], bx
	cCall	AssociateSelector,<bx,es>
	jmps	gsa_done
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1362
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector,<bx,owner>
	pop	di
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1468
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector,<selector,0>
	cCall	FreeSelArray,<selector> ; Zap old handle
	jmps	return_new_handle
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1694
	parmW	ArenaSel
cBegin
	cCall	AssociateSelector,<Selector,ArenaSel>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2762
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector,<si,0>	; Old sel has not association

	test	DscBuf.dsc_access,DSC_PRESENT	; Change handle in arena
```

<details>
<summary>6 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2768
	mov	es:[ga_handle], bx
crh_np:
	cCall	AssociateSelector,<bx,es>	; New sel associated with this
						;   arena or owner
	cCall	FreeSelArray,<hOld>		; Free old selector
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2844
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector,<bx,0>	; no arena/owner currently

	mov	ax,bx			; return with selClone in AX
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2983
	mov	ds,pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector,<Selector,ax>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 3162
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector,<bx,cx>
	mov	es, cx			; Restore ES
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 3210
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector,<bx,owner>	; And save in selector table
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 644
else
	cCall	far_get_arena_pointer,<si>
	cCall	FarAssociateSelector,<di, ax>
endif
	mov	ax, si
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
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) — WIN31/CORE/KERNEL/2PROTECT.ASM

There are 57 more functions in [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
