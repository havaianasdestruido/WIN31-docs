---
title: "get_original_from_alias (KERNEL)"
description: "get_original_from_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 193) that retrieves a value. Signature, definition, callers and call…"
keywords:
  - "get_original_from_alias"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/get-original-from-alias-06f9ebbe"
sidebar_label: "get_original_from_alias"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"get_original_from_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 193) that retrieves a value. Signature, definition, callers and call\\u2026\",\"headline\":\"get_original_from_alias (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"get_original_from_alias, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-original-from-alias-06f9ebbe\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-original-from-alias-06f9ebbe\",\"name\":\"get_original_from_alias\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"get_original_from_alias\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# get_original_from_alias

get_original_from_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 193) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/ALIASES.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ALIASES.ASM#L193) |
| Lines | 193-220 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	get_original_from_alias,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	get_original_from_alias,<PUBLIC,NEAR>

cBegin nogen
;	int	3
	SetKernelDS ES
	mov	es,sel_alias_array
	xor	di,di
	mov	cx,es:[di].sa_size
	mov	di,SIZE SASTRUC
	shr	cx,1
	and	al,NOT 07h		; remove RPL bits
gofa_keep_looking:
	cld
	repnz	scasw
	xor	bx,bx
	jcxz	gofa_exit
	.errnz	sae_sel - 0
	.errnz	sae_alias - 2
	.errnz	(SIZE SASTRUC) - 4
	test	di,2			; we avoid problems this way
	jnz	gofa_keep_looking
	sub	di,4
;	 int	 3
	mov	bx,es:[di].sae_sel
gofa_exit:
	ret

cEnd nogen
```
## Description

- **Inferred:** 28 lines of masm-win assembly. The body contains 0 call/jump instructions and references 5 registers.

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
| Registers referenced | AL, BX, CX, DI, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 94 | import | confirmed |
| [GlobalReAllocHuge](/functions/win31-core-kernel/globalreallochuge-3cc8d1ea) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1634 | call | confirmed |
| [GlobalFreeHuge](/functions/win31-core-kernel/globalfreehuge-d0995df5) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1688 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 94
externNP delete_alias
externNP get_alias_from_original
externNP get_original_from_alias
externNP wipe_out_alias
endif
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1634
	cmp	bx,nbytes.hi
	jb	grh_error_exit
	call	get_original_from_alias
	push	es
	or	bx,SEG_RING
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1688
	mov	dx,ax
	mov	ax,handle
	call	get_original_from_alias
	push	bx
	push	ax
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [add_alias](/functions/win31-core-kernel/add-alias-d0220cfe) — WIN31/CORE/KERNEL/ALIASES.ASM
- [delete_alias](/functions/win31-core-kernel/delete-alias-8192c556) — WIN31/CORE/KERNEL/ALIASES.ASM
- [get_alias_from_original](/functions/win31-core-kernel/get-alias-from-original-8ce17e12) — WIN31/CORE/KERNEL/ALIASES.ASM
- [check_for_alias](/functions/win31-core-kernel/check-for-alias-00be67e7) — WIN31/CORE/KERNEL/ALIASES.ASM
- [wipe_out_alias](/functions/win31-core-kernel/wipe-out-alias-6aa0b75b) — WIN31/CORE/KERNEL/ALIASES.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
