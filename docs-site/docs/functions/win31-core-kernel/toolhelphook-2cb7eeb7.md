---
title: "ToolHelpHook (KERNEL)"
description: "ToolHelpHook is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 1187) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ToolHelpHook"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/toolhelphook-2cb7eeb7"
sidebar_label: "ToolHelpHook"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ToolHelpHook is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 1187) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ToolHelpHook (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ToolHelpHook, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/toolhelphook-2cb7eeb7\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/toolhelphook-2cb7eeb7\",\"name\":\"ToolHelpHook\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ToolHelpHook\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ToolHelpHook

ToolHelpHook is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 1187) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/CONTEXT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/CONTEXT.ASM#L1187) |
| Lines | 1187-1211 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   ToolHelpHook,<PUBLIC,FAR>, <ds,si,di>
```
## Full definition

```nasm
cProc   ToolHelpHook,<PUBLIC,FAR>, <ds,si,di>
        parmD   lpfn
cBegin
        SetKernelDSMisc

        ;** Set/clear the ToolHelp hook installed flag + we also set the
        ;*      PTrace flag because the ToolHelp hook is just a new
        ;*      PTrace hook.  We can only clear it, though, if BOTH PTrace
        ;**     hooks are now clear.
        or      Kernel_Flags[2],KF2_TOOLHELP OR KF2_PTRACE ;Set the flags
        mov     ax,WORD PTR lpfn[0]     ;Get the offset
        mov     dx,WORD PTR lpfn[2]     ;  and the selector
        mov     bx,ax                   ;Get a copy to trash
        or      bx,dx                   ;NULL?
        jnz     THH_Installed           ;No
        and     Kernel_Flags[2],NOT KF2_TOOLHELP ;Clear the flag
        cmp     WORD PTR ptrace_dll_entry[2],0 ;WINDEBUG.DLL lurking?
        jnz     THH_Installed           ;Yes, don't clear PTrace flag
        and     Kernel_Flags[2],NOT KF2_PTRACE ;Clear the flag
THH_Installed:

        ;** Install the hook and return the old one
        xchg    ax,WORD PTR lpfnToolHelpProc[0]
        xchg    dx,WORD PTR lpfnToolHelpProc[2]
cEnd
```
## Description

- **Inferred:** 25 lines of masm-win assembly. The body contains 0 call/jump instructions and references 6 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpfn` | `DWORD` | **Inferred:** declared with `parmD   lpfn`, a stack argument. |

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
| Registers referenced | AX, BX, DI, DS, DX, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [WaitEvent](/functions/win31-core-kernel/waitevent-9c337b0f) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [DirectedYield](/functions/win31-core-kernel/directedyield-dd614177) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [Yield](/functions/win31-core-kernel/yield-6b1b498a) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [OldYield](/functions/win31-core-kernel/oldyield-7c695f92) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [PostEvent](/functions/win31-core-kernel/postevent-85a809fa) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [GetTaskQueue](/functions/win31-core-kernel/gettaskqueue-938fb396) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [GetTaskQueueDS](/functions/win31-core-kernel/gettaskqueueds-a29e2b18) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [GetTaskQueueES](/functions/win31-core-kernel/gettaskqueuees-17805bea) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [SetTaskSignalProc](/functions/win31-core-kernel/settasksignalproc-915e7d9f) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [SetTaskQueue](/functions/win31-core-kernel/settaskqueue-f556aa23) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [SetPriority](/functions/win31-core-kernel/setpriority-ad34dab9) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [IsWinoldapTask](/functions/win31-core-kernel/iswinoldaptask-d45196dd) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [IsTask](/functions/win31-core-kernel/istask-e7816067) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [CVW_Hack](/functions/win31-core-kernel/cvw-hack-121ad00a) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [FileCDR_notify](/functions/win31-core-kernel/filecdr-notify-9cc0df74) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [InitTask1](/functions/win31-core-kernel/inittask1-40bdccd6) — WIN31/CORE/KERNEL/CONTEXT.ASM

There are 8 more functions in [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
