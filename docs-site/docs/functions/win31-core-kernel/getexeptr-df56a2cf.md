---
title: "GetExePtr (KERNEL)"
description: "GetExePtr is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 104) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "GetExePtr"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getexeptr-df56a2cf"
sidebar_label: "GetExePtr"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetExePtr is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 104) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"GetExePtr (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetExePtr, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getexeptr-df56a2cf\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getexeptr-df56a2cf\",\"name\":\"GetExePtr\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetExePtr\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetExePtr

GetExePtr is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 104) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDUTIL.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDUTIL.ASM#L104) |
| Lines | 104-168 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GetExePtr,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	GetExePtr,<PUBLIC,FAR>
	parmW   hinstance
cBegin
	mov	ax,hinstance
	test	ax,GA_FIXED		; Passed a segment address?
	jz	not_module
	mov	es,ax
	cmp	es:[ne_magic],NEMAGIC	;  Yes, does it point to a Module?
	jz	gxdone

not_module:
	SetKernelDS	es
	mov	cx,headTDB
	assumes	es, nothing
find_TDB:
	jcxz	last_chance
	mov	es,cx
	cmp	ax,es:[TDB_module]
	jz	found_it
	mov	cx,es:[TDB_next]
	jmp	find_TDB
found_it:
	mov	ax,es:[TDB_pModule]
	jmps	gxdone

last_chance:				; The problem here is that USER
	cCall	MyLock,<ax>		;  KNOWS that hinstance is but
	or	ax,ax			;  the handle to his data segment.
	jz	gxdone
	mov	es,ax
	cmp	es:[ne_magic],NEMAGIC
	je	gxdone

	cCall	GetOwner,<ax>
	or	ax,ax
	jz	gxfail
	mov	es,ax
	cmp	es:[ne_magic],NEMAGIC
	je	gxdone

	; The owner,ax, is now a PDB. We gotta find the TDB
	SetKernelDS	es
	mov	cx,headTDB
	assumes	es, nothing
find_PDB:
	jcxz	gxfail
	mov	es,cx
	cmp	ax,es:[TDB_PDB]
	jz	found_PDB
	mov	cx,es:[TDB_next]
	jmp	find_PDB
found_PDB:
	mov	ax,es:[TDB_pModule]
	jmps	gxdone


gxfail:
if KDEBUG
	xor	cx,cx
	kerror	ERR_LDMODULE,<Invalid module handle>,cx,hinstance
endif
	xor	ax,ax
gxdone:	mov	cx,ax

cEnd
```
## Description

- **Inferred:** 65 lines of masm-win assembly. The body contains 2 call/jump instructions and references 3 registers.
- Calls: MyLock, GetOwner.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hinstance` | `WORD` | **Inferred:** declared with `parmW   hinstance`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 14 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 14 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, CX, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/GPFIX.ASM](/files/win31-core-kernel/gpfix-asm-555ea1b2) | 50 | import | confirmed |
| [IsSharedSelector](/functions/win31-core-kernel/issharedselector-486d847e) | [WIN31/CORE/KERNEL/GPFIX.ASM](/files/win31-core-kernel/gpfix-asm-555ea1b2) | 422 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 74 | import | confirmed |
| [ILoadLibrary](/functions/win31-core-kernel/iloadlibrary-ba5c7cf3) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 716 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 833 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1590 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2112 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 23 | import | confirmed |
| [IGetProcAddress](/functions/win31-core-kernel/igetprocaddress-0786d14f) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 307 | call | confirmed |
| [IGetModuleFileName](/functions/win31-core-kernel/igetmodulefilename-97df8357) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 465 | call | confirmed |
| [IGetModuleUsage](/functions/win31-core-kernel/igetmoduleusage-d5bdcc99) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 500 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 76 | import | confirmed |
| [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2060 | call | confirmed |
| [GetExpWinVer](/functions/win31-core-kernel/getexpwinver-756f4241) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 203 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 11 | import | confirmed |
| [IFreeModule](/functions/win31-core-kernel/ifreemodule-823dd64b) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 443 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 18 | import | confirmed |
| [DirectResAlloc](/functions/win31-core-kernel/directresalloc-a9a37bb2) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 105 | call | confirmed |
| [IAllocResource](/functions/win31-core-kernel/iallocresource-4b24283b) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 153 | call | confirmed |
| [InternalAccessResource](/functions/win31-core-kernel/internalaccessresource-572f933e) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 381 | call | confirmed |
| [ISizeofResource](/functions/win31-core-kernel/isizeofresource-75370919) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 686 | call | confirmed |
| [DefaultResourceHandler](/functions/win31-core-kernel/defaultresourcehandler-ef8ad38d) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 705 | call | confirmed |
| [ILoadResource](/functions/win31-core-kernel/iloadresource-ee079cf4) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 869 | call | confirmed |
| [GetResOrd](/functions/win31-core-kernel/getresord-f4ef41d4) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 1048 | call | confirmed |
| [ISetResourceHandler](/functions/win31-core-kernel/isetresourcehandler-07043e9f) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 1338 | call | confirmed |
| [IFindResource](/functions/win31-core-kernel/ifindresource-88ab5a07) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 1445 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/GPFIX.ASM, line 50
externNP GetOwner
externNP EntProcAddress
externFP GetExePtr

;===============================================================
```

```nasm
; File: WIN31/CORE/KERNEL/GPFIX.ASM, line 422
cBegin
	push	sharedsel
	call	GetExePtr
        or      ax,ax                   ; bogus handle: exit.
	jz	ISS_Done
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 74
externFP GetModuleHandle
externFP LoadExeHeader
externFP GetExePtr
externFP GetProcAddress
externFP MyOpenFile
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 716

	push	ax			; Now check for WEP
	cCall	GetExePtr,<ax>
	mov	es, ax
	test	es:[ne_flags],NEPROT	; ignore for OS/2 apps
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 833
	or	ax,ax			; Was a  handle passed in low word?
	jnz	@F
	cCall	GetExePtr,<si>		; Valid handle?
	or	ax, ax
	jnz	prev_instance
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1590

im_imported_exe_loaded:
	cCall	GetExePtr,<ax>
	mov	es,ax
	assumes es,nothing			; assume that dep libraries
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2112
	cmp	OnHardDisk, 0		; is it on a removable device?
	jne	@F
	cCall	GetExePtr, <ax> 	; get module handle
	cCall	FlushCachedFileHandle, <ax> ; blow that sucker off
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 23
externFP GlobalFree
externFP GlobalHandle
externFP GetExePtr
externFP FarMyUpper
externFP FarFindOrdinal
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 307
	mov	cx,hinstance
	jcxz	use_current_module
	cCall	GetExePtr,<cx>
	xor	dx,dx
	jcxz	gpdone1
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 465
	or	ax, ax
	jz	gfx
	cCall	GetExePtr,<hinstance>
	or	ax,ax
	jz	gfx
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 500
	parmW	hinstance
cBegin
	cCall	GetExePtr,<hinstance>
	or	ax,ax
	jz	gux
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 76
externFP IOpenFile
externFP lrusweep
externFP GetExePtr
externFP GetProfileInt
externFP GetPrivateProfileString
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2060
	jbe	sb6

	cCall	GetExePtr,<ax>
	mov	hShell, ax
	jmp	bootdone
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 203
	parmW   hInstance
cBegin
	cCall	GetExePtr,<hInstance>
	or	ax,ax
	jz	err_GetExpWinVer
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 11
externFP GlobalFreeAll
externFP greserve
externFP GetExePtr
externFP FarMyFree
externFP Far_genter
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 443
	parmW   hInstance
cBegin
	cCall	GetExePtr,<hInstance>	; Get exe header address
	or	ax,ax
	jz	fmexit1
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 18
externFP GlobalReAlloc
externFP GlobalHandle
externFP GetExePtr
externFP MyOpenFile
externFP FarMyUpper
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 105

cBegin
	cCall	GetExePtr, <hInstance>
	or	ax, ax
	jz	err_end
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 153
	parmD   newSize
cBegin
	cCall	GetExePtr,<hResFile>
	or	ax,ax
	jz	arx
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 381
	parmW	CachedFile
cBegin
	cCall	GetExePtr,<hResFile>
	mov	es,ax
	mov	bx, hResInfo
```

<details>
<summary>6 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 686
	parmW   hResInfo
cBegin
	cCall	GetExePtr,<hResFile>
	mov	es,ax
	mov	bx,hResInfo
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 705
	localW	SavePDB
cBegin
	cCall	GetExePtr,<hResFile>
	or	ax,ax
	jz	drhx
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 869
got_a_hResInfo:

	cCall	GetExePtr,<hResFile>
	or	ax,ax
	jnz	got_a_resource_file
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 1048

gro_do_search_nametable:
	cCall	GetExePtr,<hResFile>
        mov	es,ax
        mov	bx,es:[ne_rsrctab]
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 1338
	parmD	lpHandler
cBegin
	cCall	GetExePtr,<hResFile>
	mov	ds,ax			; DS  = pExe
	mov	si,ds:[ne_rsrctab]	; DS:SI = pRes
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 1445
	localW	nameord
cBegin
	cCall	GetExePtr,<hResFile>
	mov	ds,ax	; DS = pExe
	mov	si,ds:[ne_rsrctab]	; DS:SI = pRes
```

</details>

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 130 | call | confirmed |
| [GetOwner](/functions/win31-core-kernel/getowner-2f077880) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 137 | call | confirmed |

## Related functions

- [SafeCall](/functions/win31-core-kernel/safecall-436fbf5c) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetExpWinVer](/functions/win31-core-kernel/getexpwinver-756f4241) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyAllocLinear](/functions/win31-core-kernel/myalloclinear-867f7c2a) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyAlloc](/functions/win31-core-kernel/myalloc-d1894915) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyFree](/functions/win31-core-kernel/myfree-59c0f13d) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [EntProcAddress](/functions/win31-core-kernel/entprocaddress-20a4056c) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindOrdinal](/functions/win31-core-kernel/findordinal-0910faa2) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindROMNRTable](/functions/win31-core-kernel/findromnrtable-653fdaaa) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [ResidentFindExeFile](/functions/win31-core-kernel/residentfindexefile-0c39b709) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindExeFile](/functions/win31-core-kernel/findexefile-5df34110) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindExeInfo](/functions/win31-core-kernel/findexeinfo-2d0b4584) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FarFindExeInfo](/functions/win31-core-kernel/farfindexeinfo-47afe019) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [IncExeUsage](/functions/win31-core-kernel/incexeusage-d1810efa) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [DecExeUsage](/functions/win31-core-kernel/decexeusage-fce24f3f) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [StartProcAddress](/functions/win31-core-kernel/startprocaddress-5622b443) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetStackPtr](/functions/win31-core-kernel/getstackptr-f107c7d8) — WIN31/CORE/KERNEL/LDUTIL.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
