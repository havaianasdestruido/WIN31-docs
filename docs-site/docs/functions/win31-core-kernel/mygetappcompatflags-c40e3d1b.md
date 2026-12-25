---
title: "MyGetAppCompatFlags (KERNEL)"
description: "Simpler (faster) NEAR version for Kernel -- only works for current task! Signature, definition, callers and call sites for MyGetAppCompatFlags in the…"
keywords:
  - "MyGetAppCompatFlags"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/mygetappcompatflags-c40e3d1b"
sidebar_label: "MyGetAppCompatFlags"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Simpler (faster) NEAR version for Kernel -- only works for current task! Signature, definition, callers and call sites for MyGetAppCompatFlags in the\\u2026\",\"headline\":\"MyGetAppCompatFlags (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MyGetAppCompatFlags, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/mygetappcompatflags-c40e3d1b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/mygetappcompatflags-c40e3d1b\",\"name\":\"MyGetAppCompatFlags\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MyGetAppCompatFlags\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MyGetAppCompatFlags

Simpler (faster) NEAR version for Kernel -- only works for current task!

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/MISCAPI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MISCAPI.ASM#L360) |
| Lines | 360-380 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	MyGetAppCompatFlags,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	MyGetAppCompatFlags,<PUBLIC,NEAR>
cBegin	nogen
	push	ds
	SetKernelDS

	mov	ax, curTDB
	cwd
	or	ax, ax			; No current task while booting
	jz	mygacf_exit

	mov	ds, ax
	UnSetKernelDS
	mov	ax, ds:[TDB_CompatFlags]
	mov	dx, ds:[TDB_CompatFlags2]

mygacf_exit:
	pop	ds
	UnSetKernelDS
	ret

cEnd	nogen
```
## Description

- Source comment: Simpler (faster) NEAR version for Kernel -- only works for current task! Preserves all regs except dx:ax
- **Inferred:** 21 lines of masm-win assembly. The body contains 0 call/jump instructions and references 3 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, DS, DX |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 89 | import | confirmed |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 296 | call | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 337 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 81 | import | confirmed |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 301 | call | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 357 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 89
externFP FreeSelector
externNP GetAccessWord
externNP MyGetAppCompatFlags
if ALIASES
externNP add_alias
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 296
	PROFILE GLOBALALLOC

	cCall	MyGetAppCompatFlags		; Ignore the NODISCARD flag
	test	al, GACF_IGNORENODISCARD	;   for selected modules
	mov	ax, flags
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 337
	PROFILE GLOBALREALLOC

	cCall	MyGetAppCompatFlags		; Ignore the NODISCARD flag
	test	al, GACF_IGNORENODISCARD	;   for selected modules
	mov	ax, rflags
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 81
externNP free_arena_header
externNP PreAllocArena
externNP MyGetAppCompatFlags

if ROM
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 301
	GENTER32			; About to modify memory arena

	cCall	MyGetAppCompatFlags		; Ignore the NODISCARD flag
	test	al, GACF_IGNORENODISCARD	;   for selected modules
	mov	ax, flags
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 357
	GENTER32		; About to modify memory arena

	cCall	MyGetAppCompatFlags		; Ignore the NODISCARD flag
	test	al, GACF_IGNORENODISCARD	;   for selected modules
	mov	ax, rflags
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [A20Proc](/functions/win31-core-kernel/a20proc-03de8f48) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [NETBIOSCALL](/functions/win31-core-kernel/netbioscall-e7189fb6) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [ISetHandleCount](/functions/win31-core-kernel/isethandlecount-f608c496) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetSetKernelDOSProc](/functions/win31-core-kernel/getsetkerneldosproc-56cde3ec) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [FatalExitHook](/functions/win31-core-kernel/fatalexithook-31930671) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetLastCriticalError](/functions/win31-core-kernel/getlastcriticalerror-e30e64d9) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetAppCompatFlags](/functions/win31-core-kernel/getappcompatflags-883e07aa) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [SetAppCompatFlags](/functions/win31-core-kernel/setappcompatflags-457e1ec8) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [ValidateCodeSegments](/functions/win31-core-kernel/validatecodesegments-efd9546e) — WIN31/CORE/KERNEL/MISCAPI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
