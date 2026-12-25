---
title: "FindExeInfo (KERNEL)"
description: "FindExeInfo is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 950) that searches for an entry. Signature, definition, callers and call sites…"
keywords:
  - "FindExeInfo"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/findexeinfo-2d0b4584"
sidebar_label: "FindExeInfo"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FindExeInfo is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 950) that searches for an entry. Signature, definition, callers and call sites\\u2026\",\"headline\":\"FindExeInfo (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FindExeInfo, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findexeinfo-2d0b4584\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findexeinfo-2d0b4584\",\"name\":\"FindExeInfo\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FindExeInfo\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FindExeInfo

FindExeInfo is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 950) that searches for an entry.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDUTIL.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDUTIL.ASM#L950) |
| Lines | 950-976 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	FindExeInfo,<PUBLIC,NEAR>,<ds,si,di>
```
## Full definition

```nasm
cProc	FindExeInfo,<PUBLIC,NEAR>,<ds,si,di>
    parmD   pname
    parmW   nchars
cBegin
	cCall	MapDStoDATA
	ReSetKernelDS

	mov	bx,nchars
	mov	ax,hExeHead
feloop:
	or	ax,ax
	jz	fedone
	mov	es,ax
	mov	di,es:[ne_restab]
	cmp	es:[di],bl
	jne	fenext
	inc	di
	lds	si,pname
	UnSetKernelDS
	mov	cx,bx
	repe	cmpsb
	je	fedone
fenext:
	mov	ax,word ptr es:[ne_pnextexe]
	jmp	feloop
fedone:
cEnd
```
## Description

- **Inferred:** 27 lines of masm-win assembly. The body contains 1 call/jump instructions and references 8 registers.
- Calls: MapDStoDATA.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pname` | `DWORD` | **Inferred:** declared with `parmD   pname`, a stack argument. |
| `nchars` | `WORD` | **Inferred:** declared with `parmW   nchars`, a stack argument. |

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, CX, DI, DS, ES, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GPContinue](/functions/win31-core-kernel/gpcontinue-61857d6e) | [WIN31/CORE/KERNEL/GPCONT.ASM](/files/win31-core-kernel/gpcont-asm-b638b51a) | 186 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 127 | import | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1100 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 250 | import | confirmed |
| [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 403 | call | confirmed |
| [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 413 | call | confirmed |
| [FarFindExeInfo](/functions/win31-core-kernel/farfindexeinfo-47afe019) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 982 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/GPCONT.ASM, line 186
	push	dataoffset szDrWatson
	push	8
	Call	FarFindExeInfo
	or	ax, ax
	jnz	s_fail
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 127
externNP MapDStoDATA
externNP FindExeFile
externNP FindExeInfo
externNP AddModule
externNP DelModule
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1100
	mov	di,bx
@@:
	cCall	FindExeInfo,<ss,si,di>
al_end:
	retn
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 250

externNP MapDStoDATA
externNP FindExeInfo
externNP FindExeFile
externNP NResGetPureName
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 403
	inc	di			; point past count
	push	ax
	cCall	FindExeInfo,<ss,di,ax>
	pop	bx
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 413
	inc	di			; point past count
	push	ax
	cCall	FindExeInfo,<ss,di,ax>
	pop	bx
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 982
	parmW	nchars
cBegin
	cCall	FindExeInfo,<pname,nchars>
cEnd
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MapDStoDATA](/functions/win31-core-kernel/mapdstodata-6556c52a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 954 | call | confirmed |

## Related functions

- [SafeCall](/functions/win31-core-kernel/safecall-436fbf5c) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetExpWinVer](/functions/win31-core-kernel/getexpwinver-756f4241) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyAllocLinear](/functions/win31-core-kernel/myalloclinear-867f7c2a) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyAlloc](/functions/win31-core-kernel/myalloc-d1894915) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyFree](/functions/win31-core-kernel/myfree-59c0f13d) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [EntProcAddress](/functions/win31-core-kernel/entprocaddress-20a4056c) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindOrdinal](/functions/win31-core-kernel/findordinal-0910faa2) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindROMNRTable](/functions/win31-core-kernel/findromnrtable-653fdaaa) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [ResidentFindExeFile](/functions/win31-core-kernel/residentfindexefile-0c39b709) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindExeFile](/functions/win31-core-kernel/findexefile-5df34110) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FarFindExeInfo](/functions/win31-core-kernel/farfindexeinfo-47afe019) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [IncExeUsage](/functions/win31-core-kernel/incexeusage-d1810efa) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [DecExeUsage](/functions/win31-core-kernel/decexeusage-fce24f3f) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [StartProcAddress](/functions/win31-core-kernel/startprocaddress-5622b443) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetStackPtr](/functions/win31-core-kernel/getstackptr-f107c7d8) — WIN31/CORE/KERNEL/LDUTIL.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
