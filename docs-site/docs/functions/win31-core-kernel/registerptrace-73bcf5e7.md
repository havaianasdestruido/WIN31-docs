---
title: "RegisterPtrace (KERNEL)"
description: "RegisterPtrace is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 1144) that registers or unregisters an object."
keywords:
  - "RegisterPtrace"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/registerptrace-73bcf5e7"
sidebar_label: "RegisterPtrace"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"RegisterPtrace is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 1144) that registers or unregisters an object.\",\"headline\":\"RegisterPtrace (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"RegisterPtrace, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/registerptrace-73bcf5e7\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/registerptrace-73bcf5e7\",\"name\":\"RegisterPtrace\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"RegisterPtrace\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# RegisterPtrace

RegisterPtrace is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 1144) that registers or unregisters an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/CONTEXT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/CONTEXT.ASM#L1144) |
| Lines | 1144-1170 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	RegisterPtrace,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	RegisterPtrace,<PUBLIC,FAR>

;	parmD	ptrace_proc

cBegin nogen
	push	ds
	call	MISCMapDStoDATA
	ReSetKernelDS
	mov	bx,sp
	or	Kernel_flags[2],KF2_PTRACE
	mov	ax,ss:[bx][6]
	mov	ptrace_DLL_entry.off,ax
	or	ax,ss:[bx][8]		; is there one?
	mov	ax,ss:[bx][8]
	mov	ptrace_DLL_entry.sel,ax

	jnz	rp_done

        ;** If TOOLHELP's still installed, we don't really want to clear the
        ;**     flag.  If it's unhooked, clear the flag
        test    Kernel_flags[2], KF2_TOOLHELP
        jnz     rp_done
	and	Kernel_flags[2],NOT KF2_PTRACE
rp_done:
	pop	ds
	ret	4
cEnd nogen
```
## Description

- **Inferred:** 27 lines of masm-win assembly. The body contains 1 call/jump instructions and references 5 registers.
- Calls: MISCMapDStoDATA.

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
| Registers referenced | AX, BX, DS, SP, SS |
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
| [MISCMapDStoDATA](/functions/win31-core-kernel/miscmapdstodata-97a72373) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1150 | call | confirmed |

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
