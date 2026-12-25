---
title: "ParseFile (KERNEL)"
description: "ParseFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1406) that parses its input. Signature, definition, callers and call sites for…"
keywords:
  - "ParseFile"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/parsefile-8f50de5c"
sidebar_label: "ParseFile"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ParseFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1406) that parses its input. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"ParseFile (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ParseFile, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/parsefile-8f50de5c\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/parsefile-8f50de5c\",\"name\":\"ParseFile\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ParseFile\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ParseFile

ParseFile is an assembly entry point in WIN31/CORE/KERNEL/LDOPEN.ASM (line 1406) that parses its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDOPEN.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDOPEN.ASM#L1406) |
| Lines | 1406-1760 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   ParseFile, <NEAR,PUBLIC>
```
## Full definition

```nasm
cProc   ParseFile, <NEAR,PUBLIC>
        localW  cSlash                  ;Word ptr [bp][-2]
        localW  cchPath                 ;Word ptr [bp][-4]
        localW  fUNC                    ;Flag for UNC name (\\foo\bar)
        localW  fFirstUNC               ;Indicates we are parsing UNC name
cBegin
        mov     cSlash,0                ;Zero the local variables
        mov     cchPath,0
        mov     fUNC,0                  ;Assume it's not UNC
	cld

        ;** If a drive is on the path, parse it.  Otherwise, get the current
        ;**     drive.
	cmp	byte ptr ds:[si+1],':'
	jne	nodrive
	lodsb
	inc	si
	or	al,20h			; convert to lower case
	sub	al,'a'			; convert to number
	jb	@F                      ;Not valid, so return error
	cmp	al,'z'-'a'
	jbe	gotdrive
@@:	jmp	gpFail2
nodrive:
	mov	ah,19h
	DOSCALL
gotdrive:
	mov	dl,al
	inc	dl
	add	al,'A'			; convert to ascii
	mov	ah,':'

        ;** If this is a UNC name, we don't want to copy the drive letter
        ;**     as it is legal but unnecessary for a full path
        mov     fUNC, 1
        mov     fFirstUNC, 1
        cmp     WORD PTR ds:[si], '\\'  ;Is this a UNC? (\\foo\bar)
        je      PF_DriveOK              ;Yes, don't insert drive
        cmp     WORD PTR ds:[si], '//'  ;Is this a UNC? (//foo/bar)
        je      PF_DriveOK              ;Yes, don't insert drive
        mov     fUNC, 0                 ;Nope, not UNC
        mov     fFirstUNC, 0

	stosw				;Write drive letter and colon
        add     cchPath,2               ;Add two chars to path len
PF_DriveOK:
	push	di			; Save beginning of path

        ;** If we start with a slash, we have a qualified path here
        ;*      so we don't have to search to find the current path.
        ;**     Otherwise, we have to find where we are and make the path.
	mov	bx,'/' shl 8 + '\'      ;Separator characters
	mov	al,ds:[si]              ;Get first character
	cmp	al,bh                   ;If it's either one, we have a
	je	getpath0                ;  full path, so don't search
	cmp	al,bl
	je	getpath0
	mov	al,bl                   ;Get a '\'
	stosb                           ;  and put in the buffer
        inc     cchPath                 ;Bump path count
	mov	cx,ds                   ;Prepare for DOS call:  Save DS
	xchg	si,di                   ;DS:SI needs to point to buffer
	mov	ax,es
	mov	ds,ax
	mov	ah,47h                  ;DOS #47:  Get Current Directory
	DOSCALL
	jnc	@F
        jmp     gpfail
@@:
	push	cx	        	;DOS returns OEM characters
	push	bx                      ;  so convert to ANSI
	cCall	MyOemToAnsi,<ds,si,ds,si>
	pop	bx
	pop	ds
	xchg	si,di                   ;Get pointer back
	xor	al,al
	mov	cx,-1
	repnz	scasb                   ;Find the end of the string
        neg     cx
        dec     cx                      ;Don't count the terminator
        dec     cx
        add     cchPath,cx              ;Add into path count
	dec	di                      ;Don't leave DI past the zero byte
ifdef	DBCS				;Check for trailing slash, DBCS-style
	push	si
	push	di
	mov	si,di
	sub	si,cx			;es:si->string address
	dec	di			;es:di->last byte
	call	MyIsDBCSTrailByte	;is the last byte a DBCS trailing byte?
	pop	di
	pop	si
	jnc	loopGD3 		;yes, append a '\'
					;no, fall through
endif
	mov	al,es:[di-1]            ;Check for trailing slash.  Non-DBCS
	cmp	al,bh                   ;If there is one, we're done here
	je	getpath0
	cmp	al,bl
	je	getpath0
IFDEF DBCS
loopGD3:
ENDIF
	mov	al,bl                   ;Put a trailing slash on
	stosb
        inc     cchPath

        ;** Parse the pathname the user gave us
getpath0:
PF_GetPath label NEAR
        public PF_GetPath
	xor	cx,cx                   ;CL=# of chars, CH=# of '.'
	mov	dx,di                   ;DX points to start of user chars
gp0:
	lodsb                           ;Get a character
	cmp	al,bl                   ;Slash?
	je	gp1                     ;Yes
	cmp	al,bh
	jne	gp2                     ;No, skip this
gp1:                                    ;Character is a slash

        ;** If we have a UNC name, two slashes are OK
        ;**     (just at the start of the filename)
        cmp     cchPath, 0              ;Start of path?
        jne     PF_NotUNC               ;No, even if UNC, not valid here
        cmp     fUNC, 0                 ;UNC pathname?
        je      PF_NotUNC               ;No, handle normally
        stosb                           ;Store the first slash
	lodsb                           ;Get the second slash
        inc     cchPath                 ;Another character in string
        jmp     SHORT gp1f              ;Skip double slash failure
PF_NotUNC:

	cmp	ds:[si],bl		; if double slash, bad file name
	jz	gpFail
	cmp	ds:[si],bh
	jz	gpFail

        ;** When we get here, we will be on the first slash AFTER the
        ;**     UNC slashes:  (\\foo\bar) (or any succeeding slash)
        ;**                         ^
        ;**     So, we want clear the fFirstUNC flag so we don't allow
        ;**     more than 8 characters before a dot.
        mov     fFirstUNC, 0
gp1f:
        inc     cSlash                  ; we found a slash
	cmp	cl,ch			; number of chars = number of '.'
	jne	gp1b			; nope....

        or      cx,cx
        jnz     gp001
ifdef	DBCS
	jmp	gp2b			; We need 16 bits branch
else
        jmp     SHORT gp2b
endif
gp001:

	cmp	cl,2			; if more than 2 '.'
	ja	gpFail			; then we are bogus

	dec	di
ifdef	DBCS
	dec	cchPath 		; adjust path string length
endif
	dec	cl
	jz	getpath0
ifdef	DBCS
	dec	di
	dec	di
	mov	dx, di
	sub	di, cchPath
	add	di, 4
	cmp	di, dx
	jnc	gpfail		; illegal path such as "c:.." or "c:\.."
	mov	cchPath, 3
gp1a:
	xor	cx, cx
gp1bb:
	inc	di
	inc	cx
	mov	al, es:[di]
	cmp	al, bl
	jz	gp1c
	call	MyIsDBCSLeadByte
	jc	gp1bb
	inc	di
	inc	cx
	jmp	gp1bb
gp1c:
	cmp	di, dx
	jz	gp1d
	add	cchPath, cx
	jmp	gp1a
gp1d:
	sub	di, cx
	inc	di		    ; new di points previous '\'+1
	jmp	getpath0
else
	mov	di,dx
gp1a:
	dec	di
	mov	al,es:[di-1]
	cmp	al,bl
	je	getpath0
	cmp	al,':'
	jne	gp1a
endif
gpfail:
	pop	ax
gpFail2:
	xor	ax,ax
	jmp	gpexit
gp1b:
	mov	al,bl
	stosb
        inc     cchPath
	jmp	getpath0
gp2:
	or	al,al
        jnz     gp002
        jmp     gpx

gp002:
	cmp	al,' '
	jb	gpFail
	ja	gp20

gp2x:	lodsb			; if space encountered continue scanning...
	or	al,al		; if end of string, all ok
ifdef	DBCS
	jz	gp2x_01
	jmp	gpx
gp2x_01:
else
	jz	gpx
endif
	cmp	al,' '		; if space, keep looking...
	jz	gp2x
	jmps	gpFail		; otherwise error

gp20:	cmp	al,';'
	jz	gpFail
	cmp	al,':'
	jz	gpFail
	cmp	al,','
	jz	gpFail
	cmp	al,'|'
	jz	gpFail
	cmp	al,'+'
	jz	gpFail
	cmp	al,'<'
	jz	gpFail
	cmp	al,'>'
	jz	gpFail
	cmp	al,'"'
	jz	gpFail
	cmp	al,'['
	jz	gpFail
	cmp	al,']'
	jz	gpFail
	cmp	al,'='
	jz	gpFail

	inc	cl			; one more char
ifdef DBCS
	call	MyIsDBCSLeadByte	; First byte of 2 byte character?
	jc	gp2a			; No, convert to upper case
	stosb				; Yes, copy 1st byte
        inc     cchPath
	lodsb				; Fetch second byte
	inc	cl
        jmps    gp2a1			; with no case conversion
gp2a:
endif
	call	MyUpper
gp2a1:
        cmp     cchPath,127		; DOS pathmax is 128, room for null.
	ja	gpFail
gp2b:
	stosb
        inc     cchPath
	cmp	al,'.'
	jne	gp2c
	inc	ch
	mov	ah,cl
	dec	ah
gp2c:
        ;** If this is a UNC name, we can have up to 11 chars in first name
        cmp     fFirstUNC, 0            ;First UNC name?
        je      PF_NotFirstUNC          ;Nope
        or      ch,ch                   ;'.' encountered yet?
        jnz     PF_NotFirstUNC          ;Yes, treat like normal name
        cmp     cl, 11                  ;11 chars allowed with no '.'
        ja      gpFv                    ;Too many
        jmp     gp0                     ;Ok
PF_NotFirstUNC:

        ;** Check other lengths
	cmp	ch,0			; did we find a . yet?
	jz	gpT1			; no, max count is 8
	cmp	cl,12			; otherwise check for 12 chars
	ja	gpFv			; if more, no good
	mov	al,cl
	sub	al,ah
	cmp	al,3+1			; more than 3 chars in extension?
	ja	gpFv
	jmp	gp0			; continue

gpT1:	cmp	cl,8			; did we find 8 chars between / and .
	ja	gpFv			; if more, we fail
	jmp	gp0
gpx:
        ;** UNC names are invalid if they are SHORTER than the following:
        ;**     \\server\share\f
        cmp     fUNC,0                  ;UNC name?
        jz      PF_EnoughSlashes        ;No
        cmp     cSlash,3                ;We count \\ as one slash
        jb      gpFv                    ;Not enough, so fail it
PF_EnoughSlashes:

	cmp	ch,1
	je	gpx1
	ja	gpFv			; if more than 1 we fail
	mov	ah,cl			; No extension given
gpx1:
	mov	es:[di],al		; Zero terminate destination
	xchg	al,ah			; Get length of name in CX

	or	ax,ax
	jnz	gpx2
gpFv:	jmp	gpFail
gpx2:
	cmp	ax,8			; but no more than 8
	ja	gpFv

	pop	ax
	sub	dx,ax			;Get length of path in DX
        inc     dx                      ;Add drive letter and :, less one

        ;** Never a drive letter or colon for the UNC name case
        cmp     fUNC,0                  ;UNC name?
        jz      @F                      ;Yes, don't do this
        dec     dx                      ;UNC names ALWAYS have >=3 slashes
        dec     dx
@@:	mov	ax,dx                   ;AX = length of entire path
        xor     ch,ch                   ;Clear high byte for 16 bit add
	add	ax,cx
        cmp     dx,1                    ;If length is one, we have C:\ case
        jne     @F                      ;Nope
        inc     dx                      ;Bump it
@@:
gpexit:
        mov     di,cSlash               ;DI retured as cSlash
cEnd
```
## Description

- **Inferred:** 355 lines of masm-win assembly. The body contains 5 call/jump instructions and references 16 registers.
- Calls: MyOemToAnsi, MyIsDBCSTrailByte, MyIsDBCSLeadByte, MyUpper.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 78 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 78 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | NEAR, PUBLIC |
| Registers referenced | AH, AL, AX, BH, BL, BP, BX, CH, CL, CX, DI, DL, DS, DX, ES, SI |
| Push / pop | 5 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ParseFileName](/functions/win31-core-kernel/parsefilename-46b401fd) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 416 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 416
	lds	si,lpSrcName		;DS:SI points to source file
        les     di,lpDestName           ;ES:DI points to file buffer
	call	ParseFile		;Form a complete name in buffer
                                        ;  Returns dir len in CX when failing
        or      ax,ax                   ;Successful?
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyOemToAnsi](/functions/win31-core-kernel/myoemtoansi-dfb8b4d7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1477 | call | confirmed |
| [MyIsDBCSTrailByte](/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1495 | call | confirmed |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1590 | call | confirmed |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1672 | call | confirmed |
| [MyUpper](/functions/win31-core-kernel/myupper-63cdc11c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1681 | call | confirmed |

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
