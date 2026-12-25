---
title: "gfirstfit (KERNEL)"
description: "gfirstfit is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 588) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gfirstfit"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gfirstfit-bc9100be"
sidebar_label: "gfirstfit"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gfirstfit is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 588) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gfirstfit (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gfirstfit, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gfirstfit-bc9100be\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gfirstfit-bc9100be\",\"name\":\"gfirstfit\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gfirstfit\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gfirstfit

gfirstfit is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 588) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GCOMPAC.ASM#L588) |
| Lines | 588-643 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gfirstfit,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gfirstfit,<PUBLIC,NEAR>
cBegin nogen
	CheckKernelDS	fs
	ReSetKernelDS	fs
	push	ecx
	mov	edx, esi		; Save free block

gbfrestart:
	call	PreAllocArena		; Abort if no free arenas
	jz	short gbfabort
	mov	eax,ds:[edx].pga_size	; Compute max size to look for
	jmps	gbfnext

gbfloop:
	cmp	ds:[esi].pga_owner,di	; Is this block busy?
	je	short gbfnext		; No, continue
	cmp	ds:[esi].pga_size,eax	; Yes, is block bigger than max size?
	ja	short gbfnext		; Yes, continue
	cmp	ds:[esi].pga_owner,GA_NOT_THERE	; Is this even here?
	je	short gbfnext		; No, continue
	call	gmoveable		; Yes, is it moveable
	jnz	short gbffound
gbfnext:				; No, continue
	mov	esi, ds:[esi+ebx]	; Skip past this block
	cmp	esi, ds:[esi+ebx]	; Sentinel?
	jne	gbfloop

gbfabort:
	mov	esi, edx		; Return original free block in ESI
	jmps	gbestfit1		; Nothing found!

gbffound:
	xchg	edx, esi		; Source of move
	call	gmovebusy		; Yes, move it into free block
	mov	NextCandidate, -1
	call	gpagingcandidate
	mov	NextCandidate, -1
	xchg	esi, edx		; Put free block in esi
	call	gwin386discard
	xchg	esi, edx

	cmp	edx, ds:[esi+ebx]	; Blocks adjacent?
	je	short gbestfit1		; Yes, may have coalesced.
					; Return busy block in ESI

	mov	esi, ds:[esi+ebx]	; Get block after busy block
	cmp	ds:[esi].pga_owner,di	; Is this block busy?
	jne	short gbestfit1		;   Yes, fit was exact
	xchg	edx, esi		; EDX is new free block
	jmps	gbfrestart		; Start search from old busy block

gbestfit1:
	pop	ecx
	ret
	UnSetKernelDS	fs
cEnd nogen
```
## Description

- **Inferred:** 56 lines of masm-win assembly. The body contains 5 call/jump instructions and references 7 registers.
- Calls: PreallocArena, gmoveable, gmovebusy, gpagingcandidate, gwin386discard.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 11 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 11 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | DI, DS, EAX, EBX, ECX, EDX, ESI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 306 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 306
best_it:
	push	edx
	call	gfirstfit
	pop	edx
gchmaxfree:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [PreallocArena](/functions/win31-core-kernel/preallocarena-86fd9e8d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 596 | call | confirmed |
| [gmoveable](/functions/win31-core-kernel/gmoveable-c67805b5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 608 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 621 | call | confirmed |
| [gpagingcandidate](/functions/win31-core-kernel/gpagingcandidate-5475dbeb) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 623 | call | confirmed |
| [gwin386discard](/functions/win31-core-kernel/gwin386discard-0a094cee) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 626 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-cd9ad729) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-8656e537) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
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
