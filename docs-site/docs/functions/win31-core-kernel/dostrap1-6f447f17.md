---
title: "DosTrap1 (KERNEL)"
description: "DosTrap1 is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 84) that performs a specific step of the subsystem it belongs to."
keywords:
  - "DosTrap1"
  - "asm label"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/dostrap1-6f447f17"
sidebar_label: "DosTrap1"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DosTrap1 is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 84) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"DosTrap1 (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DosTrap1, asm label, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/dostrap1-6f447f17\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/dostrap1-6f447f17\",\"name\":\"DosTrap1\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DosTrap1\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DosTrap1

DosTrap1 is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 84) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21ENTRY.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21ENTRY.ASM#L84) |
| Lines | 84-84 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm label |
| Linkage | external (global label) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
DosTrap1:
```
## Full definition

```nasm
DosTrap1:
```
## Description

- **Inferred:** 1 lines of masm-win assembly. The body contains 0 call/jump instructions and references 0 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the label convention used by this file.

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
| Convention | Bare exported label; the caller must set up registers itself |
| Attributes | GLOBAL |
| Registers referenced | none recorded |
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

- [Int21Entry](/functions/win31-core-kernel/int21entry-b6eaa509) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [not_supported](/functions/win31-core-kernel/not-supported-c4f8fcb1) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [final_call_for_DOS](/functions/win31-core-kernel/final-call-for-dos-1f05948e) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [far_real_dos](/functions/win31-core-kernel/far-real-dos-92d9176a) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [PrevROMInt21Proc](/functions/win31-core-kernel/prevromint21proc-7b99ac14) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [NoHookDOSCall](/functions/win31-core-kernel/nohookdoscall-5a75a551) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [DOS3CALL](/functions/win31-core-kernel/dos3call-0677a674) — WIN31/CORE/KERNEL/I21ENTRY.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
