---
title: "Yield (KERNEL)"
description: "Yield is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 292) that performs a specific step of the subsystem it belongs to."
keywords:
  - "Yield"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/yield-6b1b498a"
sidebar_label: "Yield"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Yield is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 292) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"Yield (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Yield, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/yield-6b1b498a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/yield-6b1b498a\",\"name\":\"Yield\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"Yield\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# Yield

Yield is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 292) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/CONTEXT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/CONTEXT.ASM#L292) |
| Lines | 292-333 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	Yield,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	Yield,<PUBLIC,FAR>
cBegin nogen

if ROM	;----------------------------------------------------------------

	push	bp
	mov	bp,sp
	push	ds
	SetKernelDS

	push	pYieldProc.sel		; safe assumption we're going to
	push	pYieldProc.off		;   USER's yield proc

	mov	ds,curTDB
	assumes	ds, nothing
	mov	ds:[TDB_Yield_to],0
	cmp	ds:[TDB_QUEUE],0
	jz	y_oldyield
y_away:
	mov	ds,[bp][-2]		; 'pop' ds
	mov	bp,[bp] 		;   .. and bp ..
	retf	4			; off to yield proc & clean stack

y_oldyield:
	mov	word ptr [bp][-6],codeOffset OldYield	 ; bad assumption
	mov	[bp][-4],cs
	jmps	y_away

else ;ROM	---------------------------------------------------------

	push	ds
	SetKernelDS
	mov	ds,curTDB
	assumes	ds, nothing
	mov	ds:[TDB_Yield_to],0
	cmp	ds:[TDB_QUEUE],0
	pop	ds
	jz	OldYield		; If no task queue, do OLD Yield.
	jmp	cs:pYieldProc		; Pass to USER Jump through CS VARIABLE

endif ;ROM	---------------------------------------------------------
cEnd nogen
```
## Description

- **Inferred:** 42 lines of masm-win assembly. The body contains 1 call/jump instructions and references 4 registers.
- Calls: OldYield.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 4 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | BP, CS, DS, SP |
| Push / pop | 5 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 58 | import | confirmed |
| [CloseApplEnv](/functions/win31-core-kernel/closeapplenv-b5ad86eb) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 314 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 58
endif

externFP Yield
externFP CreateTask
externFP GlobalAlloc
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 314
@@:	test	kernel_flags,KF_pUID	; All done booting?
	jz	@F			; If booting then don't yield.
	cCall	Yield

@@:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [OldYield](/functions/win31-core-kernel/oldyield-7c695f92) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 329 | tail-call | confirmed |

## Related functions

- [WaitEvent](/functions/win31-core-kernel/waitevent-9c337b0f) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [DirectedYield](/functions/win31-core-kernel/directedyield-dd614177) — WIN31/CORE/KERNEL/CONTEXT.ASM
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
- [ISetErrorMode](/functions/win31-core-kernel/iseterrormode-ed6676ea) — WIN31/CORE/KERNEL/CONTEXT.ASM

There are 8 more functions in [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
