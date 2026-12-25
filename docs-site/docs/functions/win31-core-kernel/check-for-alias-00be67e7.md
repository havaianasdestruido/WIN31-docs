---
title: "check_for_alias (KERNEL)"
description: "check_for_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 242) that validates its input. Signature, definition, callers and call sites…"
keywords:
  - "check_for_alias"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/check-for-alias-00be67e7"
sidebar_label: "check_for_alias"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"check_for_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 242) that validates its input. Signature, definition, callers and call sites\\u2026\",\"headline\":\"check_for_alias (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"check_for_alias, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-for-alias-00be67e7\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-for-alias-00be67e7\",\"name\":\"check_for_alias\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"check_for_alias\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# check_for_alias

check_for_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 242) that validates its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/ALIASES.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ALIASES.ASM#L242) |
| Lines | 242-261 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	check_for_alias,<PUBLIC,NEAR>,<ds,es>
```
## Full definition

```nasm
cProc	check_for_alias,<PUBLIC,NEAR>,<ds,es>

	parmW	selector
	parmD	new_address
cBegin
;	int	3
	pusha
	pushf
	mov	ax,selector
	call	get_alias_from_original
	or	bx,bx
	jz	cfa_exit
;	 int	 3
	mov	dx,new_address.hi
	mov	ax,new_address.lo
	cCall	set_physical_address,<bx>
cfa_exit:
	popf
	popa
cEnd
```
## Description

- **Inferred:** 20 lines of masm-win assembly. The body contains 2 call/jump instructions and references 5 registers.
- Calls: get_alias_from_original, set_physical_address.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |
| `new_address` | `DWORD` | **Inferred:** declared with `parmD	new_address`, a stack argument. |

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
| Registers referenced | AX, BX, DS, DX, ES |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 60 | import | confirmed |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 838 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 60
externNP mark_sel_NP
if ALIASES
externNP check_for_alias
endif
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 838
	pop	ax
if ALIASES
	cCall	check_for_alias,<si,dx,ax>
endif
	cCall	set_physical_address,<si>	; Update source selector array
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_alias_from_original](/functions/win31-core-kernel/get-alias-from-original-8ce17e12) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 251 | call | confirmed |
| [set_physical_address](/functions/win31-core-kernel/set-physical-address-4f0e9f7a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 257 | call | confirmed |

## Related functions

- [add_alias](/functions/win31-core-kernel/add-alias-d0220cfe) — WIN31/CORE/KERNEL/ALIASES.ASM
- [delete_alias](/functions/win31-core-kernel/delete-alias-8192c556) — WIN31/CORE/KERNEL/ALIASES.ASM
- [get_alias_from_original](/functions/win31-core-kernel/get-alias-from-original-8ce17e12) — WIN31/CORE/KERNEL/ALIASES.ASM
- [get_original_from_alias](/functions/win31-core-kernel/get-original-from-alias-06f9ebbe) — WIN31/CORE/KERNEL/ALIASES.ASM
- [wipe_out_alias](/functions/win31-core-kernel/wipe-out-alias-6aa0b75b) — WIN31/CORE/KERNEL/ALIASES.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
