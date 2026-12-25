---
title: "IGlobalReAlloc (KERNEL)"
description: "IGlobalReAlloc is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 313) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IGlobalReAlloc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/iglobalrealloc-50b48122"
sidebar_label: "IGlobalReAlloc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGlobalReAlloc is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 313) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IGlobalReAlloc (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGlobalReAlloc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalrealloc-50b48122\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalrealloc-50b48122\",\"name\":\"IGlobalReAlloc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGlobalReAlloc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGlobalReAlloc

IGlobalReAlloc is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 313) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GINTERF.ASM#L313) |
| Lines | 313-354 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGlobalReAlloc,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	IGlobalReAlloc,<PUBLIC,FAR>,<si,di>
	parmW   handle
	parmD   nbytes
	parmW   rflags
cBegin
;
; Does this thing have any ring bits or LDT bit?  If not, then it
; could be a selector incorrectly converted to a handle.
;
	test	byte ptr handle,7
	jnz	@F
if KDEBUG
	Trace_Out "GlobalReAlloc:"
	push	seg ThisIsForTurboPascal
	push	offset ThisIsForTurboPascal
	cCall	OutputDebugString
	INT3_WARN
endif
	dec	handle
@@:

	call	genter		; About to modify memory arena
	PROFILE GLOBALREALLOC

	cCall	MyGetAppCompatFlags		; Ignore the NODISCARD flag
	test	al, GACF_IGNORENODISCARD	;   for selected modules
	mov	ax, rflags
	jz	@f
	call	IsKernelCalling 		; needs caller's CS @ [bp+4]
	jz	@f				; skip hack if kernel calling us
	and	al, NOT GA_NODISCARD
@@:
	mov	dx,handle
	;mov	ax,rflags
	lea	bx,nbytes	; Convert requested bytes to paragraphs
	call	gbtop		; ... into BX
	call	grealloc
gr_done:
	CheckHeap   GlobalReAlloc
	call	gleave
	mov	es,di
cEnd
```
## Description

- **Inferred:** 42 lines of masm-win assembly. The body contains 7 call/jump instructions and references 9 registers.
- Calls: OutputDebugString, genter, MyGetAppCompatFlags, IsKernelCalling, gbtop, grealloc, gleave.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `handle` | `WORD` | **Inferred:** declared with `parmW   handle`, a stack argument. |
| `nbytes` | `DWORD` | **Inferred:** declared with `parmD   nbytes`, a stack argument. |
| `rflags` | `WORD` | **Inferred:** declared with `parmW   rflags`, a stack argument. |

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
| Registers referenced | AL, AX, BP, BX, CS, DI, DX, ES, SI |
| Push / pop | 2 / 0 |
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
| [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 328 | call | confirmed |
| [genter](/functions/win31-core-kernel/genter-fd4a2bd4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 334 | call | confirmed |
| [MyGetAppCompatFlags](/functions/win31-core-kernel/mygetappcompatflags-c40e3d1b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 337 | call | confirmed |
| [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ea1c12cb) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 341 | call | confirmed |
| [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 348 | call | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 349 | call | confirmed |
| [gleave](/functions/win31-core-kernel/gleave-b0c9eb10) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 352 | call | confirmed |

## Related functions

- [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-3184899b) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) — WIN31/CORE/KERNEL/2GINTERF.ASM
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
- [IGlobalSize](/functions/win31-core-kernel/iglobalsize-3e799e71) — WIN31/CORE/KERNEL/2GINTERF.ASM

There are 20 more functions in [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
