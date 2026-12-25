---
title: "A20Proc (KERNEL)"
description: "A20Proc is an assembly entry point in WIN31/CORE/KERNEL/MISCAPI.ASM (line 70) that performs a specific step of the subsystem it belongs to."
keywords:
  - "A20Proc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/a20proc-03de8f48"
sidebar_label: "A20Proc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"A20Proc is an assembly entry point in WIN31/CORE/KERNEL/MISCAPI.ASM (line 70) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"A20Proc (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"A20Proc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/a20proc-03de8f48\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/a20proc-03de8f48\",\"name\":\"A20Proc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"A20Proc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# A20Proc

A20Proc is an assembly entry point in WIN31/CORE/KERNEL/MISCAPI.ASM (line 70) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/MISCAPI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MISCAPI.ASM#L70) |
| Lines | 70-73 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	A20Proc,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	A20Proc,<PUBLIC,FAR>,<si,di>
	parmW	enable
cBegin
cEnd
```
## Description

- **Inferred:** 4 lines of masm-win assembly. The body contains 0 call/jump instructions and references 2 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `enable` | `WORD` | **Inferred:** declared with `parmW	enable`, a stack argument. |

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
| Registers referenced | DI, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [NETBIOSCALL](/functions/win31-core-kernel/netbioscall-e7189fb6) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [ISetHandleCount](/functions/win31-core-kernel/isethandlecount-f608c496) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetSetKernelDOSProc](/functions/win31-core-kernel/getsetkerneldosproc-56cde3ec) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [FatalExitHook](/functions/win31-core-kernel/fatalexithook-31930671) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetLastCriticalError](/functions/win31-core-kernel/getlastcriticalerror-e30e64d9) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetAppCompatFlags](/functions/win31-core-kernel/getappcompatflags-883e07aa) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [MyGetAppCompatFlags](/functions/win31-core-kernel/mygetappcompatflags-c40e3d1b) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [SetAppCompatFlags](/functions/win31-core-kernel/setappcompatflags-457e1ec8) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [ValidateCodeSegments](/functions/win31-core-kernel/validatecodesegments-efd9546e) — WIN31/CORE/KERNEL/MISCAPI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
