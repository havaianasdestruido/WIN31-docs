---
title: "CloseApplEnv (KERNEL)"
description: "CloseApplEnv is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 249) that closes a resource. Signature, definition, callers and call sites for…"
keywords:
  - "CloseApplEnv"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/closeapplenv-b5ad86eb"
sidebar_label: "CloseApplEnv"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CloseApplEnv is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 249) that closes a resource. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"CloseApplEnv (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CloseApplEnv, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/closeapplenv-b5ad86eb\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/closeapplenv-b5ad86eb\",\"name\":\"CloseApplEnv\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CloseApplEnv\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CloseApplEnv

CloseApplEnv is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 249) that closes a resource.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LD.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LD.ASM#L249) |
| Lines | 249-346 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	CloseApplEnv,<PUBLIC,NEAR>,<ds,si,di>
```
## Full definition

```nasm
cProc	CloseApplEnv,<PUBLIC,NEAR>,<ds,si,di>
	parmW   hResult
	parmW   hExe
	localW  myCurTDB
	localW	cae_temp
	localW  myLoadTDB
cBegin

	ReSetKernelDS

; Copy DS variables to stack, since we may need DS
	mov	cx,curTDB
	mov	myCurTDB,cx
	mov	cx,loadTDB
	mov	myLoadTDB,cx
	mov	cae_temp, si

	mov	ax, myLoadTDB
	or	ax, ax			; Not set if LMCheckHeap failed
	jz	cae_done
	mov	ds, ax
	mov	ax, ds:[TDB_LibInitSeg]
	or	ax, ax
	jz	cae_free_stack1
	mov	ds, ax
	cmp	ds:[pStackTop], 12h
	jne	cae_free_stack1
	mov	ds,myLoadTDB
	push	ax
	cCall	GlobalUnlock,<ax>
	call	GlobalFree			; parameter pushed above
cae_free_stack1:
	mov	ds,myLoadTDB
	mov	ds:[TDB_LibInitSeg],ax
	mov	ds:[TDB_LibInitOff],10h

; Copy correct return address

cae_done:
	SetKernelDSNRES
	xor	dx,dx
	xchg	loadTDB,dx		; Done loading this guy

	mov	ax,hResult		; if hResult < 32, it's not a real
	cmp	ax,LME_MAXERR		;  handle, and in fact is the invalid
	jb	cae_cleanup		;  format return code. (11).

	mov	es,dx

; Start this guy up!  TDB_nEvents must be set here, and not before
; because message boxes may be put up if we can't find libraries,
; which would have caused this app to prematurely start.

	push	es
	mov	es:[TDB_nEvents],1
	inc	num_tasks		; Do this here or get it wrong.

	test	es:[TDB_flags],TDBF_OS2APP
	jz	@F
	cmp	dressed_for_success.sel,0
	jz	@F
	call	dressed_for_success

@@:	test	kernel_flags,KF_pUID	; All done booting?
	jz	@F			; If booting then don't yield.
	cCall	Yield

@@:
	assumes ds,nothing
	pop	dx			; return TDB
	jmps	cae_exit

; Failure case - undo the damage
cae_cleanup:
	or	dx,dx			; Did we even get a TDB?
	jz	cae_exit		; No.
	mov	ds,dx
	assumes ds,nothing
	mov	ds:[TDB_sig],ax		; mark TDB as invalid
	cCall	FarDeleteTask,<ds>
	mov	es,ds:[TDB_PDB]
	mov	dx,PDB_Chain
	mov	bx,dataOffset HeadPDB	; Kernel PDB
	cCall	FarUnlinkObject
	cCall	FreeTDB

cae_exit:
	xor	ax,ax
	mov	es,ax			; to avoid GP faults in pmode
if PMODE32
.386
	mov	fs, ax
	mov	gs, ax
.286
endif
	mov	ax,hResult
	mov	bx, cae_temp
cEnd
```
## Description

- **Inferred:** 98 lines of masm-win assembly. The body contains 4 call/jump instructions and references 8 registers.
- Calls: Yield, DeleteTask, UnlinkObject, FreeTDB.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hResult` | `WORD` | **Inferred:** declared with `parmW   hResult`, a stack argument. |
| `hExe` | `WORD` | **Inferred:** declared with `parmW   hExe`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 9 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 9 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 2 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 936 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1892 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2012 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2100 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 936
	mov	si, fLMdepth
	mov	fLMdepth, 0
	cCall   CloseApplEnv,<abortresult,es>
	mov	fLMdepth, bx
lm_ab:	mov	ax, abortresult
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1892

	pop	si
	cCall	CloseApplEnv,<hResult,pExe>
	push	bx
	mov	hResult,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2012
@@:	mov	si, fLMdepth
	mov	fLMdepth, 0
	cCall	CloseApplEnv,<ax,pExe>
	mov	fLMdepth, bx
	mov	hTDB,dx
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2100
	mov	si, fLMdepth
	mov	fLMdepth, 0
	cCall	CloseApplEnv,<ax,es>
	mov	fLMdepth, bx
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [Yield](/functions/win31-core-kernel/yield-6b1b498a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 314 | call | confirmed |
| [DeleteTask](/functions/win31-core-kernel/deletetask-fcd8549c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 328 | call | confirmed |
| [UnlinkObject](/functions/win31-core-kernel/unlinkobject-fd86f3a0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 332 | call | confirmed |
| [FreeTDB](/functions/win31-core-kernel/freetdb-f274f9a2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 333 | call | confirmed |

## Related functions

- [OpenApplEnv](/functions/win31-core-kernel/openapplenv-368140ae) — WIN31/CORE/KERNEL/LD.ASM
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
