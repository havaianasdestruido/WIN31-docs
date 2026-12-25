---
title: "IGetSystemDirectory (KERNEL)"
description: "IGetSystemDirectory is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1698) that retrieves a value. Signature, definition, callers and call…"
keywords:
  - "IGetSystemDirectory"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/igetsystemdirectory-49afd0f5"
sidebar_label: "IGetSystemDirectory"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGetSystemDirectory is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1698) that retrieves a value. Signature, definition, callers and call\\u2026\",\"headline\":\"IGetSystemDirectory (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGetSystemDirectory, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetsystemdirectory-49afd0f5\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igetsystemdirectory-49afd0f5\",\"name\":\"IGetSystemDirectory\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGetSystemDirectory\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGetSystemDirectory

IGetSystemDirectory is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1698) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/USERPRO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/USERPRO.ASM#L1698) |
| Lines | 1698-1740 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGetSystemDirectory,<PUBLIC,FAR>,<di,si>
```
## Full definition

```nasm
cProc	IGetSystemDirectory,<PUBLIC,FAR>,<di,si>
	parmD	lpBuf
	parmW	cbBuffer
cBegin
	cCall	MISCMapDStoDATA 	; point at data segment
	ResetKernelDS
	mov	cx,cBytesSysDir
	lds	si,lpSystemDir
	inc	cx			; Room for NULL
	mov	ax, cx
	cmp	cx, 3			; Just 3 bytes implies <drive>:
	jne	gsd_notroot
ifdef DBCS				;Apr.26,1990 by AkiraK
	mov	al,ds:[si+0]		;Make sure the 1st byte is not
	call	FarMyIsDBCSLeadByte	; DBCS lead byte.
	jnc	gsd_notroot
endif
	cmp	byte ptr ds:[si+1], ':'	; Make sure
	jne	gsd_notroot
	inc	ax			; Allow for \
gsd_notroot:
	cmp	ax,cbBuffer		; is there enough room in buffer?
	ja	gsd_exit
	dec	cx			; don't copy null
	les	di,lpBuf
	cld
	rep	movsb
	mov	es:[di],cl
	dec	ax			; return number of bytes in string
	cmp	ax, 3
	jne	gsd_exit
	mov	di, word ptr lpBuf	; Get pointer to dest again
ifdef DBCS				;Apr.26,1990 by AkiraK
	mov	al,ds:[di+0]		;Make sure the 1st byte is not
	call	FarMyIsDBCSLeadByte	; DBCS lead byte.
	jnc	gsd_exit
endif
	cmp	byte ptr es:[di+1], ':'
	jne	gsd_exit
	mov	byte ptr es:[di+2], '\'
	mov	byte ptr es:[di+3], cl
gsd_exit:
cEnd
```
## Description

- **Inferred:** 43 lines of masm-win assembly. The body contains 3 call/jump instructions and references 8 registers.
- Calls: MISCMapDStoDATA, MyIsDBCSLeadByte.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpBuf` | `DWORD` | **Inferred:** declared with `parmD	lpBuf`, a stack argument. |
| `cbBuffer` | `WORD` | **Inferred:** declared with `parmW	cbBuffer`, a stack argument. |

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

**Inferred:** 7 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, CL, CX, DI, DS, ES, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MISCMapDStoDATA](/functions/win31-core-kernel/miscmapdstodata-97a72373) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1702 | call | confirmed |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1712 | call | confirmed |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1732 | call | confirmed |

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
