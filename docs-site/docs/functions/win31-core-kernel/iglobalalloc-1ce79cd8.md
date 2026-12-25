---
title: "IGlobalAlloc (KERNEL) (3GINTERF.ASM)"
description: "IGlobalAlloc is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 295) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IGlobalAlloc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/iglobalalloc-1ce79cd8"
sidebar_label: "IGlobalAlloc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGlobalAlloc is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 295) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IGlobalAlloc (KERNEL) (3GINTERF.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGlobalAlloc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalalloc-1ce79cd8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalalloc-1ce79cd8\",\"name\":\"IGlobalAlloc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGlobalAlloc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGlobalAlloc

IGlobalAlloc is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 295) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM#L295) |
| Lines | 295-332 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGlobalAlloc,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	IGlobalAlloc,<PUBLIC,FAR>
	parmW	flags
	parmD	nbytes
cBegin
	GENTER32			; About to modify memory arena

	cCall	MyGetAppCompatFlags		; Ignore the NODISCARD flag
	test	al, GACF_IGNORENODISCARD	;   for selected modules
	mov	ax, flags
	jz	short @f
	call	IsKernelCalling 		; needs caller's CS @ [bp+4]
	jz	short @f			; skip hack if kernel calling us
	and	al, NOT GA_NODISCARD
@@:
	xor	dx,dx			; No handle
	lea	bx,nbytes		; Convert requested bytes to paragraphs
	call	gbtop			; ... into BX
	call	galloc
ifdef ?CHECKMEM
if KDEBUG
	call	CheckMem
endif
endif
	CheckHeap   GlobalAlloc
	GLEAVE32
if kdebug
	or	ax, ax
	jnz	@F
	push	ax
	push	bx
	mov	bx, seg_nbytes
	mov	ax, off_nbytes
	krDebugOut	<DEB_TRACE or DEB_krMemMan>, "GlobalAlloc(#bx#AX) failed for %ss2"
	pop	bx
	pop	ax
@@:
endif
cEnd
```
## Description

- **Inferred:** 38 lines of masm-win assembly. The body contains 5 call/jump instructions and references 6 registers.
- Calls: MyGetAppCompatFlags, IsKernelCalling, gbtop, galloc, CheckMem.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `flags` | `WORD` | **Inferred:** declared with `parmW	flags`, a stack argument. |
| `nbytes` | `DWORD` | **Inferred:** declared with `parmD	nbytes`, a stack argument. |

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
| Registers referenced | AL, AX, BP, BX, CS, DX |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GlobalDOSAlloc](/functions/win31-core-kernel/globaldosalloc-c03e2c1e) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1749 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 70 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1112 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1129 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 11 | import | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 212 | call | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 408 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 24 | import | confirmed (ambiguous name) |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 474 | call | confirmed (ambiguous name) |
| [iterated_data_seg](/functions/win31-core-kernel/iterated-data-seg-0b0158c0) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1097 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 12 | import | confirmed (ambiguous name) |
| [LKExeHeader](/functions/win31-core-kernel/lkexeheader-c2f6c232) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 303 | call | confirmed (ambiguous name) |
| [LKAllocSegs](/functions/win31-core-kernel/lkallocsegs-17abf024) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 491 | call | confirmed (ambiguous name) |
| [LKAllocSegs](/functions/win31-core-kernel/lkallocsegs-17abf024) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 519 | call | confirmed (ambiguous name) |
| [LKAllocSegs](/functions/win31-core-kernel/lkallocsegs-17abf024) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 540 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 50 | import | confirmed (ambiguous name) |
| [MyAlloc](/functions/win31-core-kernel/myalloc-d1894915) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 312 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1749
cBegin
	mov	ax,GA_ALLOC_DOS shl 8
	cCall	IGlobalAlloc,<ax,nbytes>
	xor	dx, dx			; In case of error return
	or	ax, ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 70

externFP lstrlen
externFP IGlobalAlloc
externFP IGlobalFree
externFP IGlobalRealloc
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1112
	xor	ax,ax
	mov	bx,GA_SHAREABLE shl 8 OR GA_MOVEABLE
	cCall	IGlobalAlloc,<bx,ax,ax>
	mov	[WinIniInfo.hBuffer], ax
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1129
	xor	ax,ax
	mov	bx,GA_SHAREABLE shl 8 OR GA_MOVEABLE
	cCall	IGlobalAlloc,<bx,ax,ax>
	mov	[PrivateProInfo.hBuffer],ax
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 11
externA	 __AHINCR

externFP IGlobalAlloc
externFP IGlobalFree
externFP FarSetOwner
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 212
	xor	ax,ax			; Allocate a fixed block for header
	mov	bx,GA_ZEROINIT or GA_MOVEABLE
	cCall	IGlobalAlloc,<bx,ax,di>  ;  that isn't code or data.
	or	ax,ax
	jnz	@F
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 408
	mov	cl, GA_MOVEABLE+GA_NODISCARD+GA_NOCOMPACT
	push	es
	cCall	IGlobalAlloc,<cx,dx,ax>  ; Allocate this much memory
	pop	es
	or	ax, ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 24

externFP IGlobalFree
externFP IGlobalAlloc
externFP IGlobalReAlloc
externFP IGlobalLock
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 474
.286
endif
	cCall	IGlobalAlloc,<ax,xsize>
	mov	hrleseg,ax	; Save handle
	or	ax,ax		; Did we get the memory
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1097
	push	bx
	push	cx
	cCall	IGlobalAlloc,<0,0,cx>
	mov	temp_buf,ax
	pop	cx
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 12
.list

externFP IGlobalAlloc
externFP IGlobalLock
externFP IGlobalUnlock
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 303

	xor	ax,ax			; Allocate a block for header
	cCall	IGlobalAlloc,<GA_MOVEABLE,ax,di>
	push	ax
	cCall	IGlobalLock,<ax>
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 491
	xor	ax,ax
	mov	bx,(GA_ALLOC_LOW or GA_CODE_DATA) shl 8
	cCall	IGlobalAlloc,<bx,ax,di>
	or	ax,ax
	jz	lkallocfail
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 519
	mov	bh,GA_DISCARDABLE + GA_SHAREABLE + GA_CODE_DATA
	mov	bl,GA_MOVEABLE + GA_DISCCODE
	cCall	IGlobalAlloc,<bx,ax,ax>
	or	ax,ax
	jz	lkallocfail
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 540
	mov	bx,ds:[si].ns_minalloc
	xor	ax,ax
	cCall	IGlobalAlloc,<ax,ax,bx>
	pop	bx
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 50
endif

externFP IGlobalAlloc
externFP IGlobalFree
;externFP IGlobalLock
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 312
@@:

	cCall	IGlobalAlloc,<bx,dwBytes>	 ;dxax>

	assumes	es, nothing
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyGetAppCompatFlags](/functions/win31-core-kernel/mygetappcompatflags-c40e3d1b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 301 | call | confirmed |
| [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ab6ae873) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 305 | call | confirmed |
| [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 311 | call | confirmed |
| [galloc](/functions/win31-core-kernel/galloc-5d93d661) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 312 | call | confirmed |
| [CheckMem](/functions/win31-core-kernel/checkmem-5880fa20) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 315 | call | confirmed |

## Related functions

- [CheckMem](/functions/win31-core-kernel/checkmem-5880fa20) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-c5e68a59) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) — WIN31/CORE/KERNEL/3GINTERF.ASM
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
- [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-2fcb9ae5) — WIN31/CORE/KERNEL/3GINTERF.ASM

There are 22 more functions in [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
