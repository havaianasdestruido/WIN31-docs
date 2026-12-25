---
title: "DebugOutput (KERNEL)"
description: "void FAR _cdecl DebugOutput(UINT flags, LPCSTR lpszFmt, ...) NOTE: there is a CMACROS bug with C that causes the parameter offsets to be calculated incorrectly."
keywords:
  - "DebugOutput"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/debugoutput-f53d59ff"
sidebar_label: "DebugOutput"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"void FAR _cdecl DebugOutput(UINT flags, LPCSTR lpszFmt, ...) NOTE: there is a CMACROS bug with C that causes the parameter offsets to be calculated incorrectly.\",\"headline\":\"DebugOutput (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DebugOutput, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/debugoutput-f53d59ff\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/debugoutput-f53d59ff\",\"name\":\"DebugOutput\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DebugOutput\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DebugOutput

void FAR _cdecl DebugOutput(UINT flags, LPCSTR lpszFmt, ...) NOTE: there is a CMACROS bug with C that causes the parameter offsets to be calculated incorrectly.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/RIPAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIPAUX.ASM#L981) |
| Lines | 981-1010 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   DebugOutput,<PUBLIC, FAR, C, NONWIN>
```
## Full definition

```nasm
cProc   DebugOutput,<PUBLIC, FAR, C, NONWIN>
flags   equ <[bp+2+4]>      ; parmW flags   point past ret addr & saved bp
lpszFmt equ <[bp+2+4+2]>    ; parmD lpszFmt
cBegin
if KDEBUG
        push    bp          ; generate a stack frame
        mov     bp,sp

        SAVEREGS            ; save all registers

        push    ds
        SetKernelDS

        lea     ax,flags    ; point at flags, lpszFmt, and rest of arguments
        push    ss
        push    ax
        call    DebugOutput2

        UnsetKernelDS
        pop     ds
        or      ax,ax       ; test break flag
        RESTOREREGS

        pop     bp

        jz      @F          ; break if needed
        INT3_DEBUG
@@:
endif
cEnd
```
## Description

- Source comment: void FAR _cdecl DebugOutput(UINT flags, LPCSTR lpszFmt, ...) NOTE: there is a CMACROS bug with C that causes the parameter offsets to be calculated incorrectly.  Offsets calculated by hand here.
- **Inferred:** 30 lines of masm-win assembly. The body contains 1 call/jump instructions and references 5 registers.
- Calls: DebugOutput2.

### Parameters

This definition takes no parameters.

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
| Attributes | PUBLIC, FAR, C, NONWIN |
| Registers referenced | AX, BP, DS, SP, SS |
| Push / pop | 4 / 2 |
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
| [DebugOutput2](/functions/win31-core-kernel/debugoutput2-1894a50f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 997 | call | confirmed |

## Related functions

- [FatalExit](/functions/win31-core-kernel/fatalexit-e8953619) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [_krDebugTest](/functions/win31-core-kernel/krdebugtest-a7d10aca) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [_krDebugTest](/functions/win31-core-kernel/krdebugtest-8cba0998) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [FatalExit](/functions/win31-core-kernel/fatalexit-154ec420) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [FatalExitDeath](/functions/win31-core-kernel/fatalexitdeath-1197a9b0) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [GetSymFileName](/functions/win31-core-kernel/getsymfilename-1adf57cb) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [OpenSymFile](/functions/win31-core-kernel/opensymfile-4c7ef9d7) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [GetExeHead](/functions/win31-core-kernel/getexehead-538a4084) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [LSHL](/functions/win31-core-kernel/lshl-af717070) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [FarKernelError](/functions/win31-core-kernel/farkernelerror-9f4e9e24) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [NearKernelError](/functions/win31-core-kernel/nearkernelerror-78173fb2) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [IsCodeSelector](/functions/win31-core-kernel/iscodeselector-6ee74ada) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [DebugBreak](/functions/win31-core-kernel/debugbreak-92d9fe25) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [TextMode](/functions/win31-core-kernel/textmode-b73d8b57) — WIN31/CORE/KERNEL/RIPAUX.ASM

There are 4 more functions in [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
