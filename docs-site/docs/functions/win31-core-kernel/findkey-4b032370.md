---
title: "FindKey (KERNEL) (USERPRO.ASM)"
description: "FindKey is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 616) that searches for an entry. Signature, definition, callers and call sites for…"
keywords:
  - "FindKey"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/findkey-4b032370"
sidebar_label: "FindKey"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FindKey is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 616) that searches for an entry. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"FindKey (KERNEL) (USERPRO.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FindKey, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findkey-4b032370\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/findkey-4b032370\",\"name\":\"FindKey\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FindKey\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FindKey

FindKey is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 616) that searches for an entry.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/USERPRO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/USERPRO.ASM#L616) |
| Lines | 616-645 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if 0 |
| Parser | asm |

## Signature

```nasm
cProc FindKey, <PUBLIC, NEAR>
```
## Full definition

```nasm
cProc FindKey, <PUBLIC, NEAR>
	parmD	keyword
cBegin

	mov	ax, SEG_keyword
	or	ax, OFF_keyword		; Do we have something to look for?
	jz	FK_NoMatch
FK_Next:
	mov	al,es:[di]
	or	al,al
	jz	FK_NoMatch
	cmp	al,SECT_LEFT
	jz	FK_NoMatch

	lds	si,keyword
	mov	bl,'='			; term on =.
	call	strcmpi			; case insensitive compare, term on 0
	je	FK_Found		; es:di has result string

	ScanTo	LINEFEED
	jmp	FK_Next

FK_NoMatch:
	stc
	jmps	FK_Done
FK_Found:
	clc
FK_Done:

cEnd
```
## Description

- **Inferred:** 30 lines of masm-win assembly. The body contains 1 call/jump instructions and references 6 registers.
- Calls: strcmpi.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `keyword` | `DWORD` | **Inferred:** declared with `parmD	keyword`, a stack argument. |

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
| Registers referenced | AL, AX, BL, DI, ES, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetString](/functions/win31-core-kernel/getstring-e0ced38d) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 666 | call | confirmed |
| [WriteProfileString](/functions/win31-core-kernel/writeprofilestring-ec859391) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1138 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 666
	cCall	FindSection, <section>	; Look for the section
	jc	NoMatch
	cCall	FindKey, <key>
	jnc	HaveKey
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1138
	jmps	WPS9
WPS2:
	cCall	FindKey, <keyword>
	jnc	WPS7
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [strcmpi](/functions/win31-core-kernel/strcmpi-79a493b9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 632 | call | confirmed |

## Related functions

- [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) — WIN31/CORE/KERNEL/USERPRO.ASM
- [SetPrivatePro](/functions/win31-core-kernel/setprivatepro-6abda337) — WIN31/CORE/KERNEL/USERPRO.ASM
- [ResetPrivatePro](/functions/win31-core-kernel/resetprivatepro-53406fac) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetProfileInt](/functions/win31-core-kernel/getprofileint-250ed264) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetKeys](/functions/win31-core-kernel/getkeys-e18f93fb) — WIN31/CORE/KERNEL/USERPRO.ASM
- [FindSection](/functions/win31-core-kernel/findsection-55749aee) — WIN31/CORE/KERNEL/USERPRO.ASM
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
