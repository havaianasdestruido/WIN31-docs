---
title: "strcpyreg (KERNEL)"
description: "strcpyreg is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1259) that performs a specific step of the subsystem it belongs to."
keywords:
  - "strcpyreg"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/strcpyreg-e0e55477"
sidebar_label: "strcpyreg"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"strcpyreg is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1259) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"strcpyreg (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"strcpyreg, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/strcpyreg-e0e55477\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/strcpyreg-e0e55477\",\"name\":\"strcpyreg\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"strcpyreg\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# strcpyreg

strcpyreg is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1259) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM#L1259) |
| Lines | 1259-1268 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	strcpyreg, <NEAR,PUBLIC>
```
## Full definition

```nasm
cProc	strcpyreg, <NEAR,PUBLIC>
cBegin  nogen
	cld
@@:	lodsb				; copy from DS:SI
	stosb				; to ES:DI
	or	al, al
	jnz	@B			; including 0
	dec	di			; point to trailing 0
	ret
cEnd	nogen
```
## Description

- **Inferred:** 10 lines of masm-win assembly. The body contains 0 call/jump instructions and references 5 registers.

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
| Attributes | NEAR, PUBLIC |
| Registers referenced | AL, DI, DS, ES, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 647 | call | confirmed |
| [ErrorReturn](/functions/win31-core-kernel/errorreturn-18852e9a) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 940 | call | confirmed |
| [MyAnsiToOem](/functions/win31-core-kernel/myansitooem-a20be6d4) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1129 | call | confirmed |
| [MyOemToAnsi](/functions/win31-core-kernel/myoemtoansi-dfb8b4d7) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1157 | call | confirmed |
| [Prompt](/functions/win31-core-kernel/prompt-8897b112) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1215 | call | confirmed |
| [Prompt](/functions/win31-core-kernel/prompt-8897b112) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1221 | call | confirmed |
| [Prompt](/functions/win31-core-kernel/prompt-8897b112) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1227 | call | confirmed |
| [AppendFirst](/functions/win31-core-kernel/appendfirst-c3d1e2a7) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1319 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 647
	;** Copy the filename
	mov     si,pCurDirName          ;Point to the 8.3 filename
	call	strcpyreg
;GP_83Loop:
;	lodsb                           ;Get the char
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 940
        lea     di,[si].opFile          ;Point to dest string
	lds     si,lpPath               ;Point to the path
	call	strcpyreg
;ER_Copy:
;	lodsb                           ;Copy the sz string for PowerPoint
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1129
	UnSetKernelDS
	les	di, pDst
	call	strcpyreg
;mao0:
;	lodsb
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1157
	UnSetKernelDS
	les	di, pDst
	call	strcpyreg
;moa0:
;	lodsb
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1215
	mov	di, dataOffset OutBuf	; ES:DI points to dest
	mov	si, dataOffset szCannotFind1
	call	strcpyreg

	lds	si, [lpstr]
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1221
	UnSetKernelDS
	mov     es:[LastDriveSwapped], al
	call	strcpyreg

	push	es
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1227
        ReSetKernelDS
	mov	si, dataOffset szCannotFind2
	call	strcpyreg

	;** Prepare the dialog box
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1319
	mov	di,[BufPos]
	mov	si,dx
	call	strcpyreg
;ap1:	lodsb
;	stosb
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
