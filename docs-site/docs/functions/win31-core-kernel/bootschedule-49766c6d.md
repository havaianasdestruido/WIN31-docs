---
title: "BootSchedule (KERNEL)"
description: "BootSchedule is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 143) that performs a specific step of the subsystem it belongs to."
keywords:
  - "BootSchedule"
  - "asm label"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/bootschedule-49766c6d"
sidebar_label: "BootSchedule"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"BootSchedule is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 143) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"BootSchedule (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"BootSchedule, asm label, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/bootschedule-49766c6d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/bootschedule-49766c6d\",\"name\":\"BootSchedule\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"BootSchedule\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# BootSchedule

BootSchedule is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 143) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/SCHEDULE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SCHEDULE.ASM#L143) |
| Lines | 143-143 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm label |
| Linkage | external (global label) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
BootSchedule:
```
## Full definition

```nasm
BootSchedule:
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
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 243 | import | confirmed |
| [BootDone](/functions/win31-core-kernel/bootdone-6a749c8a) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2394 | tail-call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 243
externNP GlobalInit
externNP DeleteTask
externNP BootSchedule
externNP InitFwdRef
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2394
else ;ROM

	jmp	BootSchedule
endif
	UnSetKernelDS	ss
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [Reschedule](/functions/win31-core-kernel/reschedule-abd9c79a) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [ExitSchedule](/functions/win31-core-kernel/exitschedule-59405298) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [dispatch](/functions/win31-core-kernel/dispatch-9c28b7d2) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [LockCurrentTask](/functions/win31-core-kernel/lockcurrenttask-9ae44aba) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [IsTaskLocked](/functions/win31-core-kernel/istasklocked-45849fb6) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [SaveState](/functions/win31-core-kernel/savestate-11572fb1) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [TaskSwitchProfileUpdate](/functions/win31-core-kernel/taskswitchprofileupdate-c991f5ca) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [PokeAtSegments](/functions/win31-core-kernel/pokeatsegments-7f8dddd1) — WIN31/CORE/KERNEL/SCHEDULE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
