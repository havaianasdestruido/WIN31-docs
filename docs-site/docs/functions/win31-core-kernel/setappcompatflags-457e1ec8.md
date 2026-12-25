---
title: "SetAppCompatFlags (KERNEL)"
description: "SetAppCompatFlags is an assembly entry point in WIN31/CORE/KERNEL/MISCAPI.ASM (line 389) that stores a value. Signature, definition, callers and call sites…"
keywords:
  - "SetAppCompatFlags"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/setappcompatflags-457e1ec8"
sidebar_label: "SetAppCompatFlags"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetAppCompatFlags is an assembly entry point in WIN31/CORE/KERNEL/MISCAPI.ASM (line 389) that stores a value. Signature, definition, callers and call sites\\u2026\",\"headline\":\"SetAppCompatFlags (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SetAppCompatFlags, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setappcompatflags-457e1ec8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setappcompatflags-457e1ec8\",\"name\":\"SetAppCompatFlags\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SetAppCompatFlags\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SetAppCompatFlags

SetAppCompatFlags is an assembly entry point in WIN31/CORE/KERNEL/MISCAPI.ASM (line 389) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/MISCAPI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MISCAPI.ASM#L389) |
| Lines | 389-465 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	SetAppCompatFlags, <PUBLIC, NEAR>, <ds, es, si, di>
```
## Full definition

```nasm
cProc	SetAppCompatFlags, <PUBLIC, NEAR>, <ds, es, si, di>
	localV	szHex,12			; read string to here
	localV	key, <SIZE TDB_Modname + 2>	; ModName of loading app
cBegin
	xor	ax, ax
	cwd
        cmp     es:[TDB_ExpWinVer], 30Ah ; Hacks don't apply to 3.1 or above
        jae     sa_exit

	push	es			; Copy ModName to zero-terminate it
	pop	ds
	lea	si, es:[TDB_ModName]
	push	ss
	pop	es
	lea	di, key
	mov	cx, SIZE TDB_Modname
	cld
	rep	movsb
	stosb

	push	cs
	push	NREScodeoffset CompatSection

	push	ss
	lea	ax, key
	push	ax

	push	cs
	push	NREScodeoffset DefVal

	push	ss
	lea	ax, szHex
	push	ax

        push    12

	call	GetProfileString
	cwd
	or	ax, ax
	jz	sa_exit
        xor     dx,dx                   ; zero our value in dx:bx
        xor     bx,bx
	push	ss
	pop	ds
	lea	si, szHex

	lodsw				; String starts with '0x'
	and	ah, not 20h
	cmp	ax, 'X0'
	jnz	sa_done
sa_again:
	lodsb
	sub	al, '0'
	jc	sa_done
        cmp     al, '9'-'0'
	jbe	@F
        add     al, '0'-'A'+10          ; map 'A'..F' to 10..15
                                        ; (lower case guys are 0x20 apart!)
@@:
        add     bx,bx                   ; value << 4;
        adc     dx,dx
        add     bx,bx
        adc     dx,dx
        add     bx,bx
        adc     dx,dx
        add     bx,bx
        adc     dx,dx

        and     al,0fh                  ; value |= (al & 0x0f);
        or      bl,al
        jmps    sa_again

sa_done:	; DX:BX contains flags
	mov	ax, bx

sa_exit:	; DX:AX contains flags, or 0x00000000
cEnd
```
## Description

- **Inferred:** 77 lines of masm-win assembly. The body contains 1 call/jump instructions and references 13 registers.
- Calls: GetProfileString.

### Parameters

This definition takes no parameters.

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
| Registers referenced | AH, AL, AX, BL, BX, CS, CX, DI, DS, DX, ES, SI, SS |
| Push / pop | 12 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 337 | import | confirmed |
| [InitTask](/functions/win31-core-kernel/inittask-06360e7d) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 1305 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 337
externNP GetInstance
externNP StartProcAddress
externNP SetAppCompatFlags

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 1305
	call	do_libinit
no_libinit:
	call	SetAppCompatFlags
	mov	es:[TDB_CompatFlags], ax
	mov	es:[TDB_CompatFlags2], dx
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 425 | call | confirmed |

## Related functions

- [A20Proc](/functions/win31-core-kernel/a20proc-03de8f48) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [NETBIOSCALL](/functions/win31-core-kernel/netbioscall-e7189fb6) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [ISetHandleCount](/functions/win31-core-kernel/isethandlecount-f608c496) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetSetKernelDOSProc](/functions/win31-core-kernel/getsetkerneldosproc-56cde3ec) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [FatalExitHook](/functions/win31-core-kernel/fatalexithook-31930671) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetLastCriticalError](/functions/win31-core-kernel/getlastcriticalerror-e30e64d9) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetAppCompatFlags](/functions/win31-core-kernel/getappcompatflags-883e07aa) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [MyGetAppCompatFlags](/functions/win31-core-kernel/mygetappcompatflags-c40e3d1b) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [ValidateCodeSegments](/functions/win31-core-kernel/validatecodesegments-efd9546e) — WIN31/CORE/KERNEL/MISCAPI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
