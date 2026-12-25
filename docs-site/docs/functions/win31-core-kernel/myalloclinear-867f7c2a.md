---
title: "MyAllocLinear (KERNEL)"
description: "MyAllocLinear is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 250) that performs a specific step of the subsystem it belongs to."
keywords:
  - "MyAllocLinear"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/myalloclinear-867f7c2a"
sidebar_label: "MyAllocLinear"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"MyAllocLinear is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 250) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"MyAllocLinear (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MyAllocLinear, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myalloclinear-867f7c2a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myalloclinear-867f7c2a\",\"name\":\"MyAllocLinear\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MyAllocLinear\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MyAllocLinear

MyAllocLinear is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 250) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDUTIL.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDUTIL.ASM#L250) |
| Lines | 250-256 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	MyAllocLinear,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	MyAllocLinear,<PUBLIC,NEAR>
	; Same as MyAlloc, except for non-brain-dead size parameter
	parmW   aflags
	parmD   dwBytes
cBegin
	jmps	MyAllocNotBrainDead
cEnd
```
## Description

- **Inferred:** 7 lines of masm-win assembly. The body contains 0 call/jump instructions and references 0 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `aflags` | `WORD` | **Inferred:** declared with `parmW   aflags`, a stack argument. |
| `dwBytes` | `DWORD` | **Inferred:** declared with `parmD   dwBytes`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instruction found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | none recorded |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 74 | import | confirmed |
| [AllocSeg](/functions/win31-core-kernel/allocseg-1e9ee88f) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 176 | call | confirmed |
| [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1601 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 136 | import | confirmed |
| [FarMyAllocLinear](/functions/win31-core-kernel/farmyalloclinear-10933a43) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 141 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 74
externNP SegReloc
externNP MyAlloc
externNP MyAllocLinear			; MyAlloc with useful parameters
externNP MyLock
externNP GetCachedFileHandle
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 176
	push	bx
	push	es
	cCall	MyAllocLinear,<bx,dxax>
	pop	es
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1601
	push	es
	or	hugeFlags, NSMOVE
	cCall	FarMyAllocLinear, <hugeFlags, hugeLen>
	pop	es
	or	ax, ax			; check for error
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 136


externNP MyAllocLinear
cProc	FarMyAllocLinear,<PUBLIC,FAR,NODATA>
    parmW   aflags
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 141
    parmD   dwBytes
cBegin
	cCall	MyAllocLinear,<aflags,dwBytes>
cEnd
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [SafeCall](/functions/win31-core-kernel/safecall-436fbf5c) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetExpWinVer](/functions/win31-core-kernel/getexpwinver-756f4241) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyAlloc](/functions/win31-core-kernel/myalloc-d1894915) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyFree](/functions/win31-core-kernel/myfree-59c0f13d) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [EntProcAddress](/functions/win31-core-kernel/entprocaddress-20a4056c) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindOrdinal](/functions/win31-core-kernel/findordinal-0910faa2) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindROMNRTable](/functions/win31-core-kernel/findromnrtable-653fdaaa) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [ResidentFindExeFile](/functions/win31-core-kernel/residentfindexefile-0c39b709) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindExeFile](/functions/win31-core-kernel/findexefile-5df34110) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindExeInfo](/functions/win31-core-kernel/findexeinfo-2d0b4584) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FarFindExeInfo](/functions/win31-core-kernel/farfindexeinfo-47afe019) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [IncExeUsage](/functions/win31-core-kernel/incexeusage-d1810efa) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [DecExeUsage](/functions/win31-core-kernel/decexeusage-fce24f3f) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [StartProcAddress](/functions/win31-core-kernel/startprocaddress-5622b443) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetStackPtr](/functions/win31-core-kernel/getstackptr-f107c7d8) — WIN31/CORE/KERNEL/LDUTIL.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
