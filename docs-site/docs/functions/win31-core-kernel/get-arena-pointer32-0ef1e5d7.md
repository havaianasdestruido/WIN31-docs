---
title: "get_arena_pointer32 (KERNEL)"
description: "get_arena_pointer32 is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2783) that retrieves a value. Signature, definition, callers and call…"
keywords:
  - "get_arena_pointer32"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7"
sidebar_label: "get_arena_pointer32"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"get_arena_pointer32 is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2783) that retrieves a value. Signature, definition, callers and call\\u2026\",\"headline\":\"get_arena_pointer32 (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"get_arena_pointer32, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7\",\"name\":\"get_arena_pointer32\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"get_arena_pointer32\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# get_arena_pointer32

get_arena_pointer32 is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2783) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L2783) |
| Lines | 2783-2832 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	get_arena_pointer32,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	get_arena_pointer32,<PUBLIC,NEAR>
	parmW	Selector
cBegin
	CheckDS
	push	es
	SetKernelDS es
	push	ebx
	movzx	ebx, Selector
	and	bl, not SEG_RING_MASK
	shr	bx, 1
	cmp	bx, SelTableLen
	jb	short gap_ok
	xor	eax, eax			; Bogus, return null
	jmps	gap_exit
gap_ok:
	add	ebx, SelTableStart
	mov	eax, ds:[ebx]

if ROM
	; hack for ROM-owned selectors.  these do not have arenas
	; but the owner is stored in the low word.  ack ack ack!!
	;
	cmp	eax, 0FFFF0000h
	jb	short @F
	xor	eax, eax
@@:
endif

if KDEBUG
	or	eax, eax
	jz	short gap_exit			; Bogus, return null
	push	si
	mov	si, ds:[eax].pga_handle
	sel_check si
	or	si, si
	jz	short gap32_match		; Boot time...
	sub	ebx, SelTableStart
	shl	bx, 1
	cmp	bx, si
	je	short gap32_match
	xor	eax, eax		; put back in 5 feb 90, alias avoided
;;;	xor	eax, eax			; Removed - may be an alias!
gap32_match:
	pop	si
endif

gap_exit:
	pop	ebx
	pop	es
cEnd
```
## Description

- **Inferred:** 50 lines of masm-win assembly. The body contains 0 call/jump instructions and references 7 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `Selector` | `WORD` | **Inferred:** declared with `parmW	Selector`, a stack argument. |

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
| Registers referenced | BL, BX, DS, EAX, EBX, ES, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 75 | import | confirmed |
| [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 195 | call | confirmed |
| [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 264 | call | confirmed |
| [MyLock](/functions/win31-core-kernel/mylock-1cf8d8f3) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 679 | call | confirmed |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-e32d7d27) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 856 | call | confirmed |
| [IGlobalUnlock](/functions/win31-core-kernel/iglobalunlock-20bedc78) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 910 | call | confirmed |
| [gwire](/functions/win31-core-kernel/gwire-da64450f) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1028 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 66 | import | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 623 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 694 | call | confirmed |
| [pdref](/functions/win31-core-kernel/pdref-9704d28a) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 2037 | call | confirmed |
| [alloc_arena_header](/functions/win31-core-kernel/alloc-arena-header-60d8a037) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 2659 | call | confirmed |
| [far_get_arena_pointer32](/functions/win31-core-kernel/far-get-arena-pointer32-53a3b06f) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 2780 | call | confirmed |
| [GetOwner](/functions/win31-core-kernel/getowner-68ce5edd) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 2848 | call | confirmed |
| [SetOwner](/functions/win31-core-kernel/setowner-bebb217a) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 2884 | call | confirmed |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-e61822ac) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 3254 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 47 | import | confirmed |
| [pdref_norip](/functions/win31-core-kernel/pdref-norip-3f978b19) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 1815 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 50 | import | confirmed |
| [Shrink](/functions/win31-core-kernel/shrink-ddd60417) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 108 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 75
externNP ShrinkHeap

externNP get_arena_pointer32
externNP get_physical_address
externNP pdref
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 195
	mov	si, ax
else
	cCall	get_arena_pointer32,<cx>
	mov	esi,eax
endif
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 264
	mov	cx,[bp].savedCS 	; Yes, make owner same as
	push	eax
	cCall	get_arena_pointer32,<cx>
	cmp	esi,eax
	je	short @F
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 679
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	get_arena_pointer32,<ss:[bx+2]>
	or	eax, eax
	jnz	SHORT got_arena_pointer
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 856
	SetKernelDS es
	mov	ds, pGlobalHeap
	cCall	get_arena_pointer32,<dx> ; Discardable, get its arena
	or	eax, eax
	jz	short GL_exit		; No arena, assume an alias
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 910
	SetKernelDS es
	mov	ds, pGlobalHeap
	cCall	get_arena_pointer32,<handle> ; Discardable, get its arena
	or	eax, eax
	jz	short GU_exit		; No arena, assume an alias
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1028
	pop	bx			; Object handle.
	push	eax			; Return from gsearch
	cCall	get_arena_pointer32,<bx>	; Get arena header, gsearch may
					; have moved the global object!
	mov	esi,eax			; ESI is old block
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 66
externNP FreeSelArray
externNP GrowSelArray
externNP get_arena_pointer32
externNP get_temp_sel
externNP get_blotto
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 623
	mov	cx,h

	cCall	get_arena_pointer32,<cx>
	mov	edx,eax
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 694
free_new:
	HtoS	bl
	cCall	get_arena_pointer32,<bx>	; Get new arena (may have moved)
	mov	esi,eax
	HtoS	cl
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 2037

pd_not_discarded:
	cCall	get_arena_pointer32,<dx>
	mov	esi, eax
	mov	ax, dx
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 2659
	shl	ebx, 16
	mov	bx, cx			; Address of our new arenas
	cCall	get_arena_pointer32,<ds>; Arena of burgermaster
	sub	ebx, [eax].pga_address	; Above present arenas?
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 2780
	parmW	Selector
cBegin
	cCall	get_arena_pointer32,<Selector>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 2848
	GENTER32
	;;;push    eax	    ;; why??? ax gets trashed anyway.
	cCall	get_arena_pointer32,<Selector>
if ROM
	or	eax, eax
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 2884
	GENTER32			; Assume ds not set!
	push	eax
	cCall	get_arena_pointer32,<Selector>
	push	owner
	pop	ds:[eax].pga_owner
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 3254

    mov     bx, hold
    cCall   get_arena_pointer32, <bx>
    or	    eax, eax
    jz	    short crh_bummer_dude
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 47

if pmode32
externNP get_arena_pointer32
else
externNP get_arena_pointer
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 1815

pd_not_discarded:
	cCall	get_arena_pointer32,<dx>
	mov	esi, eax
	mov	ax, dx
```

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 50

if PMODE32
externNP get_arena_pointer32
else
externNP get_arena_pointer
```

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 108
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	get_arena_pointer32,<ax>
	mov	edx, ds:[eax].pga_size
	shr	edx, 4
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
