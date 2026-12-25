---
title: "GetProfileString (KERNEL)"
description: "GetProfileString is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 366) that retrieves a value. Signature, definition, callers and call sites…"
keywords:
  - "GetProfileString"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getprofilestring-d6c8bf53"
sidebar_label: "GetProfileString"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetProfileString is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 366) that retrieves a value. Signature, definition, callers and call sites\\u2026\",\"headline\":\"GetProfileString (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetProfileString, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getprofilestring-d6c8bf53\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getprofilestring-d6c8bf53\",\"name\":\"GetProfileString\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetProfileString\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetProfileString

GetProfileString is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 366) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/USERPRO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/USERPRO.ASM#L366) |
| Lines | 366-466 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if 0 |
| Parser | asm |

## Signature

```nasm
cProc GetProfileString,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc GetProfileString,<PUBLIC,FAR>,<si,di>
	parmD	section
	parmD	keyword
	parmD	defString
	parmD	resString
	parmW	cchMax
cBegin
	cCall	MISCMapDStoDATA 	; point at data segment
	ReSetKernelDS

	cCall	SetDefaultPro

if KDEBUG
	mov	dx, off_defString
	or	dx, seg_defString	; Catch those NULL pointers
	jnz	ok_def
	mkerror	ERR_BADDEFAULT,<GetProfileString: NULL lpDefault>,dx,dx
ok_def:
endif
	mov	ax,off_keyword
	mov	dx,seg_keyword
	or	ax,dx
	jnz	GPS_Normal
	cCall	GetKeys,<section,resString,cchMax>

; Carry if the section not found, AX has length of "string".

	jnc	GPS_End
	jmps	GPS_DefString

GPS_Normal:
	cCall	GetString,<section,keyword>

; DX:AX contains pointer to return string
; CX has length, -1 if string not found

	cmp	cx,-1			; see if there is any string
	jz	GPS_DefString
	mov	SEG_defstring,dx
	mov	OFF_defstring,ax
GPS_DefString:
	xor	ax, ax			; Stupid bug fixed.
	cmp	SEG_defstring, 0
	je	GPS_End			; Save us from the GP fault
	les	di,defString		; DI = front of string
ifdef DBCS				;Apr.26,1990 by AkiraK
	call	strlen			; CX = strlen, di = end of string
	;get last character behind terminater
	push	si
	les	si,defString		; SI = front of string
gps_dbcs_l1:
	mov	al,es:[si]
	call	FarMyIsDBCSLeadByte
	cmc
	adc	si,1
	cmp	si,di
	jb	gps_dbcs_l1
	pop	si
else
	call	strlen			; CX = strlen, di = end of string
	mov	al,es:[di-1]		; AL = last character of string
endif
	les	di,defString		; DI = front of string

					; Strip off single and double quotes
	cmp	cx,2			; strlen < 2?
	jb	strdone			; yes, skip
	mov	ah,es:[di]		; AH = first character in the string
	cmp	ah,al			; first char = last char?
	jnz	strdone			; if no match, then no quotes
	cmp	al,"'"
	jz	strq
	cmp	al,'"'
	jnz	strdone
strq:	sub	cx,2			; string is really two smaller
	inc	di			; and starts here
strdone:

; CX now has length of return string, use it for copying.

	mov	dx,cchMax
	dec	dx
	cmp	cx,dx
	jbe	GPS1
	mov	cx,dx
GPS1:
	push	ds			; save DS
	push	es
	pop	ds
	mov	si,di			; ds:si has string
	push	cx			; save length for return
	les	di,ResString
	rep	movsb			; copy string
	mov	byte ptr es:[di], 0	; null terminate
	pop	ax
	pop	ds			; restore DS
GPS_End:
	push	ax
	call	UnlockBuffer
	pop	ax			; get length of returned string
cEnd
```
## Description

- **Inferred:** 101 lines of masm-win assembly. The body contains 8 call/jump instructions and references 9 registers.
- Calls: MISCMapDStoDATA, SetDefaultPro, GetKeys, GetString, strlen, MyIsDBCSLeadByte, UnlockBuffer.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `section` | `DWORD` | **Inferred:** declared with `parmD	section`, a stack argument. |
| `keyword` | `DWORD` | **Inferred:** declared with `parmD	keyword`, a stack argument. |
| `defString` | `DWORD` | **Inferred:** declared with `parmD	defString`, a stack argument. |
| `resString` | `DWORD` | **Inferred:** declared with `parmD	resString`, a stack argument. |
| `cchMax` | `WORD` | **Inferred:** declared with `parmW	cchMax`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 12 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 12 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AL, AX, CX, DI, DS, DX, ES, SI |
| Push / pop | 5 / 5 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/MISCAPI.ASM](/files/win31-core-kernel/miscapi-asm-cb24f2b0) | 13 | import | confirmed |
| [SetAppCompatFlags](/functions/win31-core-kernel/setappcompatflags-457e1ec8) | [WIN31/CORE/KERNEL/MISCAPI.ASM](/files/win31-core-kernel/miscapi-asm-cb24f2b0) | 425 | call | confirmed |
| [GetPrivateProfileString](/functions/win31-core-kernel/getprivateprofilestring-5fdf8d11) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1460 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/MISCAPI.ASM, line 13
externFP GlobalDOSAlloc
externFP GlobalDOSFree
externFP GetProfileString

DataBegin
```

```nasm
; File: WIN31/CORE/KERNEL/MISCAPI.ASM, line 425
        push    12

	call	GetProfileString
	cwd
	or	ax, ax
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1460
	cCall	ForcePrivatePro,<ss,si,lpFile>
	cCall	SetPrivatePro,<ss,si>
	cCall	GetProfileString,<section,keyword,defString,resString,cchMax>
	cCall	ResetPrivatePro
cEnd
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MISCMapDStoDATA](/functions/win31-core-kernel/miscmapdstodata-97a72373) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 373 | call | confirmed |
| [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 376 | call | confirmed |
| [GetKeys](/functions/win31-core-kernel/getkeys-e18f93fb) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 389 | call | confirmed |
| [GetString](/functions/win31-core-kernel/getstring-e0ced38d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 397 | call | confirmed |
| [strlen](/functions/win31-core-kernel/strlen-a4115b89) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 412 | call | confirmed |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 418 | call | confirmed |
| [strlen](/functions/win31-core-kernel/strlen-a4115b89) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 425 | call | confirmed |
| [UnlockBuffer](/functions/win31-core-kernel/unlockbuffer-c6e4f2e0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 464 | call | confirmed |

## Related functions

- [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) — WIN31/CORE/KERNEL/USERPRO.ASM
- [SetPrivatePro](/functions/win31-core-kernel/setprivatepro-6abda337) — WIN31/CORE/KERNEL/USERPRO.ASM
- [ResetPrivatePro](/functions/win31-core-kernel/resetprivatepro-53406fac) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetProfileInt](/functions/win31-core-kernel/getprofileint-250ed264) — WIN31/CORE/KERNEL/USERPRO.ASM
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
