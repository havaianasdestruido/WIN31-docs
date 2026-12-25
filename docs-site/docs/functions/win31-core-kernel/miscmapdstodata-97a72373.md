---
title: "MISCMapDStoDATA (KERNEL)"
description: "MISCMapDStoDATA is an assembly entry point in WIN31/CORE/KERNEL/MAPDATA.ASM (line 41) that performs a specific step of the subsystem it belongs to."
keywords:
  - "MISCMapDStoDATA"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/miscmapdstodata-97a72373"
sidebar_label: "MISCMapDStoDATA"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"MISCMapDStoDATA is an assembly entry point in WIN31/CORE/KERNEL/MAPDATA.ASM (line 41) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"MISCMapDStoDATA (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MISCMapDStoDATA, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/miscmapdstodata-97a72373\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/miscmapdstodata-97a72373\",\"name\":\"MISCMapDStoDATA\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MISCMapDStoDATA\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MISCMapDStoDATA

MISCMapDStoDATA is an assembly entry point in WIN31/CORE/KERNEL/MAPDATA.ASM (line 41) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/MAPDATA.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MAPDATA.ASM#L41) |
| Lines | 41-49 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	MISCMapDStoDATA,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	MISCMapDStoDATA,<PUBLIC,NEAR>
cBegin	nogen
;;;	push	ax
;;;	mov	ax,seg _DATA
;;;	mov	ds,ax
;;;	pop	ax
	mov	ds, cs:MKDataSeg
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
| import (assembly) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 925 | import | confirmed |
| [ISetErrorMode](/functions/win31-core-kernel/iseterrormode-ed6676ea) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 950 | call | confirmed |
| [GetWinFlags](/functions/win31-core-kernel/getwinflags-95ffef86) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 982 | call | confirmed |
| [GetVersion](/functions/win31-core-kernel/getversion-dfa06e4e) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 1004 | call | confirmed |
| [GetExeVersion](/functions/win31-core-kernel/getexeversion-94a5819d) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 1035 | call | confirmed |
| [WinOldApCall](/functions/win31-core-kernel/winoldapcall-3acebb77) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 1091 | call | confirmed |
| [RegisterPtrace](/functions/win31-core-kernel/registerptrace-73bcf5e7) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 1150 | call | confirmed |
| [FileCDR](/functions/win31-core-kernel/filecdr-1fe33aeb) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 1238 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 1199 | import | confirmed |
| [GetCurrentPDB](/functions/win31-core-kernel/getcurrentpdb-26c9b363) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 1211 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 544 | import | confirmed |
| [IFreeProcInstance](/functions/win31-core-kernel/ifreeprocinstance-96c1b28c) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 772 | call | confirmed |
| [DefineHandleTable](/functions/win31-core-kernel/definehandletable-b25760e3) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 821 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 1148 | import | confirmed |
| [SetSigHandler](/functions/win31-core-kernel/setsighandler-1302384b) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 1185 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1819 | import | confirmed |
| [OpenPathname](/functions/win31-core-kernel/openpathname-533f774b) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1851 | call | confirmed |
| [GetDriveType](/functions/win31-core-kernel/getdrivetype-d741b9d7) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 2115 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 493 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 1018 | import | confirmed |
| [GetResOrd](/functions/win31-core-kernel/getresord-f4ef41d4) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 1091 | call | confirmed |
| [GetResOrd](/functions/win31-core-kernel/getresord-f4ef41d4) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 1103 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 1662 | import | confirmed |
| [GetNumTasks](/functions/win31-core-kernel/getnumtasks-ff26086f) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 1735 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 63 | import | confirmed |
| [GetProfileInt](/functions/win31-core-kernel/getprofileint-250ed264) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 292 | call | confirmed |
| [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 373 | call | confirmed |
| [WriteProfileString](/functions/win31-core-kernel/writeprofilestring-ec859391) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1079 | call | confirmed |
| [GetPrivateProfileInt](/functions/win31-core-kernel/getprivateprofileint-a431afde) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1403 | call | confirmed |
| [GetPrivateProfileString](/functions/win31-core-kernel/getprivateprofilestring-5fdf8d11) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1456 | call | confirmed |
| [WritePrivateProfileString](/functions/win31-core-kernel/writeprivateprofilestring-c525c299) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1505 | call | confirmed |
| [ForcePrivatePro](/functions/win31-core-kernel/forceprivatepro-a3197f4a) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1599 | call | confirmed |
| [IGetWindowsDirectory](/functions/win31-core-kernel/igetwindowsdirectory-041e59b2) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1639 | call | confirmed |
| [IGetSystemDirectory](/functions/win31-core-kernel/igetsystemdirectory-49afd0f5) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1702 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 925
assumes	es, nothing

ExternNP MISCMapDStoDATA

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 950
	parmW	errMode
cBegin
	cCall	MISCMapDStoDATA
	ResetKernelDS
	mov	ax,errMode
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 982
cBegin nogen
	push	ds
	cCall	MISCMapDStoDATA
	ResetKernelDS
	xor	ax, ax
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 1004
cBegin nogen
	push	ds
	call	MISCMapDStoDATA
	ReSetKernelDS
	mov	ax,winVer
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 1035
cBegin	nogen
	push	ds
	call	MISCMapDStoDATA
	ReSetKernelDS
	mov	ds, CurTDB
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 1091

	push	ds
	call	MISCMapDStoDATA
	ReSetKernelDS
	mov	bx,sp			; check function code
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 1150
cBegin nogen
	push	ds
	call	MISCMapDStoDATA
	ReSetKernelDS
	mov	bx,sp
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 1238
	mov	bx,sp
	push	ds
	call	MISCMapDStoDATA
	ReSetKernelDS
	mov	ax,ss:[bx][6]
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 1199
assumes es, nothing

externNP MISCMapDStoDATA

```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 1211
cBegin  nogen
        push    ds
        call    MISCMapDStoDATA
        ReSetKernelDS
        mov     dx,TopPDB
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 544
assumes es, nothing

externNP MISCMapDStoDATA

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 772
cBegin

	cCall	MISCMapDStoDATA
	ReSetKernelDS
	mov	ax,curTDB
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 821
	jz	dhtx
	mov	di,tblOffset
	call	MISCMapDStoDATA
	ReSetKernelDS
	push	ds
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 1148
assumes es, nothing

externNP MISCMapDStoDATA

```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 1185
	parmW	SigNumber
cBegin
	call	MISCMapDStoDATA
	ReSetKernelDS
	cmp	SigNumber,1		; is it SIGINTR?
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1819
assumes	es,nothing

externNP MISCMapDStoDATA
externFP GetWindowsDirectory
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1851
; own path searching logic, but we want our code to do it.

	call	MISCMapDStoDATA
	ReSetKernelDS
	cmp	fNovell, 0
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 2115
	mov	bx,sp
	push	ds
	call	MISCMapDStoDATA
	ResetKernelDS
	mov	ax,1		; 1 = Get Drive Info from InquireSystem
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 493
assumes es, nothing

externNP MISCMapDStoDATA

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 1018
assumes ES,NOTHING

externNP MISCMapDStoDATA

cProc	GetResOrd,<PUBLIC,NEAR>,<si,di>
```

<details>
<summary>14 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 1091

	push	ds		; DS not even really used probably
	cCall	MISCMapDStoDATA ; Hack, need DS pointing to something
	cCall	ILoadResource,<hResFile,ax>    ;  with a handle
	pop	ds
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 1103
	mov	hRes,ax
	push	ds		; DS not even really used probably
	cCall	MISCMapDStoDATA ; Hack, need DS pointing to something
	cCall	ILockResource,<ax> ;  with a handle
	pop	ds
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 1662
assumes	es, nothing

externNP MISCMapDStoDATA

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 1735
	xor	ax,ax
	push	ds
	call	MISCMapDStoDATA
	ReSetKernelDS
	mov	al,num_tasks
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 63
assumes ES,NOTHING

externNP MISCMapDStoDATA

if 0
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 292
	parmW	defint
cBegin
	cCall	MISCMapDStoDATA 	; point at data segment
	ReSetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 373
	parmW	cchMax
cBegin
	cCall	MISCMapDStoDATA 	; point at data segment
	ReSetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1079
	localW	fh
cBegin
	cCall	MISCMapDStoDATA 	; point at data segment
	ReSetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1403
	localV	Buffer,80h
cBegin
	cCall	MISCMapDStoDATA 	; Safety
	lea	si,Buffer
	cCall	ForcePrivatePro,<ss,si,lpFile>
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1456
	localV	Buffer,80h
cBegin
	cCall	MISCMapDStoDATA 	; Safety
	lea	si,Buffer
	cCall	ForcePrivatePro,<ss,si,lpFile>
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1505
	localV	Buffer,80h
cBegin
	cCall	MISCMapDStoDATA 	; Safety
	lea	si,Buffer
	cCall	ForcePrivatePro,<ss,si,lpFile>
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1599
	jnz	fpp_copy_name
	push	cx
	cCall	MISCMapDStoDATA
	ResetKernelDS
	mov	cx,cBytesWinDir
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1639
	parmW	cbBuffer
cBegin
	cCall	MISCMapDStoDATA 	; point at data segment
	ResetKernelDS
	mov	cx,cBytesWinDir
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1702
	parmW	cbBuffer
cBegin
	cCall	MISCMapDStoDATA 	; point at data segment
	ResetKernelDS
	mov	cx,cBytesSysDir
```

</details>

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [MapDStoDATA](/functions/win31-core-kernel/mapdstodata-6556c52a) — WIN31/CORE/KERNEL/MAPDATA.ASM
- [MISCMapEStoDATA](/functions/win31-core-kernel/miscmapestodata-74666c17) — WIN31/CORE/KERNEL/MAPDATA.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
