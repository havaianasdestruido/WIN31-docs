---
title: "greserve (KERNEL)"
description: "greserve is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 317) that performs a specific step of the subsystem it belongs to."
keywords:
  - "greserve"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/greserve-f88cbfb6"
sidebar_label: "greserve"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"greserve is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 317) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"greserve (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"greserve, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/greserve-f88cbfb6\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/greserve-f88cbfb6\",\"name\":\"greserve\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"greserve\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# greserve

greserve is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 317) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMOREME.ASM#L317) |
| Lines | 317-359 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	greserve,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	greserve,<PUBLIC,FAR>,<si,di>	; FAR because of the gcompact below
	localW	new_size
cBegin
	call	genter
	add	ax, ax			; Double required so caller & callee
	add	ax,GA_ALIGN		;   both fit in memory
	and	al,GA_MASK
	mov	new_size,ax
	mov	si, ax

	mov	cx,[di].gi_reserve	; Get old size.
	jcxz	first_time		; Old size equal to zero?
	call	will_gi_reserve_fit
	jnc	new_okay
try_compacting:
	mov	dx,new_size
	call	gcompact		; Try compacting to get new reserve
	call	will_gi_reserve_fit
	jnc	new_okay

will_not_fit:
	xor	ax,ax
	jmps	gr_exit

first_time:				; Things are strange at first
	mov	bx, ax
	xor	cx, cx
REPT 4
	shl	bx, 1
	rcl	cx, 1
ENDM
	cCall	get_physical_address,<[di].hi_last>
	sub	ax, bx
	sbb	dx, cx			; Address of gi_reserve

new_okay:
	mov	word ptr [di].gi_disfence_lo,ax
	mov	word ptr [di].gi_disfence_hi,dx
	mov	dx,new_size
	mov	[di].gi_reserve,dx
gr_exit:
	call	gleave
cEnd
```
## Description

- **Inferred:** 43 lines of masm-win assembly. The body contains 6 call/jump instructions and references 7 registers.
- Calls: genter, will_gi_reserve_fit, gcompact, get_physical_address, gleave.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 4 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BX, CX, DI, DX, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 10 | import | confirmed (ambiguous name) |
| [CalcMaxNRSeg](/functions/win31-core-kernel/calcmaxnrseg-efc596db) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 579 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 10
;externFP GlobalCompact
externFP GlobalFreeAll
externFP greserve
externFP GetExePtr
externFP FarMyFree
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 579

no_more_tasks:
	call	greserve

not_while_booting:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [genter](/functions/win31-core-kernel/genter-570fa173) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 320 | call | confirmed |
| [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-29116ce5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 329 | call | confirmed |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 333 | call | confirmed |
| [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-29116ce5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 334 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 348 | call | confirmed |
| [gleave](/functions/win31-core-kernel/gleave-3493ee9c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 358 | call | confirmed |

## Related functions

- [genter](/functions/win31-core-kernel/genter-570fa173) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gleave](/functions/win31-core-kernel/gleave-3493ee9c) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gavail](/functions/win31-core-kernel/gavail-6d559557) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-29116ce5) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gnotify](/functions/win31-core-kernel/gnotify-0ee4d18a) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [MemoryFreed](/functions/win31-core-kernel/memoryfreed-d10487cf) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-b3d16ef7) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [SetReserve](/functions/win31-core-kernel/setreserve-6f90d37b) — WIN31/CORE/KERNEL/2GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
