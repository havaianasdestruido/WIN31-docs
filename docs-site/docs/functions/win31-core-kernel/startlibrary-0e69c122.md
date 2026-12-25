---
title: "StartLibrary (KERNEL)"
description: "StartLibrary is an assembly entry point in WIN31/CORE/KERNEL/TASK.ASM (line 869) that performs a specific step of the subsystem it belongs to."
keywords:
  - "StartLibrary"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/startlibrary-0e69c122"
sidebar_label: "StartLibrary"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"StartLibrary is an assembly entry point in WIN31/CORE/KERNEL/TASK.ASM (line 869) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"StartLibrary (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"StartLibrary, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/startlibrary-0e69c122\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/startlibrary-0e69c122\",\"name\":\"StartLibrary\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"StartLibrary\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# StartLibrary

StartLibrary is an assembly entry point in WIN31/CORE/KERNEL/TASK.ASM (line 869) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/TASK.ASM#L869) |
| Lines | 869-961 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	StartLibrary,<PUBLIC,NEAR>,<ds,si,di>
```
## Full definition

```nasm
cProc	StartLibrary,<PUBLIC,NEAR>,<ds,si,di>
	parmW   hExe
	parmD   lpParms
	parmD   startAddr
	localW	hStartSeg
cBegin
	cCall	MapDStoDATA
	ReSetKernelDS
	cmp	loadTDB,0
	je	notloading
	test	kernel_flags,KF_pUID	; All done booting?
	jz	notloading
	mov	es,loadTDB
	test	es:[TDB_Flags],TDBF_OS2APP
	jnz	notloading
	mov	ax,hExe
	mov	es,es:[TDB_LibInitSeg]
	mov	bx,es:[pStackTop]
	xchg	es:[bx-2],ax
	mov	es:[bx],ax
	add	es:[pStackTop],2
	mov	ax,hExe
	jmp	slxx

notloading:
	mov	si,hExe
	mov	es,si
	test	es:[ne_flags],NEPROT
	jnz	no_user_yet
	cmp	pSignalProc.sel,0
	jz	no_user_yet
	xor	ax,ax
	mov	bx,40h
	cCall	pSignalProc,<hExe,bx,ax,ax,ax>	; SignalProc(hModule,40h,wParam,lParam)
no_user_yet:
	cCall	GetInstance,<si>
	mov	di,ax
if ROM
	cCall	FarIsROMObject, <SEG_startAddr>
	or	ax, ax
	jz	not_rom_code_segment
	mov	hStartSeg, 0
	jmp	sl_got_handle
not_rom_code_segment:
endif
	cCall	IGlobalHandle,<SEG_startAddr>
	xchg	startAddr.sel,dx
	mov	hStartSeg,ax

if ROM
sl_got_handle:
endif

        ;** Send the SDM_LOADDLL notification
	mov	bx,startAddr.off
	mov	cx,startAddr.sel
	mov	ax,SDM_LOADDLL
        cCall   MyFarDebugCall

	cmp	SEG_startAddr, 0
	jnz	HaveStart
	mov	ax, di
	jmps	slxx
HaveStart:
	cCall	IGlobalHandle,<di>
	mov	ds,si
	UnSetKernelDS
	mov	cx,ds:[ne_heap]
	mov	ds,dx
	les	si,lpParms
	mov	ax,es
	or	ax,ax
	jz	dont_fault
	les	si,es:[si].lpcmdline
dont_fault:
	mov	ax,1			; An Arts & Letters lib init doesn't
	push	di
	cCall	SafeCall,<startAddr>	;  touch AX!!
	pop	di			; USER.EXE didn't save DI, maybe others
	or	ax,ax
	jz	slx
	mov	ax,di
slx:
	push	ax
if ROM
	cmp	hStartSeg, 0
	jz	@F
	cCall	GlobalLRUOldest,<hStartSeg>
@@:
endif
	pop	ax
slxx:
cEnd
```
## Description

- **Inferred:** 93 lines of masm-win assembly. The body contains 7 call/jump instructions and references 8 registers.
- Calls: MapDStoDATA, GetInstance, IsROMObject, IGlobalHandle, MyFarDebugCall, SafeCall.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hExe` | `WORD` | **Inferred:** declared with `parmW   hExe`, a stack argument. |
| `lpParms` | `DWORD` | **Inferred:** declared with `parmD   lpParms`, a stack argument. |
| `startAddr` | `DWORD` | **Inferred:** declared with `parmD   startAddr`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 13 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 13 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 136 | import | confirmed |
| [StartModule](/functions/win31-core-kernel/startmodule-19d4ae3a) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 434 | call | confirmed |
| [do_libinit](/functions/win31-core-kernel/do-libinit-f620b947) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 1244 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 136
externNP PreloadResources
externNP StartProcAddress
externNP StartLibrary
externNP GetStackPtr
externNP StartTask
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 434
	mov	es, hExe
	or	es:[ne_flags], NEWEPME	; Need to call my WEP on exit
	cCall	StartLibrary,<hExe,lpPBlock,pf>
	jmps	sm_ret
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 1244
;;;	jcxz	libinit_loop1
	xor	cx,cx
	cCall	StartLibrary,<es,cx,cx,dx,ax>
	or	ax,ax
	jnz	libinit_loop1
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MapDStoDATA](/functions/win31-core-kernel/mapdstodata-6556c52a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 875 | call | confirmed |
| [GetInstance](/functions/win31-core-kernel/getinstance-684d02c7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 904 | call | confirmed |
| [IsROMObject](/functions/win31-core-kernel/isromobject-4e0aea93) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 907 | call | confirmed |
| [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 914 | call | confirmed |
| [MyFarDebugCall](/functions/win31-core-kernel/myfardebugcall-a9d85aad) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 926 | call | confirmed |
| [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 933 | call | confirmed |
| [SafeCall](/functions/win31-core-kernel/safecall-436fbf5c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 946 | call | confirmed |

## Related functions

- [GetCurrentTask](/functions/win31-core-kernel/getcurrenttask-6aa705ed) — WIN31/CORE/KERNEL/TASK.ASM
- [InsertTask](/functions/win31-core-kernel/inserttask-ee9f7adb) — WIN31/CORE/KERNEL/TASK.ASM
- [DeleteTask](/functions/win31-core-kernel/deletetask-fcd8549c) — WIN31/CORE/KERNEL/TASK.ASM
- [FarCreateTask](/functions/win31-core-kernel/farcreatetask-91d417ee) — WIN31/CORE/KERNEL/TASK.ASM
- [CheckLAllocBreak](/functions/win31-core-kernel/checklallocbreak-fb3d6cd4) — WIN31/CORE/KERNEL/TASK.ASM
- [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) — WIN31/CORE/KERNEL/TASK.ASM
- [pass_environment](/functions/win31-core-kernel/pass-environment-6eaf7db4) — WIN31/CORE/KERNEL/TASK.ASM
- [StartTask](/functions/win31-core-kernel/starttask-c94b0c6e) — WIN31/CORE/KERNEL/TASK.ASM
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
