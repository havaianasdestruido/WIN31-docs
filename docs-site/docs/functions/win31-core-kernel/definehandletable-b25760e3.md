---
title: "DefineHandleTable (KERNEL)"
description: "DefineHandleTable is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 814) that performs a specific step of the subsystem it belongs to."
keywords:
  - "DefineHandleTable"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/definehandletable-b25760e3"
sidebar_label: "DefineHandleTable"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DefineHandleTable is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 814) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"DefineHandleTable (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DefineHandleTable, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/definehandletable-b25760e3\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/definehandletable-b25760e3\",\"name\":\"DefineHandleTable\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DefineHandleTable\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DefineHandleTable

DefineHandleTable is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 814) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDAUX.ASM#L814) |
| Lines | 814-850 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   DefineHandleTable,<PUBLIC,FAR>,<di>
```
## Full definition

```nasm
cProc   DefineHandleTable,<PUBLIC,FAR>,<di>
	parmW	tblOffset
cBegin
	cCall	FarMyLock,<ds>
	or	ax,ax
	jz	dhtx
	mov	di,tblOffset
	call	MISCMapDStoDATA
	ReSetKernelDS
	push	ds
	mov	ds,curTDB
	UnSetKernelDS
	or	di,di			; resetting PHT?
	jnz	@F
	mov	dx,di
@@:	mov	word ptr ds:[TDB_PHT][2],dx
	mov	word ptr ds:[TDB_PHT][0],di
	pop	ds
	ReSetKernelDS
	or	di,di			; Is the app removing the PHT?
	jnz	@F			;  setting new
	dec	PHTcount		;  resetting
	jmps	dhtx

@@:	inc	PHTcount		; bump the count of tasks with PHT's
	assumes	ds, nothing
	mov	es,ax
	mov	cx,es:[di]		; Get word count
	add	di,2			; Point to first word

	xor	ax,ax
	inc	cx			; new handle table format (skip cwClear)
	cld
	rep	stosw			; Zero words in private handle table
	inc	ax
dhtx:
cEnd
```
## Description

- **Inferred:** 37 lines of masm-win assembly. The body contains 2 call/jump instructions and references 6 registers.
- Calls: MyLock, MISCMapDStoDATA.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `tblOffset` | `WORD` | **Inferred:** declared with `parmW	tblOffset`, a stack argument. |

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
| Registers referenced | AX, CX, DI, DS, DX, ES |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 817 | call | confirmed |
| [MISCMapDStoDATA](/functions/win31-core-kernel/miscmapdstodata-97a72373) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 821 | call | confirmed |

## Related functions

- [GetSegPtr](/functions/win31-core-kernel/getsegptr-3c8de193) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetCodeInfo](/functions/win31-core-kernel/igetcodeinfo-90dde7fd) — WIN31/CORE/KERNEL/LDAUX.ASM
- [GetCodeHandle](/functions/win31-core-kernel/getcodehandle-fbddd3e5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [CallProcInstance](/functions/win31-core-kernel/callprocinstance-da458f5e) — WIN31/CORE/KERNEL/LDAUX.ASM
- [CopyName](/functions/win31-core-kernel/copyname-5f8738c9) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetProcAddress](/functions/win31-core-kernel/igetprocaddress-0786d14f) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleFileName](/functions/win31-core-kernel/igetmodulefilename-97df8357) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleUsage](/functions/win31-core-kernel/igetmoduleusage-d5bdcc99) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetInstanceData](/functions/win31-core-kernel/igetinstancedata-f771a8a5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IMakeProcInstance](/functions/win31-core-kernel/imakeprocinstance-9d35fdd7) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IFreeProcInstance](/functions/win31-core-kernel/ifreeprocinstance-96c1b28c) — WIN31/CORE/KERNEL/LDAUX.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
