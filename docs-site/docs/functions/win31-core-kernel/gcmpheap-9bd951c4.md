---
title: "gcmpheap (KERNEL)"
description: "gcmpheap is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 221) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gcmpheap"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gcmpheap-9bd951c4"
sidebar_label: "gcmpheap"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gcmpheap is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 221) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gcmpheap (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gcmpheap, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcmpheap-9bd951c4\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcmpheap-9bd951c4\",\"name\":\"gcmpheap\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gcmpheap\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gcmpheap

gcmpheap is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 221) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GCOMPAC.ASM#L221) |
| Lines | 221-324 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gcmpheap,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gcmpheap,<PUBLIC,NEAR>
cBegin nogen
	mov	cx,[di].hi_count
	xor	ax,ax			; Nothing found yet
	push	ax			; Save largest free block so far
gchloop:
	cmp	es:[di].ga_owner,di
	je	gchfreefnd
gchnext:
	mov	es,es:[bx]
	loop	gchloop
	pop	ax			; Return largest free block in AX
	ret

gchfreefnd:
	test	[di].gi_cmpflags,GA_NOCOMPACT
	jnz	gchmaxfree		; No, just compute max free.
	cmp	[di].hi_freeze,di	; Heap frozen?
	jne	gchmaxfree		; Yes, just compute max free.
	push	es
	cmp	bl,ga_prev		; Compacting upper heap?
	jnz	no_hack
	test	[di].gi_cmpflags,GA_DISCCODE
	jz	no_hack
	cmp	dx,es:[ga_size]
	ja	no_hack
	mov	es,es:[di].ga_next
	test	es:[di].ga_flags,GA_DISCCODE
	jnz	hack
	cmp	es:[di].ga_owner,GA_SENTINAL
	jz	hack
	cmp	es:[di].ga_owner,GA_NOT_THERE
	jnz	no_hack

; Check to see if anything is locked above us!

gch_hack_check:
	test	es:[di].ga_flags,GA_DISCCODE
	jnz	hat_check
	mov	ax,es:[di].ga_owner
	or	ax,ax
	jz	hat_check
	cmp	ax,GA_NOT_THERE
	jz	hat_check
	cmp	ax,GA_SENTINAL
	jz	hack
	jmp	short no_hack
hat_check:
	mov	es,es:[di].ga_next
	jmp	gch_hack_check

hack:	pop	es
	pop	ax
	mov	ax,es
	ret

no_hack:
	pop	es
	call	PreallocSel
	jz	gchmaxfree
	push	dx
	call	gslide
	pop	dx
	jnz	gchfreefnd
best_it:
	push	dx
	call	gbestfit
	pop	dx
	jnz	best_it			; Useless to gslide anymore.
gchmaxfree:
	cmp	bl,ga_prev		; Compacting upper heap?
	jne	gchnext			; No, dont compute largest free block
	pop	si			; Recover largest free block so far
	mov	ax,es			; AX = current free block
	cmp	si,ax			; Same as current?
	je	gchmf2			; Yes, no change then
	cmp	es:[di].ga_owner,di	; No, is current free?
	jne	gchmf2			; No, ignore it then
	push	es
	cmp	ds:[di].gi_reserve,di	; Is there a code reserve area?
	je	gchmf0			; No, continue
	test	ds:[di].gi_cmpflags,GA_DISCCODE ; If allocating disc
	jz	gchmf0			;  code then only use free block if
	mov	es,es:[di].ga_next
	test	es:[di].ga_flags,GA_DISCCODE
	jnz	gchmf0				; butted up against disc code
	cmp	es:[di].ga_owner,GA_SENTINAL	; or sentinal.
	pop	es
	jnz	gchmf2
	push	es
gchmf0:
	pop	es
	or	si,si			; First time?
	jz	gchmf1			; Yes, special case
	push	es
	mov	es,si
	mov	ax,es:[di].ga_size	; No, get size of largest free block
	pop	es			; Compare with size of this free block
	cmp	es:[di].ga_size,ax	; Is it bigger?
	jb	gchmf2			; No, do nothing
gchmf1: mov	si,es			; Yes, remember biggest free block
gchmf2: push	si			; Save largest free block so far
	jmp	gchnext			; Go process next block
cEnd nogen
```
## Description

- **Inferred:** 104 lines of masm-win assembly. The body contains 3 call/jump instructions and references 9 registers.
- Calls: PreallocSel, gslide, gbestfit.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 28 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 28 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 7 / 9 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 117 | call | confirmed |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 126 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 117
	mov	es,[di].hi_first	; Yes, compact lower heap
	mov	bx,ga_next
	call	gcmpheap
gcompact1:
	test	[di].gi_cmpflags,BOOT_COMPACT
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 126
	mov	es,[di].hi_last 	; Compact upper heap
	mov	bx,ga_prev
	call	gcmpheap
	pop	dx			; Get requested size
	mov	es,ax			; ES points to largest free block
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 279 | call | confirmed |
| [gslide](/functions/win31-core-kernel/gslide-1dd8d74d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 282 | call | confirmed |
| [gbestfit](/functions/win31-core-kernel/gbestfit-bc015609) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 287 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-1dd8d74d) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-bf337728) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gbestfit](/functions/win31-core-kernel/gbestfit-bc015609) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-9a70a868) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gdiscard](/functions/win31-core-kernel/gdiscard-dd6c8430) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) — WIN31/CORE/KERNEL/2GCOMPAC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
