---
title: "CVW_Hack (KERNEL)"
description: "CVW_Hack is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 607) that performs a specific step of the subsystem it belongs to."
keywords:
  - "CVW_Hack"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/cvw-hack-121ad00a"
sidebar_label: "CVW_Hack"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CVW_Hack is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 607) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"CVW_Hack (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CVW_Hack, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/cvw-hack-121ad00a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/cvw-hack-121ad00a\",\"name\":\"CVW_Hack\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CVW_Hack\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CVW_Hack

CVW_Hack is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 607) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/CONTEXT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/CONTEXT.ASM#L607) |
| Lines | 607-699 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	CVW_Hack,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	CVW_Hack,<PUBLIC,FAR>

cBegin nogen
	sub	sp, 4
	;** See if we should call the TOOLHELP hook first
	push    ds
	SetKernelDS
	test    Kernel_Flags[2],KF2_TOOLHELP ;TOOLHELP.DLL?
	jz      st_NoToolHelp           ;Nope
	push    ax                      ;Save regs we use
	push    cx
	push    bx

        push    Win_PDB                 ; Preserve Win_TDB across ToolHelp call
        cmp     curTDB,0
        jz      @F
        push    es
        mov     es,curTDB
        push    es:[TDB_PDB]
        pop     ds:Win_PDB
        pop     es
@@:
	mov     ax,SDM_LOADTASK
	mov     bx,WORD PTR ptrace_app_entry[0] ;Task start address in CX:DX
	mov     cx,WORD PTR ptrace_app_entry[2]

	call    lpfnToolHelpProc        ;Do it

        pop     Win_PDB

	pop     bx
	pop     cx
	pop     ax

	;** Since we got here, we know that at least one of the two
	;**     (WINDEBUG, TOOLHELP) or both are here.  Since we know
	;**     TOOLHELP is here, we still need to check for WINDEBUG.
	;**     If it's here, act as if TOOLHELP were not
	cmp	WORD PTR ptrace_DLL_entry[2],0 ;WINDEBUG present?
	jnz     st_NoToolHelp           ;Yes, give it a turn

	;** Since we have no one else to call, simply start the task
	;**     Stack:  AX[-2] BP[0] DS[2] RETFIP[4] RETFCS[6]
	push    bp
	mov     bp,sp
	push    ax
	mov     ax,WORD PTR ptrace_app_entry[0] ;Get the IP value
	mov     [bp + 4],ax             ;Put in place of RETFIP
	mov     ax,WORD PTR ptrace_app_entry[2] ;Get the CS value
	mov     [bp + 6],ax             ;Put in place of RETFCS
	pop     ax                      ;Clean up and start up the task
	pop     bp
	pop     ds
	retf

st_NoToolHelp:
	pop     ds
	add	sp, 4

	;** Now call CVW's hook (WINDEBUG.DLL)
	push	ax
	push	bx
	push	cx
	push	ds
	mov	bx,ds
	SetKernelDS
	push	ptrace_app_entry.sel	; push real app entry point
	push	ptrace_app_entry.off

	push	cs			; push return to return
	push	codeOffset cvwh_clever



	push	ptrace_DLL_entry.sel	; push call into ptrace
	push	ptrace_DLL_entry.off

	push	ptrace_app_entry.sel
	push	ptrace_app_entry.off
	mov	ds,bx
	UnsetKernelDS
	mov	ax,59h
	pop	bx
	pop	cx
	retf				; 'call' ptrace
cvwh_clever:
	mov	bx,sp
	mov	ax,ss:[bx].10
	mov	cx,ss:[bx].06
	mov	bx,ss:[bx].08
	retf	8			; return to real entry point

cEnd nogen
```
## Description

- **Inferred:** 93 lines of masm-win assembly. The body contains 0 call/jump instructions and references 10 registers.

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
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BP, BX, CS, CX, DS, DX, ES, SP, SS |
| Push / pop | 21 / 12 |
| Stack adjustment | 4, 4 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 43 | import | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 43
externFP FarSetOwner
externFP default_sig_handler
externFP CVW_Hack
externFP GlobalDOSAlloc
externFP GlobalDOSFree
```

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
- [FileCDR_notify](/functions/win31-core-kernel/filecdr-notify-9cc0df74) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [InitTask1](/functions/win31-core-kernel/inittask1-40bdccd6) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [ISetErrorMode](/functions/win31-core-kernel/iseterrormode-ed6676ea) — WIN31/CORE/KERNEL/CONTEXT.ASM

There are 8 more functions in [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
