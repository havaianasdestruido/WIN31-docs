---
title: "gdiscard (KERNEL) (3GCOMPAC.ASM)"
description: "gdiscard is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 936) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gdiscard"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gdiscard-d5ada713"
sidebar_label: "gdiscard"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gdiscard is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 936) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gdiscard (KERNEL) (3GCOMPAC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gdiscard, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gdiscard-d5ada713\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gdiscard-d5ada713\",\"name\":\"gdiscard\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gdiscard\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gdiscard

gdiscard is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 936) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GCOMPAC.ASM#L936) |
| Lines | 936-1020 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gdiscard,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gdiscard,<PUBLIC,NEAR>
cBegin nogen
	push	eax
	push	edx

	mov	[di].hi_ncompact,0	; Clear compaction flag
	sub	edx,eax			; How much to discard before
	mov	[di].hi_distotal,edx	; compacting again.

	xor	ebx,ebx			; EBX = amount of DISCCODE below fence
	test	[di].gi_cmpflags,GA_DISCCODE
	jnz	short fence_not_in_effect0

	mov	cx,[di].gi_lrucount
	jcxz	fence_not_in_effect0	; All done if LRU chain empty

	mov	ax, [di].gi_disfence_hi
	shl	eax, 16
	mov	ax, [di].gi_disfence_lo
	push	edx
	mov	edx, eax
	add	edx, ds:[esi].gi_reserve
	mov	esi,[di].gi_lruchain	; ESI -> most recently used (ga_lruprev
gdloop0:				; is the least recently used)
	mov	esi,ds:[esi].pga_lruprev ; Move to next block in LRU chain
	test	ds:[esi].pga_flags,GA_DISCCODE	; Discardable code?
	jz	short gdloop0a		; No, ignore
	cmp	edx, ds:[esi].pga_address
	jbe	short gdinclude
	cmp	eax, ds:[esi].pga_address ; Yes, is this code fenced off?
	jbe	short gdloop0a		; No, ignore
gdinclude:
	add	ebx,ds:[esi].pga_size	; Yes, accumulate size of discardable
gdloop0a:				; code below the fence
	loop	gdloop0
	pop	edx

fence_not_in_effect0:
	mov	esi,[di].gi_lruchain
	cmp	[di].gi_lrucount, 0
	je	short gdexit
	push	ds:[esi].pga_lruprev
	push	[di].gi_lrucount
gdloop:
	pop	cx
	pop	eax
	jcxz	gdexit			; No more see if we discarded anything
	mov	esi, eax		; ES on stack may be invalid if count 0
	dec	cx
	push	ds:[esi].pga_lruprev	; Save next handle from LRU chain
	push	cx
	cmp	ds:[esi].pga_count,0	; Is this handle locked?
	jne	short gdloop			; Yes, ignore it then
	test	[di].gi_cmpflags,GA_DISCCODE
	jnz	short fence_not_in_effect
	test	ds:[esi].pga_flags,GA_DISCCODE
	jz	short fence_not_in_effect
	or	ebx,ebx			; Discardable code below fence?
	jz	short gdloop			; No, cant discard then
	cmp	ebx,ds:[esi].pga_size	; Yes, more than size of this block?
	jb	short gdloop			; No, cant discard then
	sub	ebx,ds:[esi].pga_size	; Yes, reduce size of code below fence
fence_not_in_effect:
	push	ebx
	call	DiscardCodeSegment
	pop	ebx
	jnz	short discarded_something
	test	[di].hi_ncompact,10h	; did a GlobalNotify proc free enough?
	jz	short gdloop
	jmps	enough_discarded
discarded_something:
	test	[di].hi_ncompact,10h	; did a GlobalNotify proc free enough?
	jnz	short enough_discarded
	or	[di].hi_ncompact,1	; Remember we discarded something
	sub	[di].hi_distotal,eax	; Have we discarded enough yet?
	ja	short gdloop		; No, look at next handle
enough_discarded:
	pop	cx			; Flush enumeration counter
	pop	ecx			; and saved ESI
gdexit:
	cmp	[di].hi_ncompact,0	; Return with Z flag set or clear
	pop	edx
	pop	eax
	ret
cEnd nogen
```
## Description

- **Inferred:** 85 lines of masm-win assembly. The body contains 1 call/jump instructions and references 10 registers.
- Calls: DiscardCodeSegment.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 17 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 17 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, CX, DI, DS, EAX, EBX, ECX, EDX, ES, ESI |
| Push / pop | 8 / 8 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 151 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 151
@@:
	push	esi
	call	gdiscard		; No, try discarding
	pop	ecx			; Saved ESI may be bogus if gdiscard
					; discarded anything...
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc0910c7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1000 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-cd9ad729) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-8656e537) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmb_gmove](/functions/win31-core-kernel/gmb-gmove-99081675) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-c67805b5) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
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
