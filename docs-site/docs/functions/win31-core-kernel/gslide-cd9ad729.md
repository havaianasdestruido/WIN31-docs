---
title: "gslide (KERNEL) (3GCOMPAC.ASM)"
description: "gslide is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 394) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gslide"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gslide-cd9ad729"
sidebar_label: "gslide"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gslide is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 394) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gslide (KERNEL) (3GCOMPAC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gslide, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gslide-cd9ad729\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gslide-cd9ad729\",\"name\":\"gslide\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gslide\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gslide

gslide is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 394) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GCOMPAC.ASM#L394) |
| Lines | 394-415 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gslide,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gslide,<PUBLIC,NEAR>
cBegin nogen
	push	esi
	mov	esi,ds:[ebx+esi]
	mov	edx,esi			; Source of move in EDX
	call	gmoveable
	pop	esi
	jz	short gslide_no_move
	call	gmovebusy		; Handle exact fits etc!!
	call	gpagingcandidate
if KDEBUG
	cmp	edx, ds:[esi+ebx]	; Are we adjacent?
	je	short gslide_adjacent
	int 3
	int 3
gslide_adjacent:
endif
	mov	esi, edx
	or	esi, esi		; ZF = 0
gslide_no_move:
	ret
cEnd nogen
```
## Description

- **Inferred:** 22 lines of masm-win assembly. The body contains 3 call/jump instructions and references 4 registers.
- Calls: gmoveable, gmovebusy, gpagingcandidate.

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
| Registers referenced | DS, EBX, EDX, ESI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 29 | import | confirmed (ambiguous name) |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 206 | call | confirmed (ambiguous name) |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 301 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 29
externNP gcompact
externNP gmovebusy
externNP gslide
externNP galign
externNP gwin386discard
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 206
	mov	ebx, pga_prev		; Sliding backwards
keep_sliding:
	call	gslide
	jnz	keep_sliding
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 301
	jz	short gchmaxfree
	push	edx
	call	gslide
	pop	edx
	jnz	short gchfreefnd
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gmoveable](/functions/win31-core-kernel/gmoveable-c67805b5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 399 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 402 | call | confirmed |
| [gpagingcandidate](/functions/win31-core-kernel/gpagingcandidate-5475dbeb) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 403 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-8656e537) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmb_gmove](/functions/win31-core-kernel/gmb-gmove-99081675) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-c67805b5) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gdiscard](/functions/win31-core-kernel/gdiscard-d5ada713) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc0910c7) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [ShrinkHeap](/functions/win31-core-kernel/shrinkheap-3f5f73a2) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [InnerShrinkHeap](/functions/win31-core-kernel/innershrinkheap-8ebda59a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [UnlinkWin386Block](/functions/win31-core-kernel/unlinkwin386block-09ff85c9) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gpagingcandidate](/functions/win31-core-kernel/gpagingcandidate-5475dbeb) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gwin386discard](/functions/win31-core-kernel/gwin386discard-0a094cee) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [DiscardFreeBlocks](/functions/win31-core-kernel/discardfreeblocks-b535bd37) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [guc_findfree](/functions/win31-core-kernel/guc-findfree-eef9c51f) — WIN31/CORE/KERNEL/3GCOMPAC.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
