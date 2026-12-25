---
title: "wipe_out_alias (KERNEL)"
description: "wipe_out_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 287) that performs a specific step of the subsystem it belongs to."
keywords:
  - "wipe_out_alias"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/wipe-out-alias-6aa0b75b"
sidebar_label: "wipe_out_alias"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"wipe_out_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 287) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"wipe_out_alias (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"wipe_out_alias, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/wipe-out-alias-6aa0b75b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/wipe-out-alias-6aa0b75b\",\"name\":\"wipe_out_alias\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"wipe_out_alias\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# wipe_out_alias

wipe_out_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 287) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/ALIASES.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ALIASES.ASM#L287) |
| Lines | 287-301 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	wipe_out_alias,<PUBLIC,NEAR>,<dx,di>
```
## Full definition

```nasm
cProc	wipe_out_alias,<PUBLIC,NEAR>,<dx,di>
cBegin
;	 int	 3
	mov	ax,dx
	call	get_alias_from_original
	or	bx,bx
	jz	woa_exit
;	 int	 3
	xor	ax,ax
	mov	es:[di].sae_sel,ax
	xchg	es:[di].sae_alias,ax
	cCall	FreeSelector,<ax>
woa_exit:

cEnd
```
## Description

- **Inferred:** 15 lines of masm-win assembly. The body contains 1 call/jump instructions and references 5 registers.
- Calls: get_alias_from_original.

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
| Registers referenced | AX, BX, DI, DX, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 95 | import | confirmed |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 444 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 95
externNP get_alias_from_original
externNP get_original_from_alias
externNP wipe_out_alias
endif
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 444

if ALIASES
	call	wipe_out_alias
endif
	push	dx
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_alias_from_original](/functions/win31-core-kernel/get-alias-from-original-8ce17e12) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 291 | call | confirmed |

## Related functions

- [add_alias](/functions/win31-core-kernel/add-alias-d0220cfe) — WIN31/CORE/KERNEL/ALIASES.ASM
- [delete_alias](/functions/win31-core-kernel/delete-alias-8192c556) — WIN31/CORE/KERNEL/ALIASES.ASM
- [get_alias_from_original](/functions/win31-core-kernel/get-alias-from-original-8ce17e12) — WIN31/CORE/KERNEL/ALIASES.ASM
- [get_original_from_alias](/functions/win31-core-kernel/get-original-from-alias-06f9ebbe) — WIN31/CORE/KERNEL/ALIASES.ASM
- [check_for_alias](/functions/win31-core-kernel/check-for-alias-00be67e7) — WIN31/CORE/KERNEL/ALIASES.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
