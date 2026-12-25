---
title: "lenter (KERNEL)"
description: "lenter is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 88) that performs a specific step of the subsystem it belongs to."
keywords:
  - "lenter"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lenter-ebbf0d6b"
sidebar_label: "lenter"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"lenter is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 88) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"lenter (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"lenter, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lenter-ebbf0d6b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lenter-ebbf0d6b\",\"name\":\"lenter\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"lenter\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# lenter

lenter is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 88) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LINTERF.ASM#L88) |
| Lines | 88-104 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	lenter,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	lenter,<PUBLIC,NEAR>
cBegin nogen
	mov	di,pLocalHeap
	mov	cx,1
	xchg	[di].li_lock,cx
	jcxz	enter1

; Should really do a WaitEvent

if KDEBUG
	xor	bx,bx
	kerror	ERR_LMEMCRIT,<lenter: local heap is busy>,bx,cx
endif

enter1: ret

cEnd nogen
```
## Description

- **Inferred:** 17 lines of masm-win assembly. The body contains 0 call/jump instructions and references 3 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | BX, CX, DI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ILocalAlloc](/functions/win31-core-kernel/ilocalalloc-a98e0f72) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 396 | call | confirmed |
| [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 476 | call | confirmed |
| [ILocalFree](/functions/win31-core-kernel/ilocalfree-edcc4510) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 702 | call | confirmed |
| [LocalCompact](/functions/win31-core-kernel/localcompact-737ec5bd) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 903 | call | confirmed |
| [LocalShrink](/functions/win31-core-kernel/localshrink-5f7be6d1) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 938 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 396
cBegin
	CheckHeap LocalAlloc
	call	lenter			; About to modify memory arena
	jcxz	la_ok
	xor	ax, ax
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 476
cBegin
	CheckHeap   LocalReAlloc
	call	lenter			; About to modify memory arena
	jcxz	lr_ok
	xor	ax, ax
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 702
	parmW   h
cBegin
	call	lenter			; About to modify memory arena
	jcxz	lf_ok
	xor	ax, ax
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 903
cBegin
	CheckHeap   LocalCompact
	call	lenter			; About to modify memory arena
	jcxz	lc_ok
	xor	ax, ax
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 938
; check the heap and lock it
	CheckHeap   LocalShrink
	call	lenter			; About to modify memory arena
	jcxz	ls_ok
	xor	ax, ax
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [lleave](/functions/win31-core-kernel/lleave-8ecaa8bb) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lhexpand](/functions/win31-core-kernel/lhexpand-68761abc) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lalign](/functions/win31-core-kernel/lalign-7c3829ac) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ldref](/functions/win31-core-kernel/ldref-725f153f) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lnotify](/functions/win31-core-kernel/lnotify-dbee786d) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalAlloc](/functions/win31-core-kernel/ilocalalloc-a98e0f72) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalFree](/functions/win31-core-kernel/ilocalfree-edcc4510) — WIN31/CORE/KERNEL/LINTERF.ASM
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
