---
title: "pdref (KERNEL)"
description: "pdref is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1827) that performs a specific step of the subsystem it belongs to."
keywords:
  - "pdref"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/pdref-c041c1de"
sidebar_label: "pdref"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"pdref is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1827) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"pdref (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"pdref, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/pdref-c041c1de\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/pdref-c041c1de\",\"name\":\"pdref\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"pdref\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# pdref

pdref is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1827) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L1827) |
| Lines | 1827-1926 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	pdref,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	pdref,<PUBLIC,NEAR>

cBegin nogen
	mov	si, dx
	sel_check si

	or	si, si			; Null handle?
	mov	ax, si
	jz	pd_exit			; yes, return 0

	cCall	GetAccessWord,<dx>	; Get the access bits
	or	ax, ax
	jz	pd_totally_bogus

; We should beef up the check for a valid discarded sel.

	xor	cx,cx
	test	ah, DSC_DISCARDABLE
	jz	pd_not_discardable
	or	cl,GA_DISCARDABLE
						; Discardable, is it code?
	test	al,DSC_CODE_BIT
	jz	pd_not_code
	or	cl,GA_DISCCODE
pd_not_code:

pd_not_discardable:
	test	al,DSC_PRESENT
	jnz	pd_not_discarded

; object discarded

	or	cl,HE_DISCARDED
ife RING-1
	or	si, SEG_RING+1			; Handles are RING 2
else
	or	si, SEG_RING-1			; Handles are RING 2
endif
	cCall	get_arena_pointer,<si>		; get the owner
	mov	bx, ax
	xor	ax,ax
	jmps	pd_exit

pd_not_discarded:
if KDEBUG
	or	si, SEG_RING			; For the sel_check later
endif
	cCall	get_arena_pointer,<si>
	or	ax, ax
	jz	pd_nomatch
	mov	es, ax
	mov	ax, es:[ga_handle]		; The real thing
	mov	si, ax
	cmp	ax, dx				; Quick check - handle in header
	je	pd_match			; matches what we were given?

	test	dl, IS_SELECTOR			; NOW, we MUST have been given
	jz	pd_totally_bogus		; a selector!!
	test	al, GA_FIXED			; Fixed segment?
	jnz	pd_nomatch			; Doesn't match arena header...
	push	ax
	HtoS	al
	cmp	ax, dx				; Selector must match
	pop	ax
	jne	pd_nomatch
pd_match:
	or	cl, es:[ga_flags]
	and	cl, NOT HE_DISCARDED		; same as GA_NOTIFY!!
	test	al, GA_FIXED
	jnz	pd_fixed
	mov	ch, es:[ga_count]
	HtoS	al				; Back to ring 1

pd_exit:
	or	ax,ax
	ret

pd_totally_bogus:
if KDEBUG
	or	dx,dx
	jnz	dref_invalid
pd_null_passed:
endif
	xor	dx,dx

pd_nomatch:					; Handle did not match...
	mov	ax, dx				; Must be an alias...
pd_fixed:
	xor	si, si
	xor	dx, dx
	jmps	pd_exit

if KDEBUG
dref_invalid:
	push	ax
	kerror	ERR_GMEMHANDLE,<gdref: invalid handle>,0,dx
	pop	ax
	jmps	pd_null_passed
endif
cEnd nogen
```
## Description

- **Inferred:** 100 lines of masm-win assembly. The body contains 3 call/jump instructions and references 11 registers.
- Calls: GetAccessWord, get_arena_pointer.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 15 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 15 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BX, CH, CL, CX, DL, DX, ES, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 81 | import | confirmed (ambiguous name) |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 447 | call | confirmed (ambiguous name) |
| [xhandle](/functions/win31-core-kernel/xhandle-fdfc08d0) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 614 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 46 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 313 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 634 | call | confirmed (ambiguous name) |
| [gfree](/functions/win31-core-kernel/gfree-831df788) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 958 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 77 | import | confirmed (ambiguous name) |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 464 | call | confirmed (ambiguous name) |
| [xhandle](/functions/win31-core-kernel/xhandle-fa2015e1) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 628 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 57 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 329 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 633 | call | confirmed (ambiguous name) |
| [gfree](/functions/win31-core-kernel/gfree-2846433f) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 950 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 1949 | import | confirmed (ambiguous name) |
| [xhandle_norip](/functions/win31-core-kernel/xhandle-norip-7e73522e) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 1950 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 81

externNP get_arena_pointer
externNP pdref
externNP cmp_sel_address
externNP get_physical_address
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 447
endif
	push	dx
	call	pdref			; returns dx=handle, ax=selector
	pushf				; save pdref Z flag return
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 614
	push	si

	call	pdref

	mov	dx,ax			; get seg address in DX
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 46
externNP alloc_sel
externNP alloc_data_sel_above
externNP pdref
externNP set_sel_limit
externNP mark_sel_PRESENT
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 313
	mov	owner,cx
	mov	rsize,bx
	call	pdref
	mov	dx,bx			; save owner if discarded
	mov	word ptr mflags,cx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 634
racantmove:
	mov	dx, hMem
	call	pdref

	mov	bx,rsize
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 958

	push	cx
	call	pdref

	pop	dx
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 77
externNP get_arena_pointer32
externNP get_physical_address
externNP pdref
externNP alloc_arena_header
externNP free_arena_header
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 464

	push	dx
	call	pdref			; returns dx=handle, ax=selector
	pushf				; save pdref Z flag return
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 628
	push	dx
	mov	dx,ax
	call	pdref
	xchg	dx,ax			; get seg address in DX
	jz	short xhandle_ret		; invalid or discarded handle
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 57
externNP alloc_data_sel
externFP IAllocCStoDSAlias
externNP pdref
externNP set_sel_limit
externNP set_selector_limit32
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 329
	mov	pgLockSel, 0		; No selector to free yet

	call	pdref
	mov	dx, bx			; save owner if discarded
	mov	word ptr (mflags), cx
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 633
racantmove:
	mov	dx, h
	call	pdref

	mov	ebx,rsize
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 950

	push	cx
	call	pdref
	pop	dx
	jz	short object_discarded
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 1949
	mov	dx,ax
	push	si
externNP pdref
	call	pdref
	xchg	dx,ax			; get seg address in DX
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 1950
	push	si
externNP pdref
	call	pdref
	xchg	dx,ax			; get seg address in DX
	jz	xhandle_ret		; invalid or discarded handle
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetAccessWord](/functions/win31-core-kernel/getaccessword-ed210cd2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1837 | call | confirmed |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1865 | call | confirmed |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1874 | call | confirmed |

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
