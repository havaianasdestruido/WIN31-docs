---
title: "GlobalCompact (KERNEL) (3GINTERF.ASM)"
description: "GlobalCompact is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1162) that performs a specific step of the subsystem it belongs to."
keywords:
  - "GlobalCompact"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/globalcompact-95506ad2"
sidebar_label: "GlobalCompact"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GlobalCompact is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1162) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"GlobalCompact (KERNEL) (3GINTERF.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GlobalCompact, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globalcompact-95506ad2\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globalcompact-95506ad2\",\"name\":\"GlobalCompact\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GlobalCompact\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GlobalCompact

GlobalCompact is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1162) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM#L1162) |
| Lines | 1162-1216 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GlobalCompact,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	GlobalCompact,<PUBLIC,FAR>
	parmD	minBytes
	localD	DPMIbytes
cBegin
	GENTER32			; About to modify memory arena
	CheckHeap   GlobalCompact

	call	GetDPMIFreeSpace	; EAX = largest free DPMI block
	and	ax, GA_MASK_BYTES
	mov	ebx, eax
	clc
	call	galign			; align size
	mov	eax, edx		; EAX = aligned DPMI block
	mov	DPMIbytes, eax
	cmp	eax, minBytes		; Q: Enough to satisfy request?
	jb	SHORT GCReallyCompact	;    N: Really compact heap
	cmp	eax, 512*1024		; Q: Less than 1/2 Mb of DPMI mem?
	jnb	SHORT GCWorked

GCReallyCompact:
if KDEBUG
	push	ax
	push	bx
	mov	ax, seg_minBytes
	mov	bx, off_minBytes
	krDebugOut	DEB_WARN, "%SS2 GlobalCompact(#ax#BX), discarding segments"
	pop	bx
	pop	ax
endif
	mov	ax,-1
	lea	bx,minBytes
	call	gbtop
	assumes	es, nothing
	clc				; galign should be called with CF = 0
	call	galign
	call	gavail			; Returns paragraphs in DX:AX

	cmp	eax, DPMIbytes		; Return max of gavail or DMPI free
	jae	SHORT GCWorked		;   space
	mov	eax, DPMIbytes

GCWorked:
	mov	edx, eax
	shr	edx, 16
	mov	cx, ax
	or	cx, dx

	GLEAVE32

	pushad
	call	ShrinkHeap
	popad


cEnd
```
## Description

- **Inferred:** 55 lines of masm-win assembly. The body contains 6 call/jump instructions and references 8 registers.
- Calls: GetDPMIFreeSpace, galign, gbtop, gavail, ShrinkHeap.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `minBytes` | `DWORD` | **Inferred:** declared with `parmD	minBytes`, a stack argument. |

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
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, CX, DX, EAX, EBX, EDX, ES |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 30 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 28 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/SCHEDULE.ASM](/files/win31-core-kernel/schedule-asm-cda0a302) | 15 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 36 | import | confirmed (ambiguous name) |
| [InitTask](/functions/win31-core-kernel/inittask-06360e7d) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 1336 | call | confirmed (ambiguous name) |
| [InitTask](/functions/win31-core-kernel/inittask-06360e7d) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 1338 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 30
DataEnd

externFP GlobalCompact

sBegin	CODE
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 28
externW pLocalHeap

externFP <GlobalHandle,GlobalReAlloc,GlobalSize,GlobalCompact,GlobalFlags>
externFP <GlobalLock,GlobalUnlock>
externFP <GlobalMasterHandle,GetCurrentTask>
```

```nasm
; File: WIN31/CORE/KERNEL/SCHEDULE.ASM, line 15

externFP WriteOutProfiles
externFP GlobalCompact
externFP GetFreeSpace
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 36
;externFP GlobalLock
externFP GlobalUnLock
externFP GlobalCompact
externFP IGlobalHandle
externFP GlobalLRUOldest
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 1336
        cCall   CalcMaxNRSeg            ; Yes, Enable code swap area
        xor     dx,dx
        cCall   GlobalCompact,<dx,dx>   ; Compact memory
        xor     dx,dx
        cCall   GlobalCompact,<dx,dx>   ; Once more for completeness
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 1338
        cCall   GlobalCompact,<dx,dx>   ; Compact memory
        xor     dx,dx
        cCall   GlobalCompact,<dx,dx>   ; Once more for completeness
	cCall	IGlobalHandle		 ; ,<ax> from above
	mov	ds,dx
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetDPMIFreeSpace](/functions/win31-core-kernel/getdpmifreespace-dcada56f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1169 | call | confirmed |
| [galign](/functions/win31-core-kernel/galign-811a11f1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1173 | call | confirmed |
| [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1193 | call | confirmed |
| [galign](/functions/win31-core-kernel/galign-811a11f1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1196 | call | confirmed |
| [gavail](/functions/win31-core-kernel/gavail-79947fae) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1197 | call | confirmed |
| [ShrinkHeap](/functions/win31-core-kernel/shrinkheap-3f5f73a2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1212 | call | confirmed |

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
