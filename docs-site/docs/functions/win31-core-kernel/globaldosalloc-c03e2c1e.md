---
title: "GlobalDOSAlloc (KERNEL) (3GINTERF.ASM)"
description: "GlobalDOSAlloc is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1745) that performs a specific step of the subsystem it belongs to."
keywords:
  - "GlobalDOSAlloc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/globaldosalloc-c03e2c1e"
sidebar_label: "GlobalDOSAlloc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GlobalDOSAlloc is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1745) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"GlobalDOSAlloc (KERNEL) (3GINTERF.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GlobalDOSAlloc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globaldosalloc-c03e2c1e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globaldosalloc-c03e2c1e\",\"name\":\"GlobalDOSAlloc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GlobalDOSAlloc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GlobalDOSAlloc

GlobalDOSAlloc is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 1745) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM#L1745) |
| Lines | 1745-1762 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GlobalDOSAlloc,<PUBLIC,FAR>,<di,si>
```
## Full definition

```nasm
cProc	GlobalDOSAlloc,<PUBLIC,FAR>,<di,si>
	parmD	nbytes
cBegin
	mov	ax,GA_ALLOC_DOS shl 8
	cCall	IGlobalAlloc,<ax,nbytes>
	xor	dx, dx			; In case of error return
	or	ax, ax
	jz	short gda_exit
	push	ax
	cCall	get_physical_address,<ax>
REPT 4
	shr	dx, 1
	rcr	ax, 1
ENDM
	mov	dx, ax
	pop	ax
gda_exit:
cEnd
```
## Description

- **Inferred:** 18 lines of masm-win assembly. The body contains 2 call/jump instructions and references 4 registers.
- Calls: IGlobalAlloc, get_physical_address.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `nbytes` | `DWORD` | **Inferred:** declared with `parmD	nbytes`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, DI, DX, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 11 | import | confirmed (ambiguous name) |
| [GrowSFTToMax](/functions/win31-core-kernel/growsfttomax-cefc2c99) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 1213 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/MISCAPI.ASM](/files/win31-core-kernel/miscapi-asm-cb24f2b0) | 11 | import | confirmed (ambiguous name) |
| [ISetHandleCount](/functions/win31-core-kernel/isethandlecount-f608c496) | [WIN31/CORE/KERNEL/MISCAPI.ASM](/files/win31-core-kernel/miscapi-asm-cb24f2b0) | 145 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 44 | import | confirmed (ambiguous name) |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 431 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 11
externFP GetProcAddress
externFP Int21Handler
externFP GlobalDOSAlloc
externFP GetFreeSpace
```

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 1213

	save	<es,bx>
	cCall	GlobalDOSAlloc,<dxax>	;allocate the block
	jcxz	GrowSFTToMaxRet		;no memory to allocate
```

```nasm
; File: WIN31/CORE/KERNEL/MISCAPI.ASM, line 11
.list

externFP GlobalDOSAlloc
externFP GlobalDOSFree
externFP GetProfileString
```

```nasm
; File: WIN31/CORE/KERNEL/MISCAPI.ASM, line 145
        ;** Allocate memory for a new file handle table
	add	bx, 2
	cCall	GlobalDOSAlloc, <0, bx>
	or	ax, ax
	jnz	ok_we_got_it
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 44
externFP default_sig_handler
externFP CVW_Hack
externFP GlobalDOSAlloc
externFP GlobalDOSFree
externFP AllocSelector
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 431
	xor	dx,dx			; Make size of allocation a dword
	regptr	xsize,dx,di
	cCall	GlobalDOSAlloc,<xsize>
	or	ax,ax
	jnz	@f
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1749 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1754 | call | confirmed |

## Related functions

- [CheckMem](/functions/win31-core-kernel/checkmem-5880fa20) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-c5e68a59) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-a0f4b410) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ab6ae873) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-9df1f0e0) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fa2015e1) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-0e2e8496) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-6d0ed2ee) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-1cf8d8f3) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-476185f7) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-ece75b94) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-039ba09c) — WIN31/CORE/KERNEL/3GINTERF.ASM

There are 22 more functions in [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
