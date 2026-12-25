---
title: "check_TEMP (KERNEL)"
description: "check_TEMP is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 2424) that validates its input. Signature, definition, callers and call sites for…"
keywords:
  - "check_TEMP"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/check-temp-a99dc104"
sidebar_label: "check_TEMP"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"check_TEMP is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 2424) that validates its input. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"check_TEMP (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"check_TEMP, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-temp-a99dc104\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/check-temp-a99dc104\",\"name\":\"check_TEMP\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"check_TEMP\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# check_TEMP

check_TEMP is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 2424) that validates its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDBOOT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDBOOT.ASM#L2424) |
| Lines | 2424-2538 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	check_TEMP,<PUBLIC,NEAR>,<ds,es>
```
## Full definition

```nasm
cProc	check_TEMP,<PUBLIC,NEAR>,<ds,es>
ifdef	DBCS
	localW	pMyBuf
endif
cBegin
	pusha
	SetKernelDS
	sub	sp,130
	mov	di,sp
	CheckKernelDS
	mov	ds,TopPDB
	UnSetKernelDS
	mov	ds,ds:[PDB_environ]
	xor	si, si			; assume DS:SI points to environment
	cCall	GetTempDrive,<si>
	smov	es,ss
	cld
	stosw
ifdef	DBCS
	mov	pMyBuf,di		; save string offset(exclude D:)
endif
stmp2:
	lodsw
	or	al,al			; no more enviroment
ifdef	DBCS
	jnz	@F			; I hate this
	jmp	stmpNo1
@@:
else
	jz	stmpNo1
endif
	cmp	ax,'ET'			; Look for TEMP=
	jne	stmp3
	lodsw
	cmp	ax,'PM'
	jne	stmp3
	lodsb
	cmp	al,'='
	je	stmpYes
stmp3:	lodsb
	or	al,al
	jnz	stmp3
	jmp	stmp2
stmpYes:
	push	si			; save pointer to TEMP
	push	ds

	push	si			; spaces are legal, but they
lookForSpace:				; confuse too many apps, so
	lodsb				; we treat them as illegal
	cmp	al, ' '
	jz	stmpFoundSpace
	or	al, al
	jnz	lookForSpace
	pop	si
	cmp	byte ptr [si+1],':'
	jne	stmpnodrive
	and	byte ptr [si],NOT 20h	; springboard needs this!
	dec	di
	dec	di
stmpnodrive:
	lodsb
	or	al,al
	jz	stmpNo
	stosb
	jmp	stmpnodrive

stmpNo:
	mov	ax,'~\'
	cmp	es:[di-1],al		; does it already end in \
	jnz	stmpNoF			; no, just store it
	dec	di			; override it
ifdef	DBCS
	push	si
	mov	si,pMyBuf
	call	FarMyIsDBCSTrailByte	;is that '\' a DBCS trailing byte?
	cmc
	adc	di,0			;skip it if yes.
	pop	si
endif
stmpNoF:
	stosw
	xor	ax,ax
	stosb				; zero terminate the sucker
	pop	es			; recover pointer to TEMP
	pop	di
	smov	ds,ss
	mov	dx,sp
	mov	ax,5B00h
	xor	cx,cx
	DOSCALL
	jnc	stmpClose
	cmp	al,80			; Did we fail because the file
	jz	stmpNo1 		;  already exists?
stmpNukeIt:
	sub	di,5			; Get the TEMP= part.
@@:	mov	al,'x'
	xchg	al,es:[di]
	inc	di
	or	al,al
	jnz	@B
	mov	byte ptr es:[di-1],0
	jmps	stmpNo1

stmpClose:
	mov	bx,ax
	mov	ah,3Eh
	DOSCALL
	mov	ah,41h
	DOSCALL

stmpNo1:
	add	sp,130
	popa
cEnd
```
## Description

- **Inferred:** 115 lines of masm-win assembly. The body contains 2 call/jump instructions and references 12 registers.
- Calls: GetTempDrive, MyIsDBCSTrailByte.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 18 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 18 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BX, CX, DI, DS, DX, ES, SI, SP, SS |
| Push / pop | 5 / 5 |
| Stack adjustment | 130, 130 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2010 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2010
	cCall	InternalEnableDOS	; Enable int21 hooks
;sb4:
	call	check_TEMP

; Get the shell name from SYSTEM.INI
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetTempDrive](/functions/win31-core-kernel/gettempdrive-39ac11f6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2438 | call | confirmed |
| [MyIsDBCSTrailByte](/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2499 | call | confirmed |

## Related functions

- [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [new_code](/functions/win31-core-kernel/new-code-7371a3f7) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootTraceChar](/functions/win31-core-kernel/boottracechar-904da71a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadNewExe](/functions/win31-core-kernel/loadnewexe-1caa7dc4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootDone](/functions/win31-core-kernel/bootdone-6a749c8a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [get_windir](/functions/win31-core-kernel/get-windir-67cdc0ba) — WIN31/CORE/KERNEL/LDBOOT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
