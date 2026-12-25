---
title: "IOpenFile (KERNEL)"
description: "IOpenFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 162) that opens a resource. Signature, definition, callers and call sites for…"
keywords:
  - "IOpenFile"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/iopenfile-964761b7"
sidebar_label: "IOpenFile"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IOpenFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 162) that opens a resource. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"IOpenFile (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IOpenFile, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iopenfile-964761b7\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iopenfile-964761b7\",\"name\":\"IOpenFile\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IOpenFile\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IOpenFile

IOpenFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 162) that opens a resource.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM#L162) |
| Lines | 162-283 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   IOpenFile, <PUBLIC,FAR>, <si,di,ds>
```
## Full definition

```nasm
cProc   IOpenFile, <PUBLIC,FAR>, <si,di,ds>
        parmD   lpSrcFile               ;String pointing to filename
        parmD   lpOFStruct              ;Points to OFSTRUCT
        parmW   wFlags                  ;LowB is DOS flags, High is OF flags
        localD  lpDestDir               ;Points to dest dir in OFSTRUCT
cBegin
        SetKernelDS

        ;** If the file is to be reopened, do it
        test    BYTE PTR wFlags[1],fReopen ;Reopen file?
        jz      IOF_NoReopen            ;No
	les     di,lpOFStruct           ;Point to structure
        cCall   ReOpenFile, <es,di,wFlags> ;Reopen the file
        jmp     IOF_End                 ;Done
IOF_NoReopen:

        ;** Get a pointer into the OFSTRUCT
        mov     di,WORD PTR lpOFStruct[0] ;Point to structure
        lea     di,[di].opFile          ;Point to string
        mov     WORD PTR lpDestDir[0],di ;Save in temp variable
        mov     di,WORD PTR lpOFStruct[2] ;Get the selector
        mov     WORD PTR lpDestDir[2],di

        ;** Parse the filename and prepare for searching
        mov     bx,dataOFFSET szCurDir  ;Point to dest string
        les     si,lpSrcFile            ;Point to source string
        cCall   ParseFileName, <es,si,ds,bx,wFlags>

        ;** Check for error
        or      ax,ax                   ;Error?
        jnz     @F                      ;No

        mov     ax,0                    ;Flag that this is a parse error
        mov     bx,dataOFFSET szCurDir  ;pass lpSrcFile as error string
        cCall   ErrorReturn, <lpOFStruct,ds,bx,lpSrcFile,wFlags,ax>
        jmp     IOF_End                 ;Get out
@@:
        ;** If they just wanted to parse, fill in the structure and return
        test    BYTE PTR wFlags[1],fParse ;Parse only?
        jz      @F                      ;No, skip this
        mov     bx,dataOFFSET szCurDir  ;Point to full pathname with DX:BX
        mov     dx,ds
        xor     ax,ax                   ;No file handle
        jmp     IOF_DoCopy              ;Mimic successful file open
@@:
        ;** Save return values for future use
        mov     pCurDirName,bx          ;Points to 8.3 name
        mov     wCurDirLen,cx           ;Length of path portion

        ;** See if we should path search (flag returned in DX)
        or      dx,dx
        jz      IOF_InitSearch          ;Do the search

        ;** Try to open the file without searching any other dirs
        les     bx,lpDestDir            ;Point to dest dir
        mov     di,dataOFFSET dtDirTable ;Point to the start of the DirTable
        cCall   GetPath, <DT_CURDIR,di,es,bx> ;Dest dir returned in ES:BX
        cCall   OpenCall, <es,bx,wFlags> ;Try to open it
        jnc     IOF_Success             ;File was found
        jmp     SHORT IOF_Error         ;File found but problem opening

        ;** Point to the proper search order
IOF_InitSearch:
        SetKernelDS
        mov     si,dataOFFSET DefaultOrder
        cmp     fBooting,0              ;Booting?
        jz      IOF_DoSearch            ;No
        mov     si,dataOFFSET BootOrder
IOF_DoSearch:
        mov     al,[si]                 ;Get the first search code
        cbw
        mov     di,dataOFFSET dtDirTable ;Point to the start of the DirTable

        ;** Loop through until we have no more directories to search or
        ;**     until the file is found
IOF_SearchLoop:

        ;** Get the path and filename for this index entry
        les     bx,lpDestDir            ;Point to dest dir
        cCall   GetPath, <ax,di,es,bx>  ;Returns pointer to dest dir in ES:BX
        or      bx,bx                   ;Duplicate dir?
        jz      IOF_Continue            ;Yes, skip this

        ;** Try to open the file
        cCall   OpenCall, <es,bx,wFlags> ;Try to open it
        jnc     IOF_Success             ;File was found
        cmp     ax,3                    ;Errors 3 or less mean file not found
        ja      IOF_Error               ;File found but problem opening

        ;** File not found, so try next path if any
IOF_Continue:
        add     di,SIZE DIRTABLE        ;Bump to next DirTable entry
        inc     si                      ;Bump to next code in list
        mov     al,[si]                 ;Get this code
        cbw                             ;Make it a WORD
        or      al,al                   ;Done?
        jnz     IOF_SearchLoop          ;No

        ;** Try the DOS/Novell path next
        les     di,lpDestDir            ;Point to the dest dir
        mov     si,pCurDirName          ;Point to the 8.3 name
        cCall   SearchFullPath, <ds,si,es,di,wFlags>
        jc      IOF_Error               ;Not found here either

        ;** On SUCCESS, we come here.  Delete the file and close if
        ;**     necessary
IOF_Success:
        mov     bx,WORD PTR lpDestDir[0] ;Point to filename with DX:BX
        mov     dx,WORD PTR lpDestDir[2]
IOF_DoCopy:
        les     si,lpOFStruct           ;Point to OFSTRUCT
        cCall   SuccessCleanup, <dx,bx,es,si,wFlags,ax> ;Finish up
        jmp     SHORT IOF_End

        ;** On ERROR, complete the structure and return the error code
IOF_Error:
        les     si,lpOFStruct
        mov     bx,dataOFFSET szCurDir  ;Point to current dir
        cCall   ErrorReturn, <es,si,ds,bx,ds,pCurDirName,wFlags,ax>
IOF_End:

cEnd
```
## Description

- **Inferred:** 122 lines of masm-win assembly. The body contains 10 call/jump instructions and references 9 registers.
- Calls: ReOpenFile, ParseFileName, ErrorReturn, GetPath, OpenCall, SearchFullPath, SuccessCleanup.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpSrcFile` | `DWORD` | **Inferred:** declared with `parmD   lpSrcFile`, a stack argument. |
| `lpOFStruct` | `DWORD` | **Inferred:** declared with `parmD   lpOFStruct`, a stack argument. |
| `wFlags` | `WORD` | **Inferred:** declared with `parmW   wFlags`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 16 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 16 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 74 | import | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 784 | call | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1508 | call | confirmed |
| [MyOpenFile](/functions/win31-core-kernel/myopenfile-e73cdcea) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1796 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 74
externFP IGlobalRealloc
externFP LoadModule
externFP IOpenFile
externFP lrusweep
externFP GetExePtr
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 784
	regptr	ssdi,ss,di
	mov	bx,OF_EXIST
	cCall	IOpenFile,<essi,ssdi,bx>
	BootTrace	's'
	inc	ax			; Test for -1
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1508
	mov	si,dataOffset szUserPro
	mov	di,dataOffset [WinIniInfo.ProBuf]
	cCall	IOpenFile,<dssi,dsdi,OF_PARSE>
	lea	di,[di].opfile
	mov	lpWindowsDir.sel,ds
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1796
	mov	[wMyOpenFileReent],1

	cCall	IOpenFile,<srcFile,dstFile,Command>

	mov	es,[CurTDB]		; Restore old INT 24h processing flag
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ReOpenFile](/functions/win31-core-kernel/reopenfile-5aa4c711) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 174 | call | confirmed |
| [ParseFileName](/functions/win31-core-kernel/parsefilename-46b401fd) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 188 | call | confirmed |
| [ErrorReturn](/functions/win31-core-kernel/errorreturn-18852e9a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 196 | call | confirmed |
| [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 218 | call | confirmed |
| [OpenCall](/functions/win31-core-kernel/opencall-f4c8756a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 219 | call | confirmed |
| [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 241 | call | confirmed |
| [OpenCall](/functions/win31-core-kernel/opencall-f4c8756a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 246 | call | confirmed |
| [SearchFullPath](/functions/win31-core-kernel/searchfullpath-45996369) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 263 | call | confirmed |
| [SuccessCleanup](/functions/win31-core-kernel/successcleanup-a91b869e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 273 | call | confirmed |
| [ErrorReturn](/functions/win31-core-kernel/errorreturn-18852e9a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 280 | call | confirmed |

## Related functions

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
- [Prompt](/functions/win31-core-kernel/prompt-8897b112) — WIN31/CORE/KERNEL/LDOPEN.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
