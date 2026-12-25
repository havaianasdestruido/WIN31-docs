---
title: "IsSharedSelector (KERNEL)"
description: "BOOL IsSharedSelector(HGLOBAL h) Makes sure the given selector is shareable. Signature, definition, callers and call sites for IsSharedSelector in the…"
keywords:
  - "IsSharedSelector"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/issharedselector-486d847e"
sidebar_label: "IsSharedSelector"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"BOOL IsSharedSelector(HGLOBAL h) Makes sure the given selector is shareable. Signature, definition, callers and call sites for IsSharedSelector in the\\u2026\",\"headline\":\"IsSharedSelector (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IsSharedSelector, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/issharedselector-486d847e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/issharedselector-486d847e\",\"name\":\"IsSharedSelector\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IsSharedSelector\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IsSharedSelector

BOOL IsSharedSelector(HGLOBAL h) Makes sure the given selector is shareable.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/GPFIX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/GPFIX.ASM#L418) |
| Lines | 418-432 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IsSharedSelector,<PUBLIC,FAR,NOWIN>
```
## Full definition

```nasm
cProc	IsSharedSelector,<PUBLIC,FAR,NOWIN>
ParmW   sharedsel
cBegin
	push	sharedsel
	call	GetExePtr
        or      ax,ax                   ; bogus handle: exit.
	jz	ISS_Done
	mov	es,ax
	xor	ax,ax
	test	es:[ne_flags],NENOTP
	jz	ISS_Done		; Not a DLL
	inc	ax			; Yup a DLL

ISS_Done:
cEnd
```
## Description

- Source comment: BOOL IsSharedSelector(HGLOBAL h) Makes sure the given selector is shareable. Currently, we just check if it is owned by a DLL. We also need to check GMEM_SHARE bit but this isn't saved...
- **Inferred:** 15 lines of masm-win assembly. The body contains 1 call/jump instructions and references 2 registers.
- Calls: GetExePtr.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `sharedsel` | `WORD` | **Inferred:** declared with `ParmW   sharedsel`, a stack argument. |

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
| Attributes | PUBLIC, FAR, NOWIN |
| Registers referenced | AX, ES |
| Push / pop | 1 / 0 |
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
| [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 422 | call | confirmed |

## Related functions

- [IsBadReadPtr](/functions/win31-core-kernel/isbadreadptr-eeb9d55f) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadWritePtr](/functions/win31-core-kernel/isbadwriteptr-0e47fc9a) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadHugeReadPtr](/functions/win31-core-kernel/isbadhugereadptr-23a1a41f) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadHugeWritePtr](/functions/win31-core-kernel/isbadhugewriteptr-851eeec7) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadCodePtr](/functions/win31-core-kernel/isbadcodeptr-76923ce4) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadStringPtr](/functions/win31-core-kernel/isbadstringptr-1ec1841a) — WIN31/CORE/KERNEL/GPFIX.ASM
- [HasGPHandler](/functions/win31-core-kernel/hasgphandler-e6673c4f) — WIN31/CORE/KERNEL/GPFIX.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
