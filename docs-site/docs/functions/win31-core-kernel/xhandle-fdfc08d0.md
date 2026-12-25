---
title: "xhandle (KERNEL)"
description: "xhandle is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 596) that performs a specific step of the subsystem it belongs to."
keywords:
  - "xhandle"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/xhandle-fdfc08d0"
sidebar_label: "xhandle"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"xhandle is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 596) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"xhandle (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"xhandle, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/xhandle-fdfc08d0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/xhandle-fdfc08d0\",\"name\":\"xhandle\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"xhandle\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# xhandle

xhandle is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 596) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GINTERF.ASM#L596) |
| Lines | 596-626 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	xhandle,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	xhandle,<PUBLIC,NEAR>
cBegin nogen
	pop	dx			; Get near return address
	mov	bx,sp			; Get seg parameter from stack
	mov	ax,ss:[bx+4]
	cmp	ax,-1			; Is it -1?
	jnz	xh1
	mov	ax,ds			; Yes, use callers DS
xh1:	inc	bp
	push	bp
	mov	bp,sp
	push	ds			; Save DS:DI
	push	di
	call	genter
	push	dx
	mov	dx,ax
	push	si

	call	pdref

	mov	dx,ax			; get seg address in DX
	jz	xhandle_ret		; invalid or discarded handle
	mov	bx,si
	or	si,si
	jz	xhandle_ret
	mov	ax,si

xhandle_ret:
	pop	si
	ret
cEnd nogen
```
## Description

- **Inferred:** 31 lines of masm-win assembly. The body contains 2 call/jump instructions and references 9 registers.
- Calls: genter, pdref.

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
| Registers referenced | AX, BP, BX, DI, DS, DX, SI, SP, SS |
| Push / pop | 5 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 692 | call | confirmed |
| [ILockSegment](/functions/win31-core-kernel/ilocksegment-a0030dad) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 702 | call | confirmed |
| [IGlobalFix](/functions/win31-core-kernel/iglobalfix-10d8508d) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 716 | call | confirmed |
| [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-9ff1d17e) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 727 | call | confirmed |
| [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-68372b0e) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 740 | call | confirmed |
| [IGlobalSize](/functions/win31-core-kernel/iglobalsize-3e799e71) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 751 | call | confirmed |
| [IGlobalFlags](/functions/win31-core-kernel/iglobalflags-25775fad) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 777 | call | confirmed |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-2486a780) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 921 | call | confirmed |
| [IGlobalUnWire](/functions/win31-core-kernel/iglobalunwire-5528c6a6) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1009 | call | confirmed |
| [IGlobalLRUOldest](/functions/win31-core-kernel/igloballruoldest-c0089fa0) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1213 | call | confirmed |
| [IGlobalLRUNewest](/functions/win31-core-kernel/igloballrunewest-f4af5f82) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1224 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 692
	push	cs
	push	ax
	call	xhandle			; Go around the houses
	PROFILE	GlobalHandle
	xchg	ax, dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 702
;	parmW   seg
cBegin	nogen
	call	xhandle			; Get handle
	PROFILE	LOCKSEGMENT
	jz	@F			; Ignore invalid or discarded objects
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 716
;	parmW   seg
cBegin	nogen
	call	xhandle			; Get handle
	PROFILE	GLOBALFIX
	jz	xhandlex		; Ignore invalid or discarded objects
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 727
;	parmW   seg
cBegin	nogen
	call	xhandle			; Get handle
	PROFILE	UNLOCKSEGMENT
	jz	xhandlex		; Ignore invalid or discarded objects
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 740
;	parmW   seg
cBegin	nogen
	call	xhandle			; Get handle
	PROFILE	GLOBALUNFIX
	jz	xhandlex		; Ignore invalid or discarded objects
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 751
;	parmW   handle
cBegin	nogen
	call	xhandle			; Call ghandle with handle in DX
	PROFILE	GLOBALSIZE
	jnz	gs1			; Continue if valid handle
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 777
;	parmW   handle
cBegin	nogen
	call	xhandle			; Call ghandle with handle in DX
	PROFILE	GLOBALFLAGS
	xchg	cl,ch			; Return lock count in low half
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 921
	UnSetKernelDS
endif
	call	xhandle
	push	si
	jz	gw_done			; Ignore invalid or discarded objects
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1009
;	parmW	handle
cBegin	nogen
	call	xhandle
	jnz	guw_go
	jmp	xhandlex
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1213
;	parmW	handle
cBegin	nogen
	call	xhandle			; Call ghandle with handle in DX
	jz	xhandlex2
	call	glrubot
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1224
;	parmW	handle
cBegin	nogen
	call	xhandle			; Call ghandle with handle in DX
	jz	xhandlex2
	call	glrutop
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [genter](/functions/win31-core-kernel/genter-fd4a2bd4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 609 | call | confirmed |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 614 | call | confirmed |

## Related functions

- [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-3184899b) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ea1c12cb) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-49d20a37) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-a0030dad) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-10d8508d) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-9ff1d17e) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-68372b0e) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalSize](/functions/win31-core-kernel/iglobalsize-3e799e71) — WIN31/CORE/KERNEL/2GINTERF.ASM

There are 20 more functions in [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
