---
title: "get_sel (KERNEL)"
description: "get_sel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 663) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "get_sel"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/get-sel-ae779c5c"
sidebar_label: "get_sel"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"get_sel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 663) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"get_sel (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"get_sel, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-sel-ae779c5c\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-sel-ae779c5c\",\"name\":\"get_sel\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"get_sel\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# get_sel

get_sel is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 663) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L663) |
| Lines | 663-726 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	get_sel,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	get_sel,<PUBLIC,NEAR>
cBegin nogen
	call	SetKernelDSProc			; Must call procedure here
	ReSetKernelDS
	push	ax
	push	cx
	xor	ax, ax
	cmp	cx, 1				; One selector only?
	jne	gs_int31
	cmp	temp_sel, ax			; Have one waiting?
	je	gs_int31			;  no, get one
	xchg	temp_sel, ax			; Use the waiting selector
	jmps	gs_got_sel
gs_int31:
	int	31h				; Call WIN386

gs_got_sel:
	mov	si, ax
	and	si, not SEG_RING_MASK

if KDEBUG
	jnz	got_sel
	push	es
	pusha
	kerror	0,<Out of selectors>
	popa
	pop	es
	jmps	gs_exit
got_sel:
endif

	mov	ax, si
	shr	ax, 2
	cmp	ax, SelTableLen		; Make sure we can associate it
	jae	gs_free_sels

gs_exit:
	mov	ds, gdtdsc			; SIDE EFFECT...
	UnSetKernelDS
gs_exit_2:
	pop	cx
	pop	ax
	or	si, si
	ret

gs_free_sels:
	ReSetKernelDS
	cmp	SelTableLen, 0
	je	gs_exit			; Not set yet, so we are ok

	mov	ds, gdtdsc
	UnSetKernelDS
	push	bx
	mov	bx, si			; Could not associate, so free them
	xor	si, si
	or	bl, SEG_RING
as_free:
	DPMICALL 0001h
	lea	bx, [bx+DSC_LEN]
	loop	as_free
	pop	bx
	jmps	gs_exit_2

cEnd nogen
```
## Description

- **Inferred:** 64 lines of masm-win assembly. The body contains 1 call/jump instructions and references 7 registers.
- Calls: SetKernelDSProc.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 8 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 8 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, CX, DS, ES, SI |
| Push / pop | 5 / 5 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 361 | call | confirmed |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 363 | call | confirmed |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 365 | call | confirmed |
| [inner_alloc_selector](/functions/win31-core-kernel/inner-alloc-selector-fefd707e) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 557 | call | confirmed |
| [inner_alloc_selector](/functions/win31-core-kernel/inner-alloc-selector-fefd707e) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 579 | call | confirmed |
| [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-6e0989f5) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 634 | call | confirmed |
| [GrowSelArray](/functions/win31-core-kernel/growselarray-b31b6990) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 850 | call | confirmed |
| [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 900 | call | confirmed |
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 987 | call | confirmed |
| [get_temp_sel](/functions/win31-core-kernel/get-temp-sel-6d9d17a4) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2096 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 361
	assumes ds,nothing
	mov	cx, 1			; Argument to get_sel
	call	get_sel
	mov	kr1dsc, si
	call	get_sel
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 363
	call	get_sel
	mov	kr1dsc, si
	call	get_sel
	mov	blotdsc, si
	call	get_sel
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 365
	call	get_sel
	mov	blotdsc, si
	call	get_sel
	or	si, SEG_RING
	mov	DemandLoadSel, si
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 557
	jnz	as1

	call	get_sel
	jnz	short as_exit		; We got it
	jmps	as_exit1
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 579
	inc	cl			; # selectors

	call	get_sel
	jz	short as_exit1
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 634
cBegin
	mov	cx, nSels
	call	get_sel
	mov	ax, si
	jz	asa_fail
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 850
	je	gsa_done		;  yes, just return!

	call	get_sel			; get a new selector array
	jz	short gsa_nosels
	xchg	si, di			; DI now new array, SI old array
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 900
	push	si
	mov	cx, 1
	call	get_sel
	call	SetKernelDSProc
	ReSetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 987

as_oneonly:
	call	get_sel
	jz	short a_s_exit
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2096
cBegin
	mov	cx, 1
	call	get_sel
	mov	ax, si
	jz	gts_exit
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SetKernelDSProc](/functions/win31-core-kernel/setkerneldsproc-f1e75f25) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 665 | call | confirmed |

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-ee29a05a) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-fa837440) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [inner_alloc_selector](/functions/win31-core-kernel/inner-alloc-selector-fefd707e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-6e0989f5) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IFreeSelector](/functions/win31-core-kernel/ifreeselector-e5875439) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [free_sel](/functions/win31-core-kernel/free-sel-1b7b5a92) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [FreeSelArray](/functions/win31-core-kernel/freeselarray-21c9733c) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [GrowSelArray](/functions/win31-core-kernel/growselarray-b31b6990) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [far_alloc_data_sel](/functions/win31-core-kernel/far-alloc-data-sel-3ba9010e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-7e5cf2ab) — WIN31/CORE/KERNEL/2PROTECT.ASM

There are 57 more functions in [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
