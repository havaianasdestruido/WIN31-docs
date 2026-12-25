---
title: "set_physical_address (KERNEL) (3PROTECT.ASM)"
description: "set_physical_address is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1539) that stores a value. Signature, definition, callers and call…"
keywords:
  - "set_physical_address"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/set-physical-address-4f0e9f7a"
sidebar_label: "set_physical_address"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"set_physical_address is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1539) that stores a value. Signature, definition, callers and call\\u2026\",\"headline\":\"set_physical_address (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"set_physical_address, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/set-physical-address-4f0e9f7a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/set-physical-address-4f0e9f7a\",\"name\":\"set_physical_address\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"set_physical_address\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# set_physical_address

set_physical_address is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1539) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L1539) |
| Lines | 1539-1583 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	set_physical_address,<PUBLIC,NEAR>,<bx,di>
```
## Full definition

```nasm
cProc	set_physical_address,<PUBLIC,NEAR>,<bx,di>
	parmW	selector
cBegin
	push	ecx
	mov	bx, selector
	CheckLDT bl
	lsl	ecx, ebx
if KDEBUG
	jz	short spa_ok
	int 3
spa_ok:
endif
	Limit_To_Selectors	ecx

	mov	di, cx
	mov	cx, dx			; CX:DX has new address
	mov	dx, ax

	push	ds
	push	bx
if ROM
	SetKernelDS
	mov	ds, gdtdsc
	assumes ds, nothing
else
	mov	ds, gdtdsc
set_bases:

	and	bl, not 7
	mov	ds:[bx].dsc_lbase, dx
	mov	ds:[bx].dsc_mbase, cl
	mov	ds:[bx].dsc_hbase, ch

	lea	bx, [bx+DSC_LEN]	; On to next selector
	inc	cx			; Add 64k to base
	dec	di
	jnz	set_bases

	pop	bx
	pop	ds
endif
	mov	ax, dx			; Restore AX and DX
	mov	dx, cx
	pop	ecx
cEnd
```
## Description

- **Inferred:** 45 lines of masm-win assembly. The body contains 0 call/jump instructions and references 11 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 2 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 2 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, CH, CL, CX, DI, DS, DX, EBX, ECX |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 33 | import | confirmed (ambiguous name) |
| [gzero](/functions/win31-core-kernel/gzero-34f1286a) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1126 | call | confirmed (ambiguous name) |
| [CCCC](/functions/win31-core-kernel/cccc-0a13cd10) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1480 | call | confirmed (ambiguous name) |
| [check_this_space](/functions/win31-core-kernel/check-this-space-d7db3395) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1636 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 48 | import | confirmed (ambiguous name) |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 840 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 84 | import | confirmed (ambiguous name) |
| [GlobalReAllocHuge](/functions/win31-core-kernel/globalreallochuge-3cc8d1ea) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1645 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 43 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 696 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 45 | import | confirmed (ambiguous name) |
| [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 477 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 661 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 36 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 28 | import | confirmed (ambiguous name) |
| [set_selector_address32](/functions/win31-core-kernel/set-selector-address32-d67782ac) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1610 | call | confirmed |
| [check_for_alias](/functions/win31-core-kernel/check-for-alias-00be67e7) | [WIN31/CORE/KERNEL/ALIASES.ASM](/files/win31-core-kernel/aliases-asm-6405b9ad) | 257 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 254 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 632 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 970 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 55 | import | confirmed (ambiguous name) |
| [Shrink](/functions/win31-core-kernel/shrink-ddd60417) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 154 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 33

externNP get_physical_address
externNP set_physical_address
externNP alloc_data_sel
externNP set_sel_limit
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1126
	cCall	get_physical_address,<es>	;update selector to next
	inc	dl				;  64k block
	cCall	set_physical_address,<es>
	pop	es				;reload it with new base
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1480
	cCall	get_physical_address,<es>	;update selector to next
	inc	dl				;  64k block
	cCall	set_physical_address,<es>
	pop	es				;reload it with new base
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1636
	cCall	get_physical_address,<es>	;update selector to next
	inc	dl				;  64k block
	cCall	set_physical_address,<es>
	pop	es				;reload it with new base
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 48
externNP get_arena_pointer
externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
externNP get_rover_2
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 840
	cCall	check_for_alias,<si,dx,ax>
endif
	cCall	set_physical_address,<si>	; Update source selector array

	pop	ds			; Restore DS (it might be different)
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 84
externNP cmp_sel_address
externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
externNP alloc_data_sel
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1645
	mov	es:[di].sae_sel,ax
	cCall	get_physical_address,<ax>
	cCall	set_physical_address,<handle>
	mov	ax,handle
	jmps	grh_exit
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 43

externNP get_physical_address
externNP set_physical_address
externNP alloc_sel
externNP alloc_data_sel_above
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 696

ra_ra:	cCall	get_physical_address,<bx>
	cCall	set_physical_address,<oldhMem>
	cCall	get_arena_pointer,<hMem>
	INT3_ANCIENT
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 45

externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
externNP alloc_data_sel
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 477
	and	ax,GA_MASK_BYTES

	cCall	set_physical_address,<bx>
	mov	si,bx				;si -> initial sentinel
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 661
	and	ax, GA_MASK_BYTES

	cCall	set_physical_address, <bx>
	mov	si, bx				; first sentinal
	mov	bx, 10h				; just an arena
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 36

externNP get_physical_address
externNP set_physical_address
externNP alloc_arena_header
externNP free_arena_header
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 28

externNP get_physical_address
externNP set_physical_address
externNP set_selector_address32
externNP set_selector_limit32
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1610
	mov	dx, addr.sel
	mov	ax, addr.off
	cCall	set_physical_address,<selector>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/ALIASES.ASM, line 257
	mov	dx,new_address.hi
	mov	ax,new_address.lo
	cCall	set_physical_address,<bx>
cfa_exit:
	popf
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 254
externNP alloc_data_sel
externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
externNP free_sel
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 632
	smov	ss, ds
	mov	sp, dataOFFSET gmove_stack
	cCall	set_physical_address,<prev_gmove_SS>
	xor	ax, ax
	xchg	ax, prev_gmove_SS
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 970
	smov	ss, ds
	mov	sp, OFFSET gmove_stack
	cCall	set_physical_address,<prev_gmove_SS>
	push	bx
	mov	bx, si
```

<details>
<summary>2 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 55
endif
externNP get_physical_address
externNP set_physical_address
externNP get_rover_2
```

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 154
	assumes	ds, nothing
	pop	es
	cCall	set_physical_address,<ds>
	pop	dx
	call	BigMove			; move it on down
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
