---
title: "leh_code_fixed (KERNEL)"
description: "leh_code_fixed is an assembly entry point in WIN31/CORE/KERNEL/LDHEADER.ASM (line 739) that performs a specific step of the subsystem it belongs to."
keywords:
  - "leh_code_fixed"
  - "asm label"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/leh-code-fixed-b533847b"
sidebar_label: "leh_code_fixed"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"leh_code_fixed is an assembly entry point in WIN31/CORE/KERNEL/LDHEADER.ASM (line 739) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"leh_code_fixed (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"leh_code_fixed, asm label, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/leh-code-fixed-b533847b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/leh-code-fixed-b533847b\",\"name\":\"leh_code_fixed\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"leh_code_fixed\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# leh_code_fixed

leh_code_fixed is an assembly entry point in WIN31/CORE/KERNEL/LDHEADER.ASM (line 739) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDHEADER.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDHEADER.ASM#L739) |
| Lines | 739-739 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm label |
| Linkage | external (global label) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
leh_code_fixed:
```
## Full definition

```nasm
leh_code_fixed:	; fixed code must be preload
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

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 722 | tail-call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 722
leh_code:
	test	byte ptr es:[bx].ns_flags,NSMOVE; Moveable code?
	jz	leh_code_fixed

		; moveable code must be discardable, or must be preload
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) — WIN31/CORE/KERNEL/LDHEADER.ASM
- [FixFlags](/functions/win31-core-kernel/fixflags-76d911ba) — WIN31/CORE/KERNEL/LDHEADER.ASM
- [leh_patchnext](/functions/win31-core-kernel/leh-patchnext-cd9e3ad8) — WIN31/CORE/KERNEL/LDHEADER.ASM
- [leh_data](/functions/win31-core-kernel/leh-data-7d19a806) — WIN31/CORE/KERNEL/LDHEADER.ASM
- [leh_code](/functions/win31-core-kernel/leh-code-a7da472d) — WIN31/CORE/KERNEL/LDHEADER.ASM
- [leh_patchdone](/functions/win31-core-kernel/leh-patchdone-4c613022) — WIN31/CORE/KERNEL/LDHEADER.ASM
- [leh_slow](/functions/win31-core-kernel/leh-slow-7d4bce43) — WIN31/CORE/KERNEL/LDHEADER.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
