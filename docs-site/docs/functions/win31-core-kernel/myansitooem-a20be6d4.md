---
title: "MyAnsiToOem (KERNEL)"
description: "MyAnsiToOem is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1119) that performs a specific step of the subsystem it belongs to."
keywords:
  - "MyAnsiToOem"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/myansitooem-a20be6d4"
sidebar_label: "MyAnsiToOem"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"MyAnsiToOem is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1119) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"MyAnsiToOem (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MyAnsiToOem, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myansitooem-a20be6d4\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myansitooem-a20be6d4\",\"name\":\"MyAnsiToOem\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MyAnsiToOem\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MyAnsiToOem

MyAnsiToOem is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1119) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM#L1119) |
| Lines | 1119-1141 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	MyAnsiToOem, <PUBLIC,NEAR>, <si,di,ds>
```
## Full definition

```nasm
cProc	MyAnsiToOem, <PUBLIC,NEAR>, <si,di,ds>
	parmD pSrc
	parmD pDst
cBegin
	SetKernelDS
	cmp	pKeyProc.sel,0		; is there a keyboard yet?
        jnz     mao1                    ; Yes, so do translation
	lds	si, pSrc		; No, so just copy the strings
	UnSetKernelDS
	les	di, pDst
	call	strcpyreg
;mao0:
;	lodsb
;	stosb
;	or	al, al
;	jnz	mao0
	jmps	mao2
					; Not booting, we can call the
mao1:					; translation routine
	ReSetKernelDS
	cCall	[pKeyProc],<pSrc,pDst>	; convert string from AnsiToOem
mao2:
cEnd
```
## Description

- **Inferred:** 23 lines of masm-win assembly. The body contains 1 call/jump instructions and references 4 registers.
- Calls: strcpyreg.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pSrc` | `DWORD` | **Inferred:** declared with `parmD pSrc`, a stack argument. |
| `pDst` | `DWORD` | **Inferred:** declared with `parmD pDst`, a stack argument. |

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, DI, DS, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/DISKIO.ASM](/files/win31-core-kernel/diskio-asm-6e76c453) | 11 | import | confirmed |
| [loccommon](/functions/win31-core-kernel/loccommon-ea91fc1d) | [WIN31/CORE/KERNEL/DISKIO.ASM](/files/win31-core-kernel/diskio-asm-6e76c453) | 42 | call | confirmed |
| [ParseFileName](/functions/win31-core-kernel/parsefilename-46b401fd) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 432 | call | confirmed |
| [SearchPath](/functions/win31-core-kernel/searchpath-661429b4) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1086 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/DISKIO.ASM, line 11
ASSUMES CS,CODE

externNP	MyAnsiToOem

cProc	I_lopen,<PUBLIC,FAR>
```

```nasm
; File: WIN31/CORE/KERNEL/DISKIO.ASM, line 42
	push	cx
	lea	bx, OemBuffer
	cCall	MyAnsiToOem,<lpFilename,ss,bx>
	pop	cx
	mov	cl, byte ptr attributes
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 432
        ;** Convert the filename to OEM
	lds	si,lpDestName           ;Point to full path
	cCall	MyAnsiToOem,<ds,si,ds,si>

        ;** Return arguments
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1086
	push	ds
	push	si
	cCall	MyAnsiToOem,<pPureName,es,di>

        ;** Call the OpenCall function to search for the file.  It calls
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [strcpyreg](/functions/win31-core-kernel/strcpyreg-e0e55477) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1129 | call | confirmed |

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
- [MyOemToAnsi](/functions/win31-core-kernel/myoemtoansi-dfb8b4d7) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [IsFloppy](/functions/win31-core-kernel/isfloppy-4e03c6cd) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [FarIsFloppy](/functions/win31-core-kernel/farisfloppy-0572d3fc) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [Prompt](/functions/win31-core-kernel/prompt-8897b112) — WIN31/CORE/KERNEL/LDOPEN.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
