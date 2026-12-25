---
title: "ReOpenFile (KERNEL)"
description: "ReOpenFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 296) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ReOpenFile"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/reopenfile-5aa4c711"
sidebar_label: "ReOpenFile"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ReOpenFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 296) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ReOpenFile (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ReOpenFile, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/reopenfile-5aa4c711\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/reopenfile-5aa4c711\",\"name\":\"ReOpenFile\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ReOpenFile\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ReOpenFile

ReOpenFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 296) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM#L296) |
| Lines | 296-389 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   ReOpenFile, <PUBLIC,NEAR>, <si,di,ds>
```
## Full definition

```nasm
cProc   ReOpenFile, <PUBLIC,NEAR>, <si,di,ds>
        parmD   lpStruct                ;LPOFSTRUCT parameter
        parmW   wFlags                  ;OpenFile flags
        localW  hFile
cBegin
        ;** Set up for the reopen
	lds	si,lpStruct             ;Point to the OFSTRUCT
	lea	dx,[si].opFile		;DS:DX -> path
	call	PathDrvDSDX		;Make sure DRV letter is valid
	jc	ROF_SetDrvErr

        ;** Set up for either an OPEN or a CREATE
        mov     al,BYTE PTR wFlags[0]   ;Get the access bits
        test    BYTE PTR wFlags[1],fCreate ;Create file or open
	jnz	ROF_CreateIt            ;In create case, we just do it
        mov     ah,3dh                  ;Open file call
        jmp     SHORT @F
ROF_CreateIt:
        mov     ah,3ch                  ;Create file call
@@:	xor	cx,cx			;Default file attributes
	call	real_DOS                ;Skip overhead of Int21Handler
	jnc     ROF_10                  ;Continue on no error
        jmp     SHORT ROF_GetError      ;Get out on error

ROF_SetDrvErr:
	lds	si,lpStruct             ;Point to the OFSTRUCT
	mov	[si].opXtra,ax          ;In OFSTRUCT, this is the error code
	mov	ax,-1			;Error return
	jmp     SHORT ROF_End           ;Error

ROF_10: mov	bx,ax                   ;Get handle
        mov     hFile,ax                ;Save handle for later
       	mov	ax,5700h		;Get time and date of file
	DOSCALL
	mov	ax,bx			;Put file handle back in ax
	test	BYTE PTR wFlags[1],fVerify ;Should we test time/date?
	jz	ROF_VerifyOK
	cmp	[si].opDate,dx		;Same date as original?
	jnz	ROF_ErrorClose          ;No
	cmp	[si].opTime,cx		;Same time as original?
	jnz	ROF_ErrorClose          ;No
ROF_VerifyOK:
	mov	es:[si].opTime,cx       ;Save the date and time
	mov	es:[si].opDate,dx

        ;** See if we were supposed to just get the name, or find file
	test	BYTE PTR wFlags[1],fDelete or fExist
	jz      ROF_Done                ;Nope, we're done

        ;** If the user specified OF_DELETE, we don't want
        ;**     the file open, so close it here.
        ;**     NOTE: THIS CODE IS DUPLICATED IN FillOFStruct()!!!!
        mov     bx,hFile                ;Get handle
	mov	ah,3Eh			;Close the file
	DOSCALL

        ;** See if we should delete the file
	test	BYTE PTR wFlags[1],fDelete
	jz      ROF_Done                ;Nope, we're done
        smov    ds,es                   ;DS:DX points to full pathname
        UnSetKernelDS
	lea	dx,[si].opFile
	mov	ah,41h			;Delete the file
	DOSCALL
        jnc     ROF_Done                ;Return the file handle for compat.

        ;** Get extended error always
ROF_GetError:
 	mov	ah,59h			;See if there is an extended error
 	xor	bx,bx
 	push	bp			;GetExtendedError trashes regs
        push    si
        push    es
	DOSCALL
        pop     es
        pop     si
 	pop	bp
	mov	[si].opXtra,ax          ;In OFSTRUCT, this is the error code
        mov     ax,-1                   ;Error return
        jmp     SHORT ROF_End

ROF_ErrorClose:
        mov     bx,hFile                ;Get the file handle
	mov	ah,3Eh			;Close the bogus file
	DOSCALL
        mov     ax,-1                   ;Error return value
	lds	si,lpStruct             ;Point to the OFSTRUCT
	mov	[si].opXtra,0           ;Non-DOS error
        jmp     SHORT ROF_End           ;Get out

ROF_Done:
        mov     ax,hFile                ;Proper return value for OpenFile
ROF_End:
cEnd
```
## Description

- **Inferred:** 94 lines of masm-win assembly. The body contains 2 call/jump instructions and references 11 registers.
- Calls: PathDrvDSDX, real_dos.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpStruct` | `DWORD` | **Inferred:** declared with `parmD   lpStruct`, a stack argument. |
| `wFlags` | `WORD` | **Inferred:** declared with `parmW   wFlags`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 14 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 14 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BP, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 174 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 174
        jz      IOF_NoReopen            ;No
	les     di,lpOFStruct           ;Point to structure
        cCall   ReOpenFile, <es,di,wFlags> ;Reopen the file
        jmp     IOF_End                 ;Done
IOF_NoReopen:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [PathDrvDSDX](/functions/win31-core-kernel/pathdrvdsdx-022ff24c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 304 | call | confirmed |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 316 | call | confirmed |

## Related functions

- [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) — WIN31/CORE/KERNEL/LDOPEN.ASM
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
- [Prompt](/functions/win31-core-kernel/prompt-8897b112) — WIN31/CORE/KERNEL/LDOPEN.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
