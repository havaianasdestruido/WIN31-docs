---
title: "FindROMExe (KERNEL)"
description: "FindROMExe is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 2241) that searches for an entry. Signature, definition, callers and call sites for…"
keywords:
  - "FindROMExe"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/findromexe-732b938d"
sidebar_label: "FindROMExe"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FindROMExe is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 2241) that searches for an entry. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"FindROMExe (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FindROMExe, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findromexe-732b938d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findromexe-732b938d\",\"name\":\"FindROMExe\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FindROMExe\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FindROMExe

FindROMExe is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 2241) that searches for an entry.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LD.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LD.ASM#L2241) |
| Lines | 2241-2304 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if ROM |
| Parser | asm |

## Signature

```nasm
cProc	FindROMExe,<PUBLIC,FAR>,<ds,es,di,si>
```
## Full definition

```nasm
cProc	FindROMExe,<PUBLIC,FAR>,<ds,es,di,si>
	parmD	lpFileName
cBegin
	xor	ax,ax				; calculate length of
	mov	cx,-1				;   file name, include
	les	di,lpFileName			;   terminating null in count
	cld
	repne scasb
	not	cx
	jcxz	fre_exit

	cmp	cx,File_Name_Len		; can't be in rom if name
	ja	fre_exit			;   is too long

	call	MapDStoDATA
	ReSetKernelDS

	mov	ds,selROMTOC			; search ROM TOC for matching
	UnSetKernelDS				;   module name
	mov	bx,ds:[cModules]		; # modules in ROM TOC
	mov	ax,ModEntries+FileNameStr	; offset in ROM TOC of 1st name

	les	di,lpFileName
	mov	dx,cx

fre_next:
	mov	si,ax				; search ROM TOC, entry by entry
	push	ax
next_chr:
	mov	al, es:[di]
	call	FarMyUpper			; case insensitive
	cmp	al, ds:[si]
	jne	@f
	inc	si
	inc	di
	loop	next_chr
	pop	ax
	jmps	fre_got_it
@@:
	pop	ax
	dec	bx
	jz	fre_failed
	mov	cx,dx
	add	ax,size MODENT
	mov	di,lpFileName.off
	jmps	fre_next

fre_failed:
	xor	ax,ax				; no matching module, return 0
	jmps	fre_exit

fre_got_it:
	mov	si,ax				; return selector pointing
	sub	si,FileNameStr
	mov	ax,word ptr [si.lmaExeHdr]	;   to ROM copy of module
	mov	dx,word ptr [si.lmaExeHdr+2]	;   EXE header
	cCall	far_alloc_data_sel16,<dx,ax,1000h>
if PMODE32
	cCall	HocusROMBase, <ax>
endif

fre_exit:

cEnd
```
## Description

- **Inferred:** 64 lines of masm-win assembly. The body contains 3 call/jump instructions and references 9 registers.
- Calls: MapDStoDATA, MyUpper, HocusROMBase.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpFileName` | `DWORD` | **Inferred:** declared with `parmD	lpFileName`, a stack argument. |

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

**Inferred:** 7 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 1 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IsROMModule](/functions/win31-core-kernel/isrommodule-12b39710) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 3104 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 3104
	pop	ds			; get DS back
	lea	ax, szName		; find exe header in ROMTOC
	cCall   FindROMExe, <ss, ax>
	or	ax, ax
	jz	IRM_Exit
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MapDStoDATA](/functions/win31-core-kernel/mapdstodata-6556c52a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2255 | call | confirmed |
| [MyUpper](/functions/win31-core-kernel/myupper-63cdc11c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2271 | call | confirmed |
| [HocusROMBase](/functions/win31-core-kernel/hocusrombase-61545ab5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2299 | call | confirmed |

## Related functions

- [OpenApplEnv](/functions/win31-core-kernel/openapplenv-368140ae) — WIN31/CORE/KERNEL/LD.ASM
- [CloseApplEnv](/functions/win31-core-kernel/closeapplenv-b5ad86eb) — WIN31/CORE/KERNEL/LD.ASM
- [StartModule](/functions/win31-core-kernel/startmodule-19d4ae3a) — WIN31/CORE/KERNEL/LD.ASM
- [GetProcAddressRes](/functions/win31-core-kernel/getprocaddressres-902c1e84) — WIN31/CORE/KERNEL/LD.ASM
- [CallWEP](/functions/win31-core-kernel/callwep-cb0e0326) — WIN31/CORE/KERNEL/LD.ASM
- [ILoadLibrary](/functions/win31-core-kernel/iloadlibrary-ba5c7cf3) — WIN31/CORE/KERNEL/LD.ASM
- [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) — WIN31/CORE/KERNEL/LD.ASM
- [LMAlreadyLoaded](/functions/win31-core-kernel/lmalreadyloaded-8bc84375) — WIN31/CORE/KERNEL/LD.ASM
- [LMLoadExeFile](/functions/win31-core-kernel/lmloadexefile-61804ac1) — WIN31/CORE/KERNEL/LD.ASM
- [LMCheckHeader](/functions/win31-core-kernel/lmcheckheader-bdbec462) — WIN31/CORE/KERNEL/LD.ASM
- [LMRamNMods](/functions/win31-core-kernel/lmramnmods-79203354) — WIN31/CORE/KERNEL/LD.ASM
- [LMImports](/functions/win31-core-kernel/lmimports-71181a3a) — WIN31/CORE/KERNEL/LD.ASM
- [LMSegs](/functions/win31-core-kernel/lmsegs-8bd48990) — WIN31/CORE/KERNEL/LD.ASM
- [LMLetsGo](/functions/win31-core-kernel/lmletsgo-954125cb) — WIN31/CORE/KERNEL/LD.ASM
- [LMPrevInstance](/functions/win31-core-kernel/lmprevinstance-626279d7) — WIN31/CORE/KERNEL/LD.ASM
- [LMCleanUp](/functions/win31-core-kernel/lmcleanup-f3fd564e) — WIN31/CORE/KERNEL/LD.ASM

There are 16 more functions in [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
