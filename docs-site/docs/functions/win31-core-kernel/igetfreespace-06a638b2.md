---
title: "IGetFreeSpace (KERNEL) (3GINTERF.ASM)"
description: "IGetFreeSpace is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1572) that retrieves a value. Signature, definition, callers and call sites…"
keywords:
  - "IGetFreeSpace"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/igetfreespace-06a638b2"
sidebar_label: "IGetFreeSpace"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGetFreeSpace is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1572) that retrieves a value. Signature, definition, callers and call sites\\u2026\",\"headline\":\"IGetFreeSpace (KERNEL) (3GINTERF.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGetFreeSpace, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetfreespace-06a638b2\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetfreespace-06a638b2\",\"name\":\"IGetFreeSpace\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGetFreeSpace\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGetFreeSpace

IGetFreeSpace is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1572) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM#L1572) |
| Lines | 1572-1617 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGetFreeSpace,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	IGetFreeSpace,<PUBLIC,FAR>
	parmW	flags
cBegin
	GENTER32

	call	GetDPMIFreeSpace		; EDX = Free DPMI heap space

	mov	esi, [di].phi_first
gfs_loop:
	mov	esi, ds:[esi].pga_next
	cmp	ds:[esi].pga_sig, GA_ENDSIG
	je	short gfs_last			; End of heap
	mov	ax, ds:[esi].pga_owner
	cmp	ax, GA_NOT_THERE
	je	short gfs_loop			; Nothing there
	or	ax, ax				; Free?
	jz	short gfs_include		;   yes, include
	test	flags, 2			; Ignore discardable?
	jnz	short gfs_loop			;   yes.
	mov	bx, ds:[esi].pga_handle
	test	bl, GA_FIXED
	jnz	short gfs_loop			; Fixed block if odd
	cmp	ds:[esi].pga_sig, 0
	jne	short gfs_loop			; skip if locked
	lar	ebx, ebx
	shr	ebx, 8
	test	bh, DSC_DISCARDABLE		; include if discardable
	jz	short gfs_loop
gfs_include:
    	add	edx, ds:[esi].pga_size
	jmps	gfs_loop

gfs_last:
	test	flags, 2			; Ignoring discardable?
	jnz	short @F			;  yes, then ignore fence
	sub	edx, [di].gi_reserve		; Subtract out that above fence
@@:
	sub	edx, 10000h			; Lose 64k of it for fun
	jns	short gfs_positive		; Return zero if we
	xor	edx, edx			; went negative!
gfs_positive:
	mov	eax, edx			; Return in DX:AX
	shr	edx, 16

	GLEAVE32
cEnd
```
## Description

- **Inferred:** 46 lines of masm-win assembly. The body contains 1 call/jump instructions and references 11 registers.
- Calls: GetDPMIFreeSpace.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `flags` | `WORD` | **Inferred:** declared with `parmW	flags`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 10 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 10 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BH, BL, BX, DI, DS, DX, EAX, EBX, EDX, ESI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetDPMIFreeSpace](/functions/win31-core-kernel/getdpmifreespace-dcada56f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1577 | call | confirmed |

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
