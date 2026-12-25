---
title: "IsBadStringPtr (KERNEL)"
description: "BOOL IsBadStringPtr(LPSTR lpsz, UINT cch) Signature, definition, callers and call sites for IsBadStringPtr in the documented Windows 3.1 source tree."
keywords:
  - "IsBadStringPtr"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/isbadstringptr-1ec1841a"
sidebar_label: "IsBadStringPtr"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"BOOL IsBadStringPtr(LPSTR lpsz, UINT cch) Signature, definition, callers and call sites for IsBadStringPtr in the documented Windows 3.1 source tree.\",\"headline\":\"IsBadStringPtr (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IsBadStringPtr, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isbadstringptr-1ec1841a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isbadstringptr-1ec1841a\",\"name\":\"IsBadStringPtr\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IsBadStringPtr\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IsBadStringPtr

BOOL IsBadStringPtr(LPSTR lpsz, UINT cch)

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/GPFIX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/GPFIX.ASM#L230) |
| Lines | 230-246 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IsBadStringPtr,<PUBLIC,FAR,NONWIN>,<DI>
```
## Full definition

```nasm
cProc	IsBadStringPtr,<PUBLIC,FAR,NONWIN>,<DI>
ParmD   lpsz
ParmW   cchMax
cBegin
beg_fault_trap	BadStr1
	les	di,lpsz 	; Scan the string.
	xor	ax,ax
	mov	cx,-1
	cld
	repnz	scasb
end_fault_trap
        neg     cx              ; cx = string length + 1
        dec     cx
        cmp     cx,cchMax
        ja      BadStr          ; if string length > cchMax, then bad string.
bspexit:
cEnd
```
## Description

- Source comment: BOOL IsBadStringPtr(LPSTR lpsz, UINT cch)
- **Inferred:** 17 lines of masm-win assembly. The body contains 0 call/jump instructions and references 3 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpsz` | `DWORD` | **Inferred:** declared with `ParmD   lpsz`, a stack argument. |
| `cchMax` | `WORD` | **Inferred:** declared with `ParmW   cchMax`, a stack argument. |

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
| Attributes | PUBLIC, FAR, NONWIN |
| Registers referenced | AX, CX, DI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 16 | import | confirmed |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 109 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 16
externFP Int21Handler
externFP FarMyUpper
externFP IsBadStringPtr
externFP _hread
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 109

IF	KDEBUG				; LoadExeHeader is internal
	cCall   IsBadStringPtr, <pfilename, 128> ; so we assume file pointer is OK
	or	ax, ax
	jnz	refailj
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [IsBadReadPtr](/functions/win31-core-kernel/isbadreadptr-eeb9d55f) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadWritePtr](/functions/win31-core-kernel/isbadwriteptr-0e47fc9a) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadHugeReadPtr](/functions/win31-core-kernel/isbadhugereadptr-23a1a41f) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadHugeWritePtr](/functions/win31-core-kernel/isbadhugewriteptr-851eeec7) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadCodePtr](/functions/win31-core-kernel/isbadcodeptr-76923ce4) — WIN31/CORE/KERNEL/GPFIX.ASM
- [HasGPHandler](/functions/win31-core-kernel/hasgphandler-e6673c4f) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsSharedSelector](/functions/win31-core-kernel/issharedselector-486d847e) — WIN31/CORE/KERNEL/GPFIX.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
