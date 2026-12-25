---
title: "IGlobalWire (KERNEL)"
description: "IGlobalWire is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 901) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IGlobalWire"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/iglobalwire-2486a780"
sidebar_label: "IGlobalWire"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGlobalWire is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 901) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IGlobalWire (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGlobalWire, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalwire-2486a780\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalwire-2486a780\",\"name\":\"IGlobalWire\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGlobalWire\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGlobalWire

IGlobalWire is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 901) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GINTERF.ASM#L901) |
| Lines | 901-982 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGlobalWire,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	IGlobalWire,<PUBLIC,FAR>
;	parmW   handle
cBegin nogen
	SetKernelDS	es
	or	Kernel_Flags[1],kf1_MEMORYMOVED
	UnSetKernelDS	es
if KDEBUG
	push	ds
	SetKernelDS
	cmp	[fBooting], 0
	jnz	shutup
	push	bx
	mov	bx, sp
	mov	bx, ss:[bx+8]
	krDebugOut <DEB_WARN OR DEB_KrMemMan>, "GlobalWire(#BX of %BX2) (try GlobalLock)"
	pop	bx
shutup:
	pop	ds
	UnSetKernelDS
endif
	call	xhandle
	push	si
	jz	gw_done			; Ignore invalid or discarded objects
	push	bx			; Save handle
	push	cx
	test	cl,GA_DISCARDABLE
	jz	@F
	inc	es:[di].ga_count	; don't want to discard if discardable
@@:	xor	ax,ax			; Try to get a fixed segment.
	mov	bx,es:[di].ga_size
	mov	cx,es:[di].ga_owner
	call	gsearch 		; AX = segment
	pop	cx
	pop	bx			; Object handle.
	push	ax			; Return from gsearch
	cCall	get_arena_pointer,<bx>	; Get arena header, gsearch may
	mov	es,ax			; have moved the global object!
	test	cl,GA_DISCARDABLE
	jz	@F
	dec	es:[di].ga_count	; undo lock
@@:
;;;	mov	es, es:[di].ga_next
;;;	mov	ax, es:[di].ga_prev	; REAL arena header
	mov	si,ax
;;;	mov	es,ax
	pop	ax
	or	ax,ax
	push	bx			; Handle
	jz	lock_in_place		; Couldn't get memory.
	push	ax			; New Block
	mov	bx,ax
	cCall	cmp_sel_address,<bx,si>	; Flags set as if cmp bx,si
	ja	oh_no_mr_bill		; Let's not move it up in memory!!
	pop	es
;	mov	bx,ga_next		; This is always an exact fit.
	call	gmovebusy		; Wire it on down.
lock_in_place:
	pop	bx			; Handle
	inc	es:[di].ga_count	; Lock it down.
	test	es:[di].ga_flags,GA_DISCCODE
	jz	not_disccode
	call	glrudel
	and	es:[di].ga_flags,NOT GA_DISCCODE
not_disccode:
	mov	ax,es
	mov	ax, es:[di].ga_handle
	Handle_To_Sel	al
gw_done:
	mov	dx,ax
	xor	ax,ax			; Make address SEG:OFF.
	pop	si
gw_ret:	jmp	xhandlex

oh_no_mr_bill:
	pop	bx			; kill what's on stack
	push	es
	mov	es, ax
	xor	si, si
	call	gmarkfree
	pop	es
	jmp	lock_in_place
cEnd nogen
```
## Description

- **Inferred:** 82 lines of masm-win assembly. The body contains 7 call/jump instructions and references 12 registers.
- Calls: xhandle, gsearch, get_arena_pointer, cmp_sel_address, gmovebusy, glrudel, gmarkfree.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 8 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 8 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BX, CL, CX, DI, DS, DX, ES, SI, SP, SS |
| Push / pop | 9 / 10 |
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
| [xhandle](/functions/win31-core-kernel/xhandle-fdfc08d0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 921 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 932 | call | confirmed |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 936 | call | confirmed |
| [cmp_sel_address](/functions/win31-core-kernel/cmp-sel-address-6f243867) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 952 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 956 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 962 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 979 | call | confirmed |

## Related functions

- [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-3184899b) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ea1c12cb) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fdfc08d0) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-49d20a37) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-a0030dad) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-10d8508d) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-9ff1d17e) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-68372b0e) — WIN31/CORE/KERNEL/2GINTERF.ASM

There are 20 more functions in [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
