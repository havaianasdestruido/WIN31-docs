---
title: "alloc_arena_header (KERNEL)"
description: "alloc_arena_header is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2605) that creates or allocates an object."
keywords:
  - "alloc_arena_header"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/alloc-arena-header-60d8a037"
sidebar_label: "alloc_arena_header"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"alloc_arena_header is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2605) that creates or allocates an object.\",\"headline\":\"alloc_arena_header (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"alloc_arena_header, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/alloc-arena-header-60d8a037\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/alloc-arena-header-60d8a037\",\"name\":\"alloc_arena_header\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"alloc_arena_header\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# alloc_arena_header

alloc_arena_header is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2605) that creates or allocates an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L2605) |
| Lines | 2605-2717 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	alloc_arena_header,<PUBLIC,NEAR>,<es>
```
## Full definition

```nasm
cProc	alloc_arena_header,<PUBLIC,NEAR>,<es>
	parmD	Address
	localV	DscBuf,DSC_LEN
cBegin
	SetKernelDS es
	push	ebx

	xor	eax, eax
	cmp	temp_arena, eax			; Have one waiting?
	je	short aah_look			;  no, get one
	xchg	temp_arena, eax			; Use the waiting selector
	jmp	aah_found

aah_look:
	cmp	FreeArenaCount, 0
	jnz	aah_ok
					; Out of arenas, try to get
	push	ecx
	push	si
	push	di
	xor	bx, bx
	mov	cx, ARENA_INCR_BYTES
	mov	ax, 0501h
	int	31h
	jc	short aah_no_memory

if 0
	push	si
	push	di
	mov	ax, 0600h		; Page lock it
	mov	di, ARENA_INCR_BYTES
	xor	si, si
	int	31h
	pop	di
	pop	si
	jnc	short aah_got_memory

give_it_back:
	mov	ax, 0502h		; No good, give it back
	int	31h
else
	jmp	short aah_got_memory
endif

aah_no_memory:
	pop	di
	pop	si
	pop	ecx
	xor	eax, eax		; We are REALLY out of arenas!
	jmp	aah_exit

aah_got_memory:
	shl	ebx, 16
	mov	bx, cx			; Address of our new arenas
	cCall	get_arena_pointer32,<ds>; Arena of burgermaster
	sub	ebx, [eax].pga_address	; Above present arenas?

	lea	ecx, [ebx+ARENA_INCR_BYTES+0FFFh]
	shr	ecx, 12			; #pages selector must cover
	dec	ecx			; limit with page granularity
	cmp	ecx, HighestArena
	jbe	short aah_limitOK


	mov	HighestArena, ecx
	push	es
	push	bx
	mov	bx, ds
	lea	di, DscBuf
	smov	es, ss
	DPMICALL 000Bh			; Get DS descriptor
	mov	[DscBuf].dsc_limit, cx	; Set the new limit in the descriptor
	shr	ecx, 16
	and	cl, 0fh			; hlimit bits
	and	[DscBuf].dsc_hlimit, not 0fh; Zap old ones
	or	cl, DSC_GRANULARITY	; Granularity bit
	or	[DscBuf].dsc_hlimit, cl
	DPMICALL 000Ch			; Set new limit
	pop	bx
	pop	es

aah_limitOK:
	mov	cx, ARENA_INCR_BYTES
	shr	cx, 5			; # arenas to add
aah_loop:
	cCall	free_arena_header,<ebx>	; Free up all our new arenas
	add	ebx, size GlobalArena32
	loop	aah_loop

	pop	di
	pop	si
	pop	ecx

aah_ok:
	mov	eax, FreeArenaList
if KDEBUG
	inc	eax
	jnz	short aah_ook
	int 3
	int 3
aah_ook:
	dec	eax
endif
	mov	ebx, ds:[eax.pga_next]
	mov	FreeArenaList, ebx
	dec	FreeArenaCount
aah_found:
	mov	ebx, Address
	mov	ds:[eax.pga_address], ebx
	mov	dword ptr ds:[eax.pga_count], 0
aah_exit:
	pop	ebx
cEnd
```
## Description

- **Inferred:** 113 lines of masm-win assembly. The body contains 2 call/jump instructions and references 12 registers.
- Calls: get_arena_pointer32, free_arena_header.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `Address` | `DWORD` | **Inferred:** declared with `parmD	Address`, a stack argument. |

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

**Inferred:** 9 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CL, CX, DI, DS, EAX, EBX, ECX, ES, SI, SS |
| Push / pop | 8 / 11 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 37 | import | confirmed |
| [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 479 | call | confirmed |
| [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 488 | call | confirmed |
| [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 496 | call | confirmed |
| [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 973 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 54 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 78 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 31 | import | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 385 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 387 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 414 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 427 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 459 | call | confirmed |
| [ginit](/functions/win31-core-kernel/ginit-58a660b8) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 482 | call | confirmed |
| [PreallocArena](/functions/win31-core-kernel/preallocarena-86fd9e8d) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 2591 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 37
externNP get_physical_address
externNP set_physical_address
externNP alloc_arena_header
externNP free_arena_header
externNP get_blotto
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 479
	mov	si, di			; ESI has WIN386 handle
	xor	edi, edi
	cCall	alloc_arena_header,<ebx>
	mov	ecx, eax		; First not there arena
	mov	[ecx].pga_size, edi
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 488
	mov	[ecx].pga_lrunext, esi	; Save WIN386 handle here
	mov	[ecx].pga_lruprev, edi
	cCall	alloc_arena_header,<ebx>
	mov	[eax].pga_size, edx	; Free block
	push	ebx			; Save address
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 496
	mov	[ebx].pga_prev, ecx
	mov	[ebx].pga_owner, di
	cCall	alloc_arena_header,<edx>
	mov	edx, eax
	mov	[ebx].pga_next, edx
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 973
	mov	eax, ds:[esi].pga_address
	add	eax, edx
	cCall	alloc_arena_header,<eax>

	inc	[di].hi_count		; Adding new arena entry
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 54
externNP get_rover_232
externNP AssociateSelector32
externNP alloc_arena_header
externNP free_arena_header
externNP mark_sel_NP
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 78
externNP get_physical_address
externNP pdref
externNP alloc_arena_header
externNP free_arena_header
externNP PreAllocArena
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 31
externNP set_selector_address32
externNP set_selector_limit32
externNP alloc_arena_header
externNP AssociateSelector32
externNP alloc_data_sel
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 385
	mov	ecx, eax
	pop	esi				; Sentinel address
	cCall	alloc_arena_header,<esi>	; Sentinel
	mov	esi, eax
	cCall	alloc_arena_header,<edi>	; BurgerMaster
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 387
	cCall	alloc_arena_header,<esi>	; Sentinel
	mov	esi, eax
	cCall	alloc_arena_header,<edi>	; BurgerMaster
	mov	BurgerMaster_arena, eax
	mov	ds:[eax].pga_handle, ds		; Save selector in handle field
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 414
	mov	eax, ds:[esi].pga_address
;;;	add	eax, ecx
	cCall	alloc_arena_header,<eax>
	mov	edi, eax			; Free block arena in EDI
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 427
	and	al, GA_MASK_BYTES
	push	eax
	cCall	alloc_arena_header,<eax>
	mov	new_last_arena, eax	; Save it away
	pop	ebx
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 459
endif
	push	eax
	cCall	alloc_arena_header, <eax>
	mov	ds:[eax].pga_size, ebx	; Record size
	mov	allocated_arena, eax
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 482
	add	eax, GA_ALIGN_BYTES
	and	al, GA_MASK_BYTES
	cCall	alloc_arena_header, <eax>
	mov	edi, eax
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 2591
	push	ds
	push	eax
	cCall	alloc_arena_header,<eax>
	call	SetKernelDSProc
	ReSetKernelDS
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_arena_pointer32](/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2659 | call | confirmed |
| [free_arena_header](/functions/win31-core-kernel/free-arena-header-aefa8bf8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2690 | call | confirmed |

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
