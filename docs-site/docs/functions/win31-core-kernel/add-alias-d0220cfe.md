---
title: "add_alias (KERNEL)"
description: "add_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 26) that performs a specific step of the subsystem it belongs to."
keywords:
  - "add_alias"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/add-alias-d0220cfe"
sidebar_label: "add_alias"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"add_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 26) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"add_alias (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"add_alias, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/add-alias-d0220cfe\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/add-alias-d0220cfe\",\"name\":\"add_alias\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"add_alias\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# add_alias

add_alias is an assembly entry point in WIN31/CORE/KERNEL/ALIASES.ASM (line 26) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/ALIASES.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ALIASES.ASM#L26) |
| Lines | 26-68 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	add_alias,<PUBLIC,NEAR>,<ax>
```
## Full definition

```nasm
cProc	add_alias,<PUBLIC,NEAR>,<ax>

cBegin
	SetKernelDS ES
	mov	dx,ax
	mov	es,sel_alias_array
	UnSetKernelDS ES
aa_look:
	mov	cx,es:[sa_size]
	shr	cx,1
	mov	di, SIZE SASTRUC
	xor	ax,ax
	repnz	scasw
	jcxz	aa_grow
	and	bl,NOT 07h		; remove RPL bits
	and	dl,NOT 07h		; remove RPL bits
	mov	es:[di][-2].sae_sel,bx
	mov	es:[di][-2].sae_alias,dx
	mov	ax,1			; return success
	jmps	aa_exit

aa_grow:
	xor	di,di
	mov	ax,es:[di].sa_size
	add	ax,SIZE SASTRUC + ((SIZE SAENTRY) * 8)
	push	ax
	push	bx
	push	dx
	push	es
	cCall	GlobalRealloc,<es,di,ax,GA_MOVEABLE>
	pop	es
	pop	dx
	pop	bx
	or	ax,ax			; did we get the memory?
	pop	ax
	jz	aa_exit
	sub	ax,SIZE SASTRUC
	mov	es:[di].sa_size,ax	; reset the size
	jmps	aa_look

aa_exit:

cEnd
```
## Description

- **Inferred:** 43 lines of masm-win assembly. The body contains 0 call/jump instructions and references 8 registers.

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, CX, DI, DL, DX, ES |
| Push / pop | 4 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 91 | import | confirmed |
| [GlobalAllocHuge](/functions/win31-core-kernel/globalallochuge-1836e8aa) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1588 | call | confirmed |
| [GlobalAllocHuge](/functions/win31-core-kernel/globalallochuge-1836e8aa) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1591 | call | confirmed |
| [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 517 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 91
externNP MyGetAppCompatFlags
if ALIASES
externNP add_alias
externNP delete_alias
externNP get_alias_from_original
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1588
	mov	hAlias,ax
	mov	bx,hMem
	call	add_alias		; the key point!
	mov	bx,ax
	mov	ax,maxsegs		; the only way to remember
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1591
	mov	bx,ax
	mov	ax,maxsegs		; the only way to remember
	call	add_alias		;  the number of selectors
	mov	cx,nbytes.hi
	mov	bx,nbytes.lo
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 517
	jz	ada_nope
	mov	bx,data_selector
	call	add_alias
ada_nope:
endif
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [delete_alias](/functions/win31-core-kernel/delete-alias-8192c556) — WIN31/CORE/KERNEL/ALIASES.ASM
- [get_alias_from_original](/functions/win31-core-kernel/get-alias-from-original-8ce17e12) — WIN31/CORE/KERNEL/ALIASES.ASM
- [get_original_from_alias](/functions/win31-core-kernel/get-original-from-alias-06f9ebbe) — WIN31/CORE/KERNEL/ALIASES.ASM
- [check_for_alias](/functions/win31-core-kernel/check-for-alias-00be67e7) — WIN31/CORE/KERNEL/ALIASES.ASM
- [wipe_out_alias](/functions/win31-core-kernel/wipe-out-alias-6aa0b75b) — WIN31/CORE/KERNEL/ALIASES.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
