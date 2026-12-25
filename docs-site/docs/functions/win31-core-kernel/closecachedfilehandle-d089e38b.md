---
title: "CloseCachedFileHandle (KERNEL)"
description: "CloseCachedFileHandle is an assembly entry point in WIN31/CORE/KERNEL/LDCACHE.ASM (line 225) that closes a resource. Signature, definition, callers and call…"
keywords:
  - "CloseCachedFileHandle"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/closecachedfilehandle-d089e38b"
sidebar_label: "CloseCachedFileHandle"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CloseCachedFileHandle is an assembly entry point in WIN31/CORE/KERNEL/LDCACHE.ASM (line 225) that closes a resource. Signature, definition, callers and call\\u2026\",\"headline\":\"CloseCachedFileHandle (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CloseCachedFileHandle, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/closecachedfilehandle-d089e38b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/closecachedfilehandle-d089e38b\",\"name\":\"CloseCachedFileHandle\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CloseCachedFileHandle\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CloseCachedFileHandle

CloseCachedFileHandle is an assembly entry point in WIN31/CORE/KERNEL/LDCACHE.ASM (line 225) that closes a resource.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDCACHE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDCACHE.ASM#L225) |
| Lines | 225-238 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	CloseCachedFileHandle,<PUBLIC,NEAR>,<bx,ds,es>
```
## Full definition

```nasm
cProc	CloseCachedFileHandle,<PUBLIC,NEAR>,<bx,ds,es>
	parmW	fh
cBegin
;;;	SetKernelDS
;;;	mov	es, curTDB
;;;	mov	bx, es:[TDB_PDB]
;;;	cmp	bx, Win_PDB
;;;	je	ccfh_okPDB
;;;	mov	Win_PDB, bx
;;;	mov	cur_dos_PDB, bx
;;;	mov	ah, 50h
;;;	call	real_DOS
;;;ccfh_okPDB:
cEnd
```
## Description

- **Inferred:** 14 lines of masm-win assembly. The body contains 0 call/jump instructions and references 4 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `fh` | `WORD` | **Inferred:** declared with `parmW	fh`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, BX, DS, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 77 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 61 | import | confirmed |
| [DefaultResourceHandler](/functions/win31-core-kernel/defaultresourcehandler-ef8ad38d) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 736 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 77
externNP MyLock
externNP GetCachedFileHandle
externNP CloseCachedFileHandle
externNP GetOwner
externNP SetOwner
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 61
externNP SetOwner
externNP GetCachedFileHandle
externNP CloseCachedFileHandle

externFP AllocSelectorArray
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 736
;;;	cCall	_lclose,<di>
	push	bx
	cCall	CloseCachedFileHandle,<di>
	mov	bx, SavePDB
	mov	Win_PDB, bx	; Restore PDB
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [FarGetCachedFileHandle](/functions/win31-core-kernel/fargetcachedfilehandle-b019c229) — WIN31/CORE/KERNEL/LDCACHE.ASM
- [GetCachedFileHandle](/functions/win31-core-kernel/getcachedfilehandle-ace6e53c) — WIN31/CORE/KERNEL/LDCACHE.ASM
- [FlushCachedFileHandle](/functions/win31-core-kernel/flushcachedfilehandle-29b20da6) — WIN31/CORE/KERNEL/LDCACHE.ASM
- [CloseCachedFiles](/functions/win31-core-kernel/closecachedfiles-4a043da1) — WIN31/CORE/KERNEL/LDCACHE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
