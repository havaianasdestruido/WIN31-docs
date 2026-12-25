---
title: "OpenCall (KERNEL)"
description: "OpenCall is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 669) that opens a resource. Signature, definition, callers and call sites for…"
keywords:
  - "OpenCall"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/opencall-f4c8756a"
sidebar_label: "OpenCall"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"OpenCall is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 669) that opens a resource. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"OpenCall (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"OpenCall, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/opencall-f4c8756a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/opencall-f4c8756a\",\"name\":\"OpenCall\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"OpenCall\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# OpenCall

OpenCall is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 669) that opens a resource.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM#L669) |
| Lines | 669-733 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   OpenCall, <PUBLIC,NEAR>, <si,di,ds>
```
## Full definition

```nasm
cProc   OpenCall, <PUBLIC,NEAR>, <si,di,ds>
        parmD   lpString                ;String to open
        parmW   wFlags                  ;OpenFile flags
        localW  wInt21AX                ;Int 21 AX value
cBegin
        ;** HACK to allow SearchPath to use this call.
        ;**     If wFlags is -1, look for flags preset in AX
        cmp     wFlags,-1               ;wFlags?
        jnz     OC_Normal               ;Yes, proceed normally
        mov     wInt21AX,ax             ;Save these flags
        jmp     SHORT OC_10             ;  and go on

        ;** Set up for either an OPEN or a CREATE
OC_Normal:
        mov     al,BYTE PTR wFlags[0]   ;Get the access bits
        test    BYTE PTR wFlags[1],fCreate ;Create file or open
	jnz	OC_CreateIt             ;In create case, we just do it
        mov     ah,3dh                  ;Open file call
        mov     wInt21AX,ax             ;Save in temp var
        jmp     SHORT OC_10
OC_CreateIt:
        mov     ah,3ch                  ;Create file call
        and     al,3                    ;Strip incompatbile share bits, etc.
        mov     wInt21AX,ax             ;Save it
        jmp     SHORT OC_DoDOSCall      ;Just do it in create case

OC_10:  SetKernelDS
        cmp     fNovell,0               ;On Novell?
	je	OC_DoDOSCall            ;No, just do normal stuff

        ;** We do a Get Attribute call instead of trying to open the file
        ;**     because doing a normal file open on Novell causes them
        ;**     to search their entire path.
	lds	dx,lpString             ;Get the pathname
	mov	ax,4300h		;Get file attributes
	DOSCALL				;Does the file exist?
	jc	OC_NotThere             ;No

        ;** Try to open the file here.  In case of Novell, we already know
        ;**     it's here, so now open it
OC_DoDOSCall:
	xor	cx,cx                   ;Normal files ONLY!!
	mov	ax,wInt21AX		;Get function code + access flags
	lds	dx,lpString             ;Get the pathname
	DOSCALL				;Try to open the file
	jc	OC_NotThere             ;File can't be opened
	jmp	SHORT OC_FileOpened     ;Success

OC_NotThere:
        cmp     ax,3                    ;Errors 2 & 3 are file not found
        jbe     OC_NoExtError           ;No extended error for file not found
        SetKernelDS
	cmp	wMyOpenFileReent, 0     ;No ext err for MyOpenFile
	jnz	OC_NoExtError
 	mov	ah,59h			;See if there is an extended error
 	xor	bx,bx
 	push	bp			;GetExtendedError trashes bp
	DOSCALL
 	pop	bp
OC_NoExtError:
        stc                             ;Return error

OC_FileOpened:                          ;CY must be clear here on success

cEnd
```
## Description

- **Inferred:** 65 lines of masm-win assembly. The body contains 0 call/jump instructions and references 10 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpString` | `DWORD` | **Inferred:** declared with `parmD   lpString`, a stack argument. |
| `wFlags` | `WORD` | **Inferred:** declared with `parmW   wFlags`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 11 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 11 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BP, BX, CX, DI, DS, DX, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 219 | call | confirmed |
| [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 246 | call | confirmed |
| [SearchPath](/functions/win31-core-kernel/searchpath-661429b4) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1092 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 219
        mov     di,dataOFFSET dtDirTable ;Point to the start of the DirTable
        cCall   GetPath, <DT_CURDIR,di,es,bx> ;Dest dir returned in ES:BX
        cCall   OpenCall, <es,bx,wFlags> ;Try to open it
        jnc     IOF_Success             ;File was found
        jmp     SHORT IOF_Error         ;File found but problem opening
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 246

        ;** Try to open the file
        cCall   OpenCall, <es,bx,wFlags> ;Try to open it
        jnc     IOF_Success             ;File was found
        cmp     ax,3                    ;Errors 3 or less mean file not found
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1092
        les     si,pBuffer              ;Point to buffer
        mov     ax,Attr                 ;Get the AX word here and flag
        cCall   OpenCall, <es,si,-1>    ;  OpenCall with -1
        mov     bx,ax                   ;Save the error code if any
	pop	si
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [ReOpenFile](/functions/win31-core-kernel/reopenfile-5aa4c711) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [ParseFileName](/functions/win31-core-kernel/parsefilename-46b401fd) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [GetPointer](/functions/win31-core-kernel/getpointer-ce255178) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) — WIN31/CORE/KERNEL/LDOPEN.ASM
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
- [Prompt](/functions/win31-core-kernel/prompt-8897b112) — WIN31/CORE/KERNEL/LDOPEN.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
