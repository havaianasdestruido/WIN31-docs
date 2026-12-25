---
title: "IGlobalFree (KERNEL)"
description: "IGlobalFree is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 411) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IGlobalFree"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/iglobalfree-e160411c"
sidebar_label: "IGlobalFree"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGlobalFree is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 411) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IGlobalFree (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGlobalFree, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalfree-e160411c\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalfree-e160411c\",\"name\":\"IGlobalFree\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGlobalFree\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGlobalFree

IGlobalFree is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 411) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GINTERF.ASM#L411) |
| Lines | 411-487 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGlobalFree,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	IGlobalFree,<PUBLIC,FAR>,<si,di>
	parmW   handle

; if you add any local params or make this nogen or something similar,
; the references to [bp][-2] to access DS on stack will need to change!

cBegin
	call	genter			; About to modify memory arena
	PROFILE	GLOBALFREE
	xor	ax,ax			; In case handle = 0.
	mov	dx,handle
	or	dx,dx
	jnz	@F
	jmp	nothing_to_free
@@:
;
; Does this thing have any ring bits or LDT bit?  If not, then it
; could be a selector incorrectly converted to a handle.
;
	test	dl,7
	jnz	@F
if KDEBUG
	Trace_Out "GlobalFree:"
	push	seg ThisIsForTurboPascal
	push	offset ThisIsForTurboPascal
	cCall	OutputDebugString
	INT3_WARN
endif
	dec	dx
	mov	handle,dx
@@:

if ALIASES
	call	wipe_out_alias
endif
	push	dx
	call	pdref			; returns dx=handle, ax=selector
	pushf				; save pdref Z flag return

	cmp	ax,[bp][-2]		; Are we about to free the DS on
	jz	short yup		;  the stack and GP?
	cmp	dx,[bp][-2]
	jnz	short nope
yup:	xor	dx,dx			; Yup, zero DS image on stack...
	mov	[bp][-2],dx
nope:
	popf				; flags from pdref, Z set if discarded
	pop	dx

	jz	@f			; discarded can be freed, but has
					;   no arena pointer
	mov     bx, es			; Invalid handle if arena ptr = 0
	or	bx, bx
	jz	nothing_to_free
@@:

if KDEBUG
	or	si,si
	jz	freeo
	or	ch,ch			; Debugging check for count underflow
	jz	freeo
	pusha
	xor	bx,bx
	kerror	ERR_GMEMUNLOCK,<GlobalFree: freeing locked object>,bx,handle
	popa
freeo:
endif

	xor	cx,cx			; Dont check owner field
	call	gfree

nothing_to_free:
	CheckHeap   GlobalFree
	call	gleave
	mov	es,di

cEnd
```
## Description

- **Inferred:** 77 lines of masm-win assembly. The body contains 6 call/jump instructions and references 11 registers.
- Calls: genter, OutputDebugString, wipe_out_alias, pdref, gfree, gleave.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `handle` | `WORD` | **Inferred:** declared with `parmW   handle`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 9 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 9 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BP, BX, CH, CX, DI, DL, DS, DX, ES, SI |
| Push / pop | 5 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GlobalDOSFree](/functions/win31-core-kernel/globaldosfree-4eeb249f) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1540 | tail-call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1540
	parmW	handle
cBegin	nogen
	jmp	IGlobalFree
cEnd	nogen
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [genter](/functions/win31-core-kernel/genter-fd4a2bd4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 418 | call | confirmed |
| [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 436 | call | confirmed |
| [wipe_out_alias](/functions/win31-core-kernel/wipe-out-alias-6aa0b75b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 444 | call | confirmed |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 447 | call | confirmed |
| [gfree](/functions/win31-core-kernel/gfree-831df788) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 480 | call | confirmed |
| [gleave](/functions/win31-core-kernel/gleave-b0c9eb10) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 484 | call | confirmed |

## Related functions

- [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-3184899b) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ea1c12cb) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fdfc08d0) — WIN31/CORE/KERNEL/2GINTERF.ASM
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
