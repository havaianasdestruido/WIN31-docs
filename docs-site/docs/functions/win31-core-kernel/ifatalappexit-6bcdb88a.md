---
title: "IFatalAppExit (KERNEL)"
description: "IFatalAppExit is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 254) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IFatalAppExit"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/ifatalappexit-6bcdb88a"
sidebar_label: "IFatalAppExit"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IFatalAppExit is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 254) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IFatalAppExit (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IFatalAppExit, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ifatalappexit-6bcdb88a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ifatalappexit-6bcdb88a\",\"name\":\"IFatalAppExit\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IFatalAppExit\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IFatalAppExit

IFatalAppExit is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 254) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDINT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDINT.ASM#L254) |
| Lines | 254-270 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IFatalAppExit,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	IFatalAppExit,<PUBLIC,FAR>

	parmW	action
	parmD	lpText
cBegin

	cmp	seg_lpText,0
	jne	fae_string
	mov	off_lpText,offset szAbort
	mov	seg_lpText,seg szAbort
fae_string:
	cCall	Display_Box_of_Doom,<action,lpText>
	cmp	ax,1			; Cancel pressed?
	je	fae_ret
	jmp	KillApp
fae_ret:
cEnd
```
## Description

- **Inferred:** 17 lines of masm-win assembly. The body contains 2 call/jump instructions and references 1 registers.
- Calls: Display_Box_of_Doom, KillApp.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `action` | `WORD` | **Inferred:** declared with `parmW	action`, a stack argument. |
| `lpText` | `DWORD` | **Inferred:** declared with `parmD	lpText`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 3 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 3 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 14 | import | confirmed |
| [UndefDynlink](/functions/win31-core-kernel/undefdynlink-ae5472f8) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 88 | call | confirmed |
| [FatalExit](/functions/win31-core-kernel/fatalexit-154ec420) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 405 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 14
externFP GlobalUnLock
externFP Int21Handler
externFP IFatalAppExit

DataBegin
```

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 88
	push    ds
	push    dataOffset szUndefDyn
	cCall   IFatalAppExit   ;,<0, ds, dataOffset szUndefDyn>
endif
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 405
	push    ds
	push    dataOffset szFatalExit
	cCall   IFatalAppExit   ;,<0, ds, dataOffset szUndefDyn>
cEnd
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [Display_Box_of_Doom](/functions/win31-core-kernel/display-box-of-doom-66b22bdc) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 265 | call | confirmed |
| [KillApp](/functions/win31-core-kernel/killapp-f938aa19) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 268 | tail-call | confirmed |

## Related functions

- [Display_Box_of_Doom](/functions/win31-core-kernel/display-box-of-doom-66b22bdc) — WIN31/CORE/KERNEL/LDINT.ASM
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
- [Panic](/functions/win31-core-kernel/panic-e11a2826) — WIN31/CORE/KERNEL/LDINT.ASM

There are 3 more functions in [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
