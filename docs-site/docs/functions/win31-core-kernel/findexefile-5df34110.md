---
title: "FindExeFile (KERNEL)"
description: "FindExeFile is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 941) that searches for an entry. Signature, definition, callers and call sites…"
keywords:
  - "FindExeFile"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/findexefile-5df34110"
sidebar_label: "FindExeFile"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FindExeFile is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 941) that searches for an entry. Signature, definition, callers and call sites\\u2026\",\"headline\":\"FindExeFile (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FindExeFile, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findexefile-5df34110\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findexefile-5df34110\",\"name\":\"FindExeFile\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FindExeFile\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FindExeFile

FindExeFile is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 941) that searches for an entry.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDUTIL.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDUTIL.ASM#L941) |
| Lines | 941-945 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	FindExeFile,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	FindExeFile,<PUBLIC,NEAR>
    parmD   pFile
cBegin
    cCall   ResidentFindExeFile, <pFile>
cEnd
```
## Description

- **Inferred:** 5 lines of masm-win assembly. The body contains 1 call/jump instructions and references 0 registers.
- Calls: ResidentFindExeFile.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pFile` | `DWORD` | **Inferred:** declared with `parmD   pFile`, a stack argument. |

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
| Registers referenced | none recorded |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 126 | import | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1091 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 251 | import | confirmed |
| [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 420 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 126

externNP MapDStoDATA
externNP FindExeFile
externNP FindExeInfo
externNP AddModule
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1091
	lea	si,namebuf
	push	bx
	cCall	FindExeFile,<ss,si>
	pop	bx
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 251
externNP MapDStoDATA
externNP FindExeInfo
externNP FindExeFile
externNP NResGetPureName
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 420
	smov	es,ss
	call	NResGetPureName
	cCall	FindExeFile,<ss,di>
;	 jmps	 gmexit
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ResidentFindExeFile](/functions/win31-core-kernel/residentfindexefile-0c39b709) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 944 | call | confirmed |

## Related functions

- [SafeCall](/functions/win31-core-kernel/safecall-436fbf5c) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetExpWinVer](/functions/win31-core-kernel/getexpwinver-756f4241) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyAllocLinear](/functions/win31-core-kernel/myalloclinear-867f7c2a) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyAlloc](/functions/win31-core-kernel/myalloc-d1894915) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyFree](/functions/win31-core-kernel/myfree-59c0f13d) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [EntProcAddress](/functions/win31-core-kernel/entprocaddress-20a4056c) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindOrdinal](/functions/win31-core-kernel/findordinal-0910faa2) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindROMNRTable](/functions/win31-core-kernel/findromnrtable-653fdaaa) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [ResidentFindExeFile](/functions/win31-core-kernel/residentfindexefile-0c39b709) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindExeInfo](/functions/win31-core-kernel/findexeinfo-2d0b4584) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FarFindExeInfo](/functions/win31-core-kernel/farfindexeinfo-47afe019) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [IncExeUsage](/functions/win31-core-kernel/incexeusage-d1810efa) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [DecExeUsage](/functions/win31-core-kernel/decexeusage-fce24f3f) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [StartProcAddress](/functions/win31-core-kernel/startprocaddress-5622b443) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetStackPtr](/functions/win31-core-kernel/getstackptr-f107c7d8) — WIN31/CORE/KERNEL/LDUTIL.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
