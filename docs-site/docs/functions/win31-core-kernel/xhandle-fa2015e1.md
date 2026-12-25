---
title: "xhandle (KERNEL) (3GINTERF.ASM)"
description: "xhandle is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 608) that performs a specific step of the subsystem it belongs to."
keywords:
  - "xhandle"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/xhandle-fa2015e1"
sidebar_label: "xhandle"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"xhandle is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 608) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"xhandle (KERNEL) (3GINTERF.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"xhandle, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/xhandle-fa2015e1\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/xhandle-fa2015e1\",\"name\":\"xhandle\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"xhandle\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# xhandle

xhandle is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 608) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM#L608) |
| Lines | 608-640 |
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
	jnz	short xh1
	mov	ax,ds			; Yes, use callers DS
xh1:	inc	bp
	push	bp
	mov	bp,sp
	push	ds			; Save DS:DI
	push	edi
	push	esi
	SetKernelDS	FS
	mov	ds,pGlobalHeap		; Point to master object
	xor	edi,edi
	inc	[di].gi_lrulock
	push	dx
	mov	dx,ax
	call	pdref
	xchg	dx,ax			; get seg address in DX
	jz	short xhandle_ret		; invalid or discarded handle
	test	al, GA_FIXED
	jnz	short xhandle_fixed
	or	ax, ax
	jmps	xhandle_ret
xhandle_fixed:
	xor	bx, bx			; Set ZF
xhandle_ret:
	ret
	UnSetKernelDS	FS
cEnd nogen
```
## Description

- **Inferred:** 33 lines of masm-win assembly. The body contains 1 call/jump instructions and references 11 registers.
- Calls: pdref.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 4 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BP, BX, DI, DS, DX, EDI, ESI, SP, SS |
| Push / pop | 5 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-0e2e8496) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 649 | call | confirmed |
| [MyLock](/functions/win31-core-kernel/mylock-1cf8d8f3) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 711 | call | confirmed |
| [ILockSegment](/functions/win31-core-kernel/ilocksegment-476185f7) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 720 | call | confirmed |
| [IGlobalFix](/functions/win31-core-kernel/iglobalfix-ece75b94) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 732 | call | confirmed |
| [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-039ba09c) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 742 | call | confirmed |
| [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-2fcb9ae5) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 753 | call | confirmed |
| [IGlobalSize](/functions/win31-core-kernel/iglobalsize-3031f4a8) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 762 | call | confirmed |
| [IGlobalFlags](/functions/win31-core-kernel/iglobalflags-ed7d2a57) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 790 | call | confirmed |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-70b2a3f7) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 810 | call | confirmed |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-daa6fd39) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 992 | call | confirmed |
| [IGlobalUnWire](/functions/win31-core-kernel/iglobalunwire-57a27bf7) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1089 | call | confirmed |
| [IGlobalLRUOldest](/functions/win31-core-kernel/igloballruoldest-ff01ca4a) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1319 | call | confirmed |
| [IGlobalLRUNewest](/functions/win31-core-kernel/igloballrunewest-fa291ee5) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1330 | call | confirmed |
| [IGlobalPageLock](/functions/win31-core-kernel/iglobalpagelock-150d688b) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1813 | call | confirmed |
| [IGlobalPageUnlock](/functions/win31-core-kernel/iglobalpageunlock-f9b741cf) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1875 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 649
	call	xhandle_norip
else
	call	xhandle
endif
	mov	ebx, esi
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 711
	push	cs
	push	ax
	call	xhandle
	xchg	ax, dx
	jmps	xhandlex
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 720
;	parmW   seg
cBegin	nogen
	call	xhandle			; Get handle
	jz	short xhandlex		; Ignore invalid or discarded objects
	test	cl,GA_DISCARDABLE
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 732
;	parmW   seg
cBegin	nogen
	call	xhandle			; Get handle
	jz	short xhandlex		; Ignore invalid or discarded objects
	call	glock
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 742
;	parmW   seg
cBegin	nogen
	call	xhandle			; Get handle
	jz	short xhandlex		; Ignore invalid or discarded objects
	test	cl,GA_DISCARDABLE
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 753
;	parmW   seg
cBegin	nogen
	call	xhandle			; Get handle
	jz	short xhandlex		; Ignore invalid or discarded objects
	call	gunlock
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 762
;	parmW   handle
cBegin	nogen
	call	xhandle			; Call ghandle with handle in DX
	jnz	short gs1			; Continue if valid handle
	or	dx,dx
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 790
;	parmW   handle
cBegin	nogen
	call	xhandle			; Call ghandle with handle in DX
	xchg	cl,ch			; Return lock count in low half
	mov	ax,cx			; Let caller do jcxz to test failure
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 810
;	parmW   handle
cBegin	nogen
	call	xhandle			; Call ghandle with handle in DX
	jz	short lock1			; Ignore invalid or discarded objects
if KDEBUG
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 992
	UnSetKernelDS
endif
	call	xhandle
	jz	short gw_done		; Ignore invalid or discarded objects
	call	gwire	     		; Copy it low if possible
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1089
;	parmW	handle
cBegin	nogen
	call	xhandle
	jz	short guw_done
if 0
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1319
;	parmW	handle
cBegin	nogen
	call	xhandle			; Call ghandle with handle in DX
	jz	short xhandlex2
	call	glrubot
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1330
;	parmW	handle
cBegin	nogen
	call	xhandle			; Call ghandle with handle in DX
	jz	short xhandlex2
	call	glrutop
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1813
;	parmW   handle
cBegin	nogen
	call	xhandle
	or	ax,ax
	jz	short gpl_fail		; Ignore invalid or discarded objects
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1875
;	parmW   handle
cBegin	nogen
	call	xhandle
	or	ax,ax
	jz	short gpu_fail		; Ignore invalid or discarded objects
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 628 | call | confirmed |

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
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-0e2e8496) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-6d0ed2ee) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-1cf8d8f3) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-476185f7) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-ece75b94) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-039ba09c) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-2fcb9ae5) — WIN31/CORE/KERNEL/3GINTERF.ASM

There are 22 more functions in [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
