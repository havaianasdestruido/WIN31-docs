---
title: "WriteProfileString (KERNEL)"
description: "WriteProfileString is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1069) that writes data out. Signature, definition, callers and call sites…"
keywords:
  - "WriteProfileString"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/writeprofilestring-ec859391"
sidebar_label: "WriteProfileString"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"WriteProfileString is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1069) that writes data out. Signature, definition, callers and call sites\\u2026\",\"headline\":\"WriteProfileString (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"WriteProfileString, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/writeprofilestring-ec859391\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/writeprofilestring-ec859391\",\"name\":\"WriteProfileString\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"WriteProfileString\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# WriteProfileString

WriteProfileString is an assembly entry point in WIN31/CORE/KERNEL/USERPRO.ASM (line 1069) that writes data out.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/USERPRO.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/USERPRO.ASM#L1069) |
| Lines | 1069-1347 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if 0 |
| Parser | asm |

## Signature

```nasm
cProc WriteProfileString,<PUBLIC,FAR>,<si,di,ds>
```
## Full definition

```nasm
cProc WriteProfileString,<PUBLIC,FAR>,<si,di,ds>
	parmD	section
	parmD	keyword
	parmD	result

	localD	ptrTmp
	localW	WhatIsMissing
	localW	nBytes
	localW	fh
cBegin
	cCall	MISCMapDStoDATA 	; point at data segment
	ReSetKernelDS

	cCall	SetDefaultPro

;make sure buffer is ready

	mov	si,[hBuffer]
	call	FreeBuffer		; free up any buffer we may have
	cmp	ax,SEG_section
	jne	WPS0
	cmp	ax,SEG_keyword
	jne	WPS0
	cmp	ax,SEG_result
	jne	WPS0
	jmp	WriteDone
WPS0:
	mov	di,2			; write
	call	BufferInit		; read in a fresh copy

; DX:AX has buffer address, NULL if it didn't work

	mov	di,ax
	or	ax,dx
	jnz	WPS1
	jmp	WriteDone

WPS1:	push	dx			; save buffer selector

	cCall	GlobalSize, <hBuffer>	; how big is he?
	or	dx, dx			; more than 64k, icky
	jnz	WPS_TooBig
	cmp	ax, 0FF00h		; more than 64K-256, icky
	jb	WPS_SmallEnough

WPS_TooBig:
	pop	ax			; throw away saved buffer selector
	xor	ax, ax			; return FALSE if file too big
	jmp	WriteDone

WPS_SmallEnough:

	pop	es			; selector of buffer popped into es
	push	ds
	call	Rewind

; ES:DI now has the buffer address, buffer is locked down
; scan through buffer, looking for section

	cCall	FindSection, <section>
	jc	WPS5

	mov	ax, SEG_keyword
	or	ax, OFF_keyword
	jnz	WPS2
	mov	WhatIsMissing, REMOVESECTION
	ScanBack SECT_LEFT
	jmps	WPS9
WPS2:
	cCall	FindKey, <keyword>
	jnc	WPS7

; if it gets here, there wasn't a match

	mov	WhatIsMissing,NOKEY
	jmps	WPS8

; if it gets here, there wasn't a match

WPS5:
	mov	WhatIsMissing,NOSECTION
	jmps	WPS8

WPS7:
	inc	di			; di now points to result
	mov	WhatIsMissing,NEWRESULT
	mov	ax, SEG_result
	or	ax, OFF_result
	jnz	WPS9			; NEWRESULT

	ScanBack LINEFEED
	inc	di			; Now points to the keyword
	jmps	WPS9
WPS8:

	cmp	WhatIsMissing,NEWRESULT
	jz	WPS9
WPS14:					; get rid of extra CRLF
	or	di, di
	jz	WPS9
	dec	di
	mov	al,es:[di]
	cmp	al,CARRETURN
	jz	WPS14
	cmp	al,LINEFEED
	jz	WPS14
	add	di,3
WPS9:

; write out up to here in file

	pop	ds
	push	ds
	mov	bx,[hFile]
	cmp	bx,-1
	jnz	WPS10

	lds	dx,lpszUserPro ; create win.ini
	xor	cx,cx			; no special attributes
	cCall	_lcreat,<ds,dx,cx>	; create the file
	pop	ds
	push	ds
	mov	[hFile],ax
	mov	bx,ax			; bx has file handle
	inc	ax
	jz	WPSError		; -1 means didn't work
	xor	dx,dx
	cCall	_lwrite,<bx,dsdx,dx>	; Zero length write to reset file
	or	ax,ax
	jz	WPS10			; size on a network file (3.0 bug)
WPSError:
	pop	ds
	call	UnlockBuffer
	xor	ax,ax
	jmp	WriteDone
WPS10:
	mov	bx,[hFile]
	mov	fh,bx			; save file handle in local variable
	xor	cx,cx
	mov	nBytes,cx
; write file
	mov	off_ptrTmp,di
	mov	seg_ptrTmp,es
	mov	cx,di			; cx has file size
	push	es
	pop	ds
	xor	dx,dx
	call	WriteCheck		; write and check the write

	cmp	WhatIsMissing,NOSECTION
	jnz	WPS11
	mov	ax, SEG_keyword		; Wanted to delete it?
	or	ax, OFF_keyword
	jnz	WPS10a
	jmp	WPS13			; Yes, don't do anything
WPS10a:
	pop	ds
	push	ds
	mov	dx,codeOffset CarRetLF
	mov	cx,2
	call	WriteCheck
	mov	dx,codeOffset LeftSect
	mov	cx,1
	call	WriteCheck
	les	di,section
	call	strlen
	lds	dx,section
	call	WriteCheck
	pop	ds
	push	ds
	mov	dx,codeOffset RightSect
	mov	cx,3
	call	WriteCheck
WPS11:
	cmp	WHatIsMissing, REMOVESECTION
	jne	WPS11a

WPS11b:
	ScanTo	LINEFEED		; Skip Current Line
WPS11c:
	mov	al, es:[di]
	or	al, al
	jz	WPS13
	cmp	al, SECT_LEFT
	je	WPS13
	cmp	al, ';'
	jne	WPS11b			; Skip this line
					; Preserve Comment lines
	smov	ds, es			; Write from ds:dx
	mov	dx, di
	ScanTo	LINEFEED
	mov	cx, di
	sub	cx, dx
	call	WriteCheck
	jmps	WPS11c

WPS11a:
	cmp	WhatIsMissing,NEWRESULT
	jz	WPS15
					; WhatIsMissing == NOKEY
	mov	ax, SEG_result		; Delete keyword?
	or	ax, OFF_result
	jz	WPS13			; Yes, do nothing since not there!

	les	di,keyword
	call	strlen
	lds	dx,keyword
	call	WriteCheck
	pop	ds
	push	ds
	mov	dx,codeOffset EquStr
	mov	cx,1
	call	WriteCheck
	jmps	WPS15a			; and write out result

WPS15:					; Found keyword, have new result
	mov	ax, SEG_result
	or	ax, OFF_result		; Have result to set?
	jnz	WPS15a
	ScanTo	LINEFEED		; No result, delete line
	jmps	WPS13
WPS15a:
	les	di,result
	call	strlen
	lds	dx,result
	call	WriteCheck
	pop	ds
	push	ds
	mov	dx,codeOffset CarRetLF
	mov	cx,2
	call	WriteCheck
WPS12:
	les	di,ptrTmp
	cmp	WhatIsMissing,NEWRESULT
	jnz	WPS13
					; get rid of old result
	ScanTo	LINEFEED
WPS13:
	mov	dx,di
	xor	al,al
	mov	cx,-1
	repne	scasb
	sub	di,3			; one past end, plus extra CRLF
	sub	di,dx
if 1
	jbe	WPS23			; if di points before dx blow it off
endif
	mov	cx,di
if 0
	or	cx,cx			; if <= 0 then nothing to write
	jle	WPS23
endif
	mov	si,dx
	mov	dx,cx			; We are growing the file. Seek
	add	dx,nBytes
	xor	cx,cx			; to new EOF and set file size
	cCall	_llseek,<fh,cx,dx,cx>
					; with zero length write (DOS 2.X
					; BIOS bug with writes past current
	xor	cx,cx			; EOF with DTA near end of memory)
	call	WriteCheck
	mov	dx,nBytes		; Now backup to write rest of file
	xor	cx,cx
	cCall	_llseek,<fh,cx,dx,cx>
	push	es
	pop	ds
	mov	cx,di
	mov	dx,si
	call	WriteCheck
WPS23:
	xor	cx,cx
	call	WriteCheck
	pop	ds

	call	UnlockBuffer
	call	FreeBuffer
	mov	ax,1
WriteDone:
cEnd
```
## Description

- **Inferred:** 279 lines of masm-win assembly. The body contains 25 call/jump instructions and references 9 registers.
- Calls: MISCMapDStoDATA, SetDefaultPro, FreeBuffer, BufferInit, FindSection, FindKey, UnlockBuffer, WriteCheck, strlen.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `section` | `DWORD` | **Inferred:** declared with `parmD	section`, a stack argument. |
| `keyword` | `DWORD` | **Inferred:** declared with `parmD	keyword`, a stack argument. |
| `result` | `DWORD` | **Inferred:** declared with `parmD	result`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 41 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 41 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 9 / 12 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [WritePrivateProfileString](/functions/win31-core-kernel/writeprivateprofilestring-c525c299) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1509 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1509
	cCall	ForcePrivatePro,<ss,si,lpFile>
	cCall	SetPrivatePro,<ss,si>
	cCall	WriteProfileString,<section, keyword, result>
	cCall	ResetPrivatePro
cEnd
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MISCMapDStoDATA](/functions/win31-core-kernel/miscmapdstodata-97a72373) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1079 | call | confirmed |
| [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1082 | call | confirmed |
| [FreeBuffer](/functions/win31-core-kernel/freebuffer-90de2631) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1087 | call | confirmed |
| [BufferInit](/functions/win31-core-kernel/bufferinit-63aa0855) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1097 | call | confirmed |
| [FindSection](/functions/win31-core-kernel/findsection-55749aee) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1128 | call | confirmed |
| [FindKey](/functions/win31-core-kernel/findkey-4b032370) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1138 | call | confirmed |
| [UnlockBuffer](/functions/win31-core-kernel/unlockbuffer-c6e4f2e0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1201 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1216 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1229 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1232 | call | confirmed |
| [strlen](/functions/win31-core-kernel/strlen-a4115b89) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1234 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1236 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1241 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1262 | call | confirmed |
| [strlen](/functions/win31-core-kernel/strlen-a4115b89) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1274 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1276 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1281 | call | confirmed |
| [strlen](/functions/win31-core-kernel/strlen-a4115b89) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1292 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1294 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1299 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1329 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1337 | call | confirmed |
| [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1340 | call | confirmed |
| [UnlockBuffer](/functions/win31-core-kernel/unlockbuffer-c6e4f2e0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1343 | call | confirmed |
| [FreeBuffer](/functions/win31-core-kernel/freebuffer-90de2631) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1344 | call | confirmed |

## Related functions

- [SetDefaultPro](/functions/win31-core-kernel/setdefaultpro-74310eab) — WIN31/CORE/KERNEL/USERPRO.ASM
- [SetPrivatePro](/functions/win31-core-kernel/setprivatepro-6abda337) — WIN31/CORE/KERNEL/USERPRO.ASM
- [ResetPrivatePro](/functions/win31-core-kernel/resetprivatepro-53406fac) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetProfileInt](/functions/win31-core-kernel/getprofileint-250ed264) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetKeys](/functions/win31-core-kernel/getkeys-e18f93fb) — WIN31/CORE/KERNEL/USERPRO.ASM
- [FindSection](/functions/win31-core-kernel/findsection-55749aee) — WIN31/CORE/KERNEL/USERPRO.ASM
- [FindKey](/functions/win31-core-kernel/findkey-4b032370) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetString](/functions/win31-core-kernel/getstring-e0ced38d) — WIN31/CORE/KERNEL/USERPRO.ASM
- [BufferInit](/functions/win31-core-kernel/bufferinit-63aa0855) — WIN31/CORE/KERNEL/USERPRO.ASM
- [strlen](/functions/win31-core-kernel/strlen-a4115b89) — WIN31/CORE/KERNEL/USERPRO.ASM
- [strcmpi](/functions/win31-core-kernel/strcmpi-79a493b9) — WIN31/CORE/KERNEL/USERPRO.ASM
- [WriteCheck](/functions/win31-core-kernel/writecheck-76268172) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetPrivateProfileInt](/functions/win31-core-kernel/getprivateprofileint-a431afde) — WIN31/CORE/KERNEL/USERPRO.ASM
- [GetPrivateProfileString](/functions/win31-core-kernel/getprivateprofilestring-5fdf8d11) — WIN31/CORE/KERNEL/USERPRO.ASM
- [WritePrivateProfileString](/functions/win31-core-kernel/writeprivateprofilestring-c525c299) — WIN31/CORE/KERNEL/USERPRO.ASM

There are 4 more functions in [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
