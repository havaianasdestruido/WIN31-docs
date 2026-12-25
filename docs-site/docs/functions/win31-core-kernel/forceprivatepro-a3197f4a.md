---
title: "ForcePrivatePro (KERNEL)"
description: "ForcePrivatePro is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1534) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ForcePrivatePro"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/forceprivatepro-a3197f4a"
sidebar_label: "ForcePrivatePro"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ForcePrivatePro is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1534) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ForcePrivatePro (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ForcePrivatePro, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/forceprivatepro-a3197f4a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/forceprivatepro-a3197f4a\",\"name\":\"ForcePrivatePro\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ForcePrivatePro\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ForcePrivatePro

ForcePrivatePro is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1534) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/USERPRO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/USERPRO.ASM#L1534) |
| Lines | 1534-1610 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if 0 |
| Parser | asm |

## Signature

```nasm
cProc	ForcePrivatePro,<PUBLIC,NEAR>,<di,si,ds>
```
## Full definition

```nasm
cProc	ForcePrivatePro,<PUBLIC,NEAR>,<di,si,ds>
	parmD	lpDest
	parmD	lpSource
cBegin
ifdef DBCS				;Apr.26,1990 by AkiraK
	cld
	xor	ax,ax
	mov	bx,'/' shl 8 + '\'
	xor	dx,dx
	lds	si,lpSource		; first get length of string
	mov	cx,si
	mov	al,ds:[si]
	call	FarMyIsDBCSLeadByte
	jnc	fpp_s1
	cmp	byte ptr ds:[si].1,':'	; is it qualified with a drive?
	jnz	fpp_s1
	inc	dx
fpp_s1:

fpp_l1:
	lodsb
	or	al,al
	jz	fpp_got_length
	cmp	al,bh
	jz	fpp_qualified
	cmp	al,bl
	jz	fpp_qualified
fpp_s2:
	call	FarMyIsDBCSLeadByte
	jc	fpp_l1
	inc	si
	jmp	fpp_l1

fpp_qualified:
	inc	dx
	jmp	fpp_s2
else
	cld
	xor	ax,ax
	mov	bx,'/' shl 8 + '\'
	xor	dx,dx
	lds	si,lpSource		; first get length of string
	mov	cx,si
	cmp	byte ptr ds:[si].1,':'	; is it qualified with a drive?
	jnz	@F
	inc	dx
@@:	lodsb
	or	al,al
	jz	fpp_got_length
	cmp	al,bh
	jz	fpp_qualified
	cmp	al,bl
	jnz	@B
fpp_qualified:
	inc	dx
	jmp	@B
endif

fpp_got_length:
	sub	si,cx
	xchg	si,cx
	les	di,lpDest
	or	dx,dx
	jnz	fpp_copy_name
	push	cx
	cCall	MISCMapDStoDATA
	ResetKernelDS
	mov	cx,cBytesWinDir
	lds	si,lpWindowsDir
	rep	movsb
	mov	al,'\'
	stosb
	pop	cx
	lds	si,lpSource
fpp_copy_name:
	rep	movsb
cEnd
```
## Description

- **Inferred:** 77 lines of masm-win assembly. The body contains 3 call/jump instructions and references 10 registers.
- Calls: MyIsDBCSLeadByte, MISCMapDStoDATA.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpDest` | `DWORD` | **Inferred:** declared with `parmD	lpDest`, a stack argument. |
| `lpSource` | `DWORD` | **Inferred:** declared with `parmD	lpSource`, a stack argument. |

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BH, BL, BX, CX, DI, DS, DX, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetPrivateProfileInt](/functions/win31-core-kernel/getprivateprofileint-a431afde) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1405 | call | confirmed |
| [GetPrivateProfileString](/functions/win31-core-kernel/getprivateprofilestring-5fdf8d11) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1458 | call | confirmed |
| [WritePrivateProfileString](/functions/win31-core-kernel/writeprivateprofilestring-c525c299) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1507 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1405
	cCall	MISCMapDStoDATA 	; Safety
	lea	si,Buffer
	cCall	ForcePrivatePro,<ss,si,lpFile>
	cCall	SetPrivatePro,<ss,si>
	cCall	GetProfileInt,<section, keyword, defint>
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1458
	cCall	MISCMapDStoDATA 	; Safety
	lea	si,Buffer
	cCall	ForcePrivatePro,<ss,si,lpFile>
	cCall	SetPrivatePro,<ss,si>
	cCall	GetProfileString,<section,keyword,defString,resString,cchMax>
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1507
	cCall	MISCMapDStoDATA 	; Safety
	lea	si,Buffer
	cCall	ForcePrivatePro,<ss,si,lpFile>
	cCall	SetPrivatePro,<ss,si>
	cCall	WriteProfileString,<section, keyword, result>
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1546 | call | confirmed |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1562 | call | confirmed |
| [MISCMapDStoDATA](/functions/win31-core-kernel/miscmapdstodata-97a72373) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1599 | call | confirmed |

## Related functions

- [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) — WIN31/CORE/KERNEL/USERPRO.ASM
- [SetPrivatePro](/functions/win31-core-kernel/setprivatepro-6abda337) — WIN31/CORE/KERNEL/USERPRO.ASM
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

There are 4 more functions in [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
