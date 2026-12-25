---
title: "ISwapRecording (KERNEL)"
description: "ISwapRecording is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 1244) that tests a condition and returns a boolean."
keywords:
  - "ISwapRecording"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/iswaprecording-fa593e83"
sidebar_label: "ISwapRecording"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ISwapRecording is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 1244) that tests a condition and returns a boolean.\",\"headline\":\"ISwapRecording (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ISwapRecording, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iswaprecording-fa593e83\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iswaprecording-fa593e83\",\"name\":\"ISwapRecording\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ISwapRecording\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ISwapRecording

ISwapRecording is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 1244) that tests a condition and returns a boolean.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDINT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDINT.ASM#L1244) |
| Lines | 1244-1248 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc  ISwapRecording,<PUBLIC, FAR>
```
## Full definition

```nasm
cProc  ISwapRecording,<PUBLIC, FAR>
;	parmW  Flag
cBegin nogen
	retf  2
cEnd nogen
```
## Description

- **Inferred:** 5 lines of masm-win assembly. The body contains 0 call/jump instructions and references 0 registers.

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

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [Display_Box_of_Doom](/functions/win31-core-kernel/display-box-of-doom-66b22bdc) — WIN31/CORE/KERNEL/LDINT.ASM
- [IFatalAppExit](/functions/win31-core-kernel/ifatalappexit-6bcdb88a) — WIN31/CORE/KERNEL/LDINT.ASM
- [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) — WIN31/CORE/KERNEL/LDINT.ASM
- [CurApName](/functions/win31-core-kernel/curapname-77ccfa4e) — WIN31/CORE/KERNEL/LDINT.ASM
- [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) — WIN31/CORE/KERNEL/LDINT.ASM
- [KillApp](/functions/win31-core-kernel/killapp-f938aa19) — WIN31/CORE/KERNEL/LDINT.ASM
- [FaultFilter](/functions/win31-core-kernel/faultfilter-3c7b89b4) — WIN31/CORE/KERNEL/LDINT.ASM
- [Set_GO_BP](/functions/win31-core-kernel/set-go-bp-02d451d0) — WIN31/CORE/KERNEL/LDINT.ASM
- [ExitFault](/functions/win31-core-kernel/exitfault-83da21da) — WIN31/CORE/KERNEL/LDINT.ASM
- [BUNNY_351](/functions/win31-core-kernel/bunny-351-3fc3cf69) — WIN31/CORE/KERNEL/LDINT.ASM
- [MY_RETF](/functions/win31-core-kernel/my-retf-2f2191a1) — WIN31/CORE/KERNEL/LDINT.ASM
- [NestedFault](/functions/win31-core-kernel/nestedfault-19fdfd0a) — WIN31/CORE/KERNEL/LDINT.ASM
- [HandleFault](/functions/win31-core-kernel/handlefault-c8d4378f) — WIN31/CORE/KERNEL/LDINT.ASM
- [ExceptionHandlerProc](/functions/win31-core-kernel/exceptionhandlerproc-b755123f) — WIN31/CORE/KERNEL/LDINT.ASM
- [SegLoaderFailure](/functions/win31-core-kernel/segloaderfailure-ab56f823) — WIN31/CORE/KERNEL/LDINT.ASM
- [default_sig_handler](/functions/win31-core-kernel/default-sig-handler-49ed2010) — WIN31/CORE/KERNEL/LDINT.ASM

There are 3 more functions in [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
