---
title: "ttywrite (KERNEL)"
description: "ttywrite is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 1742) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ttywrite"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/ttywrite-3e38041c"
sidebar_label: "ttywrite"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ttywrite is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 1742) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ttywrite (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ttywrite, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ttywrite-3e38041c\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ttywrite-3e38041c\",\"name\":\"ttywrite\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ttywrite\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ttywrite

ttywrite is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 1742) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDBOOT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDBOOT.ASM#L1742) |
| Lines | 1742-1762 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	ttywrite,<PUBLIC,NEAR,NODATA>, <ds, si>
```
## Full definition

```nasm
cProc	ttywrite,<PUBLIC,NEAR,NODATA>, <ds, si>
	parmD	s
cBegin
;	cCall	lstrlen,<s>
;	mov	cx, ax
;	lds	bx, s
;	mov	bx,1
;	mov	ah,40h
;	int	21h
	lds	si, s
	cld
	mov	ah, 2
tty1:
	lodsb
	mov	dl, al
	or	dl, dl
	jz	tty2
	int	21h
	jmps	tty1
tty2:
cEnd
```
## Description

- **Inferred:** 21 lines of masm-win assembly. The body contains 0 call/jump instructions and references 8 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `s` | `DWORD` | **Inferred:** declared with `parmD	s`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 2 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 2 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR, NODATA |
| Registers referenced | AH, AL, AX, BX, CX, DL, DS, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1770 | call | confirmed |
| [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1772 | call | confirmed |
| [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1774 | call | confirmed |
| [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1775 | call | confirmed |
| [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1777 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1770
	cCall	TextMode
	mov	bx, dataoffset szCRLF
	cCall	ttywrite, dsbx
	mov	bx, dataoffset szCRLF
	cCall	ttywrite, dsbx
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1772
	cCall	ttywrite, dsbx
	mov	bx, dataoffset szCRLF
	cCall	ttywrite, dsbx
	mov	bx, dataoffset szBootLoad
	cCall	ttywrite, dsbx
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1774
	cCall	ttywrite, dsbx
	mov	bx, dataoffset szBootLoad
	cCall	ttywrite, dsbx
	cCall	ttywrite, s
	mov	bx, dataoffset szCRLF
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1775
	mov	bx, dataoffset szBootLoad
	cCall	ttywrite, dsbx
	cCall	ttywrite, s
	mov	bx, dataoffset szCRLF
	cCall	ttywrite, dsbx
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1777
	cCall	ttywrite, s
	mov	bx, dataoffset szCRLF
	cCall	ttywrite, dsbx
cEnd
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [new_code](/functions/win31-core-kernel/new-code-7371a3f7) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootTraceChar](/functions/win31-core-kernel/boottracechar-904da71a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadNewExe](/functions/win31-core-kernel/loadnewexe-1caa7dc4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootDone](/functions/win31-core-kernel/bootdone-6a749c8a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [check_TEMP](/functions/win31-core-kernel/check-temp-a99dc104) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [get_windir](/functions/win31-core-kernel/get-windir-67cdc0ba) — WIN31/CORE/KERNEL/LDBOOT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
