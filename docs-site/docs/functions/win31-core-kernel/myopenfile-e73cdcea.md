---
title: "MyOpenFile (KERNEL)"
description: "MyOpenFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1780) that performs a specific step of the subsystem it belongs to."
keywords:
  - "MyOpenFile"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/myopenfile-e73cdcea"
sidebar_label: "MyOpenFile"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"MyOpenFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1780) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"MyOpenFile (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MyOpenFile, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myopenfile-e73cdcea\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myopenfile-e73cdcea\",\"name\":\"MyOpenFile\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MyOpenFile\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MyOpenFile

MyOpenFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1780) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM#L1780) |
| Lines | 1780-1810 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	MyOpenFile,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	MyOpenFile,<PUBLIC,FAR>,<si,di>
	ParmD	srcFile
	ParmD	dstFile
	ParmW	Command
cBegin
	SetKernelDS
	xor	ax,ax
	cmp	[wMyOpenFileReent], ax  ; Prevent reentering this procedure
	jne	myoffail

	mov	es,[CurTDB]
	mov	ax,es:[TDB_ErrMode]	; Enable INT 24h processing
	and	es:[TDB_ErrMode],NOT 1
	mov	[myofint24],ax		; Save old INT 24h flag
	mov	[wMyOpenFileReent],1

	cCall	IOpenFile,<srcFile,dstFile,Command>

	mov	es,[CurTDB]		; Restore old INT 24h processing flag
	mov	dx,[myofint24]
	mov	es:[TDB_ErrMode],dx

	mov	[wMyOpenFileReent],0
	jmps	mof_ret

myoffail:
	krDebugOut DEB_ERROR, "MyOpenFile not reentrant"
	dec	ax
mof_ret:
	UnSetKernelDS
cEnd
```
## Description

- **Inferred:** 31 lines of masm-win assembly. The body contains 1 call/jump instructions and references 5 registers.
- Calls: IOpenFile.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `srcFile` | `DWORD` | **Inferred:** declared with `ParmD	srcFile`, a stack argument. |
| `dstFile` | `DWORD` | **Inferred:** declared with `ParmD	dstFile`, a stack argument. |
| `Command` | `WORD` | **Inferred:** declared with `ParmW	Command`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 2 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 2 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, DI, DX, ES, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 76 | import | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1184 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDAPPL.ASM](/files/win31-core-kernel/ldappl-asm-87a9dc2e) | 24 | import | confirmed |
| [LoadApplSegment](/functions/win31-core-kernel/loadapplsegment-5ccd526d) | [WIN31/CORE/KERNEL/LDAPPL.ASM](/files/win31-core-kernel/ldappl-asm-87a9dc2e) | 315 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDCACHE.ASM](/files/win31-core-kernel/ldcache-asm-499f8747) | 25 | import | confirmed |
| [GetCachedFileHandle](/functions/win31-core-kernel/getcachedfilehandle-ace6e53c) | [WIN31/CORE/KERNEL/LDCACHE.ASM](/files/win31-core-kernel/ldcache-asm-499f8747) | 173 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDFILE.ASM](/files/win31-core-kernel/ldfile-asm-8d14afe1) | 10 | import | confirmed |
| [LoadNRTable](/functions/win31-core-kernel/loadnrtable-4b1fe33b) | [WIN31/CORE/KERNEL/LDFILE.ASM](/files/win31-core-kernel/ldfile-asm-8d14afe1) | 99 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 27 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 19 | import | confirmed |
| [InternalAccessResource](/functions/win31-core-kernel/internalaccessresource-572f933e) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 419 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 76
externFP GetExePtr
externFP GetProcAddress
externFP MyOpenFile
externFP FarGetCachedFileHandle
externFP FarEntProcAddress
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1184
	or	ax, OF_NO_INHERIT
endif
	cCall	MyOpenFile,<lpModuleName,ss,si,ax>

ifdef notyet
```

```nasm
; File: WIN31/CORE/KERNEL/LDAPPL.ASM, line 24
sEnd	CODE

externFP MyOpenFile
externFP FarLoadSegment
externFP FarMyAlloc
```

```nasm
; File: WIN31/CORE/KERNEL/LDAPPL.ASM, line 315
	push	dx
	Save	<es>
	cCall	MyOpenFile,<esdx,esdx,bx>
	pop	dx
	mov	myfh,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDCACHE.ASM, line 25
DataEnd

externFP MyOpenFile
externFP Int21Handler
```

```nasm
; File: WIN31/CORE/KERNEL/LDCACHE.ASM, line 173
	mov	bx,OF_REOPEN or OF_VERIFY
	push	es
	cCall	MyOpenFile,<esdx,esdx,bx>
	pop	es
	cmp	ax, -1
```

```nasm
; File: WIN31/CORE/KERNEL/LDFILE.ASM, line 10
externFP GlobalAlloc
externFP GlobalFree
externFP MyOpenFile
externFP Int21Handler
```

```nasm
; File: WIN31/CORE/KERNEL/LDFILE.ASM, line 99
	push	dx
	push	es
	cCall	MyOpenFile,<esdx,esdx,bx>
	pop	es
	pop	dx
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 27
externFP IGlobalReAlloc
externFP IGlobalLock
externFP MyOpenFile
externFP FlushCachedFileHandle
externFP Int21Handler
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 19
externFP GlobalHandle
externFP GetExePtr
externFP MyOpenFile
externFP FarMyUpper
;externFP GlobalAlloc
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 419
	push	es
	push	dx
	cCall	MyOpenFile,<esdx,esdx,bx>	; returns handle in ax & bx
	pop	dx
	pop	es
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1796 | call | confirmed |

## Related functions

- [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [ReOpenFile](/functions/win31-core-kernel/reopenfile-5aa4c711) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [ParseFileName](/functions/win31-core-kernel/parsefilename-46b401fd) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [GetPointer](/functions/win31-core-kernel/getpointer-ce255178) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [OpenCall](/functions/win31-core-kernel/opencall-f4c8756a) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [SearchFullPath](/functions/win31-core-kernel/searchfullpath-45996369) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [SuccessCleanup](/functions/win31-core-kernel/successcleanup-a91b869e) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [ErrorReturn](/functions/win31-core-kernel/errorreturn-18852e9a) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [AreBooting](/functions/win31-core-kernel/arebooting-03ef60c2) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [FarGetEnv](/functions/win31-core-kernel/fargetenv-8a129d11) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [SearchPath](/functions/win31-core-kernel/searchpath-661429b4) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [MyAnsiToOem](/functions/win31-core-kernel/myansitooem-a20be6d4) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [MyOemToAnsi](/functions/win31-core-kernel/myoemtoansi-dfb8b4d7) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [IsFloppy](/functions/win31-core-kernel/isfloppy-4e03c6cd) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [FarIsFloppy](/functions/win31-core-kernel/farisfloppy-0572d3fc) — WIN31/CORE/KERNEL/LDOPEN.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
