---
title: "AssociateSelector32 (KERNEL)"
description: "AssociateSelector32 is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2749) that performs a specific step of the subsystem it belongs to."
keywords:
  - "AssociateSelector32"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/associateselector32-44bf9080"
sidebar_label: "AssociateSelector32"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"AssociateSelector32 is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2749) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"AssociateSelector32 (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"AssociateSelector32, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/associateselector32-44bf9080\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/associateselector32-44bf9080\",\"name\":\"AssociateSelector32\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"AssociateSelector32\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# AssociateSelector32

AssociateSelector32 is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2749) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L2749) |
| Lines | 2749-2772 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	AssociateSelector32,<PUBLIC,NEAR>,<ds,es>
```
## Full definition

```nasm
cProc	AssociateSelector32,<PUBLIC,NEAR>,<ds,es>
	parmW	Selector
	parmD	ArenaPtr
cBegin
	CheckDS
	SetKernelDS es
	push	eax
	push	ebx
	movzx	ebx, Selector
	and	bl, NOT SEG_RING_MASK
	shr	bx, 1
if KDEBUG
	cmp	bx, SelTableLen
	jb	short as_ok
	int 3				; Should never get here
	int 3
as_ok:
endif
	add	ebx, SelTableStart
	mov	eax, ArenaPtr
	mov	ds:[ebx], eax
	pop	ebx
	pop	eax
cEnd
```
## Description

- **Inferred:** 24 lines of masm-win assembly. The body contains 0 call/jump instructions and references 6 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `Selector` | `WORD` | **Inferred:** declared with `parmW	Selector`, a stack argument. |
| `ArenaPtr` | `DWORD` | **Inferred:** declared with `parmD	ArenaPtr`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | BL, BX, DS, EAX, EBX, ES |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 53 | import | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 788 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 69 | import | confirmed |
| [galloc](/functions/win31-core-kernel/galloc-5d93d661) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 214 | call | confirmed |
| [galloc](/functions/win31-core-kernel/galloc-5d93d661) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 255 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 477 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 697 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 710 | call | confirmed |
| [gfree](/functions/win31-core-kernel/gfree-2846433f) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 962 | call | confirmed |
| [free_object](/functions/win31-core-kernel/free-object-bcc1b142) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 1042 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 32 | import | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 406 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 468 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 473 | call | confirmed |
| [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1171 | call | confirmed |
| [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1179 | call | confirmed |
| [mark_sel_NP](/functions/win31-core-kernel/mark-sel-np-cd3fe0f7) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1792 | call | confirmed |
| [mark_sel_PRESENT](/functions/win31-core-kernel/mark-sel-present-620e25d2) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1889 | call | confirmed |
| [FarAssociateSelector32](/functions/win31-core-kernel/farassociateselector32-b761e8f0) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 2746 | call | confirmed |
| [set_discarded_sel_owner](/functions/win31-core-kernel/set-discarded-sel-owner-67dc9934) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 3008 | call | confirmed |
| [SetResourceOwner](/functions/win31-core-kernel/setresourceowner-50a42467) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 3061 | call | confirmed |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-e61822ac) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 3269 | call | confirmed |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-e61822ac) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 3277 | call | confirmed |
| [CloneROMSelector](/functions/win31-core-kernel/cloneromselector-adcad56d) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 3318 | call | confirmed |
| [SetROMOwner](/functions/win31-core-kernel/setromowner-d92b630a) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 3342 | call | confirmed |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 640 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 53
externNP set_selector_address32
externNP get_rover_232
externNP AssociateSelector32
externNP alloc_arena_header
externNP free_arena_header
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 788
	jz	short gmb1
	mov	ds:[esi].pga_handle,dx	; Set back link to handle in new block
	cCall	AssociateSelector32,<dx,esi>	; Associate with new arena
	xor	dx,dx			; Set Z flag
gmb1:
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 69
externNP get_temp_sel
externNP get_blotto
externNP AssociateSelector32
externNP free_arena_header
externNP PageLockLinear
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 214
	shr	ecx, 16
	mov	ds:[esi].pga_selcount, cl
	cCall	AssociateSelector32,<ax,esi>
	test	dl,GA_MOVEABLE		; Is this a moveable object?
	jnz	short moveable
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 255
	jz	short gaerr

	cCall	AssociateSelector32,<ax,0,cx>	; Save owner in selector table

	StoH	al			; Handles are RING 2
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 477
	xchg	eax,esi			; Return original handle
					; Set back link to handle in new block
	cCall	AssociateSelector32,<ax,esi>
	mov	ds:[esi].pga_handle,ax
	mov	ds:[esi].pga_count,0
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 697
	mov	esi,eax
	HtoS	cl
	cCall	AssociateSelector32,<cx,esi>	; Set up old sel array
	cCall	set_selector_address32,<cx,ds:[esi].pga_address>
	lsl	ecx, ecx			; Get old length
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 710
	mov	ax, oldh
	xchg	ds:[esi].pga_handle, ax	; Reset handle
	cCall	AssociateSelector32,<ax,0,0>	; Disassociate new array
fsloop:
	cCall	free_sel,<ax>			; Free new selector array
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 962
        PUBLIC object_discarded
        xor     eax,eax
        cCall   AssociateSelector32, <si,eax> ;Remove in the sel table
	cCall	FreeSelArray,<si>
	xor	ax,ax			;Force success
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 1042
fo_no_discard:
	Handle_To_Sel	dl
	cCall	AssociateSelector32,<dx,edi>	; Trash sel table entry
	cCall	FreeSelArray,<dx>
	pop	dx
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 32
externNP set_selector_limit32
externNP alloc_arena_header
externNP AssociateSelector32
externNP alloc_data_sel
externNP alloc_data_sel32
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 406
	pop	ecx
	pop	edi
	cCall	AssociateSelector32,<ds,BurgerMaster_Arena>	; Set back link

; EDI = the Free block address (initial free block)
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 468
	mov	allocated_sel, es
	mov	ds:[ebx.pga_handle], es
	cCall	AssociateSelector32,<es, ebx>
else
	cCall	alloc_data_sel32, <eax, ds:[ebx].pga_size>
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 473
	mov	allocated_sel, ax
	mov	ds:[ebx.pga_handle], ax	; Save selector
	cCall	AssociateSelector32,<ax,ebx>	; Set back link
endif
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1171
	pop	si
	pop	ds
	cCall	AssociateSelector32,<si,0,0>
	pop	es
	pop	si
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1179
	mov	ds:[esi].pga_handle, ax
	mov	ds:[esi].pga_selcount, cl
	cCall	AssociateSelector32,<ax,esi>
	jmps	gsa_done
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1792
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector32,<bx,0,cx>	; Save owner in selector table
	pop	di
	pop	es
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1889
	HtoS	selector
@@:
	cCall	AssociateSelector32,<selector,0,0>
	cCall	FreeSelArray,<selector>		; Zap old handle
	jmps	return_new_handle
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 2746
	parmD	ArenaPtr
cBegin
	cCall	AssociateSelector32,<Selector,ArenaPtr>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 3008
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector32,<bx,0,cx>	; And save in selector table
	pop	ds
	mov	es, cx
```

<details>
<summary>6 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 3061
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector32,<bx,0,owner> ; And save in selector table
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 3269
    DPMICALL	000Ch

    cCall   AssociateSelector32, <si, 0, 0>

    pop     eax
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 3277
    mov     ds:[eax].pga_handle, bx
@@:
    cCall   AssociateSelector32, <bx, eax>
    cCall   FreeSelArray, <hold>
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 3318

    mov     ds, ArenaSel
    cCall   AssociateSelector32, <bx, 0, 0>

    mov     ax, bx
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 3342
cBegin
	GENTER32
	cCall	AssociateSelector32, <selector, 0FFFFh, owner>
	GLEAVE32
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 640
	.386
	cCall	far_get_arena_pointer32,<si>
	cCall	FarAssociateSelector32,<di, eax>
	.286p
else
```

</details>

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
