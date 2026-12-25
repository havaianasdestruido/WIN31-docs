---
title: "init_alias_list (KERNEL)"
description: "init_alias_list is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 989) that initialises state. Signature, definition, callers and call sites…"
keywords:
  - "init_alias_list"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/init-alias-list-bf653d8d"
sidebar_label: "init_alias_list"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"init_alias_list is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 989) that initialises state. Signature, definition, callers and call sites\\u2026\",\"headline\":\"init_alias_list (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"init_alias_list, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/init-alias-list-bf653d8d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/init-alias-list-bf653d8d\",\"name\":\"init_alias_list\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"init_alias_list\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# init_alias_list

init_alias_list is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 989) that initialises state.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEMINI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEMINI.ASM#L989) |
| Lines | 989-1006 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	init_alias_list,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	init_alias_list,<PUBLIC,NEAR>

cBegin nogen
	push	ds
	SetKernelDS
	cCall	GlobalAlloc,<GA_ZEROINIT,0,256>
	or	ax,ax
	jz	ial_exit
	mov	sel_alias_array,ax
	mov	es,ax
	xor	di,di
	mov	es:[di].sa_size,256 - SIZE SASTRUC
	mov	es:[di].sa_allocated,(256 - (SIZE SASTRUC)) / (SIZE SAENTRY)
	mov	ax,1			; signify success
ial_exit:
	pop	ds
	ret
cEnd nogen
```
## Description

- **Inferred:** 18 lines of masm-win assembly. The body contains 0 call/jump instructions and references 4 registers.

### Parameters

This definition takes no parameters.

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
| Registers referenced | AX, DI, DS, ES |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 408 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 408

if ALIASES
	call	init_alias_list
endif
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [GlobalPigAll](/functions/win31-core-kernel/globalpigall-9e286ddc) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [Find_DPMI_block](/functions/win31-core-kernel/find-dpmi-block-e4fb5a7a) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [gi_set_size](/functions/win31-core-kernel/gi-set-size-86381685) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [ginit](/functions/win31-core-kernel/ginit-9726e472) — WIN31/CORE/KERNEL/2GMEMINI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
