---
title: "UndefDynlink (KERNEL)"
description: "UndefDynlink is an assembly entry point in WIN31/CORE/KERNEL/LDRELOC.ASM (line 73) that performs a specific step of the subsystem it belongs to."
keywords:
  - "UndefDynlink"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/undefdynlink-ae5472f8"
sidebar_label: "UndefDynlink"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"UndefDynlink is an assembly entry point in WIN31/CORE/KERNEL/LDRELOC.ASM (line 73) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"UndefDynlink (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"UndefDynlink, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/undefdynlink-ae5472f8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/undefdynlink-ae5472f8\",\"name\":\"UndefDynlink\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"UndefDynlink\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# UndefDynlink

UndefDynlink is an assembly entry point in WIN31/CORE/KERNEL/LDRELOC.ASM (line 73) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDRELOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDRELOC.ASM#L73) |
| Lines | 73-90 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	UndefDynlink,<PUBLIC,FAR>,<ds>
```
## Full definition

```nasm
cProc	UndefDynlink,<PUBLIC,FAR>,<ds>
	localW	foo			; force stack frame
cBegin
	SetKernelDS
if KDEBUG
	cCall	GetOwner,<[bp].savedCS>
	mov	es,[bp].savedCS
	mov	bx,[bp].savedIP
	sub	bx,5
	krDebugOut DEB_FERROR, "%AX1 #ES:#BX called undefined dynalink"
;	kerror	ERR_LDNAME,<Call to undefined dynlink entry point at >,es,bx
else
	push    0
	push    ds
	push    dataOffset szUndefDyn
	cCall   IFatalAppExit   ;,<0, ds, dataOffset szUndefDyn>
endif
cEnd
```
## Description

- **Inferred:** 18 lines of masm-win assembly. The body contains 2 call/jump instructions and references 4 registers.
- Calls: GetOwner, IFatalAppExit.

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
| Registers referenced | BP, BX, DS, ES |
| Push / pop | 3 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 93 | import | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 93
if ROM
externFP ChangeROMHandle
externFP UndefDynLink
externFP GetProcAddress
externFP IPrestoChangoSelector
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetOwner](/functions/win31-core-kernel/getowner-2f077880) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 78 | call | confirmed |
| [IFatalAppExit](/functions/win31-core-kernel/ifatalappexit-6bcdb88a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 88 | call | confirmed |

## Related functions

- [SegReloc](/functions/win31-core-kernel/segreloc-238b6df8) — WIN31/CORE/KERNEL/LDRELOC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
