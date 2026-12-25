---
title: "NoHookDOSCall (KERNEL)"
description: "NoHookDOSCall -- Issue an INT 21 circumventing all Windows Hooks This call is provided as a Kernel service to Core routines which wish to issue DOS INT 21h…"
keywords:
  - "NoHookDOSCall"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/nohookdoscall-5a75a551"
sidebar_label: "NoHookDOSCall"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"NoHookDOSCall -- Issue an INT 21 circumventing all Windows Hooks This call is provided as a Kernel service to Core routines which wish to issue DOS INT 21h\\u2026\",\"headline\":\"NoHookDOSCall (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"NoHookDOSCall, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/nohookdoscall-5a75a551\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/nohookdoscall-5a75a551\",\"name\":\"NoHookDOSCall\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"NoHookDOSCall\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# NoHookDOSCall

NoHookDOSCall -- Issue an INT 21 circumventing all Windows Hooks This call is provided as a Kernel service to Core routines which wish to issue DOS INT 21h calls WITHOUT the intervention of the Windows INT 21h hooks.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21ENTRY.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21ENTRY.ASM#L845) |
| Lines | 845-848 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	NoHookDOSCall,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	NoHookDOSCall,<PUBLIC,FAR>
cBegin
	call	real_DOS
cEnd
```
## Description

- Source comment: NoHookDOSCall -- Issue an INT 21 circumventing all Windows Hooks This call is provided as a Kernel service to Core routines which wish to issue DOS INT 21h calls WITHOUT the intervention of the Windows INT 21h hooks. ENTRY: All registers as for INT 21h EXIT: All registers as for particular INT 21h call USES: As per INT 21h call
- **Inferred:** 4 lines of masm-win assembly. The body contains 1 call/jump instructions and references 0 registers.
- Calls: real_dos.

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

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 847 | call | confirmed |

## Related functions

- [DosTrap1](/functions/win31-core-kernel/dostrap1-6f447f17) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [Int21Entry](/functions/win31-core-kernel/int21entry-b6eaa509) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [not_supported](/functions/win31-core-kernel/not-supported-c4f8fcb1) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [final_call_for_DOS](/functions/win31-core-kernel/final-call-for-dos-1f05948e) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [far_real_dos](/functions/win31-core-kernel/far-real-dos-92d9176a) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [PrevROMInt21Proc](/functions/win31-core-kernel/prevromint21proc-7b99ac14) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [DOS3CALL](/functions/win31-core-kernel/dos3call-0677a674) — WIN31/CORE/KERNEL/I21ENTRY.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
