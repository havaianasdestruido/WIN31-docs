---
title: "PokeAtSegments (KERNEL)"
description: "PokeAtSegments is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 581) that performs a specific step of the subsystem it belongs to."
keywords:
  - "PokeAtSegments"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/pokeatsegments-7f8dddd1"
sidebar_label: "PokeAtSegments"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"PokeAtSegments is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 581) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"PokeAtSegments (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"PokeAtSegments, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/pokeatsegments-7f8dddd1\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/pokeatsegments-7f8dddd1\",\"name\":\"PokeAtSegments\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"PokeAtSegments\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# PokeAtSegments

PokeAtSegments is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 581) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/SCHEDULE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SCHEDULE.ASM#L581) |
| Lines | 581-671 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	PokeAtSegments,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	PokeAtSegments,<PUBLIC,NEAR>
cBegin
	push	ds
	push	es
	pusha

	cCall	GetFreeSpace,<2>		; Ignore discardable
	or	dx, dx				; Insist on > 64k free
if KDEBUG
	jz	never_again
else
	jz	short never_again
endif

if PMODE32
	SetKernelDS

	test	WinFlags[1], WF1_PAGING
	jz	short have_room

	sub	sp, 30h				; Room for info
	smov	es, ss
	mov	di, sp
	mov	ax, 0500h			; Get Paging Info
	int	31h
	mov	eax, es:[di][14h]		; Free pages
	add	sp, 30h
	cmp	eax, 16				; Insist on 64k
	jb	short never_again

have_room:
	smov	es, ds
	ResetKernelDS	es
else
	SetKernelDS es
endif

	mov	ds, hExehead
	UnsetKernelDS

next_exe:
	mov	cx, ds:[ne_cseg]		; Module has segments?
	jcxz	no_segs				;  no, on to next module
	mov	di, 1				; Segment number
	mov	si, ds:[ne_segtab]		; Pointer to segment table

next_seg:
	test	ds:[si].ns_flags, NSLOADED	; This segment in memory?
	jnz	short seg_here			;  yes, look at next one
	test    ds:[si].ns_flags, NSDISCARD     ; Only load if discardable
	jz	short seg_here			; Skip this one
if KDEBUG
	push	ds
	SetKernelDS
	mov	fPreloadSeg, 1
	pop	ds
	UnsetKernelDS
endif
	cCall	LoadSegment,<ds,di,-1,-1>
if KDEBUG
	push	ds
	SetKernelDS
	mov	fPreloadSeg, 0
	pop	ds
	UnsetKernelDS
endif
	stc					; We loaded something!
	jmps	all_done

seg_here:
	lea	si, [si + size NEW_SEG1]	; On to next segment
	inc	di
	loop	next_seg			; looked at all in this module?

no_segs:
	mov	cx, ds:[ne_pnextexe]		; On to next module
	jcxz	all_done			; End of list?
	mov	ax, ds
	mov	ds, cx
	cmp	ax, hShell			; Only boot time modules
	jne	short next_exe
	UnSetKernelDS es
never_again:
	SetKernelDS
	mov	fPokeAtSegments, 0		; That's all folks
	clc
all_done:
	popa
	pop	es
	pop	ds
cEnd
```
## Description

- **Inferred:** 91 lines of masm-win assembly. The body contains 1 call/jump instructions and references 10 registers.
- Calls: LoadSegment.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 10 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 10 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, CX, DI, DS, DX, EAX, ES, SI, SP, SS |
| Push / pop | 5 / 5 |
| Stack adjustment | 30h, 30h |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [Reschedule](/functions/win31-core-kernel/reschedule-abd9c79a) | [WIN31/CORE/KERNEL/SCHEDULE.ASM](/files/win31-core-kernel/schedule-asm-cda0a302) | 217 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/SCHEDULE.ASM, line 217
	test	PokeCount, 1Fh		; Only every 32 times through
	jnz	short @F
	call	PokeAtSegments
	jc	search_the_queue
@@:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 639 | call | confirmed |

## Related functions

- [Reschedule](/functions/win31-core-kernel/reschedule-abd9c79a) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [BootSchedule](/functions/win31-core-kernel/bootschedule-49766c6d) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [ExitSchedule](/functions/win31-core-kernel/exitschedule-59405298) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [dispatch](/functions/win31-core-kernel/dispatch-9c28b7d2) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [LockCurrentTask](/functions/win31-core-kernel/lockcurrenttask-9ae44aba) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [IsTaskLocked](/functions/win31-core-kernel/istasklocked-45849fb6) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [SaveState](/functions/win31-core-kernel/savestate-11572fb1) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [TaskSwitchProfileUpdate](/functions/win31-core-kernel/taskswitchprofileupdate-c991f5ca) — WIN31/CORE/KERNEL/SCHEDULE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
