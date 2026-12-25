---
title: "DefaultResourceHandler (KERNEL)"
description: "DefaultResourceHandler is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 699) that performs a specific step of the subsystem it belongs to."
keywords:
  - "DefaultResourceHandler"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/defaultresourcehandler-ef8ad38d"
sidebar_label: "DefaultResourceHandler"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DefaultResourceHandler is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 699) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"DefaultResourceHandler (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DefaultResourceHandler, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/defaultresourcehandler-ef8ad38d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/defaultresourcehandler-ef8ad38d\",\"name\":\"DefaultResourceHandler\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DefaultResourceHandler\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DefaultResourceHandler

DefaultResourceHandler is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 699) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/RESAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RESAUX.ASM#L699) |
| Lines | 699-742 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	DefaultResourceHandler,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	DefaultResourceHandler,<PUBLIC,FAR>,<si,di>
	parmW   hRes
	parmW   hResFile
	parmW   hResInfo
	localW	SavePDB
cBegin
	cCall	GetExePtr,<hResFile>
	or	ax,ax
	jz	drhx
	mov	si,ax
	mov	cx,hRes 	; if hRes == NULL, we need to allocate.
	jcxz	@F
	cCall	GlobalHandle,<cx>
	or	dx,dx		; Nothing to do for allocated resources
	jnz	drhx
@@:
if ROM
	mov	es,si
	mov	bx, hResInfo
	test	es:[bx].rn_flags, RNINROM or RNCOMPR
	jz	drh_file
	cCall	DefROMResHandler,<si,hResInfo>
	jmps	drhx
drh_file:
endif
	SetKernelDS
	mov	ax, Win_PDB	; Save current PDB
	mov	SavePDB, ax
	mov	ax, 1
	cCall	InternalAccessResource,<si,hResInfo,ax>
	mov	di,ax
	inc	ax
	jz	drhx
	cCall	ResAlloc,<si,hResInfo,di,di>
	push	ax
;;;	cCall	_lclose,<di>
	push	bx
	cCall	CloseCachedFileHandle,<di>
	mov	bx, SavePDB
	mov	Win_PDB, bx	; Restore PDB
	pop	bx
	pop	ax
drhx:
cEnd
```
## Description

- **Inferred:** 44 lines of masm-win assembly. The body contains 5 call/jump instructions and references 7 registers.
- Calls: GetExePtr, DefROMResHandler, InternalAccessResource, ResAlloc, CloseCachedFileHandle.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hRes` | `WORD` | **Inferred:** declared with `parmW   hRes`, a stack argument. |
| `hResFile` | `WORD` | **Inferred:** declared with `parmW   hResFile`, a stack argument. |
| `hResInfo` | `WORD` | **Inferred:** declared with `parmW   hResInfo`, a stack argument. |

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
| Registers referenced | AX, BX, CX, DI, DX, ES, SI |
| Push / pop | 2 / 2 |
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
| [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 705 | call | confirmed |
| [DefROMResHandler](/functions/win31-core-kernel/defromreshandler-afd202d4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 720 | call | confirmed |
| [InternalAccessResource](/functions/win31-core-kernel/internalaccessresource-572f933e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 728 | call | confirmed |
| [ResAlloc](/functions/win31-core-kernel/resalloc-32fda479) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 732 | call | confirmed |
| [CloseCachedFileHandle](/functions/win31-core-kernel/closecachedfilehandle-d089e38b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 736 | call | confirmed |

## Related functions

- [DirectResAlloc](/functions/win31-core-kernel/directresalloc-a9a37bb2) — WIN31/CORE/KERNEL/RESAUX.ASM
- [MyResAlloc](/functions/win31-core-kernel/myresalloc-d4060a7b) — WIN31/CORE/KERNEL/RESAUX.ASM
- [IAllocResource](/functions/win31-core-kernel/iallocresource-4b24283b) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ResAlloc](/functions/win31-core-kernel/resalloc-32fda479) — WIN31/CORE/KERNEL/RESAUX.ASM
- [CopyResource](/functions/win31-core-kernel/copyresource-0aad4717) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ReadResource](/functions/win31-core-kernel/readresource-76ce7964) — WIN31/CORE/KERNEL/RESAUX.ASM
- [IAccessResource](/functions/win31-core-kernel/iaccessresource-5f061914) — WIN31/CORE/KERNEL/RESAUX.ASM
- [InternalAccessResource](/functions/win31-core-kernel/internalaccessresource-572f933e) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ILockResource](/functions/win31-core-kernel/ilockresource-85dc0f6c) — WIN31/CORE/KERNEL/RESAUX.ASM
- [IFreeResource](/functions/win31-core-kernel/ifreeresource-e1d30ba3) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ISizeofResource](/functions/win31-core-kernel/isizeofresource-75370919) — WIN31/CORE/KERNEL/RESAUX.ASM
- [DefROMResHandler](/functions/win31-core-kernel/defromreshandler-afd202d4) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ILoadResource](/functions/win31-core-kernel/iloadresource-ee079cf4) — WIN31/CORE/KERNEL/RESAUX.ASM
- [GetResOrd](/functions/win31-core-kernel/getresord-f4ef41d4) — WIN31/CORE/KERNEL/RESAUX.ASM
- [OrdinalOrString](/functions/win31-core-kernel/ordinalorstring-422e77db) — WIN31/CORE/KERNEL/RESAUX.ASM
- [CmpResStr](/functions/win31-core-kernel/cmpresstr-cfd65480) — WIN31/CORE/KERNEL/RESAUX.ASM

There are 3 more functions in [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
