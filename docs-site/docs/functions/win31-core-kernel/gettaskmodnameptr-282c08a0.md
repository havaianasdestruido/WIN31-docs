---
title: "GetTaskModNamePtr (KERNEL)"
description: "char FAR* GetTaskModNamePtr(HTASK htask) Returns a far pointer to a task's module name Used by SetupAllocBreak to access the task module name."
keywords:
  - "GetTaskModNamePtr"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gettaskmodnameptr-282c08a0"
sidebar_label: "GetTaskModNamePtr"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"char FAR* GetTaskModNamePtr(HTASK htask) Returns a far pointer to a task's module name Used by SetupAllocBreak to access the task module name.\",\"headline\":\"GetTaskModNamePtr (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetTaskModNamePtr, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gettaskmodnameptr-282c08a0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gettaskmodnameptr-282c08a0\",\"name\":\"GetTaskModNamePtr\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetTaskModNamePtr\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetTaskModNamePtr

char FAR* GetTaskModNamePtr(HTASK htask) Returns a far pointer to a task's module name Used by SetupAllocBreak to access the task module name.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/TASK.ASM#L1646) |
| Lines | 1646-1651 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if KDEBUG |
| Parser | asm |

## Signature

```nasm
cProc   GetTaskModNamePtr,<NEAR, PUBLIC>
```
## Full definition

```nasm
cProc   GetTaskModNamePtr,<NEAR, PUBLIC>
ParmW   htask
cBegin
	mov     dx,htask
	mov     ax,TDB_ModName
cEnd
```
## Description

- Source comment: char FAR* GetTaskModNamePtr(HTASK htask) Returns a far pointer to a task's module name Used by SetupAllocBreak to access the task module name. Coded in assembly because no C header file that describes the TDB exists (and it's a little late to create one now)
- **Inferred:** 6 lines of masm-win assembly. The body contains 0 call/jump instructions and references 2 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `htask` | `WORD` | **Inferred:** declared with `ParmW   htask`, a stack argument. |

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
| Attributes | NEAR, PUBLIC |
| Registers referenced | AX, DX |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-d5836b50) | [WIN31/CORE/KERNEL/ERROR.C](/files/win31-core-kernel/error-c-1b6e33b9) | 367 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/ERROR.C, line 367

    pchAlloc = allocModName;
    pchTask = GetTaskModNamePtr(htask);

    for (i = 8; --i != 0; pchAlloc++, pchTask++)
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [GetCurrentTask](/functions/win31-core-kernel/getcurrenttask-6aa705ed) — WIN31/CORE/KERNEL/TASK.ASM
- [InsertTask](/functions/win31-core-kernel/inserttask-ee9f7adb) — WIN31/CORE/KERNEL/TASK.ASM
- [DeleteTask](/functions/win31-core-kernel/deletetask-fcd8549c) — WIN31/CORE/KERNEL/TASK.ASM
- [FarCreateTask](/functions/win31-core-kernel/farcreatetask-91d417ee) — WIN31/CORE/KERNEL/TASK.ASM
- [CheckLAllocBreak](/functions/win31-core-kernel/checklallocbreak-fb3d6cd4) — WIN31/CORE/KERNEL/TASK.ASM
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
- [GetDOSEnvironment](/functions/win31-core-kernel/getdosenvironment-540907a5) — WIN31/CORE/KERNEL/TASK.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
