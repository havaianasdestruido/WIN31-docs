---
title: "IsDBCSLeadByte (KERNEL)"
description: "IsDBCSLeadByte is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 391) that tests a condition and returns a boolean."
keywords:
  - "IsDBCSLeadByte"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/isdbcsleadbyte-1e277b1e"
sidebar_label: "IsDBCSLeadByte"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IsDBCSLeadByte is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 391) that tests a condition and returns a boolean.\",\"headline\":\"IsDBCSLeadByte (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IsDBCSLeadByte, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isdbcsleadbyte-1e277b1e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isdbcsleadbyte-1e277b1e\",\"name\":\"IsDBCSLeadByte\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IsDBCSLeadByte\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IsDBCSLeadByte

IsDBCSLeadByte is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 391) that tests a condition and returns a boolean.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LSTRING.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LSTRING.ASM#L391) |
| Lines | 391-419 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IsDBCSLeadByte,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	IsDBCSLeadByte,<PUBLIC,FAR>
;	parmW	char	ss:[bx+04]
cBegin	nogen
ifdef DBCS
	mov	bx,sp
	push	ds
	SetKernelDS
;;	push	di
;;
;;	mov	ax,ss:[bx+04]
;;	call	MyIsDBCSLeadByte
;;	jnc	id1
;;	xor	ax,ax
;;	jmp	idx
;;id1:	mov	ax,1
;;idx:
;;
;;	pop	di
	mov	al, byte ptr ss:[bx+4]
	mov	bx, offset fDBCSLeadTable
	xlat
	xor	ah,ah
	pop	ds
	UnSetKernelDS
else
	xor	ax,ax
endif
	ret	2
cEnd	nogen
```
## Description

- **Inferred:** 29 lines of masm-win assembly. The body contains 0 call/jump instructions and references 8 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AL, AX, BX, DI, DS, SP, SS |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [lstrfinish](/functions/win31-core-kernel/lstrfinish-671d6ef0) — WIN31/CORE/KERNEL/LSTRING.ASM
- [lstrcpyn](/functions/win31-core-kernel/lstrcpyn-c69eae87) — WIN31/CORE/KERNEL/LSTRING.ASM
- [lstrncpy](/functions/win31-core-kernel/lstrncpy-81c072eb) — WIN31/CORE/KERNEL/LSTRING.ASM
- [AnsiUpper](/functions/win31-core-kernel/ansiupper-c7b15f3d) — WIN31/CORE/KERNEL/LSTRING.ASM
- [AnsiLower](/functions/win31-core-kernel/ansilower-47b8c354) — WIN31/CORE/KERNEL/LSTRING.ASM
- [AnsiPrev](/functions/win31-core-kernel/ansiprev-febd8e24) — WIN31/CORE/KERNEL/LSTRING.ASM
- [AnsiNext](/functions/win31-core-kernel/ansinext-6dc598b9) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyUpper](/functions/win31-core-kernel/myupper-63cdc11c) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyLower](/functions/win31-core-kernel/mylower-21249520) — WIN31/CORE/KERNEL/LSTRING.ASM
- [GetDBCSEnv](/functions/win31-core-kernel/getdbcsenv-200acbac) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSLeadByte](/functions/win31-core-kernel/farmyisdbcsleadbyte-f303f0a2) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyIsDBCSTrailByte](/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSTrailByte](/functions/win31-core-kernel/farmyisdbcstrailbyte-227375f8) — WIN31/CORE/KERNEL/LSTRING.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
