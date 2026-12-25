---
title: "LoadFail (KERNEL)"
description: "LoadFail is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 1764) that loads data into memory. Signature, definition, callers and call sites for…"
keywords:
  - "LoadFail"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/loadfail-16b6e5c4"
sidebar_label: "LoadFail"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LoadFail is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 1764) that loads data into memory. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"LoadFail (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LoadFail, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/loadfail-16b6e5c4\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/loadfail-16b6e5c4\",\"name\":\"LoadFail\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LoadFail\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LoadFail

LoadFail is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 1764) that loads data into memory.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDBOOT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDBOOT.ASM#L1764) |
| Lines | 1764-1778 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	LoadFail,<PUBLIC,NEAR,NODATA>, <ds>
```
## Full definition

```nasm
cProc	LoadFail,<PUBLIC,NEAR,NODATA>, <ds>
	parmD	s
cBegin
	SetKernelDS
	cCall	TextMode
	mov	bx, dataoffset szCRLF
	cCall	ttywrite, dsbx
	mov	bx, dataoffset szCRLF
	cCall	ttywrite, dsbx
	mov	bx, dataoffset szBootLoad
	cCall	ttywrite, dsbx
	cCall	ttywrite, s
	mov	bx, dataoffset szCRLF
	cCall	ttywrite, dsbx
cEnd
```
## Description

- **Inferred:** 15 lines of masm-win assembly. The body contains 6 call/jump instructions and references 2 registers.
- Calls: TextMode, ttywrite.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `s` | `DWORD` | **Inferred:** declared with `parmD	s`, a stack argument. |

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
| Attributes | PUBLIC, NEAR, NODATA |
| Registers referenced | BX, DS |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2068 | call | confirmed |
| [LoadNewExe](/functions/win31-core-kernel/loadnewexe-1caa7dc4) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2130 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2068
	les	bx, lpBootApp
	krDebugOut DEB_ERROR, "BOOT: unable to load @ES:BX"
	cCall	LoadFail,<lpBootApp>

;	cmp	pDisableProc.sel,0	; Is there a USER around yet?
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2130
	krDebugOut DEB_ERROR, "Unable to load @DS:DI (#ax)"
lne4:
	cCall	LoadFail,dsdi
	mov	ax,1
	cCall	ExitKernel,<ax>
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [TextMode](/functions/win31-core-kernel/textmode-b73d8b57) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1768 | call | confirmed |
| [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1770 | call | confirmed |
| [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1772 | call | confirmed |
| [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1774 | call | confirmed |
| [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1775 | call | confirmed |
| [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1777 | call | confirmed |

## Related functions

- [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [new_code](/functions/win31-core-kernel/new-code-7371a3f7) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootTraceChar](/functions/win31-core-kernel/boottracechar-904da71a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadNewExe](/functions/win31-core-kernel/loadnewexe-1caa7dc4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootDone](/functions/win31-core-kernel/bootdone-6a749c8a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [check_TEMP](/functions/win31-core-kernel/check-temp-a99dc104) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [get_windir](/functions/win31-core-kernel/get-windir-67cdc0ba) — WIN31/CORE/KERNEL/LDBOOT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
