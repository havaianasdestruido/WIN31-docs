---
title: "NETBIOSCALL (KERNEL)"
description: "NETBIOSCALL -- Issue an INT 5C for caller This call is provided as a Kernel service to applications that wish to issue NETBIOS INT 5Ch calls WITHOUT coding an…"
keywords:
  - "NETBIOSCALL"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/netbioscall-e7189fb6"
sidebar_label: "NETBIOSCALL"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"NETBIOSCALL -- Issue an INT 5C for caller This call is provided as a Kernel service to applications that wish to issue NETBIOS INT 5Ch calls WITHOUT coding an\\u2026\",\"headline\":\"NETBIOSCALL (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"NETBIOSCALL, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/netbioscall-e7189fb6\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/netbioscall-e7189fb6\",\"name\":\"NETBIOSCALL\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"NETBIOSCALL\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# NETBIOSCALL

NETBIOSCALL -- Issue an INT 5C for caller This call is provided as a Kernel service to applications that wish to issue NETBIOS INT 5Ch calls WITHOUT coding an INT 5Ch, which is incompatible with protected mode.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/MISCAPI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MISCAPI.ASM#L94) |
| Lines | 94-97 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	NETBIOSCALL,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	NETBIOSCALL,<PUBLIC,FAR>
cBegin
	int	5Ch
cEnd
```
## Description

- Source comment: NETBIOSCALL -- Issue an INT 5C for caller This call is provided as a Kernel service to applications that wish to issue NETBIOS INT 5Ch calls WITHOUT coding an INT 5Ch, which is incompatible with protected mode. ENTRY: All registers as for INT 5Ch EXIT: All registers as for particular INT 5Ch call USES: As per INT 5Ch call
- **Inferred:** 4 lines of masm-win assembly. The body contains 0 call/jump instructions and references 0 registers.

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
| Attributes | PUBLIC, FAR |
| Registers referenced | none recorded |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [A20Proc](/functions/win31-core-kernel/a20proc-03de8f48) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [ISetHandleCount](/functions/win31-core-kernel/isethandlecount-f608c496) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetSetKernelDOSProc](/functions/win31-core-kernel/getsetkerneldosproc-56cde3ec) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [FatalExitHook](/functions/win31-core-kernel/fatalexithook-31930671) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetLastCriticalError](/functions/win31-core-kernel/getlastcriticalerror-e30e64d9) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetAppCompatFlags](/functions/win31-core-kernel/getappcompatflags-883e07aa) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [MyGetAppCompatFlags](/functions/win31-core-kernel/mygetappcompatflags-c40e3d1b) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [SetAppCompatFlags](/functions/win31-core-kernel/setappcompatflags-457e1ec8) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [ValidateCodeSegments](/functions/win31-core-kernel/validatecodesegments-efd9546e) — WIN31/CORE/KERNEL/MISCAPI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
