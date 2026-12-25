---
title: "DummyKeyboardOEMToAnsi (KERNEL)"
description: "DummyKeyboardOEMToAnsi is an assembly entry point in WIN31/CORE/KERNEL/KDATA.ASM (line 422) that performs a specific step of the subsystem it belongs to."
keywords:
  - "DummyKeyboardOEMToAnsi"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/dummykeyboardoemtoansi-613e1afb"
sidebar_label: "DummyKeyboardOEMToAnsi"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DummyKeyboardOEMToAnsi is an assembly entry point in WIN31/CORE/KERNEL/KDATA.ASM (line 422) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"DummyKeyboardOEMToAnsi (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DummyKeyboardOEMToAnsi, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/dummykeyboardoemtoansi-613e1afb\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/dummykeyboardoemtoansi-613e1afb\",\"name\":\"DummyKeyboardOEMToAnsi\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DummyKeyboardOEMToAnsi\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DummyKeyboardOEMToAnsi

DummyKeyboardOEMToAnsi is an assembly entry point in WIN31/CORE/KERNEL/KDATA.ASM (line 422) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/KDATA.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/KDATA.ASM#L422) |
| Lines | 422-424 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if 0 |
| Parser | asm |

## Signature

```nasm
DummyKeyboardOEMToAnsi proc far
```
## Full definition

```nasm
DummyKeyboardOEMToAnsi proc far
	ret		    ; used for non-graphics version
DummyKeyboardOEMToAnsi endp
```
## Description

- **Inferred:** 3 lines of masm-win assembly. The body contains 0 call/jump instructions and references 0 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the PROC convention used by this file.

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
| Convention | MASM PROC: far, PUBLIC |
| Attributes | far, PUBLIC |
| Registers referenced | none recorded |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 499 | import | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 499
;
if 0
externFP <DummyKeyboardOEMToAnsi>
endif
externFP <OldYield>
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

No other function shares this file.

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
