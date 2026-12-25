---
title: "SetCarryRet (KERNEL)"
description: "SetCarryRet is an assembly entry point in WIN31/CORE/KERNEL/I21FILE.ASM (line 533) that stores a value. Signature, definition, callers and call sites for…"
keywords:
  - "SetCarryRet"
  - "asm label"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/setcarryret-0e1ddafc"
sidebar_label: "SetCarryRet"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetCarryRet is an assembly entry point in WIN31/CORE/KERNEL/I21FILE.ASM (line 533) that stores a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"SetCarryRet (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SetCarryRet, asm label, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setcarryret-0e1ddafc\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setcarryret-0e1ddafc\",\"name\":\"SetCarryRet\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SetCarryRet\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SetCarryRet

SetCarryRet is an assembly entry point in WIN31/CORE/KERNEL/I21FILE.ASM (line 533) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21FILE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21FILE.ASM#L533) |
| Lines | 533-533 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm label |
| Linkage | external (global label) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
SetCarryRet:
```
## Full definition

```nasm
SetCarryRet:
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
| [Change_Dir](/functions/win31-core-kernel/change-dir-d38d90cd) | [WIN31/CORE/KERNEL/I21FILE.ASM](/files/win31-core-kernel/i21file-asm-6380dd56) | 149 | tail-call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 100 | import | confirmed |
| [ExecCall](/functions/win31-core-kernel/execcall-56329df6) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 421 | tail-call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/I21FILE.ASM, line 149
	jnc	cd_no_drive_check	; Drive OK
	call	SetErrorDrvDSDX
	jmp	SetCarryRet
cd_no_drive_check:
	SetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 100
externNP PathDrvDSDX
externNP SetErrorDrvDSDX
externNP SetCarryRet
externNP ExitSchedule
externNP UnlinkObject
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 421
        jnc     EC1                     ; Drive OK
        call    SetErrorDrvDSDX         ; Set up errors
        jmp     SetCarryRet             ; Error

EC1:    call    SaveRegs
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [Select_Disk](/functions/win31-core-kernel/select-disk-db29dd9f) — WIN31/CORE/KERNEL/I21FILE.ASM
- [Change_Dir](/functions/win31-core-kernel/change-dir-d38d90cd) — WIN31/CORE/KERNEL/I21FILE.ASM
- [FileHandleCall](/functions/win31-core-kernel/filehandlecall-0ba52a31) — WIN31/CORE/KERNEL/I21FILE.ASM
- [Xenix_Status](/functions/win31-core-kernel/xenix-status-d3a656e2) — WIN31/CORE/KERNEL/I21FILE.ASM
- [PathDrvDSDX](/functions/win31-core-kernel/pathdrvdsdx-022ff24c) — WIN31/CORE/KERNEL/I21FILE.ASM
- [SetErrorDrvDSDX](/functions/win31-core-kernel/seterrordrvdsdx-1656f4c8) — WIN31/CORE/KERNEL/I21FILE.ASM
- [DealWithCachedModule](/functions/win31-core-kernel/dealwithcachedmodule-d30b9fa6) — WIN31/CORE/KERNEL/I21FILE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
