---
title: "AnsiPrev (KERNEL)"
description: "AnsiPrev is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 285) that performs a specific step of the subsystem it belongs to."
keywords:
  - "AnsiPrev"
  - "asm label"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/ansiprev-febd8e24"
sidebar_label: "AnsiPrev"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"AnsiPrev is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 285) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"AnsiPrev (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"AnsiPrev, asm label, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ansiprev-febd8e24\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ansiprev-febd8e24\",\"name\":\"AnsiPrev\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"AnsiPrev\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# AnsiPrev

AnsiPrev is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 285) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LSTRING.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LSTRING.ASM#L285) |
| Lines | 285-285 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm label |
| Linkage | external (global label) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
AnsiPrev:
```
## Full definition

```nasm
AnsiPrev:
```
## Description

- **Inferred:** 1 lines of masm-win assembly. The body contains 0 call/jump instructions and references 0 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the label convention used by this file.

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
| Convention | Bare exported label; the caller must set up registers itself |
| Attributes | GLOBAL |
| Registers referenced | none recorded |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 22 | import | confirmed |
| [GetKeys](/functions/win31-core-kernel/getkeys-e18f93fb) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 566 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 22

ifdef DBCS				;Apr.26,1990 by AkiraK
externFP AnsiPrev
externFP FarMyIsDBCSLeadByte
endif
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 566
	push	dx

	cCall	AnsiPrev,<resstr,ds,si>
	mov	si,ax
	mov	byte ptr [si], 0
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [lstrfinish](/functions/win31-core-kernel/lstrfinish-671d6ef0) — WIN31/CORE/KERNEL/LSTRING.ASM
- [lstrcpyn](/functions/win31-core-kernel/lstrcpyn-c69eae87) — WIN31/CORE/KERNEL/LSTRING.ASM
- [lstrncpy](/functions/win31-core-kernel/lstrncpy-81c072eb) — WIN31/CORE/KERNEL/LSTRING.ASM
- [AnsiUpper](/functions/win31-core-kernel/ansiupper-c7b15f3d) — WIN31/CORE/KERNEL/LSTRING.ASM
- [AnsiLower](/functions/win31-core-kernel/ansilower-47b8c354) — WIN31/CORE/KERNEL/LSTRING.ASM
- [AnsiNext](/functions/win31-core-kernel/ansinext-6dc598b9) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyUpper](/functions/win31-core-kernel/myupper-63cdc11c) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyLower](/functions/win31-core-kernel/mylower-21249520) — WIN31/CORE/KERNEL/LSTRING.ASM
- [IsDBCSLeadByte](/functions/win31-core-kernel/isdbcsleadbyte-1e277b1e) — WIN31/CORE/KERNEL/LSTRING.ASM
- [GetDBCSEnv](/functions/win31-core-kernel/getdbcsenv-200acbac) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSLeadByte](/functions/win31-core-kernel/farmyisdbcsleadbyte-f303f0a2) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyIsDBCSTrailByte](/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSTrailByte](/functions/win31-core-kernel/farmyisdbcstrailbyte-227375f8) — WIN31/CORE/KERNEL/LSTRING.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
