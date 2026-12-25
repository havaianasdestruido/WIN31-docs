---
title: "UnlinkWin386Block (KERNEL)"
description: "UnlinkWin386Block is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 1235) that performs a specific step of the subsystem it belongs to."
keywords:
  - "UnlinkWin386Block"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/unlinkwin386block-09ff85c9"
sidebar_label: "UnlinkWin386Block"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"UnlinkWin386Block is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 1235) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"UnlinkWin386Block (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"UnlinkWin386Block, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/unlinkwin386block-09ff85c9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/unlinkwin386block-09ff85c9\",\"name\":\"UnlinkWin386Block\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"UnlinkWin386Block\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# UnlinkWin386Block

UnlinkWin386Block is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 1235) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GCOMPAC.ASM#L1235) |
| Lines | 1235-1287 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	UnlinkWin386Block,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	UnlinkWin386Block,<PUBLIC,NEAR>
cBegin nogen

	CheckKernelDS	FS
	ReSetKernelDS	FS
	push	dx

	mov	edx, [ecx].pga_next		; Block after all this
	cmp	edx, [edx].pga_next		; Last sentinel?
	je	RSHORT dont_do_it		;   Never free last block

if KDEBUG
	push	edx
	mov	eax, [esi].pga_size
	mov	edx, eax
	shr	edx, 16
	krDebugOut <DEB_TRACE OR DEB_krMemMan>, "UnlinkWin386Block: releasing #dx#AX bytes"
	pop	edx
endif
	push	esi
	call	gdel_free			; Remove from free list
	mov	esi, [ebx].pga_lrunext		; Saved WIN386 handle
	mov	di, si
	shr	esi, 16				; Put in SI:DI
	mov	ax, 0502h			; Free Memory Block
	int	31h
	xor	edi, edi
	pop	esi

	dec	Win386_Blocks

	mov	eax, [ebx].pga_prev		; Block before all this
	mov	[eax].pga_next, edx		; Unlink them.
	mov	[edx].pga_prev, eax

	cCall	free_arena_header,<ebx>		; Free the arena headers
	cCall	free_arena_header,<esi>
	cCall	free_arena_header,<ecx>

	mov	esi, eax			; For gfreeall

	sub	[edi].hi_count, 3

if KDEBUG
	call	CheckGlobalHeap
endif

dont_do_it:
	pop	dx
	ret
	UnSetKernelDS	FS

cEnd nogen
```
## Description

- **Inferred:** 53 lines of masm-win assembly. The body contains 5 call/jump instructions and references 10 registers.
- Calls: gdel_free, free_arena_header, CheckGlobalHeap.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, DI, DX, EAX, EBX, ECX, EDI, EDX, ESI, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [InnerShrinkHeap](/functions/win31-core-kernel/innershrinkheap-8ebda59a) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 1189 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 72 | import | confirmed |
| [free_object](/functions/win31-core-kernel/free-object-bcc1b142) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 1035 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 1189
	push	[esi].pga_freeprev		; Current block will be freed

	cCall	UnlinkWin386Block

	pop	esi				; Continue before block freed
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 72
externNP free_arena_header
externNP PageLockLinear
externNP UnlinkWin386Block
externNP gwin386discard
externNP PreAllocArena
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 1035
	je	short fo_no_return		;  yes, keep this block

	cCall	UnlinkWin386Block
	jmps	fo_no_discard
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gdel_free](/functions/win31-core-kernel/gdel-free-82cbc5bc) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1255 | call | confirmed |
| [free_arena_header](/functions/win31-core-kernel/free-arena-header-aefa8bf8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1270 | call | confirmed |
| [free_arena_header](/functions/win31-core-kernel/free-arena-header-aefa8bf8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1271 | call | confirmed |
| [free_arena_header](/functions/win31-core-kernel/free-arena-header-aefa8bf8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1272 | call | confirmed |
| [CheckGlobalHeap](/functions/win31-core-kernel/checkglobalheap-8a7c055f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1279 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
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
- [gpagingcandidate](/functions/win31-core-kernel/gpagingcandidate-5475dbeb) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gwin386discard](/functions/win31-core-kernel/gwin386discard-0a094cee) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [DiscardFreeBlocks](/functions/win31-core-kernel/discardfreeblocks-b535bd37) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [guc_findfree](/functions/win31-core-kernel/guc-findfree-eef9c51f) — WIN31/CORE/KERNEL/3GCOMPAC.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
