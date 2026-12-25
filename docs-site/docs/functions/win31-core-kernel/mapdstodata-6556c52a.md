---
title: "MapDStoDATA (KERNEL)"
description: "MapDStoDATA is an assembly entry point in WIN31/CORE/KERNEL/MAPDATA.ASM (line 18) that performs a specific step of the subsystem it belongs to."
keywords:
  - "MapDStoDATA"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/mapdstodata-6556c52a"
sidebar_label: "MapDStoDATA"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"MapDStoDATA is an assembly entry point in WIN31/CORE/KERNEL/MAPDATA.ASM (line 18) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"MapDStoDATA (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MapDStoDATA, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/mapdstodata-6556c52a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/mapdstodata-6556c52a\",\"name\":\"MapDStoDATA\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MapDStoDATA\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MapDStoDATA

MapDStoDATA is an assembly entry point in WIN31/CORE/KERNEL/MAPDATA.ASM (line 18) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/MAPDATA.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MAPDATA.ASM#L18) |
| Lines | 18-26 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	MapDStoDATA,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	MapDStoDATA,<PUBLIC,NEAR>
cBegin	nogen
;;;	push	ax
;;;	mov	ax,seg _DATA
;;;	mov	ds,ax
;;;	pop	ax
	mov	ds, cs:KDataSeg
	ret
cEnd	nogen
```
## Description

- **Inferred:** 9 lines of masm-win assembly. The body contains 0 call/jump instructions and references 3 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, CS, DS |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 863 | import | confirmed |
| [BuildPDB](/functions/win31-core-kernel/buildpdb-b22bf650) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 908 | call | confirmed |
| [FarExecCall](/functions/win31-core-kernel/farexeccall-e5efa073) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 1077 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 125 | import | confirmed |
| [FindROMExe](/functions/win31-core-kernel/findromexe-732b938d) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2255 | call | confirmed |
| [FindROMFile](/functions/win31-core-kernel/findromfile-3ff0f96e) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2346 | call | confirmed |
| [GetHeapSpaces](/functions/win31-core-kernel/getheapspaces-89d1fd62) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2779 | call | confirmed |
| [FindROMModule](/functions/win31-core-kernel/findrommodule-70bf8e5d) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2825 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDAPPL.ASM](/files/win31-core-kernel/ldappl-asm-87a9dc2e) | 41 | import | confirmed |
| [BootAppl](/functions/win31-core-kernel/bootappl-801769e6) | [WIN31/CORE/KERNEL/LDAPPL.ASM](/files/win31-core-kernel/ldappl-asm-87a9dc2e) | 114 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 249 | import | confirmed |
| [IGetProcAddress](/functions/win31-core-kernel/igetprocaddress-0786d14f) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 323 | call | confirmed |
| [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 393 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1364 | import | confirmed |
| [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1415 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 939 | import | confirmed |
| [FindExeInfo](/functions/win31-core-kernel/findexeinfo-2d0b4584) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 954 | call | confirmed |
| [DecExeUsage](/functions/win31-core-kernel/decexeusage-fce24f3f) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 1127 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 124 | import | confirmed |
| [IFreeModule](/functions/win31-core-kernel/ifreemodule-823dd64b) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 463 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 334 | import | confirmed |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 394 | call | confirmed |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 475 | call | confirmed |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 513 | call | confirmed |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 573 | call | confirmed |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 593 | call | confirmed |
| [CreateTask](/functions/win31-core-kernel/createtask-10e2c163) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 633 | call | confirmed |
| [StartLibrary](/functions/win31-core-kernel/startlibrary-0e69c122) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 875 | call | confirmed |
| [StartTask](/functions/win31-core-kernel/starttask-c94b0c6e) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 1013 | call | confirmed |
| [InitTask](/functions/win31-core-kernel/inittask-06360e7d) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 1318 | call | confirmed |
| [InitLib](/functions/win31-core-kernel/initlib-00dd1efe) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 1450 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 863
assumes es, nothing

externNP MapDStoDATA

```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 908
        ParmW   fWOA
cBegin
        call    MapDStoDATA
        ReSetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 1077
        mov     bx,es
        push    ds
        call    MapDStoDATA
        smov    es, ds
        pop     ds
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 125
externB msgRealModeApp2

externNP MapDStoDATA
externNP FindExeFile
externNP FindExeInfo
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2255
	ja	fre_exit			;   is too long

	call	MapDStoDATA
	ReSetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2346
	ja	frf_exit			;   is too long

	call	MapDStoDATA
	ReSetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2779
	parmW	hInstance
cBegin
	call	MapDStoDATA
	ReSetKernelDS
	cCall	FarMyLock,<hInstance>
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2825
cBegin
	push	ds
	call	MapDSToData
	ResetKernelDS
	mov	es, selROMTOC
```

```nasm
; File: WIN31/CORE/KERNEL/LDAPPL.ASM, line 41
assumes ES,NOTHING

externNP MapDSToDATA

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/LDAPPL.ASM, line 114

	push	ds
	call	MapDStoData
	mov	word ptr es:[bx].lppsMob+2,ds	;* segment address of krnl data
	pop	ds
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 249
assumes CS,NRESCODE

externNP MapDStoDATA
externNP FindExeInfo
externNP FindExeFile
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 323
	jmps	gpdone
use_current_module:
	cCall	MapDStoDATA
	ReSetKernelDS
	mov	es,curTDB
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 393
	localV  nameBuf,130
cBegin
	cCall	MapDStoDATA
	ReSetKernelDS
	cmp	pname.sel,0
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1364
assumes ES,NOTHING

externNP MapDStoDATA

externA __AHINCR
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1415

cBegin
	call	MapDStoDATA
	ReSetKernelDS
	mov	es,hexe
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 939

externNP DelModule
externNP MapDStoDATA

cProc	FindExeFile,<PUBLIC,NEAR>
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 954
    parmW   nchars
cBegin
	cCall	MapDStoDATA
	ReSetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 1127
	parmW   hexe
cBegin
	call	MapDStoDATA
	ReSetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 124
assumes ES,NOTHING

externNP MapDStoDATA
externNP DecExeUsage
IFNDEF NO_APPLOADER
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 463
	jne	fmexit			; No, then continue

	cCall	MapDStoDATA
	ReSetKernelDS
	xor	ax,ax
```

<details>
<summary>11 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 334
assumes ES,NOTHING

externNP MapDStoDATA
externNP GetInstance
externNP StartProcAddress
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 394
	localW	comline_start
cBegin
	call	MapDStoDATA
	ReSetKernelDS
	cld
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 475
	or	ds:[TDB_ErrMode],08000h ; don't prompt for .DLL's
@@:
	call	MapDStoDATA
	ReSetKernelDS
	test	dx,NEPROT		; OS/2 app?
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 513
	mov	ax,si			; link on another PDB
	push	ds
	call	MapDStoDATA
	ReSetKernelDS
	xchg	HeadPDB,ax
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 573

	mov	di,TDB_INTVECS
	call	MapDStoDATA
	ReSetKernelDS
ife ROM
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 593
@@:
	push	ds
	call	MapDStoDATA
	ReSetKernelDS
	mov	es,curTDB		; inherit the parents
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 633
	mov	si, ds
	mov	di, ax
	call	MapDStoDATA
	ReSetKernelDS
	mov	ds, pGlobalHeap
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 875
	localW	hStartSeg
cBegin
	cCall	MapDStoDATA
	ReSetKernelDS
	cmp	loadTDB,0
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 1013
	parmD   startAddr
cBegin
	cCall	MapDStoDATA
	ReSetKernelDS
	xor	di,di
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 1318

	push	ds
	cCall	MapDStoDATA
	ReSetKernelDS
	test	kernel_flags,KF_pUID	; All done booting?
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 1450
noheap1:
	push	ds
	cCall	MapDStoDATA
	push	ds
	pop	es
```

</details>

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [MISCMapDStoDATA](/functions/win31-core-kernel/miscmapdstodata-97a72373) — WIN31/CORE/KERNEL/MAPDATA.ASM
- [MISCMapEStoDATA](/functions/win31-core-kernel/miscmapestodata-74666c17) — WIN31/CORE/KERNEL/MAPDATA.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
