---
title: "GetTempDrive (KERNEL)"
description: "Return the drive letter of a good disk to put a temp file on Signature, definition, callers and call sites for GetTempDrive in the documented Windows 3.1…"
keywords:
  - "GetTempDrive"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gettempdrive-39ac11f6"
sidebar_label: "GetTempDrive"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Return the drive letter of a good disk to put a temp file on Signature, definition, callers and call sites for GetTempDrive in the documented Windows 3.1\\u2026\",\"headline\":\"GetTempDrive (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetTempDrive, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gettempdrive-39ac11f6\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gettempdrive-39ac11f6\",\"name\":\"GetTempDrive\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetTempDrive\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetTempDrive

Return the drive letter of a good disk to put a temp file on

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM#L1877) |
| Lines | 1877-1913 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   GetTempDrive,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc   GetTempDrive,<PUBLIC,FAR>
;	ParmB	Drive
cBegin	nogen
	mov	bx,sp
	push	si
	push	di
	mov	ax,ss:[bx+4]
	and	al,not TF_FORCEDRIVE
	jnz	gtd1
	mov	ah,19h		; get the current disk
	DOSFCALL
	add	al,'A'
gtd1:	and	al,01011111b	; convert to upper case (always a-z)
	test	byte ptr ss:[bx+4],TF_FORCEDRIVE	; Forcing drive letter?
	jnz	gtdz		; Yes, all done
	sub	al,'A'		; A: = 0, etc.
	cbw
	mov	si,ax		; SI = drive to return if no hard disk
	xor	di,di		; start with drive A
gtd2:	call	FarIsFloppy	; while drive = floppy, keep looking
	cmp	al,3		; did we find a hard disk?
	mov	dx,1		; return we have a hard disk
	jz	gtdx		; yes, return it
	inc	di
	cmp	di,"Z"-"A"
	jbe	gtd2
	xor	dx,dx		; indicate its a floppy
	mov	di,si		; return default disk

gtdx:	mov	ax,di
	add	al,"A"

gtdz:	mov	ah,":"
	pop	di
	pop	si
	ret	2
cEnd	nogen
```
## Description

- Source comment: Return the drive letter of a good disk to put a temp file on
- **Inferred:** 37 lines of masm-win assembly. The body contains 0 call/jump instructions and references 9 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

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
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AL, AX, BX, DI, DX, SI, SP, SS |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 81 | import | confirmed |
| [check_TEMP](/functions/win31-core-kernel/check-temp-a99dc104) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2438 | call | confirmed |
| [IGetTempFileName](/functions/win31-core-kernel/igettempfilename-b0f5a1de) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1947 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 81
externFP GetPrivateProfileInt
externFP GetProcAddress
externFP GetTempDrive
externFP ExitKernel
externFP InternalEnableDOS
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2438
	mov	ds,ds:[PDB_environ]
	xor	si, si			; assume DS:SI points to environment
	cCall	GetTempDrive,<si>
	smov	es,ss
	cld
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1947
	mov	di, sp
	mov	mybuf, sp		; save
        cCall   GetTempDrive,<drive>
	mov	mydx,dx
	;les	di,lpBuf
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [ReOpenFile](/functions/win31-core-kernel/reopenfile-5aa4c711) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [ParseFileName](/functions/win31-core-kernel/parsefilename-46b401fd) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [GetPointer](/functions/win31-core-kernel/getpointer-ce255178) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [OpenCall](/functions/win31-core-kernel/opencall-f4c8756a) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [SearchFullPath](/functions/win31-core-kernel/searchfullpath-45996369) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [SuccessCleanup](/functions/win31-core-kernel/successcleanup-a91b869e) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [ErrorReturn](/functions/win31-core-kernel/errorreturn-18852e9a) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [AreBooting](/functions/win31-core-kernel/arebooting-03ef60c2) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [FarGetEnv](/functions/win31-core-kernel/fargetenv-8a129d11) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [SearchPath](/functions/win31-core-kernel/searchpath-661429b4) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [MyAnsiToOem](/functions/win31-core-kernel/myansitooem-a20be6d4) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [MyOemToAnsi](/functions/win31-core-kernel/myoemtoansi-dfb8b4d7) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [IsFloppy](/functions/win31-core-kernel/isfloppy-4e03c6cd) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [FarIsFloppy](/functions/win31-core-kernel/farisfloppy-0572d3fc) — WIN31/CORE/KERNEL/LDOPEN.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
