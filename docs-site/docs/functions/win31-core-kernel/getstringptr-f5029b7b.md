---
title: "GetStringPtr (KERNEL)"
description: "GetStringPtr( hExe, offset ) - Procedure to return the far address of a string in the passed new EXE file's string table"
keywords:
  - "GetStringPtr"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getstringptr-f5029b7b"
sidebar_label: "GetStringPtr"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetStringPtr( hExe, offset ) - Procedure to return the far address of a string in the passed new EXE file's string table\",\"headline\":\"GetStringPtr (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetStringPtr, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getstringptr-f5029b7b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getstringptr-f5029b7b\",\"name\":\"GetStringPtr\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetStringPtr\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetStringPtr

GetStringPtr( hExe, offset ) - Procedure to return the far address of a string in the passed new EXE file's string table

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDFILE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDFILE.ASM#L286) |
| Lines | 286-295 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GetStringPtr,<PUBLIC,NEAR>,<si,di>
```
## Full definition

```nasm
cProc	GetStringPtr,<PUBLIC,NEAR>,<si,di>
	parmW	hExe
	parmW	fh
	parmW	soffset
cBegin
	mov	es,hExe
	mov	dx,es
	mov	ax,es:[ne_imptab]
	add	ax,soffset
cEnd
```
## Description

- Source comment: GetStringPtr( hExe, offset ) - Procedure to return the far address of a string in the passed new EXE file's string table
- **Inferred:** 10 lines of masm-win assembly. The body contains 0 call/jump instructions and references 5 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hExe` | `WORD` | **Inferred:** declared with `parmW	hExe`, a stack argument. |
| `fh` | `WORD` | **Inferred:** declared with `parmW	fh`, a stack argument. |
| `soffset` | `WORD` | **Inferred:** declared with `parmW	soffset`, a stack argument. |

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
| Registers referenced | AX, DI, DX, ES, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 33 | import | confirmed |
| [SegReloc](/functions/win31-core-kernel/segreloc-238b6df8) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 262 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 33
assumes CS,CODE

externNP GetStringPtr
externNP FindOrdinal
externNP EntProcAddress
```

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 262

srrnam:						; Convert name to ordinal
	cCall	GetStringPtr,<hexe,fh,ax>
	cCall	FindOrdinal,<himpexe,dxax,fh>
	mov	bx,himpexe
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [LoadNRTable](/functions/win31-core-kernel/loadnrtable-4b1fe33b) — WIN31/CORE/KERNEL/LDFILE.ASM
- [FreeNRTable](/functions/win31-core-kernel/freenrtable-4337e0d8) — WIN31/CORE/KERNEL/LDFILE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
