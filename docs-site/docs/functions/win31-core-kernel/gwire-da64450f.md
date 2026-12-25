---
title: "gwire (KERNEL)"
description: "gwire is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1011) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gwire"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gwire-da64450f"
sidebar_label: "gwire"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gwire is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1011) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gwire (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gwire, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gwire-da64450f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gwire-da64450f\",\"name\":\"gwire\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gwire\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gwire

gwire is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1011) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM#L1011) |
| Lines | 1011-1062 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gwire,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gwire,<PUBLIC,NEAR>
cBegin nogen
	ReSetKernelDS	fs
	or	Kernel_Flags[1],kf1_MEMORYMOVED
	push	ax			; Save handle
	push	cx
	test	cl,GA_DISCARDABLE
	jz	short @F
	inc	ds:[esi].pga_count	; don't want to discard if discardable
@@:	xor	ax,ax			; Try to get a fixed segment.
	mov	ebx,ds:[esi].pga_size
	mov	cx,ds:[esi].pga_owner

	call	gsearch 		; AX = segment
	pop	cx
	pop	bx			; Object handle.
	push	eax			; Return from gsearch
	cCall	get_arena_pointer32,<bx>	; Get arena header, gsearch may
					; have moved the global object!
	mov	esi,eax			; ESI is old block
	test	cl,GA_DISCARDABLE
	jz	short @F
	dec	ds:[esi].pga_count	; undo lock
@@:
	pop	eax			; EAX is new block
	or	eax,eax
	push	bx			; Handle
	jz	short lock_in_place	; Couldn't get memory.
	mov	ebx, ds:[eax].pga_address
	cmp	ebx, ds:[esi].pga_address
	jbe	short ok_to_move	; Let's not move it up in memory!!
	cCall	PreAllocArena
	jz	short lock_in_place

	push	esi
	mov	esi, eax
	xor	edx, edx
	call	gmarkfree
	pop	esi
	jmp	short lock_in_place

ok_to_move:
	mov	edx, esi
	mov	esi, eax
	mov	ebx,ga_next		; This is always an exact fit.
	call	gmovebusy		; Wire it on down.

lock_in_place:
	pop	bx			; Handle
	ret
	UnSetKernelDS	fs
cEnd nogen
```
## Description

- **Inferred:** 52 lines of masm-win assembly. The body contains 5 call/jump instructions and references 9 registers.
- Calls: gsearch, get_arena_pointer32, PreallocArena, gmarkfree, gmovebusy.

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
| Registers referenced | AX, BX, CL, CX, DS, EAX, EBX, EDX, ESI |
| Push / pop | 5 / 5 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-daa6fd39) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 994 | call | confirmed |
| [IGlobalPageLock](/functions/win31-core-kernel/iglobalpagelock-150d688b) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1821 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 994
	call	xhandle
	jz	short gw_done		; Ignore invalid or discarded objects
	call	gwire	     		; Copy it low if possible
	inc	ds:[esi].pga_count	; Lock it down.
	test	ds:[esi].pga_flags,GA_DISCCODE
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1821

	push	dx
	call	gwire			; Move it LOW!
	pop	bx
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1024 | call | confirmed |
| [get_arena_pointer32](/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1028 | call | confirmed |
| [PreallocArena](/functions/win31-core-kernel/preallocarena-86fd9e8d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1042 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1048 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1056 | call | confirmed |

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
