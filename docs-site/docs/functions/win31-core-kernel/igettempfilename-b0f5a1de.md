---
title: "IGetTempFileName (KERNEL)"
description: "IGetTempFileName is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1935) that retrieves a value. Signature, definition, callers and call sites…"
keywords:
  - "IGetTempFileName"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/igettempfilename-b0f5a1de"
sidebar_label: "IGetTempFileName"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGetTempFileName is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1935) that retrieves a value. Signature, definition, callers and call sites\\u2026\",\"headline\":\"IGetTempFileName (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGetTempFileName, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igettempfilename-b0f5a1de\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igettempfilename-b0f5a1de\",\"name\":\"IGetTempFileName\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGetTempFileName\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGetTempFileName

IGetTempFileName is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1935) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM#L1935) |
| Lines | 1935-2081 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGetTempFileName,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	IGetTempFileName,<PUBLIC,FAR>,<si,di>
	parmW   drive
	parmD   lpPrefix
	parmW   nUnique
	parmD   lpBuf
	localW  myUnique
	localW  mydx
	localW	mybuf
cBegin
	sub	sp, 128			; local buffer for buiding lpBuf
	mov	di, sp
	mov	mybuf, sp		; save
        cCall   GetTempDrive,<drive>
	mov	mydx,dx
	;les	di,lpBuf
	smov	es, ss
	stosw				; AX = 'drive:'
	mov	ax,drive
	test	al,TF_FORCEDRIVE
	jnz	stmpForce
	call	FarGetEnv		; look for environ TEMP=
stmp2:
	lodsw
	or	al,al			; no more enviroment
	jz	stmpNo

	cmp	ax,'ET'			; Look for TEMP=
	jne	stmp3
	lodsw
	cmp	ax,'PM'
	jne	stmp3
	lodsb
	cmp	al,'='
	je	stmpYes
stmp3:	lodsb				; find end of string
	or	al,al
	jnz	stmp3
	jmp	stmp2

stmpYes:
ifdef DBCS
	mov	al,[si]
	mov	ah,0
	call	FarMyIsDBCSLeadByte
	jnc	stmpnodrive
endif
	cmp	byte ptr [si+1],':'	; TEMP has drive?
	jne	stmpnodrive
	dec	di
	dec	di
stmpnodrive:				; copy path to ES:DI
	lodsb
	or	al,al
	jz	stmpPath
	stosb
	jmp	stmpnodrive

stmpForce:
	mov	al,'~'
	stosb
	jmps	stmpNo1

stmpNo:					; ES:DI points to "drive:"
	dec	di
	dec	di
	cCall	GetWindowsDirectory, <esdi, 144>
	add	di, ax

stmpPath:				; ES:DI points to "drive:path"
	mov	ax,'~\'
	cmp	es:[di-1],al		; does it already end in \
	jnz	stmpNoF			; no, just store it
	dec	di			; override it
stmpNoF:
	stosw
stmpNo1:
	lds	si,lpPrefix
	mov	cx,3
stmpPfx:
	lodsb
	or	al,al
	jz	stmpPfx1
	stosb
	loop	stmpPfx
stmpPfx1:
	mov	dx,nUnique
	or	dx,dx
	jnz	stmpNum
	mov	ah,2Ch
	DOSFCALL
	xor	dx,cx
stmpNum:
	mov	myUnique,dx
	jnz	stmpNum1
	inc	dx			; Dont ever use 0 as the unique num.
	jmp	stmpNum
stmpNum1:
	mov	al,dh
	call	hextoa
	stosw
	mov	al,dl
	call	hextoa
	stosw
	mov	ax,'T.'
	stosw
	mov	ax,'PM'
	stosw
	xor	ax,ax
	stosb

; Don't call AnsiUpper on this string because it has OEM characters
; in it (from the app and the temp environment variable).

	cmp	nUnique,0
	jne	stmpDone
	;lds	dx,lpBuf
	mov	dx, mybuf
	smov	ds, ss
	mov	ax,5B00h
	xor	cx,cx
	DOSFCALL
	jnc	stmpClose
	cmp	al,80			; Did we fail because the file
	jnz	stmpfail		;  already exists?
	sub	di,9
	mov	dx,myUnique
	inc	dx
	jmp	stmpNum

stmpClose:
	mov	bx,ax
	mov	ah,3Eh
	DOSFCALL
	jmps	stmpdone

stmpfail:
	xor	ax,ax
	mov	myunique,ax
stmpdone:
	mov	di, mybuf		; robustness crap
	smov	es, ss			; bug #15493 ami pro
	RegPtr	esdi, es, di
	cCall	lstrcpy <lpBuf,esdi>	; now copy to user spc
	mov	ax,myunique
	mov	dx,mydx
	add	sp, 128
cEnd
```
## Description

- **Inferred:** 147 lines of masm-win assembly. The body contains 4 call/jump instructions and references 14 registers.
- Calls: GetTempDrive, MyIsDBCSLeadByte, hextoa.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `drive` | `WORD` | **Inferred:** declared with `parmW   drive`, a stack argument. |
| `lpPrefix` | `DWORD` | **Inferred:** declared with `parmD   lpPrefix`, a stack argument. |
| `nUnique` | `WORD` | **Inferred:** declared with `parmW   nUnique`, a stack argument. |
| `lpBuf` | `DWORD` | **Inferred:** declared with `parmD   lpBuf`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 22 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 22 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AL, AX, BX, CX, DH, DI, DL, DS, DX, ES, SI, SP, SS |
| Push / pop | 0 / 0 |
| Stack adjustment | 128, 128 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetTempDrive](/functions/win31-core-kernel/gettempdrive-39ac11f6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1947 | call | confirmed |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1978 | call | confirmed |
| [hextoa](/functions/win31-core-kernel/hextoa-49df6675) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2033 | call | confirmed |
| [hextoa](/functions/win31-core-kernel/hextoa-49df6675) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2036 | call | confirmed |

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
