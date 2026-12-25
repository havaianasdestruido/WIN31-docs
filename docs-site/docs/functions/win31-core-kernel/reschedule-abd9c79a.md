---
title: "Reschedule (KERNEL)"
description: "Reschedule is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 125) that performs a specific step of the subsystem it belongs to."
keywords:
  - "Reschedule"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/reschedule-abd9c79a"
sidebar_label: "Reschedule"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Reschedule is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 125) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"Reschedule (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Reschedule, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/reschedule-abd9c79a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/reschedule-abd9c79a\",\"name\":\"Reschedule\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"Reschedule\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# Reschedule

Reschedule is an assembly entry point in WIN31/CORE/KERNEL/SCHEDULE.ASM (line 125) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/SCHEDULE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/SCHEDULE.ASM#L125) |
| Lines | 125-386 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	Reschedule,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	Reschedule,<PUBLIC,FAR>
cBegin	nogen

; get all the registers up on the stack

	inc	bp
	push	bp
	mov	bp,sp
	push	ds
	push	si
	push	di
	push	ax
	push	cx
	push	es
	push	bx
	push	dx

	public	BootSchedule
BootSchedule:
	call	TaskSwitchProfileUpdate ;Update profile information

	public	ExitSchedule
ExitSchedule:

; see if we're supposed to do a directed yield

	SetKernelDS	es
	mov	cx,curTDB
	jcxz	search_the_queue	; this happens first after boot time!
	mov	ds,cx
	cmp	ds:[TDB_sig],TDB_SIGNATURE
	jnz	short search_the_queue	; task may have suicided
	xor	cx,cx
	xchg	ds:[TDB_Yield_to],cx
	jcxz	search_the_queue	; nope
	mov	ds,cx
	cmp	ds:[TDB_nevents],0	; anything for this guy?
	jnz	found_one

; run down the task queue looking for someone with events

search_the_queue:
	CheckKernelDS	es
	mov	ax,HeadTDB
keep_searching:
	or	ax,ax			; Anyone to schedule?
	jnz	short try_this_one		; Yes, go do it

; if no one is dispatchable, do an idle interrupt

if PMODE32
	xor	PagingFlags, 4
	test	PagingFlags, 4
	jnz	short NoDiscarding	; Every other time through!

	test	PagingFlags, 8		; An app has exited?
	jz	short NoShrink
	push	es
	call	ShrinkHeap
	pop	es
NoShrink:

;;;	or	PagingFlags, 2		; Causes early exit from GlobalCompact
;;;	mov	ax, -1
;;;	push	es
;;;	cCall	GlobalCompact,<ax,ax>
;;;	pop	es
;;;	and	PagingFlags, not 2

	test	byte ptr WinFlags[1], WF1_PAGING
	jz	short NoDiscarding
	test	PagingFlags, 1
	jz	short NoDiscarding
	call	DiscardFreeBlocks
	jmps	search_the_queue
NoDiscarding:
endif

	mov	ax, 1			; Assume User is idle
	cmp	word ptr pIsUserIdle[2], 0
	je	short go_idle
	call	pIsUserIdle
	SetKernelDS	es
go_idle:

	cmp	fPokeAtSegments, 0	; Disabled?
	je	short @F	 	;  yep, skip
	or	ax, ax			; Only if USER is idle
	jz	short @F
	inc	PokeCount
	test	PokeCount, 1Fh		; Only every 32 times through
	jnz	short @F
	call	PokeAtSegments
	jc	search_the_queue
@@:
	push	ax			; Ralph's paranoia
	int	28h			; No, generate DOS idle int
	pop	ax
	xor	bx, bx
	or	ax, ax
	jnz	short tell_ralph
	or	bl, 1
tell_ralph:
	mov	ax,1689h		; Do an idle to Win386.
	int	2fh
	jmp	search_the_queue

get_out_fast:
	jmp	reschedule_done

; see if the given task has events

try_this_one:
	mov	ds,ax
	mov	ax,ds:[TDB_next]
	cmp	ds:[TDB_nevents],0	; anything for this guy?
	jz	keep_searching

; is this the guy we're already running?

found_one:
	mov	di,ds			; DI = handle of new task
	cmp	di,curTDB
	jz	short get_out_fast

; is there a locked task?

	mov	cx,LockTDB		; are any tasks super priority?
	jcxz	no_locked_task
	cmp	cx,di			; are we it?
	jnz	short get_out_fast		; No => don't switch
no_locked_task:

; don't switch if in DOS or int 24 handler

	cmp	Kernel_InDOS,0		; if inside INT2[0,4] handler
	jnz	keep_searching		; ...don't reschedule

	inc	InScheduler		; set flag for INT 24...

	inc	ds:[TDB_priority]	; lower task priority
	push	es
	UnSetKernelDS	es
	cCall	DeleteTask,<ds>		; remove him from queue
	cCall	InsertTask,<ds>		; put him back further down
	dec	ds:[TDB_priority]	; restore former priority
	pop	es
	ReSetKernelDS	es

; Around saving state and restoring state go critical on memory
;  heap access because of EMS.

	push	es
	mov	es,pGlobalHeap
	UnSetKernelDS	es
	inc	es:[gi_lrulock]
	pop	es
	ReSetKernelDS	es

; Signature is trashed when we suicide so we dont save state
;   for the non-existant task.

	mov	di,ds			; DI = destination task
	xor	si,si			; SI is an argument to RestoreState
	mov	es,curTDB		; ES = current TDB
	UnSetKernelDS	es
	mov	ax,es
	or	ax,ax
	jz	short dont_save_stack
	cmp	es:[TDB_sig],TDB_SIGNATURE
	jnz	short dont_save_stack
	mov	si,es			; SI = current task

; save the present stack

	mov	es:[TDB_taskSS],ss
	mov	es:[TDB_taskSP],sp
dont_save_stack:

; get onto a temporary stack while we switch the EEMS memory

	mov	ax,es
	or	ax,ax
	jz	short dont_save_state
	cmp	es:[TDB_sig],TDB_SIGNATURE
	jnz	short dont_save_state

	cCall	SaveState,<si>
	push	ds
	mov	ds,ax
if SDEBUG
	call	DebugSwitchOut
endif
	pop	ds
dont_save_state:
	SetKernelDS	es
	mov	curTDB,di

	mov	ax, ds:[TDB_PDB]	; Set our idea of the PDB
	mov	Win_PDB, ax
     ;;;mov	ax,ds:[TDB_EMSPID]
     ;;;mov	EMSCurPID,ax
	cmp	f8087, 0
	je	short no_fldcw
	.8087
	fnclex
	fldcw	ds:[TDB_FCW]
no_fldcw:

	or	Kernel_flags,kf_restore_CtrlC OR kf_restore_disk
if SDEBUG
	call	DebugSwitchIn
endif

fast_switch:
	mov	cx,ds:[TDB_taskSS]	; Switch to new task stack.
	mov	ax,ds:[TDB_taskSP]
	mov	ss,cx
	mov	sp,ax
	mov	curTDB,di
	dec	InScheduler		; reset flag for INT 24

if PMODE32
	mov	al,Kernel_Flags[2]
	and	Kernel_Flags[2],NOT KF2_WIN386CRAZINESS

; Tell the display driver to speak its mind. added 20 feb 1990

	test	al,KF2_WIN386CRAZINESS
	jz	short @F
	xor	ax,ax
        push    es                      ; preserve es
	cCall	pDisplayCritSec,<ax>
        pop     es
@@:
endif

; Around saving state and restoring state go critical on memory
;  arena access because of EMS.

	mov	es,pGlobalHeap
	UnSetKernelDS	es
	dec	es:[gi_lrulock]

; pop the task's registers off the stack

reschedule_done:
	pop	dx
	pop	bx
	pop	es
	pop	cx
	pop	ax
	pop	di
	pop	si
	pop	ds
	pop	bp
	dec	bp
	public	dispatch
dispatch:
	ret

cEnd nogen
```
## Description

- **Inferred:** 262 lines of masm-win assembly. The body contains 9 call/jump instructions and references 13 registers.
- Calls: TaskSwitchProfileUpdate, ShrinkHeap, DiscardFreeBlocks, PokeAtSegments, DeleteTask, InsertTask, SaveState, DebugSwitchOut, DebugSwitchIn.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 29 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 29 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BL, BP, BX, CX, DI, DS, DX, ES, SI, SP, SS |
| Push / pop | 15 / 15 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 68 | import | confirmed |
| [WaitEvent](/functions/win31-core-kernel/waitevent-9c337b0f) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 141 | call | confirmed |
| [OldYield](/functions/win31-core-kernel/oldyield-7c695f92) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 358 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 68
endif

externNP Reschedule
externNP DeleteTask
externNP InsertTask
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 141
endif
	push	cs
	call	Reschedule
	mov	al,-1
	jmp	wait_test
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 358
endif
	push	cs
	call	Reschedule
	dec	ds:[TDB_nEvents]
	mov	ax,-1			; TRUE
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [TaskSwitchProfileUpdate](/functions/win31-core-kernel/taskswitchprofileupdate-c991f5ca) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 144 | call | confirmed |
| [ShrinkHeap](/functions/win31-core-kernel/shrinkheap-3f5f73a2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 183 | call | confirmed |
| [DiscardFreeBlocks](/functions/win31-core-kernel/discardfreeblocks-b535bd37) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 198 | call | confirmed |
| [PokeAtSegments](/functions/win31-core-kernel/pokeatsegments-7f8dddd1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 217 | call | confirmed |
| [DeleteTask](/functions/win31-core-kernel/deletetask-fcd8549c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 268 | call | confirmed |
| [InsertTask](/functions/win31-core-kernel/inserttask-ee9f7adb) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 269 | call | confirmed |
| [SaveState](/functions/win31-core-kernel/savestate-11572fb1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 312 | call | confirmed |
| [DebugSwitchOut](/functions/win31-core-kernel/debugswitchout-c49c7659) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 316 | call | confirmed |
| [DebugSwitchIn](/functions/win31-core-kernel/debugswitchin-9301aaff) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 336 | call | confirmed |

## Related functions

- [BootSchedule](/functions/win31-core-kernel/bootschedule-49766c6d) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [ExitSchedule](/functions/win31-core-kernel/exitschedule-59405298) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [dispatch](/functions/win31-core-kernel/dispatch-9c28b7d2) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [LockCurrentTask](/functions/win31-core-kernel/lockcurrenttask-9ae44aba) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [IsTaskLocked](/functions/win31-core-kernel/istasklocked-45849fb6) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [SaveState](/functions/win31-core-kernel/savestate-11572fb1) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [TaskSwitchProfileUpdate](/functions/win31-core-kernel/taskswitchprofileupdate-c991f5ca) — WIN31/CORE/KERNEL/SCHEDULE.ASM
- [PokeAtSegments](/functions/win31-core-kernel/pokeatsegments-7f8dddd1) — WIN31/CORE/KERNEL/SCHEDULE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
