---
title: "gmoveable (KERNEL) (3GCOMPAC.ASM)"
description: "gmoveable is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 868) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gmoveable"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gmoveable-c67805b5"
sidebar_label: "gmoveable"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gmoveable is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 868) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gmoveable (KERNEL) (3GCOMPAC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gmoveable, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmoveable-c67805b5\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmoveable-c67805b5\",\"name\":\"gmoveable\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gmoveable\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gmoveable

gmoveable is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 868) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GCOMPAC.ASM#L868) |
| Lines | 868-891 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gmoveable,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gmoveable,<PUBLIC,NEAR>
cBegin nogen
	test	ds:[esi].pga_handle,GA_FIXED	; If no handle then fixed
	jnz	short gmfixed

	cmp	ds:[esi].pga_count,bh		 ; If locked then fixed
	jne	short  gmfixed

	test	ds:[esi].pga_flags,GA_DISCCODE  ; If discardable code
	jz	short gmnotcode
	cmp	bl,pga_next			; Discardable code can only
	ret					; move up in memory
gmnotcode:
	cmp	[di].gi_reserve,edi		; If no reserved code area?
	je	short gmokay			; Then anything can move up
	cmp	bl,pga_prev			; Otherwise can only move down
	ret					; in memory
gmfixed:
	or	bh,bh				; Return with ZF = 1 if
	ret					; not moveable
gmokay:
	or	esi,esi
	ret
cEnd nogen
```
## Description

- **Inferred:** 24 lines of masm-win assembly. The body contains 0 call/jump instructions and references 6 registers.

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
| Registers referenced | BH, BL, DI, DS, EDI, ESI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gslide](/functions/win31-core-kernel/gslide-cd9ad729) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 399 | call | confirmed |
| [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 608 | call | confirmed |
| [guncompact](/functions/win31-core-kernel/guncompact-8c5eb459) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 1520 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 399
	mov	esi,ds:[ebx+esi]
	mov	edx,esi			; Source of move in EDX
	call	gmoveable
	pop	esi
	jz	short gslide_no_move
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 608
	cmp	ds:[esi].pga_owner,GA_NOT_THERE	; Is this even here?
	je	short gbfnext		; No, continue
	call	gmoveable		; Yes, is it moveable
	jnz	short gbffound
gbfnext:				; No, continue
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 1520
    jz	    short guc_skipblock

    call    gmoveable				; can this block be moved?
    jz	    short guc_error			; if not, swap area toast
    push    edx
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-cd9ad729) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-8656e537) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmb_gmove](/functions/win31-core-kernel/gmb-gmove-99081675) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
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
