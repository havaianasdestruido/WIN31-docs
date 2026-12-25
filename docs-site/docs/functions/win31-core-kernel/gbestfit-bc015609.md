---
title: "gbestfit (KERNEL)"
description: "gbestfit is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 894) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gbestfit"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gbestfit-bc015609"
sidebar_label: "gbestfit"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gbestfit is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 894) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gbestfit (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gbestfit, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gbestfit-bc015609\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gbestfit-bc015609\",\"name\":\"gbestfit\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gbestfit\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gbestfit

gbestfit is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 894) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GCOMPAC.ASM#L894) |
| Lines | 894-923 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gbestfit,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gbestfit,<PUBLIC,NEAR>
cBegin nogen
	push	es
	push	cx
	xor	si,si			; Have not found anything yet
	xor	ax, ax			; largest block so far
	mov	dx,es:[di].ga_size	; Compute max size to look for
gbfloop:
	cmp	es:[di].ga_owner,di	; Is this block busy?
	je	gbfnext			; No, continue
	cmp	es:[di].ga_size,dx	; Yes, is block bigger than max size?
	ja	gbfnext			; Yes, continue
	call	gmoveable		; Yes, is it moveable
	jz	gbfnext			; No, continue
	cmp	es:[di].ga_size,ax	; Is it bigger than the largest so far?
	jbe	gbfnext			; No, continue
gbf1st:
	mov	si,es			; Yes, remember biggest block
	mov	ax,es:[di].ga_size	; ...and size
gbfnext:
	mov	es,es:[bx]		; Skip past this block
	loop	gbfloop
	pop	cx			; All done looking
	pop	es
	or	si,si			; Did we find a block?
	jz	gbestfit1		; No, return with Z flag
	call	gmovebusy		; Yes, move it into free block
gbestfit1:
	ret
cEnd nogen
```
## Description

- **Inferred:** 30 lines of masm-win assembly. The body contains 2 call/jump instructions and references 7 registers.
- Calls: gmoveable, gmovebusy.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 5 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 5 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DX, ES, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 287 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 287
best_it:
	push	dx
	call	gbestfit
	pop	dx
	jnz	best_it			; Useless to gslide anymore.
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gmoveable](/functions/win31-core-kernel/gmoveable-9a70a868) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 906 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 920 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-1dd8d74d) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-bf337728) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-9a70a868) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gdiscard](/functions/win31-core-kernel/gdiscard-dd6c8430) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) — WIN31/CORE/KERNEL/2GCOMPAC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
