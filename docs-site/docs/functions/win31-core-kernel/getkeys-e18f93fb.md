---
title: "GetKeys (KERNEL)"
description: "GetKeys is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 468) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "GetKeys"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getkeys-e18f93fb"
sidebar_label: "GetKeys"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetKeys is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 468) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"GetKeys (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetKeys, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getkeys-e18f93fb\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getkeys-e18f93fb\",\"name\":\"GetKeys\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetKeys\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetKeys

GetKeys is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 468) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/USERPRO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/USERPRO.ASM#L468) |
| Lines | 468-582 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if 0 |
| Parser | asm |

## Signature

```nasm
cProc GetKeys,<PUBLIC,NEAR>,<si,di,ds>
```
## Full definition

```nasm
cProc GetKeys,<PUBLIC,NEAR>,<si,di,ds>
	parmD	section
	parmD	resstr
	parmW	cchMax
cBegin

	xor	di,di			; make sure buffer is ready
	call	BufferInit

; DX:AX has buffer address, NULL if it didn't work.

	mov	di,ax			; save offset
	or	ax,dx			; see if no address
ifdef DBCS
	jnz	skip1
	jmp	GetKeysNone		; if no address, done
skip1:
else
	jz	GetKeysNone		; if no address, done
endif
	dec	cchMax			; Leave room for terminating null byte
	mov	es,dx

	cCall	FindSection, <section>
	jc	GetKeysNone

	lds	si,resstr
	xor	dx,dx
GK3:					; Key name loop
	mov	bx,di
GK3a:
	mov	al,es:[di]
ifdef DBCS				;Apr.26,1990 by AkiraK
	call	FarMyIsDBCSLeadByte
	cmc				;if the char is lead byte of DBCS,
	adc	di,1			; then di += 2 else di += 1
else
	inc	di
endif
	cmp	al,'='
	je	GK3c
	cmp	al,LINEFEED		; Ignore lines without =
	je	GK3
	cmp	al,SECT_LEFT		; Done if it's a section header
	je	GK4
	or	al,al			; or null.
	jnz	GK3a
	jmps	GK4
GK3c:
	mov	di,bx
GK3d:
	mov	al,es:[di]
	inc	di
	cmp	al,'='
	jne	GK3e
	xor	al,al
GK3e:
	mov	[si],al
	inc	dx
	inc	si
	cmp	dx,cchMax
	jb	GK3f
	dec	si
	dec	dx
GK3f:
ifdef DBCS				;Apr.26,1990 by AkiraK
	call	FarMyIsDBCSLeadByte
	jc	GK3_s1
	mov	al,es:[di]
	inc	di

	mov	[si],al
	inc	dx
	inc	si
	cmp	dx,cchMax
	jb	GK3f2
	dec	si
	dec	dx
GK3f2:

GK3_s1:
endif
	or	al,al
	jnz	GK3d
	ScanTo	LINEFEED
	jmp	GK3

GetKeysNone:
	stc
	jmps	GetKeysDone

GK4:
	mov	byte ptr [si], 0	; Terminating null
	or	dx, dx			; No extra zapping if nothing found
	jz	GK4x
ifdef DBCS				;Apr.26,1990 by AkiraK
	push	dx

	cCall	AnsiPrev,<resstr,ds,si>
	mov	si,ax
	mov	byte ptr [si], 0
	mov	byte ptr [si+1], 0

	pop	dx
else
	mov	byte ptr [si-1], 0	; [si-1] already zero unless we hit
					; cchMax above in which case, we must
					; zap the previous character.
endif
GK4x:
	mov	ax,dx
	clc

GetKeysDone:
cEnd
```
## Description

- **Inferred:** 115 lines of masm-win assembly. The body contains 5 call/jump instructions and references 8 registers.
- Calls: BufferInit, FindSection, MyIsDBCSLeadByte, AnsiPrev.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `section` | `DWORD` | **Inferred:** declared with `parmD	section`, a stack argument. |
| `resstr` | `DWORD` | **Inferred:** declared with `parmD	resstr`, a stack argument. |
| `cchMax` | `WORD` | **Inferred:** declared with `parmW	cchMax`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 17 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 17 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BX, DI, DS, DX, ES, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 389 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 389
	or	ax,dx
	jnz	GPS_Normal
	cCall	GetKeys,<section,resString,cchMax>

; Carry if the section not found, AX has length of "string".
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [BufferInit](/functions/win31-core-kernel/bufferinit-63aa0855) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 475 | call | confirmed |
| [FindSection](/functions/win31-core-kernel/findsection-55749aee) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 491 | call | confirmed |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 501 | call | confirmed |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 534 | call | confirmed |
| [AnsiPrev](/functions/win31-core-kernel/ansiprev-febd8e24) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 566 | call | confirmed |

## Related functions

- [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) — WIN31/CORE/KERNEL/USERPRO.ASM
- [SetPrivatePro](/functions/win31-core-kernel/setprivatepro-6abda337) — WIN31/CORE/KERNEL/USERPRO.ASM
- [ResetPrivatePro](/functions/win31-core-kernel/resetprivatepro-53406fac) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetProfileInt](/functions/win31-core-kernel/getprofileint-250ed264) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) — WIN31/CORE/KERNEL/USERPRO.ASM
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
