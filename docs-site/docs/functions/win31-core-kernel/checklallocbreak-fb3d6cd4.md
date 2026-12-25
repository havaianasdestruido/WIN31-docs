---
title: "CheckLAllocBreak (KERNEL)"
description: "CheckLAllocBreak is an assembly entry point in WIN31/CORE/KERNEL/TASK.ASM (line 287) that validates its input. Signature, definition, callers and call sites…"
keywords:
  - "CheckLAllocBreak"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/checklallocbreak-fb3d6cd4"
sidebar_label: "CheckLAllocBreak"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CheckLAllocBreak is an assembly entry point in WIN31/CORE/KERNEL/TASK.ASM (line 287) that validates its input. Signature, definition, callers and call sites\\u2026\",\"headline\":\"CheckLAllocBreak (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CheckLAllocBreak, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/checklallocbreak-fb3d6cd4\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/checklallocbreak-fb3d6cd4\",\"name\":\"CheckLAllocBreak\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CheckLAllocBreak\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CheckLAllocBreak

CheckLAllocBreak is an assembly entry point in WIN31/CORE/KERNEL/TASK.ASM (line 287) that validates its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/TASK.ASM#L287) |
| Lines | 287-321 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if KDEBUG |
| Parser | asm |

## Signature

```nasm
cProc   CheckLAllocBreak,<PUBLIC,NEAR>,<DS,AX>
```
## Full definition

```nasm
cProc   CheckLAllocBreak,<PUBLIC,NEAR>,<DS,AX>
cBegin
	SetKernelDS
assumes ds,DATA

        mov     ax,allocTask        ; if allocTask != curTDB, exit.
        or      ax,ax               ; curTDB may be NULL during boot.
        jz      cab_nofail
        cmp     ax,curTDB
        jnz     cab_nofail

        mov     ax,word ptr allocBreak
        cmp     ax,word ptr allocCount   ; if allocBreak != allocCount
        jnz     cab_increment       ;   inc allocCount
        mov     ax,word ptr allocBreak+2
        cmp     ax,word ptr allocCount+2
        jnz     cab_increment

        or      ax,word ptr allocBreak   ; if allocBreak is 0L, just inc.
        jz      cab_increment

	krDebugOut <DEB_ERROR>, "Alloc break: Failing allocation"

        stc                         ; return carry set
        jmp     short cab_exit

cab_increment:
        inc     word ptr allocCount      ; increment allocCount
        jnz     cab_nofail
        inc     word ptr allocCount+2
cab_nofail:
        clc
cab_exit:
assumes ds,NOTHING
cEnd
```
## Description

- **Inferred:** 35 lines of masm-win assembly. The body contains 0 call/jump instructions and references 2 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 7 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 7 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, DS |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LALLOC.ASM](/files/win31-core-kernel/lalloc-asm-35126cd8) | 23 | import | confirmed |
| [lalloc](/functions/win31-core-kernel/lalloc-8f916b0e) | [WIN31/CORE/KERNEL/LALLOC.ASM](/files/win31-core-kernel/lalloc-asm-35126cd8) | 272 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 55 | import | confirmed |
| [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 612 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LALLOC.ASM, line 23

if KDEBUG
externNP CheckLAllocBreak   ; LINTERF.ASM
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LALLOC.ASM, line 272

if KDEBUG
        call    CheckLAllocBreak
        jnc     @F
        xor     ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 55

if KDEBUG
externNP <CheckLAllocBreak>
endif   ;KDEBUG
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 612
ragrow:
if KDEBUG
        call    CheckLAllocBreak
        jc      rafail1
endif
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [GetCurrentTask](/functions/win31-core-kernel/getcurrenttask-6aa705ed) — WIN31/CORE/KERNEL/TASK.ASM
- [InsertTask](/functions/win31-core-kernel/inserttask-ee9f7adb) — WIN31/CORE/KERNEL/TASK.ASM
- [DeleteTask](/functions/win31-core-kernel/deletetask-fcd8549c) — WIN31/CORE/KERNEL/TASK.ASM
- [FarCreateTask](/functions/win31-core-kernel/farcreatetask-91d417ee) — WIN31/CORE/KERNEL/TASK.ASM
- [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) — WIN31/CORE/KERNEL/TASK.ASM
- [pass_environment](/functions/win31-core-kernel/pass-environment-6eaf7db4) — WIN31/CORE/KERNEL/TASK.ASM
- [StartLibrary](/functions/win31-core-kernel/startlibrary-0e69c122) — WIN31/CORE/KERNEL/TASK.ASM
- [StartTask](/functions/win31-core-kernel/starttask-c94b0c6e) — WIN31/CORE/KERNEL/TASK.ASM
- [do_libinit](/functions/win31-core-kernel/do-libinit-f620b947) — WIN31/CORE/KERNEL/TASK.ASM
- [InitTask](/functions/win31-core-kernel/inittask-06360e7d) — WIN31/CORE/KERNEL/TASK.ASM
- [InitLib](/functions/win31-core-kernel/initlib-00dd1efe) — WIN31/CORE/KERNEL/TASK.ASM
- [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-3093cab8) — WIN31/CORE/KERNEL/TASK.ASM
- [LookupEnvString](/functions/win31-core-kernel/lookupenvstring-d22a3b56) — WIN31/CORE/KERNEL/TASK.ASM
- [ParseHex](/functions/win31-core-kernel/parsehex-278fbcb7) — WIN31/CORE/KERNEL/TASK.ASM
- [GetTaskModNamePtr](/functions/win31-core-kernel/gettaskmodnameptr-282c08a0) — WIN31/CORE/KERNEL/TASK.ASM
- [GetDOSEnvironment](/functions/win31-core-kernel/getdosenvironment-540907a5) — WIN31/CORE/KERNEL/TASK.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
