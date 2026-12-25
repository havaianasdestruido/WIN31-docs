---
title: "LookupEnvString (KERNEL)"
description: "LookupEnvString ES -> environment segment CS:BX -> string to search for (which must include trailing '=') DX -> length of string to search for returns: es:bx…"
keywords:
  - "LookupEnvString"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lookupenvstring-d22a3b56"
sidebar_label: "LookupEnvString"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LookupEnvString ES -\\u003e environment segment CS:BX -\\u003e string to search for (which must include trailing '=') DX -\\u003e length of string to search for returns: es:bx\\u2026\",\"headline\":\"LookupEnvString (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LookupEnvString, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lookupenvstring-d22a3b56\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lookupenvstring-d22a3b56\",\"name\":\"LookupEnvString\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LookupEnvString\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LookupEnvString

LookupEnvString ES -&gt; environment segment CS:BX -&gt; string to search for (which must include trailing '=') DX -&gt; length of string to search for returns: es:bx = pointer to environment string past '='

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/TASK.ASM#L1536) |
| Lines | 1536-1563 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if KDEBUG; if 0 |
| Parser | asm |

## Signature

```nasm
cProc   LookupEnvString,<NEAR, PUBLIC>,<SI,DI,DS>
```
## Full definition

```nasm
cProc   LookupEnvString,<NEAR, PUBLIC>,<SI,DI,DS>
cBegin
        push    cs                      ; ds = cs
        pop     ds

	cld
        xor     di,di                   ;start at beginning of environment seg
lenv_nextstring:
        mov     si,bx                   ;si = start of compare string
        mov     cx,dx                   ;cx = string length
        mov     ax,di                   ;Save current position in env seg
        repe    cmpsb
        je      lenv_foundit

        mov     di,ax                   ; start at beginning again
        xor     ax,ax                   ; and skip to end.
        xor     cx,cx
        dec     cx                      ; cx = -1
        repne   scasb
        cmp     es:[di],al              ;End of environment?
        jne     lenv_nextstring         ;No, try next string
        xor     bx,bx                   ; BX == NULL == not found.
        jmp     short lenv_exit

lenv_foundit:
        mov     bx,di
lenv_exit:
cEnd
```
## Description

- Source comment: LookupEnvString ES -&gt; environment segment CS:BX -&gt; string to search for (which must include trailing '=') DX -&gt; length of string to search for returns: es:bx = pointer to environment string past '='
- **Inferred:** 28 lines of masm-win assembly. The body contains 0 call/jump instructions and references 10 registers.

### Parameters

This definition takes no parameters.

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
| Attributes | NEAR, PUBLIC |
| Registers referenced | AL, AX, BX, CS, CX, DI, DS, DX, ES, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-3093cab8) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 1485 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 1485
        lea     bx,szALLOCBRK
        mov     dx,cchALLOCBRK
        call    LookupEnvString
        or      bx,bx
        jz      nomatch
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
- [ParseHex](/functions/win31-core-kernel/parsehex-278fbcb7) — WIN31/CORE/KERNEL/TASK.ASM
- [GetTaskModNamePtr](/functions/win31-core-kernel/gettaskmodnameptr-282c08a0) — WIN31/CORE/KERNEL/TASK.ASM
- [GetDOSEnvironment](/functions/win31-core-kernel/getdosenvironment-540907a5) — WIN31/CORE/KERNEL/TASK.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
