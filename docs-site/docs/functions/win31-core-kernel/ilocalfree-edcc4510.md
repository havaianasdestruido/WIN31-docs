---
title: "ILocalFree (KERNEL)"
description: "ILocalFree is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 699) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ILocalFree"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/ilocalfree-edcc4510"
sidebar_label: "ILocalFree"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ILocalFree is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 699) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ILocalFree (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ILocalFree, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ilocalfree-edcc4510\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ilocalfree-edcc4510\",\"name\":\"ILocalFree\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ILocalFree\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ILocalFree

ILocalFree is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 699) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LINTERF.ASM#L699) |
| Lines | 699-733 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	ILocalFree,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	ILocalFree,<PUBLIC,FAR>,<si,di>
	parmW   h
cBegin
	call	lenter			; About to modify memory arena
	jcxz	lf_ok
	xor	ax, ax
	jmp	lf_crit
lf_ok:
	CheckHeap   LocalFree
	mov	si,h			; Dereference handle
	call	ldref
	jz	free1			; Free handle if object discarded
if KDEBUG
	push	ds
	SetKernelDS
	mov	ds,curTDB
	assumes	ds, nothing
	cmp	ds:[TDB_ExpWinVer],201h
	pop	ds
	jb	dont_do_error_checking

	or	ch,ch			; No, is the handle locked?
	jz	freeo			; Yes, then don't free
	xor	bx,bx
	kerror	ERR_LMEMUNLOCK,<LocalFree: freeing locked object>,bx,h
	mov	si,h			; Dereference handle again
	call	ldref
freeo:
dont_do_error_checking:
endif
	call	lfree			; No, free the object
free1:	call	lhfree			; and any handle
freex:	call	lleave			; Arena is consistent now
lf_crit:
cEnd
```
## Description

- **Inferred:** 35 lines of masm-win assembly. The body contains 4 call/jump instructions and references 6 registers.
- Calls: lenter, ldref, lfree.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `h` | `WORD` | **Inferred:** declared with `parmW   h`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 5 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 5 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, CH, DI, DS, SI |
| Push / pop | 1 / 1 |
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
| [lenter](/functions/win31-core-kernel/lenter-ebbf0d6b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 702 | call | confirmed |
| [ldref](/functions/win31-core-kernel/ldref-725f153f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 709 | call | confirmed |
| [ldref](/functions/win31-core-kernel/ldref-725f153f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 725 | call | confirmed |
| [lfree](/functions/win31-core-kernel/lfree-6860f777) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 729 | call | confirmed |

## Related functions

- [lenter](/functions/win31-core-kernel/lenter-ebbf0d6b) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lleave](/functions/win31-core-kernel/lleave-8ecaa8bb) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lhexpand](/functions/win31-core-kernel/lhexpand-68761abc) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lalign](/functions/win31-core-kernel/lalign-7c3829ac) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ldref](/functions/win31-core-kernel/ldref-725f153f) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lnotify](/functions/win31-core-kernel/lnotify-dbee786d) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalAlloc](/functions/win31-core-kernel/ilocalalloc-a98e0f72) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalSize](/functions/win31-core-kernel/ilocalsize-fe548e41) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalFlags](/functions/win31-core-kernel/ilocalflags-30c6e5c1) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalLock](/functions/win31-core-kernel/ilocallock-b51ae5e1) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalLock](/functions/win31-core-kernel/ilocallock-fe961d16) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalUnlock](/functions/win31-core-kernel/ilocalunlock-9c54a027) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalUnlock](/functions/win31-core-kernel/ilocalunlock-1fc2080a) — WIN31/CORE/KERNEL/LINTERF.ASM
- [LocalHandle](/functions/win31-core-kernel/localhandle-61023b2b) — WIN31/CORE/KERNEL/LINTERF.ASM
- [LocalCompact](/functions/win31-core-kernel/localcompact-737ec5bd) — WIN31/CORE/KERNEL/LINTERF.ASM

There are 7 more functions in [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
