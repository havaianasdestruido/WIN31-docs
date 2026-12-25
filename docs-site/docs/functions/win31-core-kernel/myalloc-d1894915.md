---
title: "MyAlloc (KERNEL)"
description: "MyAlloc is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 262) that performs a specific step of the subsystem it belongs to."
keywords:
  - "MyAlloc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/myalloc-d1894915"
sidebar_label: "MyAlloc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"MyAlloc is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 262) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"MyAlloc (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MyAlloc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myalloc-d1894915\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myalloc-d1894915\",\"name\":\"MyAlloc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MyAlloc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MyAlloc

MyAlloc is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 262) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDUTIL.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDUTIL.ASM#L262) |
| Lines | 262-321 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	MyAlloc,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	MyAlloc,<PUBLIC,NEAR>
	parmW   aflags
	parmD	dwBytes
;	parmW   nsize
;	parmW   nelem
cBegin
	xor	dx,dx
	mov	ax,seg_dwBytes	;nsize
	mov	cx,off_dwBytes	;nelem
	jcxz	ma3
ma2:
	shl	ax,1
	rcl	dx,1
	loop	ma2
ma3:
	mov	seg_dwBytes, dx
	mov	off_dwBytes, ax
MyAllocNotBrainDead:
	SetKernelDS	es
	mov	cx,aflags
	mov	al,NSTYPE
	and	al,cl			; al has SEGTYPE
	mov	bx,NSDISCARD
	and	bx,cx
	jz	@F
	shr	bx,1
	shr	bx,1
	shr	bx,1
	shr	bx,1			; BX has GA_DISCARDABLE
	cmp	al,NSCODE
	jne	@F
	or	bl,GA_DISCCODE		; Allocating discardable code
@@:

	cmp	al,NSDATA
	jne	@F
	and	cx,NOT NSWINCODE	; undo Excel bogusness
	or	bl,GA_DGROUP		; Allocating automatic data segment
@@:

	test	cl,NSMOVE
	jz	@F
	or	bl,GA_MOVEABLE
@@:

	cmp	al,NSTYPE
	jz	@F
	or	bh,GA_CODE_DATA
@@:

	cCall	IGlobalAlloc,<bx,dwBytes>	 ;dxax>

	assumes	es, nothing
	push	ax
	test	al,GA_FIXED
	jnz	@F
	cCall	MyLock,<ax>
@@:
	pop	dx
cEnd
```
## Description

- **Inferred:** 60 lines of masm-win assembly. The body contains 2 call/jump instructions and references 9 registers.
- Calls: IGlobalAlloc, MyLock.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `aflags` | `WORD` | **Inferred:** declared with `parmW   aflags`, a stack argument. |
| `dwBytes` | `DWORD` | **Inferred:** declared with `parmD	dwBytes`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 7 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 7 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BH, BL, BX, CL, CX, DX, ES |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 73 | import | confirmed |
| [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1483 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 126 | import | confirmed |
| [FarMyAlloc](/functions/win31-core-kernel/farmyalloc-8cfdd79c) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 132 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 56 | import | confirmed |
| [MyResAlloc](/functions/win31-core-kernel/myresalloc-d4060a7b) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 130 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 73
;externNP MyFree
externNP SegReloc
externNP MyAlloc
externNP MyAllocLinear			; MyAlloc with useful parameters
externNP MyLock
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1483
	xor	cx,cx			; No, allocate zero length
	push	es			; object so that we guarantee
	cCall	FarMyAlloc,<bx,cx,cx>	; we will have a handle.
	pop	es
	or	dx,dx			; Fail if we cant get a handle
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 126


externNP MyAlloc
cProc	FarMyAlloc,<PUBLIC,FAR,NODATA>
    parmW   aflags
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 132
    parmW   nelem
cBegin
	cCall	MyAlloc,<aflags,nsize,nelem>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 56
assumes ES,NOTHING

externNP MyAlloc
externNP MyLock
externNP GetOwner
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 130
	mov	bx,resFlags		; Allocate memory for
	or	bl,NSTYPE or RNMOVE	; non-code, non-data segment
	cCall	MyAlloc,<bx,nBytes,nAlign>
	test	dl,GA_FIXED
	jnz	mysox
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 312 | call | confirmed |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 318 | call | confirmed |

## Related functions

- [SafeCall](/functions/win31-core-kernel/safecall-436fbf5c) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetExpWinVer](/functions/win31-core-kernel/getexpwinver-756f4241) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyAllocLinear](/functions/win31-core-kernel/myalloclinear-867f7c2a) — WIN31/CORE/KERNEL/LDUTIL.ASM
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
