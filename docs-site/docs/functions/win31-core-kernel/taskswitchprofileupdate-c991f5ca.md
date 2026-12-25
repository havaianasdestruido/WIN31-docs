---
title: "TaskSwitchProfileUpdate (KERNEL)"
description: "TaskSwitchProfileUpdate is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 552) that performs a specific step of the subsystem it belongs to."
keywords:
  - "TaskSwitchProfileUpdate"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/taskswitchprofileupdate-c991f5ca"
sidebar_label: "TaskSwitchProfileUpdate"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"TaskSwitchProfileUpdate is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 552) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"TaskSwitchProfileUpdate (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"TaskSwitchProfileUpdate, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/taskswitchprofileupdate-c991f5ca\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/taskswitchprofileupdate-c991f5ca\",\"name\":\"TaskSwitchProfileUpdate\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"TaskSwitchProfileUpdate\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# TaskSwitchProfileUpdate

TaskSwitchProfileUpdate is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 552) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/SCHEDULE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SCHEDULE.ASM#L552) |
| Lines | 552-570 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	TaskSwitchProfileUpdate,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	TaskSwitchProfileUpdate,<PUBLIC,NEAR>
cBegin
	SetKernelDS es

        ;** See if we need to write out the profile string cache.  We
        ;**     do this at task switch time.
      	cmp	es:fProfileDirty, 0
      	je	short PU_NoFlushProfiles
        push    es
	call	WriteOutProfiles
        pop     es
PU_NoFlushProfiles:

        ;** Set the flag saying that the profile cache MAY be invalid.
        ;**     If a task switch occurs, on the next Get/SetProfileXXX() we
        ;**     will have to see if the file has been modified by this
        ;**     (or any other) task
        mov     es:fProfileMaybeStale,1
cEnd
```
## Description

- **Inferred:** 19 lines of masm-win assembly. The body contains 1 call/jump instructions and references 1 registers.
- Calls: WriteOutProfiles.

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | ES |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [Reschedule](/functions/win31-core-kernel/reschedule-abd9c79a) | [WIN31/CORE/KERNEL/SCHEDULE.ASM](/files/win31-core-kernel/schedule-asm-cda0a302) | 144 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/SCHEDULE.ASM, line 144
	public	BootSchedule
BootSchedule:
	call	TaskSwitchProfileUpdate ;Update profile information

	public	ExitSchedule
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [WriteOutProfiles](/functions/win31-core-kernel/writeoutprofiles-188e3445) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 561 | call | confirmed |

## Related functions

- [Reschedule](/functions/win31-core-kernel/reschedule-abd9c79a) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [BootSchedule](/functions/win31-core-kernel/bootschedule-49766c6d) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [ExitSchedule](/functions/win31-core-kernel/exitschedule-59405298) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [dispatch](/functions/win31-core-kernel/dispatch-9c28b7d2) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [LockCurrentTask](/functions/win31-core-kernel/lockcurrenttask-9ae44aba) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [IsTaskLocked](/functions/win31-core-kernel/istasklocked-45849fb6) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [SaveState](/functions/win31-core-kernel/savestate-11572fb1) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [PokeAtSegments](/functions/win31-core-kernel/pokeatsegments-7f8dddd1) — WIN31/CORE/KERNEL/SCHEDULE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
