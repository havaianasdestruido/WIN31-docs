---
title: "KillLibraries (KERNEL)"
description: "KillLibraries is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 163) that performs a specific step of the subsystem it belongs to."
keywords:
  - "KillLibraries"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/killlibraries-59542205"
sidebar_label: "KillLibraries"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"KillLibraries is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 163) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"KillLibraries (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"KillLibraries, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/killlibraries-59542205\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/killlibraries-59542205\",\"name\":\"KillLibraries\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"KillLibraries\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# KillLibraries

KillLibraries is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 163) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/MODULE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MODULE.ASM#L163) |
| Lines | 163-178 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	KillLibraries,<PUBLIC,FAR>,<DS>
```
## Full definition

```nasm
cProc	KillLibraries,<PUBLIC,FAR>,<DS>
	localW	hExe
cBegin
	SetKernelDSNRes
	mov	cx, hExeHead
kl_NextExe:
	UnSetKernelDS
	mov	ds, cx			; This skips first module (kernel)
	mov	cx, ds:[ne_pnextexe]
	jcxz	kl_done
	push	cx
	cCall	CallWEP, <cx, 1>	; Call for any module (call is fast)
	pop	cx
	jmp	kl_NextExe
kl_done:
cEnd
```
## Description

- **Inferred:** 16 lines of masm-win assembly. The body contains 1 call/jump instructions and references 2 registers.
- Calls: CallWEP.

### Parameters

This definition takes no parameters.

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
| Attributes | PUBLIC, FAR |
| Registers referenced | CX, DS |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 11 | import | confirmed |
| [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 516 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 11
.list

externFP KillLibraries
externFP WriteOutProfiles
```

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 516
	SetKernelDS
	or	Kernel_flags[2],KF2_WIN_EXIT	; prevent int 24h dialogs
	call	KillLibraries		; Tell DLLs that the system is exiting

	mov	si,sp
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [CallWEP](/functions/win31-core-kernel/callwep-cb0e0326) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 174 | call | confirmed |

## Related functions

- [UnlinkObject](/functions/win31-core-kernel/unlinkobject-fd86f3a0) — WIN31/CORE/KERNEL/MODULE.ASM
- [AddModule](/functions/win31-core-kernel/addmodule-5499de97) — WIN31/CORE/KERNEL/MODULE.ASM
- [DelModule](/functions/win31-core-kernel/delmodule-e6338fdc) — WIN31/CORE/KERNEL/MODULE.ASM
- [IFreeModule](/functions/win31-core-kernel/ifreemodule-823dd64b) — WIN31/CORE/KERNEL/MODULE.ASM
- [CalcMaxNRSeg](/functions/win31-core-kernel/calcmaxnrseg-efc596db) — WIN31/CORE/KERNEL/MODULE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
