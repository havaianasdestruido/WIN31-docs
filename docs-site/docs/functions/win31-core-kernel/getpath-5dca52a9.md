---
title: "GetPath (KERNEL)"
description: "GetPath is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 559) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "GetPath"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getpath-5dca52a9"
sidebar_label: "GetPath"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetPath is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 559) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"GetPath (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetPath, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getpath-5dca52a9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getpath-5dca52a9\",\"name\":\"GetPath\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetPath\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetPath

GetPath is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 559) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM#L559) |
| Lines | 559-655 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   GetPath, <PUBLIC,NEAR>, <si,di>
```
## Full definition

```nasm
cProc   GetPath, <PUBLIC,NEAR>, <si,di>
        parmW   wIndex                  ;Index from search order table
	parmW   pDirTable               ;Points to current DIRTABLE entry
        parmD   lpDest                  ;Place to copy filename
cBegin
        CheckKernelDS

	;** Gets the pointer and length of the requested string
        cCall   GetPointer, <wIndex>    ;lpstr in ES:BX, len in CX
IFDEF ROM
	or	cx, cx			; if in ROM && APPDIR
	jnz	@f
	xor	bx, bx
	jmp     SHORT GP_End
@@:
ENDIF
        ;** Save it in the table
        mov     di,pDirTable            ;Point to the table entry
        mov     WORD PTR [di].dt_lpstr[0],bx
        mov     WORD PTR [di].dt_lpstr[2],es
        mov     [di].dt_wLen,cx

	;** Check for duplicates
        mov     si,bx                   ;Point to string with SI
        mov     bx,dataOFFSET dtDirTable ;Point to the start of the table
GP_Loop:
        cmp     bx,di                   ;Checked everything before us yet?
	je      GP_Done                 ;Yes

        ;** Compare the strings
        cmp     cx,[bx].dt_wLen         ;Compare lengths
        jne     GP_Continue             ;No dup here
        mov     dx,cx                   ;Save len in DX
	push    si
        push    di
        push    ds
        les     di,ds:[di].dt_lpstr     ;Point to the strings to be compared
        lds     si,ds:[bx].dt_lpstr
        repe    cmpsb                   ;Compare the strings
        pop     ds
        pop     di
        pop     si
	or      cx,cx                   ;At end of string?
        jz      GP_FoundMatch           ;Yes, we matched so ignore this string
        mov     cx,dx                   ;Get len back in CX
GP_Continue:
        add     bx,SIZE DIRTABLE        ;Bump to next table entry
	jmp     GP_Loop

GP_FoundMatch:
        mov     WORD PTR [di].dt_lpstr[0],0 ;Null out this entry
        mov     WORD PTR [di].dt_lpstr[2],0
        mov     [di].dt_wLen,0
	xor     bx,bx                   ;Return NULL
        jmp     SHORT GP_End

GP_Done:
        ;** Copy the string in
        push    ds                      ;Save DS around this
        lds     si,[di].dt_lpstr        ;Return ES:BX pointing to string
        les     di,lpDest               ;Point to buffer to copy string to
        mov     bx,di                   ;Point with BX to struct
	rep     movsb                   ;Copy the strings
	pop     ds                      ;Restore KERNEL's DS

	;** Put a '\' only if needed
IFDEF DBCS
	push	si
	push	di
	mov	si,word ptr lpDest[0]	    ;es:si -> string address
	dec	di			    ;di points to the last valid byte
	call	MyIsDBCSTrailByte	    ;the last byts a DBCS trailing byte?
	pop	di
	pop	si
	jnc	GP_DoSlash		    ;yes, go ahead to append a '\'
					    ;no, fall through
ENDIF
	cmp     BYTE PTR es:[di - 1],'\';Terminating slash?
	je      GP_SkipSlash            ;Yes
	cmp     BYTE PTR es:[di - 1],'/';Terminating slash?
	je      GP_SkipSlash            ;Yes
GP_DoSlash:
	mov     al,'\'                  ;Get the slash
	stosb                           ;  and write it
GP_SkipSlash:

	;** Copy the filename
	mov     si,pCurDirName          ;Point to the 8.3 filename
	call	strcpyreg
;GP_83Loop:
;	lodsb                           ;Get the char
;        stosb                           ;  and write it
;        or      al,al                   ;Done?
;        jnz     GP_83Loop               ;Nope
					;Returns ES:BX points to filename
GP_End:
cEnd
```
## Description

- **Inferred:** 97 lines of masm-win assembly. The body contains 3 call/jump instructions and references 8 registers.
- Calls: GetPointer, MyIsDBCSTrailByte, strcpyreg.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `wIndex` | `WORD` | **Inferred:** declared with `parmW   wIndex`, a stack argument. |
| `pDirTable` | `WORD` | **Inferred:** declared with `parmW   pDirTable`, a stack argument. |
| `lpDest` | `DWORD` | **Inferred:** declared with `parmD   lpDest`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 10 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 10 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 6 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [FileCDR_notify](/functions/win31-core-kernel/filecdr-notify-9cc0df74) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 780 | tail-call | confirmed |
| [FileCDR_notify](/functions/win31-core-kernel/filecdr-notify-9cc0df74) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 782 | tail-call | confirmed |
| [FileCDR_notify](/functions/win31-core-kernel/filecdr-notify-9cc0df74) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 808 | tail-call | confirmed |
| [FileCDR_notify](/functions/win31-core-kernel/filecdr-notify-9cc0df74) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 816 | tail-call | confirmed |
| [FileCDR_notify](/functions/win31-core-kernel/filecdr-notify-9cc0df74) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 818 | tail-call | confirmed |
| [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 218 | call | confirmed |
| [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 241 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 780

	cmp	al,bh
	jz	getpath
	cmp	al,bl
	jz	getpath
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 782
	jz	getpath
	cmp	al,bl
	jz	getpath
	mov	al,bl
	stosb
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 808
bsl_2:
	test	ah,ah			; last char is DBC?
	jnz	getpath			; yes - don't test '\/'
else
	mov	cx,-1
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 816
	mov	al,es:[di-1]
	cmp	al,bh
	je	getpath
	cmp	al,bl
	je	getpath
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 818
	je	getpath
	cmp	al,bl
	je	getpath
	mov	al,bl
	stosb
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 218
        les     bx,lpDestDir            ;Point to dest dir
        mov     di,dataOFFSET dtDirTable ;Point to the start of the DirTable
        cCall   GetPath, <DT_CURDIR,di,es,bx> ;Dest dir returned in ES:BX
        cCall   OpenCall, <es,bx,wFlags> ;Try to open it
        jnc     IOF_Success             ;File was found
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 241
        ;** Get the path and filename for this index entry
        les     bx,lpDestDir            ;Point to dest dir
        cCall   GetPath, <ax,di,es,bx>  ;Returns pointer to dest dir in ES:BX
        or      bx,bx                   ;Duplicate dir?
        jz      IOF_Continue            ;Yes, skip this
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetPointer](/functions/win31-core-kernel/getpointer-ce255178) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 567 | call | confirmed |
| [MyIsDBCSTrailByte](/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 630 | call | confirmed |
| [strcpyreg](/functions/win31-core-kernel/strcpyreg-e0e55477) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 647 | call | confirmed |

## Related functions

- [IOpenFile](/functions/win31-core-kernel/iopenfile-964761b7) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [ReOpenFile](/functions/win31-core-kernel/reopenfile-5aa4c711) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [ParseFileName](/functions/win31-core-kernel/parsefilename-46b401fd) — WIN31/CORE/KERNEL/LDOPEN.ASM
- [GetPointer](/functions/win31-core-kernel/getpointer-ce255178) — WIN31/CORE/KERNEL/LDOPEN.ASM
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
