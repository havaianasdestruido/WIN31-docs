---
title: "Far_lfillCC (KERNEL)"
description: "Far_lfillCC is an assembly entry point in WIN31/CORE/KERNEL/LDSELF.ASM (line 184) that performs a specific step of the subsystem it belongs to."
keywords:
  - "Far_lfillCC"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/far-lfillcc-e03f6f49"
sidebar_label: "Far_lfillCC"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Far_lfillCC is an assembly entry point in WIN31/CORE/KERNEL/LDSELF.ASM (line 184) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"Far_lfillCC (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Far_lfillCC, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/far-lfillcc-e03f6f49\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/far-lfillcc-e03f6f49\",\"name\":\"Far_lfillCC\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"Far_lfillCC\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# Far_lfillCC

Far_lfillCC is an assembly entry point in WIN31/CORE/KERNEL/LDSELF.ASM (line 184) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDSELF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDSELF.ASM#L184) |
| Lines | 184-187 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if KDEBUG |
| Parser | asm |

## Signature

```nasm
cProc	Far_lfillCC,<PUBLIC,FAR,NODATA,ATOMIC>
```
## Full definition

```nasm
cProc	Far_lfillCC,<PUBLIC,FAR,NODATA,ATOMIC>
cBegin
	cCall	 lfillCC
cEnd
```
## Description

- **Inferred:** 4 lines of masm-win assembly. The body contains 1 call/jump instructions and references 0 registers.
- Calls: lfillCC.

### Parameters

This definition takes no parameters.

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
| Attributes | PUBLIC, FAR, NODATA, ATOMIC |
| Registers referenced | none recorded |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 1066 | import | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 1066
externFP Far_lrepsetup
if KDEBUG
externFP Far_lfillCC
endif
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [lfillCC](/functions/win31-core-kernel/lfillcc-6a9632c1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 186 | call | confirmed |

## Related functions

- [FarEntProcAddress](/functions/win31-core-kernel/farentprocaddress-a61eaff2) — WIN31/CORE/KERNEL/LDSELF.ASM
- [AppLoaderEntProcAddress](/functions/win31-core-kernel/apploaderentprocaddress-e1df9adf) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarFindOrdinal](/functions/win31-core-kernel/farfindordinal-9c60f4bf) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarLoadSegment](/functions/win31-core-kernel/farloadsegment-c090f7ec) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarAllocSeg](/functions/win31-core-kernel/farallocseg-be1451a4) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarDeleteTask](/functions/win31-core-kernel/fardeletetask-2069ec67) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarUnlinkObject](/functions/win31-core-kernel/farunlinkobject-0b6526cb) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyLower](/functions/win31-core-kernel/farmylower-0874c0e0) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyUpper](/functions/win31-core-kernel/farmyupper-822f356e) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyAlloc](/functions/win31-core-kernel/farmyalloc-8cfdd79c) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyAllocLinear](/functions/win31-core-kernel/farmyalloclinear-10933a43) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyLock](/functions/win31-core-kernel/farmylock-dace122d) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyFree](/functions/win31-core-kernel/farmyfree-9b803853) — WIN31/CORE/KERNEL/LDSELF.ASM
- [Far_genter](/functions/win31-core-kernel/far-genter-c610e393) — WIN31/CORE/KERNEL/LDSELF.ASM
- [Far_lalign](/functions/win31-core-kernel/far-lalign-cd46c18d) — WIN31/CORE/KERNEL/LDSELF.ASM
- [Far_lrepsetup](/functions/win31-core-kernel/far-lrepsetup-d9b73cc8) — WIN31/CORE/KERNEL/LDSELF.ASM

There are 2 more functions in [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
