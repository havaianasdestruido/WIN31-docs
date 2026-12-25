---
title: "strlen (KERNEL)"
description: "strlen is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 941) that performs a specific step of the subsystem it belongs to."
keywords:
  - "strlen"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/strlen-a4115b89"
sidebar_label: "strlen"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"strlen is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 941) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"strlen (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"strlen, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/strlen-a4115b89\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/strlen-a4115b89\",\"name\":\"strlen\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"strlen\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# strlen

strlen is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 941) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/USERPRO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/USERPRO.ASM#L941) |
| Lines | 941-967 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if 0 |
| Parser | asm |

## Signature

```nasm
strlen	PROC	NEAR
```
## Full definition

```nasm
strlen	PROC	NEAR
ifdef DBCS				;Apr.26,1990 by AkiraK
; Space, Carridge Return, NULL are never in lead byte of DBCS.
; So, we don't need to enable here.
endif
	push	ax			; Save ax
	mov	cx,di			; cx = start of string
	dec	di
str1:	inc	di			; Search for CR or NULL
	mov	al,es:[di]		;  AL has CR or NULL
	cmp	al,CARRETURN
	ja	str1
str2:	dec	di			; Remove trailing blanks
	cmp	di,cx			; Check for start of string
	jb	str3
	cmp	byte ptr es:[di],SPACE
	jz	str2
str3:	inc	di			; Restore CR or NULL
	cmp	es:[di],al
	jz	maybe_in_code
	mov	es:[di],al
maybe_in_code:
	neg	cx
	add	cx,di
	pop	ax			; Restore ax
	ret
strlen	ENDP
```
## Description

- **Inferred:** 27 lines of masm-win assembly. The body contains 0 call/jump instructions and references 5 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the PROC convention used by this file.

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
| Convention | MASM PROC: NEAR, PUBLIC |
| Attributes | NEAR, PUBLIC |
| Registers referenced | AL, AX, CX, DI, ES |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 424 | call | confirmed |
| [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 598 | call | confirmed |
| [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 412 | call | confirmed |
| [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 425 | call | confirmed |
| [WriteProfileString](/functions/win31-core-kernel/writeprofilestring-ec859391) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1234 | call | confirmed |
| [WriteProfileString](/functions/win31-core-kernel/writeprofilestring-ec859391) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1274 | call | confirmed |
| [WriteProfileString](/functions/win31-core-kernel/writeprofilestring-ec859391) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1292 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 424
   	   		   /* First case: no segment specified; e.g. format of
   			         arg would be "user" */
            		if (nArgSep == strlen(module_table[j]) ||
                           module_table[j][nArgSep+1] == '\0')
            			pms->segno = -1;
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 598
	pch = (BYTE *) memcpy(pchOut, pch, cch) + cch;

   if((len = strlen(pchOut)) < 2)
      return (-1);
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 412
	les	di,defString		; DI = front of string
ifdef DBCS				;Apr.26,1990 by AkiraK
	call	strlen			; CX = strlen, di = end of string
	;get last character behind terminater
	push	si
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 425
	pop	si
else
	call	strlen			; CX = strlen, di = end of string
	mov	al,es:[di-1]		; AL = last character of string
endif
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1234
	call	WriteCheck
	les	di,section
	call	strlen
	lds	dx,section
	call	WriteCheck
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1274

	les	di,keyword
	call	strlen
	lds	dx,keyword
	call	WriteCheck
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1292
WPS15a:
	les	di,result
	call	strlen
	lds	dx,result
	call	WriteCheck
```

## Calls

No call to another indexed function was detected in the body.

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
- [strcmpi](/functions/win31-core-kernel/strcmpi-79a493b9) — WIN31/CORE/KERNEL/USERPRO.ASM
- [WriteProfileString](/functions/win31-core-kernel/writeprofilestring-ec859391) — WIN31/CORE/KERNEL/USERPRO.ASM
- [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetPrivateProfileInt](/functions/win31-core-kernel/getprivateprofileint-a431afde) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetPrivateProfileString](/functions/win31-core-kernel/getprivateprofilestring-5fdf8d11) — WIN31/CORE/KERNEL/USERPRO.ASM
- [WritePrivateProfileString](/functions/win31-core-kernel/writeprivateprofilestring-c525c299) — WIN31/CORE/KERNEL/USERPRO.ASM

There are 4 more functions in [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
