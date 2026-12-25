---
title: "CloseCachedFiles (KERNEL)"
description: "CloseCachedFiles is an assembly entry point in WIN31/CORE/KERNEL/LDCACHE.ASM (line 348) that closes a resource. Signature, definition, callers and call sites…"
keywords:
  - "CloseCachedFiles"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/closecachedfiles-4a043da1"
sidebar_label: "CloseCachedFiles"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CloseCachedFiles is an assembly entry point in WIN31/CORE/KERNEL/LDCACHE.ASM (line 348) that closes a resource. Signature, definition, callers and call sites\\u2026\",\"headline\":\"CloseCachedFiles (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CloseCachedFiles, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/closecachedfiles-4a043da1\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/closecachedfiles-4a043da1\",\"name\":\"CloseCachedFiles\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CloseCachedFiles\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CloseCachedFiles

CloseCachedFiles is an assembly entry point in WIN31/CORE/KERNEL/LDCACHE.ASM (line 348) that closes a resource.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDCACHE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDCACHE.ASM#L348) |
| Lines | 348-377 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	CloseCachedFiles,<PUBLIC,FAR>,<ax,bx,cx,di,ds>
```
## Full definition

```nasm
cProc	CloseCachedFiles,<PUBLIC,FAR>,<ax,bx,cx,di,ds>
	parmW	pdb
cBegin
	SetKernelDS
	mov	bx, pdb
	mov	Win_PDB, bx
;;;	mov	ah, 50h
;;;	call	real_DOS		; Run on the new guy

	mov	dx, bx
	mov	cx, fhCacheLen
	mov	di, dataOffset fhCache
ccf_search:
	mov	bx, [di.Cachefh]
	or	bx, bx
	je	ccf_next
	mov	ah, 3Eh			; Close the file
	call	real_DOS

	cmp	dx,topPDB		; If closing cached files on
	jne	ccf_next		;   the kernel's PDB, mark the
	xor	ax,ax			;   cache entry as free
	mov	[di.Cachefh], ax
	mov	[di.CacheExe], ax

ccf_next:
	add	di, size fhCacheStruc
	loop	ccf_search

cEnd
```
## Description

- **Inferred:** 30 lines of masm-win assembly. The body contains 1 call/jump instructions and references 7 registers.
- Calls: real_dos.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pdb` | `WORD` | **Inferred:** declared with `parmW	pdb`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 2 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 2 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AX, BX, CX, DI, DS, DX |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 12 | import | confirmed |
| [WinOldApCall](/functions/win31-core-kernel/winoldapcall-3acebb77) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 1098 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 12
.list

externFP CloseCachedFiles
externFP Int21Handler
externFP Far_real_dos
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 1098

	push	Win_PDB			; Save current PDB
	cCall	CloseCachedFiles,<topPDB> ; close the cached files--really
	pop	Win_PDB			; 'Set' it back
;;;	mov	bx, Win_PDB
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 365 | call | confirmed |

## Related functions

- [FarGetCachedFileHandle](/functions/win31-core-kernel/fargetcachedfilehandle-b019c229) — WIN31/CORE/KERNEL/LDCACHE.ASM
- [GetCachedFileHandle](/functions/win31-core-kernel/getcachedfilehandle-ace6e53c) — WIN31/CORE/KERNEL/LDCACHE.ASM
- [CloseCachedFileHandle](/functions/win31-core-kernel/closecachedfilehandle-d089e38b) — WIN31/CORE/KERNEL/LDCACHE.ASM
- [FlushCachedFileHandle](/functions/win31-core-kernel/flushcachedfilehandle-29b20da6) — WIN31/CORE/KERNEL/LDCACHE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
