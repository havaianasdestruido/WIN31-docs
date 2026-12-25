---
title: "gcmpheap (KERNEL) (3GCOMPAC.ASM)"
description: "gcmpheap is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 243) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gcmpheap"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gcmpheap-184a4a86"
sidebar_label: "gcmpheap"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gcmpheap is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 243) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gcmpheap (KERNEL) (3GCOMPAC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gcmpheap, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcmpheap-184a4a86\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcmpheap-184a4a86\",\"name\":\"gcmpheap\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gcmpheap\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gcmpheap

gcmpheap is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 243) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GCOMPAC.ASM#L243) |
| Lines | 243-354 |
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
	CheckKernelDS	fs
	ReSetKernelDS	fs
	mov	NextCandidate, -1
	xor	eax,eax			; Nothing found yet
	push	eax			; Save largest free block so far
gchloop:
	cmp	ds:[esi].pga_owner,di
	je	short gchfreefnd
	cmp	ds:[esi].pga_owner, GA_NOT_THERE
	jne	short gchnext
	mov	NextCandidate, -1
gchnext:
	mov	esi, ds:[esi+ebx]
	cmp	esi, ds:[esi+ebx]	; Sentinel?
	jne	short gchloop		;   no, continue

gchexit:
	pop	eax			; Return largest free block in AX
	ret

gchfreefnd:
	test	[di].gi_cmpflags,GA_NOCOMPACT
	jnz	short gchmaxfree	; No, just compute max free.
	cmp	[di].hi_freeze,di	; Heap frozen?
	jne	short gchmaxfree	; Yes, just compute max free.
	push	esi
	test	[di].gi_cmpflags,COMPACT_ALLOC
	jz	short no_hack
	call	gcheckfree		; Allocating, this big enough?
	jb	short no_hack		; yes, STOP NOW!
	cmp	bl,pga_prev		; Compacting upper heap?
	jnz	short no_hack
	test	[di].gi_cmpflags,GA_DISCCODE
	jz	short no_hack
	cmp	edx,ds:[esi].pga_size
	ja	short no_hack
	mov	esi,ds:[esi].pga_next
	test	ds:[esi].pga_flags,GA_DISCCODE
	jnz	short hack
	cmp	ds:[esi].pga_owner,GA_SENTINAL
	jz	short hack
	cmp	ds:[esi].pga_owner,GA_NOT_THERE
	jnz	short no_hack
hack:
	pop	esi
	pop	eax
	mov	eax,esi
	ret

no_hack:
	pop	esi
	test	byte ptr WinFlags[1], WF1_PAGING	; Paging?
	jnz	short best_it				;  yes, don't slide
	call	PreAllocArena
	jz	short gchmaxfree
	push	edx
	call	gslide
	pop	edx
	jnz	short gchfreefnd
best_it:
	push	edx
	call	gfirstfit
	pop	edx
gchmaxfree:
	cmp	bl,pga_prev		; Compacting upper heap?
	jne	short gchnext		; No, dont compute largest free block
	cmp	ds:[esi].pga_owner,di	; Is current free?
	jne	gchnext			; No, ignore it then
	pop	eax			; Recover largest free block so far
	push	edx
	cmp	esi,eax			; Same as current?
	je	short gchmf2		; Yes, no change then
	push	eax
	cmp	ds:[di].gi_reserve,edi	; Is there a code reserve area?
	je	short gchmf0			; No, continue
	test	ds:[di].gi_cmpflags,GA_DISCCODE ; If allocating disc
	jnz	short gchmf0			;  code ignore the fence
	mov	ax, [di].gi_disfence_hi
	shl	eax, 16
	mov	ax, [di].gi_disfence_lo
	mov	edx, ds:[esi].pga_size		; Size of this block
	add	edx, ds:[esi].pga_address	; End of this block
	sub	eax, edx			; Fence above it?
	jae	short gchmf0			;   yes, use the whole block
	neg	eax				; Amount above the fence
	cmp	eax, ds:[di].gi_reserve		; Above reserve?
	jae	short gchmf0			;   yes, use all of it
	sub	edx, eax			; Subtract off that above fence
	ja	short gchmf00			; Use as size of block
	pop	eax
	jmps	gchmf2

gchmf0:
	mov	edx, ds:[esi].pga_size	; Size of this block
gchmf00:
	pop	eax
	or	eax,eax			; First time?
	jz	short gchmf1		; Yes, special case
	cmp	edx, ds:[eax].pga_size	; Is it bigger?
	jb	short gchmf2		; No, do nothing
gchmf1:
	mov	eax,esi			; Yes, remember biggest free block
gchmf2:
	pop	edx
	push	eax			; Save largest free block so far
	test	PagingFlags, 2		; Idle time compaction!
	jnz	gchexit
	jmp	gchnext			; Go process next block
	UnSetKernelDS	fs
cEnd nogen
```
## Description

- **Inferred:** 112 lines of masm-win assembly. The body contains 4 call/jump instructions and references 9 registers.
- Calls: gcheckfree, PreallocArena, gslide, gfirstfit.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 29 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 29 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, DI, DS, EAX, EBX, EDI, EDX, ESI |
| Push / pop | 7 / 10 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 129 | call | confirmed |
| [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 133 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 129
	mov	esi,[di].phi_first	; Yes, compact lower heap
	mov	ebx,pga_next
	call	gcmpheap
gcompact1:
	mov	esi,[di].phi_last	; Compact upper heap
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 133
	mov	esi,[di].phi_last	; Compact upper heap
	mov	ebx,pga_prev
	call	gcmpheap
	pop	edx			; Get requested size
	mov	esi,eax			; ES points to largest free block
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 273 | call | confirmed |
| [PreallocArena](/functions/win31-core-kernel/preallocarena-86fd9e8d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 298 | call | confirmed |
| [gslide](/functions/win31-core-kernel/gslide-cd9ad729) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 301 | call | confirmed |
| [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 306 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-cd9ad729) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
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
