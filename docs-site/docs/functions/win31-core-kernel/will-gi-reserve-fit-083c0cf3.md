---
title: "will_gi_reserve_fit (KERNEL) (3GMOREME.ASM)"
description: "will_gi_reserve_fit is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 403) that performs a specific step of the subsystem it belongs to."
keywords:
  - "will_gi_reserve_fit"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3"
sidebar_label: "will_gi_reserve_fit"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"will_gi_reserve_fit is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 403) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"will_gi_reserve_fit (KERNEL) (3GMOREME.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"will_gi_reserve_fit, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3\",\"name\":\"will_gi_reserve_fit\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"will_gi_reserve_fit\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# will_gi_reserve_fit

will_gi_reserve_fit is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 403) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMOREME.ASM#L403) |
| Lines | 403-431 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	will_gi_reserve_fit,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	will_gi_reserve_fit,<PUBLIC,NEAR>
cBegin nogen

	push	esi

	mov	esi, [di].phi_last
	mov	esi, [esi].pga_prev		     ; skip sentinal

does_it_fit:
	mov	esi, [esi].pga_prev		    ; do first to skip nothere
	cmp	[esi].pga_owner, di		    ; is it free?
	je	short ok_thisll_fit
	test	[esi].pga_flags, GA_DISCCODE	    ; is it code?
	jz	short nope_wont_fit
ok_thisll_fit:
	cmp	eax, [esi].pga_address		    ; do we have enough
	jb	short does_it_fit

it_all_fits:
	clc					    ; return excellent!
	pop	esi
	ret

nope_wont_fit:
	stc					    ; return heinous!
	pop	esi
	ret

cEnd nogen
```
## Description

- **Inferred:** 29 lines of masm-win assembly. The body contains 0 call/jump instructions and references 3 registers.

### Parameters

This definition takes no parameters.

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
| Registers referenced | DI, EAX, ESI |
| Push / pop | 1 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 322 | call | confirmed |
| [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 331 | call | confirmed |
| [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 343 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 322
endif

	call	will_gi_reserve_fit
	jnc	short new_okay
```

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 331
	mov	eax, ds:[eax].pga_address
	sub	eax, new_size
	call	will_gi_reserve_fit
	jnc	short new_okay
```

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 343
	pop	edx
	pop	eax
	call	will_gi_reserve_fit
	jnc	short new_okay
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [genter](/functions/win31-core-kernel/genter-fd4a2bd4) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gleave](/functions/win31-core-kernel/gleave-b0c9eb10) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gavail](/functions/win31-core-kernel/gavail-79947fae) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gnotify](/functions/win31-core-kernel/gnotify-66132465) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [MemoryFreed](/functions/win31-core-kernel/memoryfreed-fd80bf71) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-19349741) — WIN31/CORE/KERNEL/3GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
