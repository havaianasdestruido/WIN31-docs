---
title: "SearchPath (KERNEL)"
description: "SearchPath is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1028) that searches for an entry. Signature, definition, callers and call sites…"
keywords:
  - "SearchPath"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/searchpath-661429b4"
sidebar_label: "SearchPath"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SearchPath is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1028) that searches for an entry. Signature, definition, callers and call sites\\u2026\",\"headline\":\"SearchPath (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SearchPath, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/searchpath-661429b4\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/searchpath-661429b4\",\"name\":\"SearchPath\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SearchPath\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SearchPath

SearchPath is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1028) that searches for an entry.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM#L1028) |
| Lines | 1028-1109 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	SearchPath,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	SearchPath,<PUBLIC,FAR>
	ParmD	pName			; Pointer to name
	ParmD	pBuffer			; Pointer to temporary buffer
	ParmW	Attr			; AX paramter for DOS (Open, etc.)

	LocalD	pPureName		; pointer to stripped name
cBegin
	les	di,pName
	call	GetPureName
	mov	pPureName.off,di
	mov	pPureName.sel,es

	push	cs
	call	near ptr FarGetEnv
	mov	bx, 3			; preset error to "path not found"
spth2:	cmp	byte ptr [si],0		; no more enviroment
	jz	spthNo

	lodsw
	cmp	ax,'AP'			; Look for PATH=
	jnz	spth3
	lodsw
	cmp	ax,'HT'
	jnz	spth3
	lodsb
	cmp	al,'='
	jz	spth4
spth3:	lodsb
	or	al,al
	jnz	spth3
	jmp	spth2

spth4:	les	di,pBuffer
spth5:	lodsb
	stosb
	cmp	al,";"
	jz	spth6
	or	al,al
	jnz	spth5
	dec	si

spth6:	mov	al,'\'
ifdef	DBCS
	push	si
	push	di
	mov	si,word ptr pBuffer	; buffer address
	dec	di			; point di to the byte before ';'
	call	MyIsDBCSTrailByte	; is it a DBCS trailing byte?
	pop	di
	pop	si
	jnc	spth6a			;yes, overwrite ';' with '\'
endif
	cmp	es:[di-2],al		; path terminated with '\'
	jnz	spth6a
	dec	di
spth6a: mov	es:[di-1],al
	push	ds
	push	si
	cCall	MyAnsiToOem,<pPureName,es,di>

        ;** Call the OpenCall function to search for the file.  It calls
        ;**     the extended error function on failure
        les     si,pBuffer              ;Point to buffer
        mov     ax,Attr                 ;Get the AX word here and flag
        cCall   OpenCall, <es,si,-1>    ;  OpenCall with -1
        mov     bx,ax                   ;Save the error code if any
	pop	si
	pop	ds
	jnc	spthYes
	cmp	byte ptr [si],0         ;At end of path?
	jnz	spth4

spthNo: mov	ax,-1
        ;** Bug 14960:  If the last error code was path not found, the user
        ;**     has a bogus directory in their path.  Since we were unable
        ;**     to find the file, return file not found instead of path not
        ;**     found.   2 November 1991      Clark R. Cyr
        cmp     bx, 3                   ;Path Not Found?
        jne     spthYes
        mov     bx, 2                   ;Make it File Not Found
spthYes:
cEnd
```
## Description

- **Inferred:** 82 lines of masm-win assembly. The body contains 4 call/jump instructions and references 8 registers.
- Calls: GetPureName, MyIsDBCSTrailByte, MyAnsiToOem, OpenCall.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pName` | `DWORD` | **Inferred:** declared with `ParmD	pName`, a stack argument. |
| `pBuffer` | `DWORD` | **Inferred:** declared with `ParmD	pBuffer`, a stack argument. |
| `Attr` | `WORD` | **Inferred:** declared with `ParmW	Attr`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 13 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 13 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BX, CS, DI, DS, ES, SI |
| Push / pop | 5 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [OpenPathname](/functions/win31-core-kernel/openpathname-533f774b) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1868 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1868
	regptr	dsdx,ds,dx
	regptr	ssax,ss,ax
	cCall	SearchPath,<dsdx,ssax,di>
opn2:	mov	bx,ax
cEnd
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetPureName](/functions/win31-core-kernel/getpurename-d520c12f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1036 | call | confirmed |
| [MyIsDBCSTrailByte](/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1075 | call | confirmed |
| [MyAnsiToOem](/functions/win31-core-kernel/myansitooem-a20be6d4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1086 | call | confirmed |
| [OpenCall](/functions/win31-core-kernel/opencall-f4c8756a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1092 | call | confirmed |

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
- [MyAnsiToOem](/functions/win31-core-kernel/myansitooem-a20be6d4) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [MyOemToAnsi](/functions/win31-core-kernel/myoemtoansi-dfb8b4d7) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [IsFloppy](/functions/win31-core-kernel/isfloppy-4e03c6cd) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [FarIsFloppy](/functions/win31-core-kernel/farisfloppy-0572d3fc) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [Prompt](/functions/win31-core-kernel/prompt-8897b112) — WIN31/CORE/KERNEL/LDOPEN.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
