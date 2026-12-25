---
title: "IsBadWritePtr (KERNEL)"
description: "IsBadWritePtr is an assembly entry point in WIN31/CORE/KERNEL/GPFIX.ASM (line 82) that tests a condition and returns a boolean."
keywords:
  - "IsBadWritePtr"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/isbadwriteptr-0e47fc9a"
sidebar_label: "IsBadWritePtr"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IsBadWritePtr is an assembly entry point in WIN31/CORE/KERNEL/GPFIX.ASM (line 82) that tests a condition and returns a boolean.\",\"headline\":\"IsBadWritePtr (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IsBadWritePtr, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isbadwriteptr-0e47fc9a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isbadwriteptr-0e47fc9a\",\"name\":\"IsBadWritePtr\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IsBadWritePtr\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IsBadWritePtr

IsBadWritePtr is an assembly entry point in WIN31/CORE/KERNEL/GPFIX.ASM (line 82) that tests a condition and returns a boolean.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/GPFIX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/GPFIX.ASM#L82) |
| Lines | 82-98 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   IsBadWritePtr,<PUBLIC,FAR,NONWIN>
```
## Full definition

```nasm
cProc   IsBadWritePtr,<PUBLIC,FAR,NONWIN>
ParmD	lp
ParmW	cb
cBegin
beg_fault_trap  BadWrite1
	les	bx,lp		; check selector
	mov	cx,cb
	jcxz	WriteDone1
	dec	cx
	add	bx,cx
	jc      BadWrite	; check 16 bit overflow
	or	es:byte ptr [bx],0 ; check write permission, limit
end_fault_trap
WriteDone1:
	xor     ax, ax
WriteDone:
cEnd
```
## Description

- **Inferred:** 17 lines of masm-win assembly. The body contains 0 call/jump instructions and references 4 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lp` | `DWORD` | **Inferred:** declared with `ParmD	lp`, a stack argument. |
| `cb` | `WORD` | **Inferred:** declared with `ParmW	cb`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 2 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 2 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR, NONWIN |
| Registers referenced | AX, BX, CX, ES |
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

- [IsBadReadPtr](/functions/win31-core-kernel/isbadreadptr-eeb9d55f) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadHugeReadPtr](/functions/win31-core-kernel/isbadhugereadptr-23a1a41f) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadHugeWritePtr](/functions/win31-core-kernel/isbadhugewriteptr-851eeec7) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadCodePtr](/functions/win31-core-kernel/isbadcodeptr-76923ce4) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadStringPtr](/functions/win31-core-kernel/isbadstringptr-1ec1841a) — WIN31/CORE/KERNEL/GPFIX.ASM
- [HasGPHandler](/functions/win31-core-kernel/hasgphandler-e6673c4f) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsSharedSelector](/functions/win31-core-kernel/issharedselector-486d847e) — WIN31/CORE/KERNEL/GPFIX.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
