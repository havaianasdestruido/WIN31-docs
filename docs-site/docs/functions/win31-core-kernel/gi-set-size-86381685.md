---
title: "gi_set_size (KERNEL)"
description: "gi_set_size is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 423) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gi_set_size"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gi-set-size-86381685"
sidebar_label: "gi_set_size"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gi_set_size is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 423) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gi_set_size (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gi_set_size, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gi-set-size-86381685\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gi-set-size-86381685\",\"name\":\"gi_set_size\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gi_set_size\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gi_set_size

gi_set_size is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 423) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEMINI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEMINI.ASM#L423) |
| Lines | 423-439 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | internal |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
gi_set_size	proc	near
```
## Full definition

```nasm
gi_set_size	proc	near

	cCall	get_physical_address, <es:[di].ga_next>
	mov	bx, ax
	mov	cx, dx
	cCall	get_physical_address, <es>
	sub	bx, ax
	sbb	cx, dx
rept 4
	shr	cx, 1
	rcr	bx, 1
endm
	dec	bx
	mov	es:[di].ga_size, bx
	ret

gi_set_size	endp
```
## Description

- **Inferred:** 17 lines of masm-win assembly. The body contains 2 call/jump instructions and references 6 registers.
- Calls: get_physical_address.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the PROC convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | MASM PROC: near |
| Attributes | near |
| Registers referenced | AX, BX, CX, DI, DX, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 425 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 428 | call | confirmed |

## Related functions

- [GlobalPigAll](/functions/win31-core-kernel/globalpigall-9e286ddc) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [Find_DPMI_block](/functions/win31-core-kernel/find-dpmi-block-e4fb5a7a) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [ginit](/functions/win31-core-kernel/ginit-9726e472) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [init_alias_list](/functions/win31-core-kernel/init-alias-list-bf653d8d) — WIN31/CORE/KERNEL/2GMEMINI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
