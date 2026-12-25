---
title: "OpenApplEnv (KERNEL)"
description: "OpenApplEnv is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 180) that opens a resource. Signature, definition, callers and call sites for…"
keywords:
  - "OpenApplEnv"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/openapplenv-368140ae"
sidebar_label: "OpenApplEnv"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"OpenApplEnv is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 180) that opens a resource. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"OpenApplEnv (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"OpenApplEnv, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/openapplenv-368140ae\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/openapplenv-368140ae\",\"name\":\"OpenApplEnv\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"OpenApplEnv\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# OpenApplEnv

OpenApplEnv is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 180) that opens a resource.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LD.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LD.ASM#L180) |
| Lines | 180-213 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	OpenApplEnv,<PUBLIC,NEAR>,<ds,si,di>
```
## Full definition

```nasm
cProc	OpenApplEnv,<PUBLIC,NEAR>,<ds,si,di>
	parmD   lpPBlock
	parmW	pExe
	parmW	fWOA
;	localW  myCodeDS
;	localW  myCurTDB
;	localW  myLoadTDB
cBegin
	ReSetKernelDS			; Assume DS:KRNLDS

	cCall	CreateTask,<lpPBlock,pExe,fWOA>
	or	ax,ax
	jz	oae_done

	test	kernel_flags,KF_pUID	; All done booting?
	jz	oae_done

	xor	ax,ax
	mov	bx,LOADSTACKSIZE
	mov	cx,(GA_ALLOC_LOW or GA_SHAREABLE) shl 8 or GA_ZEROINIT or GA_MOVEABLE
	cCall	GlobalAlloc,<cx,ax,bx>
	or	ax,ax
	jz	oae_done
	cCall	GlobalLock,<ax>
	mov	ax,dx
	push	es			; added 13 feb 1990
	mov	es,loadTDB
	mov	es:[TDB_LibInitSeg],ax
	mov	es:[TDB_LibInitOff],10h
	mov	es,dx
	mov	es:[pStackTop],12h
	pop	es
oae_done:
cEnd
```
## Description

- **Inferred:** 34 lines of masm-win assembly. The body contains 1 call/jump instructions and references 8 registers.
- Calls: CreateTask.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpPBlock` | `DWORD` | **Inferred:** declared with `parmD   lpPBlock`, a stack argument. |
| `pExe` | `WORD` | **Inferred:** declared with `parmW	pExe`, a stack argument. |
| `fWOA` | `WORD` | **Inferred:** declared with `parmW	fWOA`, a stack argument. |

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1381 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1989 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1381
	or	ax,ax
	jz	@F
	cCall	OpenApplEnv,<lpPBlock,pExe,fWOA>
	mov	es,pExe
	or	ax,ax			; AX is a selector, therefor > 32
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1989

pi_not_multiple_data:			; Prepare the application
	cCall	OpenApplEnv,<lpPBlock,si,fWOA>
	cCall	GetInstance,<si>	; Why do we call this?
	mov	di,ax
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 190 | call | confirmed |

## Related functions

- [CloseApplEnv](/functions/win31-core-kernel/closeapplenv-b5ad86eb) — WIN31/CORE/KERNEL/LD.ASM
- [StartModule](/functions/win31-core-kernel/startmodule-19d4ae3a) — WIN31/CORE/KERNEL/LD.ASM
- [GetProcAddressRes](/functions/win31-core-kernel/getprocaddressres-902c1e84) — WIN31/CORE/KERNEL/LD.ASM
- [CallWEP](/functions/win31-core-kernel/callwep-cb0e0326) — WIN31/CORE/KERNEL/LD.ASM
- [ILoadLibrary](/functions/win31-core-kernel/iloadlibrary-ba5c7cf3) — WIN31/CORE/KERNEL/LD.ASM
- [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) — WIN31/CORE/KERNEL/LD.ASM
- [LMAlreadyLoaded](/functions/win31-core-kernel/lmalreadyloaded-8bc84375) — WIN31/CORE/KERNEL/LD.ASM
- [LMLoadExeFile](/functions/win31-core-kernel/lmloadexefile-61804ac1) — WIN31/CORE/KERNEL/LD.ASM
- [LMCheckHeader](/functions/win31-core-kernel/lmcheckheader-bdbec462) — WIN31/CORE/KERNEL/LD.ASM
- [LMRamNMods](/functions/win31-core-kernel/lmramnmods-79203354) — WIN31/CORE/KERNEL/LD.ASM
- [LMImports](/functions/win31-core-kernel/lmimports-71181a3a) — WIN31/CORE/KERNEL/LD.ASM
- [LMSegs](/functions/win31-core-kernel/lmsegs-8bd48990) — WIN31/CORE/KERNEL/LD.ASM
- [LMLetsGo](/functions/win31-core-kernel/lmletsgo-954125cb) — WIN31/CORE/KERNEL/LD.ASM
- [LMPrevInstance](/functions/win31-core-kernel/lmprevinstance-626279d7) — WIN31/CORE/KERNEL/LD.ASM
- [LMCleanUp](/functions/win31-core-kernel/lmcleanup-f3fd564e) — WIN31/CORE/KERNEL/LD.ASM
- [My_lclose](/functions/win31-core-kernel/my-lclose-6d753f5b) — WIN31/CORE/KERNEL/LD.ASM

There are 16 more functions in [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
