---
title: "Xenix_Status (KERNEL)"
description: "Xenix_Status is an assembly entry point in WIN31/CORE/KERNEL/I21FILE.ASM (line 237) that performs a specific step of the subsystem it belongs to."
keywords:
  - "Xenix_Status"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/xenix-status-d3a656e2"
sidebar_label: "Xenix_Status"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Xenix_Status is an assembly entry point in WIN31/CORE/KERNEL/I21FILE.ASM (line 237) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"Xenix_Status (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Xenix_Status, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/xenix-status-d3a656e2\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/xenix-status-d3a656e2\",\"name\":\"Xenix_Status\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"Xenix_Status\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# Xenix_Status

Xenix_Status is an assembly entry point in WIN31/CORE/KERNEL/I21FILE.ASM (line 237) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21FILE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21FILE.ASM#L237) |
| Lines | 237-248 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	Xenix_Status,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	Xenix_Status,<PUBLIC,NEAR>
cBegin nogen
	cmp	al,4
	jb	xs1
	cmp	al,7
	jz	xs1
	cmp	al,10
	jz	xs1
	jmp	PassOnThrough

xs1:	jmp	FileHandleCall
cEnd nogen
```
## Description

- **Inferred:** 12 lines of masm-win assembly. The body contains 1 call/jump instructions and references 1 registers.
- Calls: PassOnThrough.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 4 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 245 | tail-call | confirmed |

## Related functions

- [Select_Disk](/functions/win31-core-kernel/select-disk-db29dd9f) — WIN31/CORE/KERNEL/I21FILE.ASM
- [Change_Dir](/functions/win31-core-kernel/change-dir-d38d90cd) — WIN31/CORE/KERNEL/I21FILE.ASM
- [FileHandleCall](/functions/win31-core-kernel/filehandlecall-0ba52a31) — WIN31/CORE/KERNEL/I21FILE.ASM
- [SetCarryRet](/functions/win31-core-kernel/setcarryret-0e1ddafc) — WIN31/CORE/KERNEL/I21FILE.ASM
- [PathDrvDSDX](/functions/win31-core-kernel/pathdrvdsdx-022ff24c) — WIN31/CORE/KERNEL/I21FILE.ASM
- [SetErrorDrvDSDX](/functions/win31-core-kernel/seterrordrvdsdx-1656f4c8) — WIN31/CORE/KERNEL/I21FILE.ASM
- [DealWithCachedModule](/functions/win31-core-kernel/dealwithcachedmodule-d30b9fa6) — WIN31/CORE/KERNEL/I21FILE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
