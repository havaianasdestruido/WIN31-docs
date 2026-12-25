---
title: "GetProfileInt (KERNEL)"
description: "GetProfileInt is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 287) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "GetProfileInt"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getprofileint-250ed264"
sidebar_label: "GetProfileInt"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetProfileInt is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 287) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"GetProfileInt (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetProfileInt, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getprofileint-250ed264\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getprofileint-250ed264\",\"name\":\"GetProfileInt\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetProfileInt\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetProfileInt

GetProfileInt is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 287) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/USERPRO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/USERPRO.ASM#L287) |
| Lines | 287-329 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if 0 |
| Parser | asm |

## Signature

```nasm
cProc GetProfileInt,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc GetProfileInt,<PUBLIC,FAR>,<si,di>
	parmD	section
	parmD	keyword
	parmW	defint
cBegin
	cCall	MISCMapDStoDATA 	; point at data segment
	ReSetKernelDS

	cCall	SetDefaultPro

	cCall	GetString, <section,keyword>

; DX:AX contains pointer to return string
; CX is the length of the string, -1 if none

	mov	si,ax			; save pointer offset
	mov	ax,defint		; if so, return default integer
	cmp	cx,-1			; was there no string?
	jz	intdone			; if none, use default
	push	ds			; save DS
	mov	ds,dx			; DS:SI has string

; AtoI function, CX has count of characters, AX is result, DS:SI is string.

	xor	ax,ax
AtoI:	mov	dx,10
	mov	bl,[si]
	sub	bl,'0'
	jc	AtoIDone
	cmp	bl,10
	jnc	AtoIDone
	inc	si
	mul	dx
	xor	bh,bh
	add	ax,bx
	loop	AtoI
AtoIdone:
	pop	ds			; restore DS
intdone:
	push	ax
	call	UnlockBuffer
	pop	ax			; get result to return
cEnd
```
## Description

- **Inferred:** 43 lines of masm-win assembly. The body contains 4 call/jump instructions and references 9 registers.
- Calls: MISCMapDStoDATA, SetDefaultPro, GetString, UnlockBuffer.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `section` | `DWORD` | **Inferred:** declared with `parmD	section`, a stack argument. |
| `keyword` | `DWORD` | **Inferred:** declared with `parmD	keyword`, a stack argument. |
| `defint` | `WORD` | **Inferred:** declared with `parmW	defint`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 3 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 3 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BH, BL, BX, CX, DI, DS, DX, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 77 | import | confirmed |
| [GetPrivateProfileInt](/functions/win31-core-kernel/getprivateprofileint-a431afde) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1407 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 77
externFP lrusweep
externFP GetExePtr
externFP GetProfileInt
externFP GetPrivateProfileString
externFP GetPrivateProfileInt
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1407
	cCall	ForcePrivatePro,<ss,si,lpFile>
	cCall	SetPrivatePro,<ss,si>
	cCall	GetProfileInt,<section, keyword, defint>
	cCall	ResetPrivatePro
cEnd
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MISCMapDStoDATA](/functions/win31-core-kernel/miscmapdstodata-97a72373) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 292 | call | confirmed |
| [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 295 | call | confirmed |
| [GetString](/functions/win31-core-kernel/getstring-e0ced38d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 297 | call | confirmed |
| [UnlockBuffer](/functions/win31-core-kernel/unlockbuffer-c6e4f2e0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 327 | call | confirmed |

## Related functions

- [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) — WIN31/CORE/KERNEL/USERPRO.ASM
- [SetPrivatePro](/functions/win31-core-kernel/setprivatepro-6abda337) — WIN31/CORE/KERNEL/USERPRO.ASM
- [ResetPrivatePro](/functions/win31-core-kernel/resetprivatepro-53406fac) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetKeys](/functions/win31-core-kernel/getkeys-e18f93fb) — WIN31/CORE/KERNEL/USERPRO.ASM
- [FindSection](/functions/win31-core-kernel/findsection-55749aee) — WIN31/CORE/KERNEL/USERPRO.ASM
- [FindKey](/functions/win31-core-kernel/findkey-4b032370) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetString](/functions/win31-core-kernel/getstring-e0ced38d) — WIN31/CORE/KERNEL/USERPRO.ASM
- [BufferInit](/functions/win31-core-kernel/bufferinit-63aa0855) — WIN31/CORE/KERNEL/USERPRO.ASM
- [strlen](/functions/win31-core-kernel/strlen-a4115b89) — WIN31/CORE/KERNEL/USERPRO.ASM
- [strcmpi](/functions/win31-core-kernel/strcmpi-79a493b9) — WIN31/CORE/KERNEL/USERPRO.ASM
- [WriteProfileString](/functions/win31-core-kernel/writeprofilestring-ec859391) — WIN31/CORE/KERNEL/USERPRO.ASM
- [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetPrivateProfileInt](/functions/win31-core-kernel/getprivateprofileint-a431afde) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetPrivateProfileString](/functions/win31-core-kernel/getprivateprofilestring-5fdf8d11) — WIN31/CORE/KERNEL/USERPRO.ASM
- [WritePrivateProfileString](/functions/win31-core-kernel/writeprivateprofilestring-c525c299) — WIN31/CORE/KERNEL/USERPRO.ASM

There are 4 more functions in [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
