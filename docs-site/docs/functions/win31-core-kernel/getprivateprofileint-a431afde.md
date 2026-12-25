---
title: "GetPrivateProfileInt (KERNEL)"
description: "GetPrivateProfileInt is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1396) that retrieves a value. Signature, definition, callers and call…"
keywords:
  - "GetPrivateProfileInt"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getprivateprofileint-a431afde"
sidebar_label: "GetPrivateProfileInt"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetPrivateProfileInt is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1396) that retrieves a value. Signature, definition, callers and call\\u2026\",\"headline\":\"GetPrivateProfileInt (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetPrivateProfileInt, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getprivateprofileint-a431afde\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getprivateprofileint-a431afde\",\"name\":\"GetPrivateProfileInt\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetPrivateProfileInt\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetPrivateProfileInt

GetPrivateProfileInt is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1396) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/USERPRO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/USERPRO.ASM#L1396) |
| Lines | 1396-1409 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if 0 |
| Parser | asm |

## Signature

```nasm
cProc	GetPrivateProfileInt,<PUBLIC,FAR>,<si>
```
## Full definition

```nasm
cProc	GetPrivateProfileInt,<PUBLIC,FAR>,<si>
	parmD	Section
	parmD	keyword
	parmW	defint
	parmD	lpFile
	localV	Buffer,80h
cBegin
	cCall	MISCMapDStoDATA 	; Safety
	lea	si,Buffer
	cCall	ForcePrivatePro,<ss,si,lpFile>
	cCall	SetPrivatePro,<ss,si>
	cCall	GetProfileInt,<section, keyword, defint>
	cCall	ResetPrivatePro
cEnd
```
## Description

- **Inferred:** 14 lines of masm-win assembly. The body contains 5 call/jump instructions and references 2 registers.
- Calls: MISCMapDStoDATA, ForcePrivatePro, SetPrivatePro, GetProfileInt, ResetPrivatePro.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `Section` | `DWORD` | **Inferred:** declared with `parmD	Section`, a stack argument. |
| `keyword` | `DWORD` | **Inferred:** declared with `parmD	keyword`, a stack argument. |
| `defint` | `WORD` | **Inferred:** declared with `parmW	defint`, a stack argument. |
| `lpFile` | `DWORD` | **Inferred:** declared with `parmD	lpFile`, a stack argument. |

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
| Registers referenced | SI, SS |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 79 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/REBOOT.ASM](/files/win31-core-kernel/reboot-asm-dda16a05) | 71 | import | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 79
externFP GetProfileInt
externFP GetPrivateProfileString
externFP GetPrivateProfileInt
externFP GetProcAddress
externFP GetTempDrive
```

```nasm
; File: WIN31/CORE/KERNEL/REBOOT.ASM, line 71

externFP Int21Handler
externFP GetPrivateProfileInt
IFDEF DBCS
externFP FarMyIsDBCSLeadByte
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MISCMapDStoDATA](/functions/win31-core-kernel/miscmapdstodata-97a72373) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1403 | call | confirmed |
| [ForcePrivatePro](/functions/win31-core-kernel/forceprivatepro-a3197f4a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1405 | call | confirmed |
| [SetPrivatePro](/functions/win31-core-kernel/setprivatepro-6abda337) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1406 | call | confirmed |
| [GetProfileInt](/functions/win31-core-kernel/getprofileint-250ed264) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1407 | call | confirmed |
| [ResetPrivatePro](/functions/win31-core-kernel/resetprivatepro-53406fac) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1408 | call | confirmed |

## Related functions

- [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) — WIN31/CORE/KERNEL/USERPRO.ASM
- [SetPrivatePro](/functions/win31-core-kernel/setprivatepro-6abda337) — WIN31/CORE/KERNEL/USERPRO.ASM
- [ResetPrivatePro](/functions/win31-core-kernel/resetprivatepro-53406fac) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetProfileInt](/functions/win31-core-kernel/getprofileint-250ed264) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetKeys](/functions/win31-core-kernel/getkeys-e18f93fb) — WIN31/CORE/KERNEL/USERPRO.ASM
- [FindSection](/functions/win31-core-kernel/findsection-55749aee) — WIN31/CORE/KERNEL/USERPRO.ASM
- [FindKey](/functions/win31-core-kernel/findkey-4b032370) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetString](/functions/win31-core-kernel/getstring-e0ced38d) — WIN31/CORE/KERNEL/USERPRO.ASM
- [BufferInit](/functions/win31-core-kernel/bufferinit-63aa0855) — WIN31/CORE/KERNEL/USERPRO.ASM
- [strlen](/functions/win31-core-kernel/strlen-a4115b89) — WIN31/CORE/KERNEL/USERPRO.ASM
- [strcmpi](/functions/win31-core-kernel/strcmpi-79a493b9) — WIN31/CORE/KERNEL/USERPRO.ASM
- [WriteProfileString](/functions/win31-core-kernel/writeprofilestring-ec859391) — WIN31/CORE/KERNEL/USERPRO.ASM
- [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetPrivateProfileString](/functions/win31-core-kernel/getprivateprofilestring-5fdf8d11) — WIN31/CORE/KERNEL/USERPRO.ASM
- [WritePrivateProfileString](/functions/win31-core-kernel/writeprivateprofilestring-c525c299) — WIN31/CORE/KERNEL/USERPRO.ASM

There are 4 more functions in [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
