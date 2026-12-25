---
title: "LoadNewExe (KERNEL)"
description: "LoadNewExe is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 2084) that loads data into memory. Signature, definition, callers and call sites…"
keywords:
  - "LoadNewExe"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/loadnewexe-1caa7dc4"
sidebar_label: "LoadNewExe"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LoadNewExe is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 2084) that loads data into memory. Signature, definition, callers and call sites\\u2026\",\"headline\":\"LoadNewExe (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LoadNewExe, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/loadnewexe-1caa7dc4\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/loadnewexe-1caa7dc4\",\"name\":\"LoadNewExe\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LoadNewExe\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LoadNewExe

LoadNewExe is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 2084) that loads data into memory.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDBOOT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDBOOT.ASM#L2084) |
| Lines | 2084-2135 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	LoadNewExe,<PUBLIC,NEAR>,<si,di>
```
## Full definition

```nasm
cProc	LoadNewExe,<PUBLIC,NEAR>,<si,di>
	parmW	pname
cBegin
	farptr	lpparm,ax,ax
	farptr	lpBootBuf,ds,di
	mov	di, dataoffset BootBuf

	CheckKernelDS
	ReSetKernelDS
	GPPS1	BootSect, pname, pname, BootBuf, BootBufLen, BootFile
	xor	ax,ax
	cCall	LoadModule,<lpBootBuf,lpparm>

	cmp	ax,2
	jne	lne1
	krDebugOut DEB_ERROR, "Can't find @DS:DI"
;	kerror	ERR_LDBOOT,<BOOT: Unable to find file - >,ds,di
	jmps	lne4
lne1:
	cmp	ax,11
	jne	lne2
	krDebugOut DEB_ERROR, "Invalid EXE file @DS:DI"
;	kerror	ERR_LDBOOT,<BOOT: Invalid .EXE file - >,ds,di
	jmps	lne4
lne2:
	cmp	ax,15
	jnz	lne3
	krDebugOut DEB_ERROR, "Invalid protect mode EXE file @DS:DI"
;	kerror	ERR_LDBOOT,<BOOT: Invalid protect mode .EXE file - >,ds,di
	jmps	lne4

lne3:
	cmp	ax, 4
	jne	lne3a
	krDebugOut DEB_ERROR, "Out of files (set FILES=30 in CONFIG.SYS) @DS:DI"
;	kerror	ERR_LDFILES,<BOOT: Out of files, (set FILES=30 in CONFIG.SYS) loading - >,ds,di
	jmps	lne4

lne3a:
	cmp	ax, 32
	jae	lnex

NoLoadIt:
;	kerror	ERR_LDBOOT,<BOOT: Unable to load - >,ds,pname
	krDebugOut DEB_ERROR, "Unable to load @DS:DI (#ax)"
lne4:
	cCall	LoadFail,dsdi
	mov	ax,1
	cCall	ExitKernel,<ax>
lnex:
	UnSetKernelDS
cEnd
```
## Description

- **Inferred:** 52 lines of masm-win assembly. The body contains 2 call/jump instructions and references 4 registers.
- Calls: LoadFail, ExitKernel.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pname` | `WORD` | **Inferred:** declared with `parmW	pname`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 9 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 9 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, DI, DS, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1949 | call | confirmed |
| [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1965 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1949

sbloop1:
	cCall	LoadNewExe,<di>
	SetKernelDS	es
	mov	cx,-1
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1965

sbloop2:				; load USER.EXE, GDI.EXE
	cCall	LoadNewExe,<di>
        push    ax                      ; Save hInst return value
	SetKernelDS	es
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2130 | call | confirmed |
| [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2132 | call | confirmed |

## Related functions

- [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [new_code](/functions/win31-core-kernel/new-code-7371a3f7) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootTraceChar](/functions/win31-core-kernel/boottracechar-904da71a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootDone](/functions/win31-core-kernel/bootdone-6a749c8a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [check_TEMP](/functions/win31-core-kernel/check-temp-a99dc104) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [get_windir](/functions/win31-core-kernel/get-windir-67cdc0ba) — WIN31/CORE/KERNEL/LDBOOT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
