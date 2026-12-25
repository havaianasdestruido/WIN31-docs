---
title: "FarGetCachedFileHandle (KERNEL)"
description: "FarGetCachedFileHandle is an assembly entry point in WIN31/CORE/KERNEL/LDCACHE.ASM (line 69) that performs a specific step of the subsystem it belongs to."
keywords:
  - "FarGetCachedFileHandle"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/fargetcachedfilehandle-b019c229"
sidebar_label: "FarGetCachedFileHandle"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FarGetCachedFileHandle is an assembly entry point in WIN31/CORE/KERNEL/LDCACHE.ASM (line 69) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"FarGetCachedFileHandle (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FarGetCachedFileHandle, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/fargetcachedfilehandle-b019c229\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/fargetcachedfilehandle-b019c229\",\"name\":\"FarGetCachedFileHandle\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FarGetCachedFileHandle\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FarGetCachedFileHandle

FarGetCachedFileHandle is an assembly entry point in WIN31/CORE/KERNEL/LDCACHE.ASM (line 69) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDCACHE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDCACHE.ASM#L69) |
| Lines | 69-75 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	FarGetCachedFileHandle,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	FarGetCachedFileHandle,<PUBLIC,FAR>
	parmW	hExe
	parmW	keepfh
	parmW	fh
cBegin
	cCall	GetCachedFileHandle,<hExe,keepfh,fh>
cEnd
```
## Description

- **Inferred:** 7 lines of masm-win assembly. The body contains 1 call/jump instructions and references 0 registers.
- Calls: GetCachedFileHandle.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hExe` | `WORD` | **Inferred:** declared with `parmW	hExe`, a stack argument. |
| `keepfh` | `WORD` | **Inferred:** declared with `parmW	keepfh`, a stack argument. |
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
| Attributes | PUBLIC, FAR |
| Registers referenced | none recorded |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 77 | import | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 77
externFP GetProcAddress
externFP MyOpenFile
externFP FarGetCachedFileHandle
externFP FarEntProcAddress
externFP FlushCachedFileHandle
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetCachedFileHandle](/functions/win31-core-kernel/getcachedfilehandle-ace6e53c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 74 | call | confirmed |

## Related functions

- [GetCachedFileHandle](/functions/win31-core-kernel/getcachedfilehandle-ace6e53c) — WIN31/CORE/KERNEL/LDCACHE.ASM
- [CloseCachedFileHandle](/functions/win31-core-kernel/closecachedfilehandle-d089e38b) — WIN31/CORE/KERNEL/LDCACHE.ASM
- [FlushCachedFileHandle](/functions/win31-core-kernel/flushcachedfilehandle-29b20da6) — WIN31/CORE/KERNEL/LDCACHE.ASM
- [CloseCachedFiles](/functions/win31-core-kernel/closecachedfiles-4a043da1) — WIN31/CORE/KERNEL/LDCACHE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
