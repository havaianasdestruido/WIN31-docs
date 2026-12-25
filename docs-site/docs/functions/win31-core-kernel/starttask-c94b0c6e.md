---
title: "StartTask (KERNEL)"
description: "StartTask is an assembly entry point in WIN31/CORE/KERNEL/TASK.ASM (line 1007) that performs a specific step of the subsystem it belongs to."
keywords:
  - "StartTask"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/starttask-c94b0c6e"
sidebar_label: "StartTask"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"StartTask is an assembly entry point in WIN31/CORE/KERNEL/TASK.ASM (line 1007) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"StartTask (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"StartTask, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/starttask-c94b0c6e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/starttask-c94b0c6e\",\"name\":\"StartTask\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"StartTask\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# StartTask

StartTask is an assembly entry point in WIN31/CORE/KERNEL/TASK.ASM (line 1007) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/TASK.ASM#L1007) |
| Lines | 1007-1151 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	StartTask,<PUBLIC,NEAR>,<si,di>
```
## Full definition

```nasm
cProc	StartTask,<PUBLIC,NEAR>,<si,di>
	parmW   hPrev
	parmW   hExe
	parmD   stackAddr
	parmD   startAddr
cBegin
	cCall	MapDStoDATA
	ReSetKernelDS
	xor	di,di
	cmp	loadTDB,di
	jnz	st1
	jmp	stx

stfail0:
	xor	ax,ax
	pop	ds
	jmp	stfail

st1:	push	ds
	cmp	stackAddr.sel,di
	jz	stfail0

	cmp	startAddr.sel,di
	jz	stfail0

	mov	ds,loadTDB
	UnSetKernelDS
	cmp	ds:[TDB_sig],TDB_SIGNATURE
	jnz	stfail0

; Get new task stack

	cCall	IGlobalHandle,<SEG_stackAddr>
	mov	ds:[TDB_taskSS],dx
	mov	ax,stackAddr.off
	sub	ax,(SIZE TASK_REGS)
	mov	ds:[TDB_taskSP],ax

; get my instance

        cCall   GetInstance,<hExe>
        mov     di,ax
	mov	ds:[TDB_Module],ax

; find my real code segment

	cCall	IGlobalHandle,<SEG_startAddr>
        or      dx,dx
	jz	stfail0
	mov	startAddr.sel,dx

; find my real data segment

        cCall   IGlobalHandle,<di>      ; DI = handle of DGROUP
	mov	si,dx			; SI = address of DGROUP

if KDEBUG

; Set up the allocBreak globals if needed

        cCall   SetupAllocBreak,<ds>

endif   ;KDEBUG

; copy junk from hExe -> TDB

	mov	es,hExe
	mov	cx,es:[ne_expver]
	mov	ds:[TDB_ExpWinVer],cx
	mov	cx,es:[ne_stack]	; CX = STACKSIZE
	mov	dx,es:[ne_heap] 	; DX = HEAPSIZE



; set up the task registers

	test	es:[ne_flags],NEPROT
	jnz	st_OS2_binary

	les	bx,dword ptr ds:[TDB_TaskSP]
	mov	es:[bx].TASK_AX,0	; Task AX = NULL
	mov	ax,ds:[TDB_PDB]
	mov	es:[bx].TASK_ES,ax	; Task ES = PDB
	mov	es:[bx].TASK_DI,di	; Task DI = hInstance or hExe
	mov	es:[bx].TASK_DS,si	; Task DS = data segment
	mov	ax,hPrev
	mov	es:[bx].TASK_SI,ax	; Task SI = previous instance
	mov	es:[bx].TASK_BX,cx	; Task BX = STACKSIZE
	mov	es:[bx].TASK_CX,dx	; Task CX = HEAPSIZE
	mov	es:[bx].TASK_BP,1	; Task BP = 1 (far frame)
	jmps	st_regs_set

st_OS2_binary:
	push	di
	mov	es,ds:[TDB_PDB]
	mov	di,es:[PDB_environ]
	les	bx,dword ptr ds:[TDB_TaskSP]
	mov	es:[bx].TASK_AX,di	; Task AX = environment
	mov	es:[bx].TASK_DX,cx	; Task DX = STACKSIZE
	lsl	cx,si
	inc	cx
	mov	es:[bx].TASK_CX,cx	; Task CX = Length of data segment
	mov	ax,ds:[TDB_pModule]
	mov	es:[bx].TASK_DI,ax	; Task DI = hExe
	mov	es:[bx].TASK_SI,dx	; Task SI = HEAPSIZE
	mov	es:[bx].TASK_DS,si	; Task DS = data segment
	mov	es:[bx].TASK_ES,0	; Task ES = 0
	mov	es:[bx].TASK_BP,1	; Task BP = 1 (far frame)
	xor	ax,ax
	xchg	ax,ds:[TDB_Validity]
	mov	es:[bx].TASK_BX,ax	; Task BX = offset in env of comline
	pop	di

st_regs_set:

        pop     ds
	push	ds
	ReSetKernelDS

        test    Kernel_Flags[2],KF2_PTRACE ;TOOLHELP.DLL and/or WINDEBUG.DLL?
        jz      st_NoPTrace

	mov	ax,startAddr.sel
	mov	ptrace_app_entry.sel,ax
	mov	ax,startAddr.off
	mov	ptrace_app_entry.off,ax

	mov	ax,SEG CVW_HACK
	mov	ds,ax
	UnSetKernelDS
	mov	ax,codeOffset CVW_Hack
	jmps	st_PTraceHere

st_NoPTrace:
	lds	ax,startAddr		; Task CS:IP = start address
	UnSetKernelDS
st_PTraceHere:
	mov	es:[bx].TASK_CS,ds
	mov	es:[bx].TASK_IP,ax
        pop     ds
	ReSetKernelDS

stx:	mov	ax,di
stfail:
cEnd
```
## Description

- **Inferred:** 145 lines of masm-win assembly. The body contains 6 call/jump instructions and references 10 registers.
- Calls: MapDStoDATA, IGlobalHandle, GetInstance, SetupAllocBreak.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hPrev` | `WORD` | **Inferred:** declared with `parmW   hPrev`, a stack argument. |
| `hExe` | `WORD` | **Inferred:** declared with `parmW   hExe`, a stack argument. |
| `stackAddr` | `DWORD` | **Inferred:** declared with `parmD   stackAddr`, a stack argument. |
| `startAddr` | `DWORD` | **Inferred:** declared with `parmD   startAddr`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 11 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 11 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BP, BX, CS, CX, DI, DS, DX, ES, SI |
| Push / pop | 2 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 138 | import | confirmed |
| [StartModule](/functions/win31-core-kernel/startmodule-19d4ae3a) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 428 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 138
externNP StartLibrary
externNP GetStackPtr
externNP StartTask

IFNDEF NO_APPLOADER
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 428
	jz	nothing_to_start
	cCall	GetStackPtr,<es>
	cCall	StartTask,<hPrev,hExe,dx,ax,pf>
	jmps	sm_ret
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MapDStoDATA](/functions/win31-core-kernel/mapdstodata-6556c52a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1013 | call | confirmed |
| [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1039 | call | confirmed |
| [GetInstance](/functions/win31-core-kernel/getinstance-684d02c7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1047 | call | confirmed |
| [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1053 | call | confirmed |
| [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1060 | call | confirmed |
| [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-3093cab8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1067 | call | confirmed |

## Related functions

- [GetCurrentTask](/functions/win31-core-kernel/getcurrenttask-6aa705ed) — WIN31/CORE/KERNEL/TASK.ASM
- [InsertTask](/functions/win31-core-kernel/inserttask-ee9f7adb) — WIN31/CORE/KERNEL/TASK.ASM
- [DeleteTask](/functions/win31-core-kernel/deletetask-fcd8549c) — WIN31/CORE/KERNEL/TASK.ASM
- [FarCreateTask](/functions/win31-core-kernel/farcreatetask-91d417ee) — WIN31/CORE/KERNEL/TASK.ASM
- [CheckLAllocBreak](/functions/win31-core-kernel/checklallocbreak-fb3d6cd4) — WIN31/CORE/KERNEL/TASK.ASM
- [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) — WIN31/CORE/KERNEL/TASK.ASM
- [pass_environment](/functions/win31-core-kernel/pass-environment-6eaf7db4) — WIN31/CORE/KERNEL/TASK.ASM
- [StartLibrary](/functions/win31-core-kernel/startlibrary-0e69c122) — WIN31/CORE/KERNEL/TASK.ASM
- [do_libinit](/functions/win31-core-kernel/do-libinit-f620b947) — WIN31/CORE/KERNEL/TASK.ASM
- [InitTask](/functions/win31-core-kernel/inittask-06360e7d) — WIN31/CORE/KERNEL/TASK.ASM
- [InitLib](/functions/win31-core-kernel/initlib-00dd1efe) — WIN31/CORE/KERNEL/TASK.ASM
- [SetupAllocBreak](/functions/win31-core-kernel/setupallocbreak-3093cab8) — WIN31/CORE/KERNEL/TASK.ASM
- [LookupEnvString](/functions/win31-core-kernel/lookupenvstring-d22a3b56) — WIN31/CORE/KERNEL/TASK.ASM
- [ParseHex](/functions/win31-core-kernel/parsehex-278fbcb7) — WIN31/CORE/KERNEL/TASK.ASM
- [GetTaskModNamePtr](/functions/win31-core-kernel/gettaskmodnameptr-282c08a0) — WIN31/CORE/KERNEL/TASK.ASM
- [GetDOSEnvironment](/functions/win31-core-kernel/getdosenvironment-540907a5) — WIN31/CORE/KERNEL/TASK.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
