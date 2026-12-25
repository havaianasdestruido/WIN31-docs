---
title: "gdiscard (KERNEL)"
description: "gdiscard is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 1161) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gdiscard"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gdiscard-dd6c8430"
sidebar_label: "gdiscard"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gdiscard is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 1161) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gdiscard (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gdiscard, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gdiscard-dd6c8430\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gdiscard-dd6c8430\",\"name\":\"gdiscard\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gdiscard\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gdiscard

gdiscard is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 1161) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GCOMPAC.ASM#L1161) |
| Lines | 1161-1242 |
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
	push	ax
	push	dx

	mov	[di].hi_ncompact,0	; Clear compaction flag
	sub	dx,ax			; How much to discard before
	mov	[di].hi_distotal,dx	; compacting again.

	xor	bx,bx			; BX = amount of DISCCODE below fence
	test	[di].gi_cmpflags,GA_DISCCODE
	jnz	fence_not_in_effect0

	mov	cx,[di].gi_lrucount
	jcxz	fence_not_in_effect0	; All done if LRU chain empty
	mov	es,[di].gi_lruchain	; ES -> most recently used (ga_lruprev
	push	dx
gdloop0:				; is the least recently used)
	mov	es,es:[di].ga_lruprev	; Move to next block in LRU chain
	test	es:[di].ga_flags,GA_DISCCODE	; Discardable code?
	jz	gdloop0a		; No, ignore
	mov	ax,es
	cCall	get_physical_address,<ax>
	cmp	word ptr [di].gi_disfence_hi,dx ; Yes, is this code fenced off?
	ja	gdloop0b
	jb	gdloop0a		; No, ignore
	cmp	word ptr [di].gi_disfence_lo,ax ; Yes, is this code fenced off?
	jbe	gdloop0a		; No, ignore
gdloop0b:
	add	bx,es:[di].ga_size	; Yes, accumulate size of discardable
gdloop0a:				; code below the fence
	loop	gdloop0
	pop	dx

fence_not_in_effect0:
	mov	es,[di].gi_lruchain
	cmp	[di].gi_lrucount, 0
	je	gdexit
	push	es:[di].ga_lruprev
	push	[di].gi_lrucount
gdloop:
	pop	cx
	pop	ax
	jcxz	gdexit			; No more see if we discarded anything
	mov	es, ax			; ES on stack may be invalid if count 0
	dec	cx
	push	es:[di].ga_lruprev	; Save next handle from LRU chain
	push	cx
	cmp	es:[di].ga_count,0	; Is this handle locked?
	jne	gdloop			; Yes, ignore it then
	test	[di].gi_cmpflags,GA_DISCCODE
	jnz	fence_not_in_effect
	test	es:[di].ga_flags,GA_DISCCODE
	jz	fence_not_in_effect
	or	bx,bx			; Discardable code below fence?
	jz	gdloop			; No, cant discard then
	cmp	bx,es:[di].ga_size	; Yes, more than size of this block?
	jb	gdloop			; No, cant discard then
	sub	bx,es:[di].ga_size	; Yes, reduce size of code below fence
fence_not_in_effect:
	push	bx
	call	DiscardCodeSegment
	pop	bx
	jnz	discarded_something
	test	[di].hi_ncompact,10h	; did a GlobalNotify proc free enough?
	jz	gdloop
	jmps	enough_discarded
discarded_something:
	test	[di].hi_ncompact,10h	; did a GlobalNotify proc free enough?
	jnz	enough_discarded
	or	[di].hi_ncompact,1	; Remember we discarded something
	sub	[di].hi_distotal,ax	; Have we discarded enough yet?
	ja	gdloop			; No, look at next handle
enough_discarded:
	pop	cx			; Flush enumeration counter
	pop	cx			; and saved ES
gdexit:
	cmp	[di].hi_ncompact,0	; Return with Z flag set or clear
	pop	dx
	pop	ax
	ret
cEnd nogen
```
## Description

- **Inferred:** 82 lines of masm-win assembly. The body contains 2 call/jump instructions and references 6 registers.
- Calls: get_physical_address, DiscardCodeSegment.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 18 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 18 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DX, ES |
| Push / pop | 8 / 8 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 140 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 140

	push	es
	call	gdiscard		; No, try discarding
	pop	cx			; Saved ES may be bogus if gdiscard
					; discarded anything...
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1183 | call | confirmed |
| [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1222 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-1dd8d74d) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-bf337728) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gbestfit](/functions/win31-core-kernel/gbestfit-bc015609) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-9a70a868) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) — WIN31/CORE/KERNEL/2GCOMPAC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
