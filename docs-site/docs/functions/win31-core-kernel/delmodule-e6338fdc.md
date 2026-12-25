---
title: "DelModule (KERNEL)"
description: "DelModule is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 334) that performs a specific step of the subsystem it belongs to."
keywords:
  - "DelModule"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/delmodule-e6338fdc"
sidebar_label: "DelModule"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DelModule is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 334) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"DelModule (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DelModule, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/delmodule-e6338fdc\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/delmodule-e6338fdc\",\"name\":\"DelModule\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DelModule\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DelModule

DelModule is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 334) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/MODULE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MODULE.ASM#L334) |
| Lines | 334-399 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	DelModule,<PUBLIC,NEAR>,<ds,di>
```
## Full definition

```nasm
cProc	DelModule,<PUBLIC,NEAR>,<ds,di>
	parmW	pExe
cBegin
	SetKernelDSNRes

if SDEBUG
	mov	es, pExe
	call	FarDebugDelModule	; is ES preserved?
endif

	cCall	CallWEP,<pExe,0>

	mov	es, pExe
	test	es:[ne_flags],NENOTP
	jz	dm_not_a_lib


; call user to clean up any stuff
	test	es:[ne_flags],NEPROT	; OS/2 app?  is this necessary???
	jnz	no_user_yet
	cmp	pSignalProc.sel,0
	jz	no_user_yet
	xor	ax,ax
	mov	bx,80h
	mov	es:[ne_usage],1
	push	es
	cCall	pSignalProc,<pExe,bx,ax,ax,ax>
	pop	es
	mov	es:[ne_usage],0
no_user_yet:

dm_not_a_lib:
					; Following code moved here
					; from FreeModule  1/18/89
	mov	es,pExe
	mov	bx,es:[ne_pautodata]
	or	bx,bx
	jz	fm00
	cCall	FarMyFree,<es:[bx].ns_handle>	; Free DS separately to free thunks
fm00:
IFNDEF NO_APPLOADER
	mov	es,pExe
	test	es:[ne_flags],NEAPPLOADER
	jz	normal_unload
;*	* special unload for AppLoader
	cCall	ExitAppl,<es>
normal_unload:
ENDIF ;!NO_APPLOADER			; END code from FreeModule

	cCall	FlushCachedFileHandle,<pExe>	; Flush out of file handle cache
	cCall	Far_genter		; so we don't interfere with lrusweep
	SetKernelDSNRes
	mov	es,pExe
	mov	dx,ne_pnextexe
	mov	bx,dataOffset hExeHead
	call	FarUnlinkObject
	mov	es,pGlobalHeap
	xor	di,di
	dec	es:[di].gi_lrulock

	mov	es,pExe 		; Make sure no one mistakes this for
	mov	es:[di].ne_magic,di	; an exe header anymore.
	cCall	GlobalFreeAll,<pExe>
	Call	far ptr CalcMaxNRSeg
	xor	ax,ax
cEnd
```
## Description

- **Inferred:** 66 lines of masm-win assembly. The body contains 7 call/jump instructions and references 6 registers.
- Calls: CallWEP, MyFree, ExitAppl, FlushCachedFileHandle, UnlinkObject, GlobalFreeAll, CalcMaxNRSeg.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pExe` | `WORD` | **Inferred:** declared with `parmW	pExe`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 5 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 5 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, DI, DS, DX, ES |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 129 | import | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 921 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 938 | import | confirmed |
| [DecExeUsage](/functions/win31-core-kernel/decexeusage-fce24f3f) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 1224 | call | confirmed |
| [IFreeModule](/functions/win31-core-kernel/ifreemodule-823dd64b) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 449 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 129
externNP FindExeInfo
externNP AddModule
externNP DelModule
externNP GetInstance
externNP IncExeUsage
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 921
	mov	es,pExe
	push	es:[ne_flags]
	cCall	DelModule,<es>
	mov	pExe, 0
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 938
assumes ES,NOTHING

externNP DelModule
externNP MapDStoDATA
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 1224
	pop	cx				; Get next module to delete
	jcxz    all_deleted
	cCall   DelModule,<cx>			; Delete him
	jmps    de_done1
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 449
	cCall	DecExeUsage,<si>	; Decrement usage count
	jnz	fmfree			; If non-zero, then just free inst.
	cCall	DelModule,<si>		; If zero, free entire module
fmexit1:
	jmps	fmexit
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [CallWEP](/functions/win31-core-kernel/callwep-cb0e0326) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 344 | call | confirmed |
| [MyFree](/functions/win31-core-kernel/myfree-59c0f13d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 372 | call | confirmed |
| [ExitAppl](/functions/win31-core-kernel/exitappl-69a6517e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 379 | call | confirmed |
| [FlushCachedFileHandle](/functions/win31-core-kernel/flushcachedfilehandle-29b20da6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 383 | call | confirmed |
| [UnlinkObject](/functions/win31-core-kernel/unlinkobject-fd86f3a0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 389 | call | confirmed |
| [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 396 | call | confirmed |
| [CalcMaxNRSeg](/functions/win31-core-kernel/calcmaxnrseg-efc596db) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 397 | call | confirmed |

## Related functions

- [UnlinkObject](/functions/win31-core-kernel/unlinkobject-fd86f3a0) — WIN31/CORE/KERNEL/MODULE.ASM
- [KillLibraries](/functions/win31-core-kernel/killlibraries-59542205) — WIN31/CORE/KERNEL/MODULE.ASM
- [AddModule](/functions/win31-core-kernel/addmodule-5499de97) — WIN31/CORE/KERNEL/MODULE.ASM
- [IFreeModule](/functions/win31-core-kernel/ifreemodule-823dd64b) — WIN31/CORE/KERNEL/MODULE.ASM
- [CalcMaxNRSeg](/functions/win31-core-kernel/calcmaxnrseg-efc596db) — WIN31/CORE/KERNEL/MODULE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
