---
title: "Int07Handler (KERNEL)"
description: "Int07Handler is an assembly entry point in WIN31/CORE/KERNEL/INTNN.ASM (line 71) that performs a specific step of the subsystem it belongs to."
keywords:
  - "Int07Handler"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/int07handler-22d628e9"
sidebar_label: "Int07Handler"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Int07Handler is an assembly entry point in WIN31/CORE/KERNEL/INTNN.ASM (line 71) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"Int07Handler (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Int07Handler, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/int07handler-22d628e9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/int07handler-22d628e9\",\"name\":\"Int07Handler\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"Int07Handler\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# Int07Handler

Int07Handler is an assembly entry point in WIN31/CORE/KERNEL/INTNN.ASM (line 71) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/INTNN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/INTNN.ASM#L71) |
| Lines | 71-76 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	Int07Handler,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	Int07Handler,<PUBLIC,FAR>
cBegin nogen
	push	bx
	mov	bx, TDB_INTVECS+16
	jmps	IntnnCommon
cEnd nogen
```
## Description

- **Inferred:** 6 lines of masm-win assembly. The body contains 0 call/jump instructions and references 1 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | BX |
| Push / pop | 1 / 0 |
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

- [Int00Handler](/functions/win31-core-kernel/int00handler-1e340f9d) — WIN31/CORE/KERNEL/INTNN.ASM
- [Int02Handler](/functions/win31-core-kernel/int02handler-9afcfd5a) — WIN31/CORE/KERNEL/INTNN.ASM
- [Int04Handler](/functions/win31-core-kernel/int04handler-6ff9ff6b) — WIN31/CORE/KERNEL/INTNN.ASM
- [Int06Handler](/functions/win31-core-kernel/int06handler-9f81adee) — WIN31/CORE/KERNEL/INTNN.ASM
- [Int3EHandler](/functions/win31-core-kernel/int3ehandler-d817d3c8) — WIN31/CORE/KERNEL/INTNN.ASM
- [Int75Handler](/functions/win31-core-kernel/int75handler-81460893) — WIN31/CORE/KERNEL/INTNN.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
