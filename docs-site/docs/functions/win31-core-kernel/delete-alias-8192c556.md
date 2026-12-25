---
title: "delete_alias (KERNEL)"
description: "delete_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 92) that destroys or releases an object. Signature, definition, callers and…"
keywords:
  - "delete_alias"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/delete-alias-8192c556"
sidebar_label: "delete_alias"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"delete_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 92) that destroys or releases an object. Signature, definition, callers and\\u2026\",\"headline\":\"delete_alias (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"delete_alias, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/delete-alias-8192c556\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/delete-alias-8192c556\",\"name\":\"delete_alias\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"delete_alias\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# delete_alias

delete_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 92) that destroys or releases an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/ALIASES.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ALIASES.ASM#L92) |
| Lines | 92-115 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	delete_alias,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	delete_alias,<PUBLIC,NEAR>
cBegin
;	int	3
	SetKernelDS ES
	mov	es,sel_alias_array
	xor	di,di
	mov	cx,es:[di].sa_size
	shr	cx,1
	mov	di, SIZE SASTRUC
	and	al,NOT 07h		; remove RPL bits
da_keep_looking:
	repnz	scasw
	jcxz	da_exit
	.errnz	sae_sel - 0
	.errnz	sae_alias - 2
	.errnz	(SIZE SASTRUC) - 4
	test	di,2			; we avoid problems this way
	jnz	da_keep_looking
	sub	di,4
	xor	ax,ax
	mov	es:[di].sae_alias,ax
	mov	es:[di].sae_sel,ax
da_exit:
cEnd
```
## Description

- **Inferred:** 24 lines of masm-win assembly. The body contains 0 call/jump instructions and references 5 registers.

### Parameters

This definition takes no parameters.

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
| Registers referenced | AL, AX, CX, DI, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 92 | import | confirmed |
| [GlobalFreeHuge](/functions/win31-core-kernel/globalfreehuge-d0995df5) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1691 | call | confirmed |
| [IFreeSelector](/functions/win31-core-kernel/ifreeselector-e5875439) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 760 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 92
if ALIASES
externNP add_alias
externNP delete_alias
externNP get_alias_from_original
externNP get_original_from_alias
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1691
	push	bx
	push	ax
	call	delete_alias
	pop	ax			; wastes a couple of bytes
	cCall	FreeSelector,<ax>
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 760
if ALIASES
	mov	ax,selector
	call	delete_alias
endif
	xor	ax, ax
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [add_alias](/functions/win31-core-kernel/add-alias-d0220cfe) — WIN31/CORE/KERNEL/ALIASES.ASM
- [get_alias_from_original](/functions/win31-core-kernel/get-alias-from-original-8ce17e12) — WIN31/CORE/KERNEL/ALIASES.ASM
- [get_original_from_alias](/functions/win31-core-kernel/get-original-from-alias-06f9ebbe) — WIN31/CORE/KERNEL/ALIASES.ASM
- [check_for_alias](/functions/win31-core-kernel/check-for-alias-00be67e7) — WIN31/CORE/KERNEL/ALIASES.ASM
- [wipe_out_alias](/functions/win31-core-kernel/wipe-out-alias-6aa0b75b) — WIN31/CORE/KERNEL/ALIASES.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
