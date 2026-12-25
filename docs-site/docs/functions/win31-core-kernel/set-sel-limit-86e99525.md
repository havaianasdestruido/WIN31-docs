---
title: "set_sel_limit (KERNEL)"
description: "set_sel_limit is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1251) that stores a value. Signature, definition, callers and call sites for…"
keywords:
  - "set_sel_limit"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/set-sel-limit-86e99525"
sidebar_label: "set_sel_limit"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"set_sel_limit is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1251) that stores a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"set_sel_limit (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"set_sel_limit, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/set-sel-limit-86e99525\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/set-sel-limit-86e99525\",\"name\":\"set_sel_limit\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"set_sel_limit\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# set_sel_limit

set_sel_limit is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1251) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L1251) |
| Lines | 1251-1319 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	set_sel_limit,<PUBLIC,NEAR>,<ax,bx,dx>
```
## Full definition

```nasm
cProc	set_sel_limit,<PUBLIC,NEAR>,<ax,bx,dx>
	parmW	selector
	localV	DscBuf,DSC_LEN
cBegin

	push	es
	push	di

	push	bx			; Get existing descriptor
	smov	es, ss
	lea	di, DscBuf
	mov	bx, selector
	CheckLDT bl

	push	ds			; Get Descriptor
	mov	ds, gdtdsc
	push	si
	mov	si, bx
	and	si, not 7
	MovsDsc
	lea	di, [di-DSC_LEN]	; Restore DI
	pop	si
	pop	ds
	pop	bx

	mov	dx, word ptr [DscBuf.dsc_access]
	and	dh, 0F0h		; Zap old hlimit bits

	sub	bx, 1			; Turn length into linit
	sbb	cx, 0
	and	cx, 0Fh			; Get bits 19:16 of new limit
	or	dh, cl			; Set new hlimit bits

	mov	word ptr DscBuf.dsc_access, dx
	mov	DscBuf.dsc_limit, bx
	mov	bx, Selector

	jcxz	ssl_set_limit1		; Only one, fast out

	inc	cx			; Turn CX into selector count
	call	fill_in_selector_array
	jmps	ssl_done

ssl_set_limit1:					; Fast out for one only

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

ssl_done:
	pop	di
	pop	es

	smov	ss,ss				; It might be SS we're changing
cEnd
```
## Description

- **Inferred:** 69 lines of masm-win assembly. The body contains 2 call/jump instructions and references 12 registers.
- Calls: fill_in_selector_array, CheckROMSelector.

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
| Registers referenced | AX, BL, BX, CL, CX, DH, DI, DS, DX, ES, SI, SS |
| Push / pop | 7 / 7 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 35 | import | confirmed (ambiguous name) |
| [gzero](/functions/win31-core-kernel/gzero-34f1286a) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1117 | call | confirmed (ambiguous name) |
| [CCCC](/functions/win31-core-kernel/cccc-0a13cd10) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1471 | call | confirmed (ambiguous name) |
| [check_this_space](/functions/win31-core-kernel/check-this-space-d7db3395) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1627 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 49 | import | confirmed (ambiguous name) |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 746 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 85 | import | confirmed (ambiguous name) |
| [GlobalAllocHuge](/functions/win31-core-kernel/globalallochuge-1836e8aa) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1594 | call | confirmed (ambiguous name) |
| [GlobalFreeHuge](/functions/win31-core-kernel/globalfreehuge-d0995df5) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1685 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 47 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 616 | call | confirmed (ambiguous name) |
| [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 806 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 46 | import | confirmed (ambiguous name) |
| [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 482 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 665 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 58 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 255 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 974 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 35
externNP set_physical_address
externNP alloc_data_sel
externNP set_sel_limit
externNP free_sel
externNP get_blotto
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1117
	mov	bx,cx			;  a limit of 64k - it might be higher
	inc	cx			;  which would cause set_physical_adr
	cCall	set_sel_limit,<es>	;  to destroy following descriptors.
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1471
	mov	bx,cx			;  a limit of 64k - it might be higher
	inc	cx			;  which would cause set_physical_adr
	cCall	set_sel_limit,<es>	;  to destroy following descriptors.
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1627
	mov	bx,cx			;  a limit of 64k - it might be higher
	inc	cx			;  which would cause set_physical_adr
	cCall	set_sel_limit,<es>	;  to destroy following descriptors.
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 49
externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
externNP get_rover_2
externNP cmp_sel_address
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 746

	push	cx
	cCall	set_sel_limit,<di>	; Set destination selector array
	pop	cx
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 85
externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
externNP alloc_data_sel
externFP FreeSelector
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1594
	mov	cx,nbytes.hi
	mov	bx,nbytes.lo
	cCall	set_sel_limit,<hAlias>
	mov	ax,hAlias
	jmps	gah_exit
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1685
	mov	cx,bx
	mov	bx,0FFFFh
	cCall	set_sel_limit,<ax>
	mov	dx,ax
	mov	ax,handle
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 47
externNP alloc_data_sel_above
externNP pdref
externNP set_sel_limit
externNP mark_sel_PRESENT
externNP mark_sel_NP
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 616
	rcl	cx,1
ENDM
	cCall	set_sel_limit, <es:[di].ga_handle>

	pop	cx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 806

	Handle_To_Sel	al
	cCall	set_sel_limit,<ax>
ra_free:
	inc	dx			; Test for small shrinkage
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 46
externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
externNP alloc_data_sel
externNP get_arena_pointer
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 482
	mov	bx,10h				;set initial selector to
	xor	cx,cx				;  be just 1 arena long
	cCall	set_sel_limit,<si>

; Setup selector to second arena (the free block)
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 665
	mov	bx, 10h				; just an arena
	xor	cx, cx
	cCall	set_sel_limit, <si>

if ROM	;----------------------------------------------------------------
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 58
externFP IAllocCStoDSAlias
externNP pdref
externNP set_sel_limit
externNP set_selector_limit32
externNP set_selector_address32
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 255
externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
externNP free_sel
externFP set_discarded_sel_owner
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 974
	mov	bx, si
	xor	cx, cx			; cx:bx=stack len (for set_sel_limit)
	cCall	set_sel_limit,<prev_gmove_SS>
	pop	bx
	xor	ax, ax
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-7e5cf2ab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1291 | call | confirmed |
| [CheckROMSelector](/functions/win31-core-kernel/checkromselector-d689faaf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1309 | call | confirmed |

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
