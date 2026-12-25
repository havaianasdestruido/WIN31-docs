---
title: "gwin386discard (KERNEL)"
description: "gwin386discard is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 1328) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gwin386discard"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gwin386discard-0a094cee"
sidebar_label: "gwin386discard"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gwin386discard is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 1328) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gwin386discard (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gwin386discard, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gwin386discard-0a094cee\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gwin386discard-0a094cee\",\"name\":\"gwin386discard\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gwin386discard\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gwin386discard

gwin386discard is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 1328) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GCOMPAC.ASM#L1328) |
| Lines | 1328-1355 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gwin386discard,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gwin386discard,<PUBLIC,NEAR>
cBegin nogen
	CheckKernelDS	FS
	ReSetKernelDS	FS
	cmp	ds:[esi].pga_size, 4096
	jb	short not_a_chance	; Quick exit
	cmp	ds:[esi].pga_size, 16*1024
	jb	short inform_later

	pushad
	mov	ebx, ds:[esi].pga_address
	mov	esi, ds:[esi].pga_size

	mov	di, si
	shr	esi, 16			; SI:DI is # bytes to discard
	mov	cx, bx
	shr	ebx, 16			; BX:CX is first bytes to discard
	mov	ax, 0703h
	int	31h    			; Say goodbye, pages
	popad
	jmps	not_a_chance

inform_later:
	or	PagingFlags, 1
not_a_chance:
	ret
	UnSetKernelDS	FS
cEnd nogen
```
## Description

- **Inferred:** 28 lines of masm-win assembly. The body contains 0 call/jump instructions and references 8 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 3 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 3 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, EBX, ESI, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 31 | import | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-b8972b33) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 1193 | call | confirmed |
| [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 626 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 73 | import | confirmed |
| [free_object](/functions/win31-core-kernel/free-object-bcc1b142) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 1039 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 31
externNP gslide
externNP galign
externNP gwin386discard
externNP GetDPMIFreeSpace
externNP InnerShrinkHeap
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 1193
	mov	esi,ds:[esi].pga_next	; No, leave ES pointing at free block
free4:
	call	gwin386discard
gmf_exit:
	or	dx,dx
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 626
	mov	NextCandidate, -1
	xchg	esi, edx		; Put free block in esi
	call	gwin386discard
	xchg	esi, edx
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 73
externNP PageLockLinear
externNP UnlinkWin386Block
externNP gwin386discard
externNP PreAllocArena
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 1039

fo_no_return:
	call	gwin386discard
fo_no_discard:
	Handle_To_Sel	dl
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
- [gmoveable](/functions/win31-core-kernel/gmoveable-c67805b5) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gdiscard](/functions/win31-core-kernel/gdiscard-d5ada713) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc0910c7) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [ShrinkHeap](/functions/win31-core-kernel/shrinkheap-3f5f73a2) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [InnerShrinkHeap](/functions/win31-core-kernel/innershrinkheap-8ebda59a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [UnlinkWin386Block](/functions/win31-core-kernel/unlinkwin386block-09ff85c9) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gpagingcandidate](/functions/win31-core-kernel/gpagingcandidate-5475dbeb) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [DiscardFreeBlocks](/functions/win31-core-kernel/discardfreeblocks-b535bd37) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [guc_findfree](/functions/win31-core-kernel/guc-findfree-eef9c51f) — WIN31/CORE/KERNEL/3GCOMPAC.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
