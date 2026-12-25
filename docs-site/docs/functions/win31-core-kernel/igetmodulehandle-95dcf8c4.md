---
title: "IGetModuleHandle (KERNEL)"
description: "IGetModuleHandle is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 389) that retrieves a value. Signature, definition, callers and call sites…"
keywords:
  - "IGetModuleHandle"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/igetmodulehandle-95dcf8c4"
sidebar_label: "IGetModuleHandle"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGetModuleHandle is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 389) that retrieves a value. Signature, definition, callers and call sites\\u2026\",\"headline\":\"IGetModuleHandle (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGetModuleHandle, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetmodulehandle-95dcf8c4\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetmodulehandle-95dcf8c4\",\"name\":\"IGetModuleHandle\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGetModuleHandle\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGetModuleHandle

IGetModuleHandle is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 389) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDAUX.ASM#L389) |
| Lines | 389-449 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGetModuleHandle,<PUBLIC,FAR>,<di,si>
```
## Full definition

```nasm
cProc	IGetModuleHandle,<PUBLIC,FAR>,<di,si>
	parmD   pname
	localV  nameBuf,130
cBegin
	cCall	MapDStoDATA
	ReSetKernelDS
	cmp	pname.sel,0
	jz	gm1

	lea	di,namebuf
	xor	dx,dx			; Try as is first
	cCall	CopyName,<pname,di,dx>
	inc	di			; point past count
	push	ax
	cCall	FindExeInfo,<ss,di,ax>
	pop	bx
	or	ax,ax
	jnz	gmexit

	lea	di,namebuf
	mov	dx,-1			; Now force upper case
	cCall	CopyName,<pname,di,dx>
	inc	di			; point past count
	push	ax
	cCall	FindExeInfo,<ss,di,ax>
	pop	bx
	or	ax,ax
	jnz	gmexit

	smov	es,ss
	call	NResGetPureName
	cCall	FindExeFile,<ss,di>
;	 jmps	 gmexit

if 1
	or	ax,ax
	jnz	gmexit

; The problem here is that Excel 2.1 and below determine
;  if they are runtime by looking for MSDOS.  Well, if
;  ExeHeaders are above the line then it won't be found,
;  or if a different shell is used it won't be found either.
;  So we return 1 in this case.  If this selector is accessed
;  then a GP will be generated.

	mov	si,Offset msdos
	lea	di,namebuf[1]
	push	ds
	smov	ds,cs
	smov	es,ss
	mov	cx,5
	rep	cmpsb
	pop	ds
	jnz	gmexit
	inc	ax
	jmps	gmexit
endif
gm1:	cCall	GetExePtr,<OFF_pname>
gmexit:
	mov	dx,hExeHead		; return this as a freebie
cEnd
```
## Description

- **Inferred:** 61 lines of masm-win assembly. The body contains 7 call/jump instructions and references 10 registers.
- Calls: MapDStoDATA, CopyName, FindExeInfo, NResGetPureName, FindExeFile.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pname` | `DWORD` | **Inferred:** declared with `parmD   pname`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 6 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 6 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, CS, CX, DI, DS, DX, ES, SI, SS |
| Push / pop | 3 / 3 |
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
| [MapDStoDATA](/functions/win31-core-kernel/mapdstodata-6556c52a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 393 | call | confirmed |
| [CopyName](/functions/win31-core-kernel/copyname-5f8738c9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 400 | call | confirmed |
| [FindExeInfo](/functions/win31-core-kernel/findexeinfo-2d0b4584) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 403 | call | confirmed |
| [CopyName](/functions/win31-core-kernel/copyname-5f8738c9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 410 | call | confirmed |
| [FindExeInfo](/functions/win31-core-kernel/findexeinfo-2d0b4584) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 413 | call | confirmed |
| [NResGetPureName](/functions/win31-core-kernel/nresgetpurename-ff97ff6b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 419 | call | confirmed |
| [FindExeFile](/functions/win31-core-kernel/findexefile-5df34110) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 420 | call | confirmed |

## Related functions

- [GetSegPtr](/functions/win31-core-kernel/getsegptr-3c8de193) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetCodeInfo](/functions/win31-core-kernel/igetcodeinfo-90dde7fd) — WIN31/CORE/KERNEL/LDAUX.ASM
- [GetCodeHandle](/functions/win31-core-kernel/getcodehandle-fbddd3e5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [CallProcInstance](/functions/win31-core-kernel/callprocinstance-da458f5e) — WIN31/CORE/KERNEL/LDAUX.ASM
- [CopyName](/functions/win31-core-kernel/copyname-5f8738c9) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetProcAddress](/functions/win31-core-kernel/igetprocaddress-0786d14f) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleFileName](/functions/win31-core-kernel/igetmodulefilename-97df8357) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleUsage](/functions/win31-core-kernel/igetmoduleusage-d5bdcc99) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetInstanceData](/functions/win31-core-kernel/igetinstancedata-f771a8a5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IMakeProcInstance](/functions/win31-core-kernel/imakeprocinstance-9d35fdd7) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IFreeProcInstance](/functions/win31-core-kernel/ifreeprocinstance-96c1b28c) — WIN31/CORE/KERNEL/LDAUX.ASM
- [DefineHandleTable](/functions/win31-core-kernel/definehandletable-b25760e3) — WIN31/CORE/KERNEL/LDAUX.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
