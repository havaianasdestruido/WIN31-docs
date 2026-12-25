---
title: "GetDPMIFreeSpace (KERNEL)"
description: "GetDPMIFreeSpace is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1652) that retrieves a value. Signature, definition, callers and call…"
keywords:
  - "GetDPMIFreeSpace"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getdpmifreespace-dcada56f"
sidebar_label: "GetDPMIFreeSpace"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetDPMIFreeSpace is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1652) that retrieves a value. Signature, definition, callers and call\\u2026\",\"headline\":\"GetDPMIFreeSpace (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetDPMIFreeSpace, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getdpmifreespace-dcada56f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getdpmifreespace-dcada56f\",\"name\":\"GetDPMIFreeSpace\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetDPMIFreeSpace\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetDPMIFreeSpace

GetDPMIFreeSpace is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1652) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM#L1652) |
| Lines | 1652-1722 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GetDPMIFreeSpace,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	GetDPMIFreeSpace,<PUBLIC,NEAR>
	localV	mem_info,30h
cBegin
	xor	edx, edx		; In case of DPMI failure
	lea	di, mem_info
	smov	es, ss
	mov	ax, 0500h		; Get Free Memory Information
	int	31h
	jc	short xoredxedx

	mov	edx, dword ptr mem_info[14h]	; Number of free pages (if not paging)

	mov	eax, dword ptr mem_info[20h]	; Paging file size
	inc	eax
	cmp	eax, 1				; 0 or -1?
	jbe	short not_paging		;  yes, no paging
	lea	edx, [eax-1]			;  no, paging file size in edx
;
; Calculation is:
;	(Paging file size + Total physical pages)
;	- (Total linear space - Free linear space)
;

; Actually, there are two limits to total swap area. (Since Win386
; isn't a planned product, it first allocates data structures for
; linear memory, then discovers how big the page file is.)
; First, find out how many pages we have - this is the sum of
; physical pages owned by DPMI, and pages in the disk swap file.
; Next, find out how many pages are allowed for in the linear
; address data structure.  The lesser of these two values is
; the limit.  Next, subtract the already allocated pages.  This
; is found as the difference between total linear, and free linear
; space.  The final result is close to the amount of allocatable
; virtual memory.

	add	edx, dword ptr mem_info[18h]	; Total physical pages
	cmp	edx, dword ptr mem_info[0ch]	; Allocatable linear memory
	jl	short @F
	mov	edx, dword ptr mem_info[0ch]	; take the smaller
@@:

	add	edx, dword ptr mem_info[1Ch]	; Free linear space
	sub	edx, dword ptr mem_info[0Ch]	; Total linear space

not_paging:

	mov	eax, dword ptr mem_info		; size of largest free block

	shl	edx, 12				; Convert to bytes
	jns	short no_info			; Went negative?
	xor	edx, edx

no_info:
;
; !!! HACK ALERT !!!
; We don't actually want to grab all the memory from DPMI, because then
; we won't be able to allocate DPMI memory for arena tables, if we
; need them, and WIN386 won't be able to grow the LDT.
;
	sub	edx,10000h
	ja	@F
xoredxedx:
	xor	edx,edx
@@:
	cmp	eax,edx
	jb	@F
	mov	eax,edx
@@:
	xor	di, di

cEnd
```
## Description

- **Inferred:** 71 lines of masm-win assembly. The body contains 0 call/jump instructions and references 6 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 6 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 6 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, DI, EAX, EDX, ES, SS |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 32 | import | confirmed |
| [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 440 | call | confirmed |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-95506ad2) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1169 | call | confirmed |
| [IGetFreeSpace](/functions/win31-core-kernel/igetfreespace-06a638b2) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1577 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 32
externNP galign
externNP gwin386discard
externNP GetDPMIFreeSpace
externNP InnerShrinkHeap
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 440

					; Couldn't get our 1st choice, how
	call	GetDPMIFreeSpace	;   much is available
	mov	ebx, eax		;   ebx = largest available
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1169
	CheckHeap   GlobalCompact

	call	GetDPMIFreeSpace	; EAX = largest free DPMI block
	and	ax, GA_MASK_BYTES
	mov	ebx, eax
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1577
	GENTER32

	call	GetDPMIFreeSpace		; EDX = Free DPMI heap space

	mov	esi, [di].phi_first
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [CheckMem](/functions/win31-core-kernel/checkmem-5880fa20) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-c5e68a59) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-a0f4b410) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ab6ae873) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-9df1f0e0) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fa2015e1) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-0e2e8496) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-6d0ed2ee) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-1cf8d8f3) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-476185f7) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-ece75b94) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-039ba09c) — WIN31/CORE/KERNEL/3GINTERF.ASM

There are 22 more functions in [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
