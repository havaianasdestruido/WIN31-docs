---
title: "SetPrivatePro (KERNEL)"
description: "SetPrivatePro is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 175) that stores a value. Signature, definition, callers and call sites for…"
keywords:
  - "SetPrivatePro"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/setprivatepro-6abda337"
sidebar_label: "SetPrivatePro"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetPrivatePro is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 175) that stores a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"SetPrivatePro (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SetPrivatePro, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setprivatepro-6abda337\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setprivatepro-6abda337\",\"name\":\"SetPrivatePro\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SetPrivatePro\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SetPrivatePro

SetPrivatePro is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 175) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/USERPRO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/USERPRO.ASM#L175) |
| Lines | 175-222 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if 0 |
| Parser | asm |

## Signature

```nasm
cProc	SetPrivatePro,<PUBLIC,NEAR>,<di>
```
## Full definition

```nasm
cProc	SetPrivatePro,<PUBLIC,NEAR>,<di>
	parmD	lpszProfile
	localV	NewFileBuf, 80h
cBegin
ifndef PHILISAWEENIE
	mov	si, [hPBuffer]
	mov	[hBuffer], si
else
	cmp	fUserPro, PROWASPRIVATE
	jne	SPP_SetIt
endif
	les	di,lpszProfile
	test	fBooting,1
	jnz	spr_booting
	smov	es, ss
	lea	di, NewFileBuf
	mov	byte ptr es:[di.opFile], 0	; Zap junk on stack
	mov	ax,OF_EXIST			; OF_EXIST searches path!
	cCall	OpenFile,<lpszProfile,es,di,ax>
	lea	di, [di.opFile]
spr_booting:
	lea	si, [PrivateProBuf]
	xor	cx, cx
	mov	cl, [si.opLen]
	lea	si, [si.opFile]
	sub	cx, 8
	cld
ifndef PHILISAWEENIE
	test	fBooting, 1
	jz	@F
	xor	bl, bl			; Terminate on null
	call	strcmpi
	je	SPP_KeepBuffer
	jmps	SPP_SetIt
@@:
endif
	rep	cmpsb
	je	SPP_KeepBuffer
SPP_SetIt:
	mov	si,[hBuffer]
	call	FreeBuffer		; free up any buffer we may have
SPP_KeepBuffer:
	mov	fUserPro, PROPRIVATE
	mov	ax, lpszProfile.off
	mov	[lpszUserPro].off, ax
	mov	ax, lpszProfile.sel
	mov	[lpszUserPro].sel, ax
cEnd
```
## Description

- **Inferred:** 48 lines of masm-win assembly. The body contains 2 call/jump instructions and references 8 registers.
- Calls: strcmpi, FreeBuffer.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpszProfile` | `DWORD` | **Inferred:** declared with `parmD	lpszProfile`, a stack argument. |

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, CL, CX, DI, ES, SI, SS |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetPrivateProfileInt](/functions/win31-core-kernel/getprivateprofileint-a431afde) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1406 | call | confirmed |
| [GetPrivateProfileString](/functions/win31-core-kernel/getprivateprofilestring-5fdf8d11) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1459 | call | confirmed |
| [WritePrivateProfileString](/functions/win31-core-kernel/writeprivateprofilestring-c525c299) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1508 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1406
	lea	si,Buffer
	cCall	ForcePrivatePro,<ss,si,lpFile>
	cCall	SetPrivatePro,<ss,si>
	cCall	GetProfileInt,<section, keyword, defint>
	cCall	ResetPrivatePro
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1459
	lea	si,Buffer
	cCall	ForcePrivatePro,<ss,si,lpFile>
	cCall	SetPrivatePro,<ss,si>
	cCall	GetProfileString,<section,keyword,defString,resString,cchMax>
	cCall	ResetPrivatePro
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1508
	lea	si,Buffer
	cCall	ForcePrivatePro,<ss,si,lpFile>
	cCall	SetPrivatePro,<ss,si>
	cCall	WriteProfileString,<section, keyword, result>
	cCall	ResetPrivatePro
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [strcmpi](/functions/win31-core-kernel/strcmpi-79a493b9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 206 | call | confirmed |
| [FreeBuffer](/functions/win31-core-kernel/freebuffer-90de2631) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 215 | call | confirmed |

## Related functions

- [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) — WIN31/CORE/KERNEL/USERPRO.ASM
- [ResetPrivatePro](/functions/win31-core-kernel/resetprivatepro-53406fac) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetProfileInt](/functions/win31-core-kernel/getprofileint-250ed264) — WIN31/CORE/KERNEL/USERPRO.ASM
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
