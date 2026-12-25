---
title: "SlowBoot (KERNEL)"
description: "SlowBoot is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 1780) that performs a specific step of the subsystem it belongs to."
keywords:
  - "SlowBoot"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/slowboot-7a8b6217"
sidebar_label: "SlowBoot"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SlowBoot is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 1780) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"SlowBoot (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SlowBoot, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/slowboot-7a8b6217\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/slowboot-7a8b6217\",\"name\":\"SlowBoot\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SlowBoot\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SlowBoot

SlowBoot is an assembly entry point in WIN31/CORE/KERNEL/LDBOOT.ASM (line 1780) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDBOOT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDBOOT.ASM#L1780) |
| Lines | 1780-2076 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	SlowBoot,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	SlowBoot,<PUBLIC,NEAR>
cBegin nogen

	CheckKernelDS
	ReSetKernelDS

GPPI	macro	sect, key, defval, file, storeit
	push	ds
	push	dataoffset sect

	push	ds
	push	dataoffset key

	push	defval

	push	ds
	push	dataoffset file

	call	GetPrivateProfileInt
ifb	<storeit>
	mov	defval, ax
endif
endm


GPPS	macro	sect, key, defval, here, hereLen, file
	push	ds
	push	dataoffset sect

	push	ds
	push	dataoffset key

	push	ds
	push	dataoffset defval

	push	ds
	push	dataoffset here

	push	hereLen

	push	ds
	push	dataoffset file

	call	GetPrivateProfileString
endm

GPPS1	macro	sect, key, defval, here, hereLen, file
	push	ds
	push	dataoffset sect

	push	ds
	push	key

	push	ds
	push	defval

	push	ds
	push	dataoffset here

	push	hereLen

	push	ds
	push	dataoffset file

	call	GetPrivateProfileString
endm

GPI	macro	sect, key, defval, storeit
	push	ds
	push	dataoffset sect

	push	ds
	push	dataoffset key

	push	defval

	call	GetProfileInt
ifb	<storeit>
	mov	defval, ax
endif
endm

ife PMODE32
        xor     ax,ax
        mov     al,fPadCode
        GPPI    Standard, PadCodeStr, ax, BootFile, nostore
        or      al,ah
        mov     fPadCode,al
endif

if SHERLOCK
	GPI	szKernel, szGPC, gpEnable
endif

if KDEBUG
ifdef DISABLE
	GPPI	szDebugSect, szKRInfo, _krInfoLevel, BootFile

	GPPI	szDebugSect, szKRBreak, _krBreakLevel, BootFile

	GPPI	szDebugSect, szWin3Info, _Win3InfoLevel, Bootfile

	GPPI	szDebugSect, szWin3Break, _Win3BreakLevel, Bootfile
endif
endif	;KDEBUG

	GPPS	szDebugSect, szOutputTo, szAux, BootBuf, BootBufLen, BootFile
	or	ax, ax
	jz	@F
	cmp	ax, BootBufLen-2
	jz	@F

	mov	ah, 3ch		; creat file (zero length)
	xor	cx, cx
	mov	dx, dataOffset BootBuf
	DOSCALL
	jc	@F

	mov	bx, ax
	mov	ah, 3eh		; now close it
	DOSCALL
	jc	@F

	mov	ax, 3d42h	; open inherit, deny none, read/write
	DOSCALL
	jc	@F

	mov	bx, ax		; dup handle
	mov	cx, 3		; force AUX to be this file
	mov	ah, 46h
	DOSCALL

	mov	ah, 3eh		; close temp file
	DOSCALL
	mov	wDefRIP, 'i'	; since AUX is redirected, assume Ignore RIP
@@:

	GPPI	BootSect, FilesCached, MAXFHCACHELEN, BootFile, nostore
	cmp	ax, MINFHCACHELEN		; Validate length
	jae	@F
	mov	ax, MINFHCACHELEN
@@:	cmp	ax, MAXFHCACHELEN
	jbe	@F
	mov	ax, MAXFHCACHELEN
@@:	mov	fhCacheLen, ax		; Adjust # of cached file handles
	shl	ax, 1
	shl	ax, 1
	add	ax, dataoffset fhCache
	mov	fhCacheEnd, ax

	GPPI    BootSect, IdleSegLoad, 1, BootFile, nostore
	mov	fPokeAtSegments, al

	mov	bootExecBlock.lpfcb1.off,dataOffset win_show
	mov	bootExecBlock.lpfcb1.sel,ds
	mov	es,topPDB
	mov	bootExecBlock.lpcmdline.off,80h
	mov	bootExecBlock.lpcmdline.sel,es
	mov	lpBootApp.off,dataOffset app_name
	mov	lpBootApp.sel,ds
	cmp	graphics,1
	jnz	sb1

	mov	lpBootApp.off,dataOffset defapp
	mov	lpBootApp.sel,ds

sb1:	mov	di,dataOffset bootMods

sbloop1:
	cCall	LoadNewExe,<di>
	SetKernelDS	es
	mov	cx,-1
	xor	ax,ax
	cld
	repnz	scasb
	cmp	di,dataOffset winmods
	jb	sbloop1

	cmp	graphics,1
	jz	sbloop2
;	 cCall	 InitFwdRef
	jmps	sb4
	UnSetKernelDS	es

sbloop2:				; load USER.EXE, GDI.EXE
	cCall	LoadNewExe,<di>
        push    ax                      ; Save hInst return value
	SetKernelDS	es
	mov	cx,-1
	xor	ax,ax
	cld
	repnz	scasb
        pop     si                      ; Get hInst of latest module in SI

        ;** If we just loaded the keyboard driver, we want to
        ;**     point our explicit link variables to the AnsiToOem and
        ;**     OemToAnsi functions so OpenFile can use them for the
        ;**     remaining boot modules
        cmp     di,dataOffset szAfterKeyboardDriver
        jne     SB_NotKeyboardDriver

        push    ds                      ; Save regs we care about
        push    di
	regptr	pStr,ds,bx

	mov	bx,dataOffset keyprocstr
	cCall	GetProcAddress,<si,pStr>
	mov	pKeyProc.off,ax
	mov	pKeyProc.sel,dx

	mov	bx,dataOffset keyprocstr1
	cCall	GetProcAddress,<si,pStr>
	mov	pKeyProc1.off,ax
	mov	pKeyProc1.sel,dx

	pop     di
	pop     ds

SB_NotKeyboardDriver:
	cmp	di,dataOffset defapp
	jb	sbloop2

; OPTIMIZE BEGIN

; OPTIMIZE END

sb4:
	cCall	InitFwdRef              ; Gets stuff we can't dynalink to
	cCall	InternalEnableDOS	; Enable int21 hooks
;sb4:
	call	check_TEMP

; Get the shell name from SYSTEM.INI

	GPPS	BootSect, Shell, lpBootApp.off, BootBuf, BootBufLen, BootFile

	;** Here we need to convert the command line to ANSI
	cmp     WORD PTR pKeyProc1[2],0 ; Paranoia...
	jz      @F

	;** Zero terminate the string before passing to OemToAnsi
	mov     es,bootExecBlock.lpcmdline.sel
	mov     bl,es:[80h]             ; Get length byte
	xor     bh,bh
	xchg    BYTE PTR es:[bx+81h],bh ; Replace terminator char with zero

	;** Call the keyboard driver
	push    es                      ; Save the seg reg
	push    bx                      ; Save offset and char saved
	push    es
	push    81h                     ; Always starts here (fixed offset)
	push    es
	push    81h
	cCall	[pKeyProc1]             ; Call OemToAnsi in keyboard driver
	pop     bx                      ; Get saved info
	pop     es
	mov     al,bh                   ; Saved char from string
	xor     bh,bh
	mov     BYTE PTR es:[bx+81h],al ; Replace the character
@@:

	mov	ax,dataOffset bootExecBlock
	regptr	dsax,ds,ax
	cmp	graphics,1
	jz	@F

	cCall	LoadModule,<lpBootApp,dsax>
	or	kernel_flags,KF_pUID
	mov	fBooting,0
	jmps	asdf

@@:	cCall	FlushCachedFileHandle,<hUser>	; in case 100 fonts are loaded
	farptr	lpBootBuf,ds,di
	mov	di, dataoffset BootBuf
	cCall	LoadModule,<lpBootBuf,dsax>

asdf:
	cmp	ax,32
	jbe	sb6

	cCall	GetExePtr,<ax>
	mov	hShell, ax
	jmp	bootdone

sb6:
	ReSetKernelDS
	les	bx, lpBootApp
	krDebugOut DEB_ERROR, "BOOT: unable to load @ES:BX"
	cCall	LoadFail,<lpBootApp>

;	cmp	pDisableProc.sel,0	; Is there a USER around yet?
;	jz	@F
;	cCall	pDisableProc
;@@:
	jmp	bootfail
	UnSetKernelDS
cEnd nogen
```
## Description

- **Inferred:** 297 lines of masm-win assembly. The body contains 8 call/jump instructions and references 12 registers.
- Calls: LoadNewExe, InitFwdRef, InternalEnableDOS, check_TEMP, GetExePtr, BootDone, LoadFail.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 19 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 19 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BH, BL, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 43 / 5 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LoadNewExe](/functions/win31-core-kernel/loadnewexe-1caa7dc4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1949 | call | confirmed |
| [LoadNewExe](/functions/win31-core-kernel/loadnewexe-1caa7dc4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1965 | call | confirmed |
| [InitFwdRef](/functions/win31-core-kernel/initfwdref-4dd6029d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2007 | call | confirmed |
| [InternalEnableDOS](/functions/win31-core-kernel/internalenabledos-9a0086fb) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2008 | call | confirmed |
| [check_TEMP](/functions/win31-core-kernel/check-temp-a99dc104) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2010 | call | confirmed |
| [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2060 | call | confirmed |
| [BootDone](/functions/win31-core-kernel/bootdone-6a749c8a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2062 | tail-call | confirmed |
| [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2068 | call | confirmed |

## Related functions

- [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [new_code](/functions/win31-core-kernel/new-code-7371a3f7) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootTraceChar](/functions/win31-core-kernel/boottracechar-904da71a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [ttywrite](/functions/win31-core-kernel/ttywrite-3e38041c) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadFail](/functions/win31-core-kernel/loadfail-16b6e5c4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [LoadNewExe](/functions/win31-core-kernel/loadnewexe-1caa7dc4) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [BootDone](/functions/win31-core-kernel/bootdone-6a749c8a) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [check_TEMP](/functions/win31-core-kernel/check-temp-a99dc104) — WIN31/CORE/KERNEL/LDBOOT.ASM
- [get_windir](/functions/win31-core-kernel/get-windir-67cdc0ba) — WIN31/CORE/KERNEL/LDBOOT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
