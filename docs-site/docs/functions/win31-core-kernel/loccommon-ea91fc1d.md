---
title: "loccommon (KERNEL)"
description: "loccommon is an assembly entry point in WIN31/CORE/KERNEL/DISKIO.ASM (line 32) that performs a specific step of the subsystem it belongs to."
keywords:
  - "loccommon"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/loccommon-ea91fc1d"
sidebar_label: "loccommon"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"loccommon is an assembly entry point in WIN31/CORE/KERNEL/DISKIO.ASM (line 32) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"loccommon (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"loccommon, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/loccommon-ea91fc1d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/loccommon-ea91fc1d\",\"name\":\"loccommon\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"loccommon\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# loccommon

loccommon is an assembly entry point in WIN31/CORE/KERNEL/DISKIO.ASM (line 32) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/DISKIO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DISKIO.ASM#L32) |
| Lines | 32-53 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	loccommon,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	loccommon,<PUBLIC,FAR>
	parmD   lpFilename
	parmW   attributes
	localV	OemBuffer,128
cBegin

; Common code for open and creat functions. CH = function code

	push	cx
	lea	bx, OemBuffer
	cCall	MyAnsiToOem,<lpFilename,ss,bx>
	pop	cx
	mov	cl, byte ptr attributes
        mov     ax,cx
        xor     ch,ch
	smov	ds, ss
	lea	dx, OemBuffer
	DOSCALL
        jnc     lopen_ok
        mov     ax,-1
lopen_ok:
cEnd
```
## Description

- **Inferred:** 22 lines of masm-win assembly. The body contains 1 call/jump instructions and references 8 registers.
- Calls: MyAnsiToOem.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpFilename` | `DWORD` | **Inferred:** declared with `parmD   lpFilename`, a stack argument. |
| `attributes` | `WORD` | **Inferred:** declared with `parmW   attributes`, a stack argument. |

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
| Registers referenced | AX, BX, CH, CL, CX, DS, DX, SS |
| Push / pop | 1 / 1 |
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
| [MyAnsiToOem](/functions/win31-core-kernel/myansitooem-a20be6d4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 42 | call | confirmed |

## Related functions

- [I_lopen](/functions/win31-core-kernel/i-lopen-aef97a7b) — WIN31/CORE/KERNEL/DISKIO.ASM
- [I_lcreat](/functions/win31-core-kernel/i-lcreat-d1977f5e) — WIN31/CORE/KERNEL/DISKIO.ASM
- [I_lclose](/functions/win31-core-kernel/i-lclose-c7dcd9c1) — WIN31/CORE/KERNEL/DISKIO.ASM
- [I_llseek](/functions/win31-core-kernel/i-llseek-a9735876) — WIN31/CORE/KERNEL/DISKIO.ASM
- [I_lwrite](/functions/win31-core-kernel/i-lwrite-29363232) — WIN31/CORE/KERNEL/DISKIO.ASM
- [I_lread](/functions/win31-core-kernel/i-lread-fe71751e) — WIN31/CORE/KERNEL/DISKIO.ASM
- [_lrw](/functions/win31-core-kernel/lrw-3c727113) — WIN31/CORE/KERNEL/DISKIO.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
