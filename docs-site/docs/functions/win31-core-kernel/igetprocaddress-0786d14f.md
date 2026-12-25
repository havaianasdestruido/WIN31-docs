---
title: "IGetProcAddress (KERNEL)"
description: "IGetProcAddress is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 300) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "IGetProcAddress"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/igetprocaddress-0786d14f"
sidebar_label: "IGetProcAddress"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGetProcAddress is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 300) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"IGetProcAddress (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGetProcAddress, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetprocaddress-0786d14f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetprocaddress-0786d14f\",\"name\":\"IGetProcAddress\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGetProcAddress\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGetProcAddress

IGetProcAddress is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 300) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDAUX.ASM#L300) |
| Lines | 300-350 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGetProcAddress,<PUBLIC,FAR>,<ds,si>
```
## Full definition

```nasm
cProc	IGetProcAddress,<PUBLIC,FAR>,<ds,si>
	parmW   hinstance
	parmD   pname
	localV  namebuf,130
cBegin
	mov	cx,hinstance
	jcxz	use_current_module
	cCall	GetExePtr,<cx>
	xor	dx,dx
	jcxz	gpdone1
	mov	si,ax
	mov	es,ax
	test	es:[ne_flags],NENOTP
	jnz	have_module_address
	xor	bx,bx
if KDEBUG
	fkerror 00FFh,<Can not GetProcAddress a task.>,es,bx
endif
	xor	ax,ax
	xor	dx,dx
gpdone1:
	jmps	gpdone
use_current_module:
	cCall	MapDStoDATA
	ReSetKernelDS
	mov	es,curTDB
	UnSetKernelDS
	mov	si,es:[TDB_pModule]
have_module_address:
	cmp	seg_pname,0
	jne	gp0
	mov	ax,off_pname
	jmps	gpaddr
gp0:
	lea	bx,namebuf
	xor	dx,dx
	cCall	CopyName,<pname,bx,dx>
	lea	bx,namebuf
	mov	dx,-1
	cCall	FarFindOrdinal,<si,ssbx,dx>

	cwd				; set DX to 0 if no ordinal
	or	ax,ax
	jz	gpdone			; if no ordinal, leave with 0:0

gpaddr:
	cCall	FarEntProcAddress,<si,ax>
gpdone:
	mov	cx,ax
	or	cx,dx
cEnd
```
## Description

- **Inferred:** 51 lines of masm-win assembly. The body contains 5 call/jump instructions and references 7 registers.
- Calls: GetExePtr, MapDStoDATA, CopyName, FindOrdinal, EntProcAddress.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hinstance` | `WORD` | **Inferred:** declared with `parmW   hinstance`, a stack argument. |
| `pname` | `DWORD` | **Inferred:** declared with `parmD   pname`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 7 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 7 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, CX, DS, DX, ES, SI |
| Push / pop | 0 / 0 |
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
| [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 307 | call | confirmed |
| [MapDStoDATA](/functions/win31-core-kernel/mapdstodata-6556c52a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 323 | call | confirmed |
| [CopyName](/functions/win31-core-kernel/copyname-5f8738c9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 336 | call | confirmed |
| [FindOrdinal](/functions/win31-core-kernel/findordinal-0910faa2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 339 | call | confirmed |
| [EntProcAddress](/functions/win31-core-kernel/entprocaddress-20a4056c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 346 | call | confirmed |

## Related functions

- [GetSegPtr](/functions/win31-core-kernel/getsegptr-3c8de193) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetCodeInfo](/functions/win31-core-kernel/igetcodeinfo-90dde7fd) — WIN31/CORE/KERNEL/LDAUX.ASM
- [GetCodeHandle](/functions/win31-core-kernel/getcodehandle-fbddd3e5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [CallProcInstance](/functions/win31-core-kernel/callprocinstance-da458f5e) — WIN31/CORE/KERNEL/LDAUX.ASM
- [CopyName](/functions/win31-core-kernel/copyname-5f8738c9) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleFileName](/functions/win31-core-kernel/igetmodulefilename-97df8357) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleUsage](/functions/win31-core-kernel/igetmoduleusage-d5bdcc99) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetInstanceData](/functions/win31-core-kernel/igetinstancedata-f771a8a5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IMakeProcInstance](/functions/win31-core-kernel/imakeprocinstance-9d35fdd7) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IFreeProcInstance](/functions/win31-core-kernel/ifreeprocinstance-96c1b28c) — WIN31/CORE/KERNEL/LDAUX.ASM
- [DefineHandleTable](/functions/win31-core-kernel/definehandletable-b25760e3) — WIN31/CORE/KERNEL/LDAUX.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
