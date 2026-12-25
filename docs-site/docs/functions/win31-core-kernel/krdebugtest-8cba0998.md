---
title: "_krDebugTest (KERNEL) (RIPAUX.ASM)"
description: "myDS equ word ptr [bp-6] Signature, definition, callers and call sites for _krDebugTest in the documented Windows 3.1 source tree."
keywords:
  - "_krDebugTest"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/krdebugtest-8cba0998"
sidebar_label: "_krDebugTest"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"myDS equ word ptr [bp-6] Signature, definition, callers and call sites for _krDebugTest in the documented Windows 3.1 source tree.\",\"headline\":\"_krDebugTest (KERNEL) (RIPAUX.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"_krDebugTest, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/krdebugtest-8cba0998\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/krdebugtest-8cba0998\",\"name\":\"_krDebugTest\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"_krDebugTest\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# _krDebugTest

myDS equ word ptr [bp-6]

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/RIPAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIPAUX.ASM#L308) |
| Lines | 308-380 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if      KDEBUG; ifdef DISABLE |
| Parser | asm |

## Signature

```nasm
_krDebugTest proc far
```
## Full definition

```nasm
_krDebugTest proc far			;Per-component - check right flags
public _krDebugTest
	push	bp
	mov	bp, sp
	push	ds			; at BP-2
	push	ax			; at BP-4
	mov	ax, _DATA
	cmp	ax, 1000h		;; DATA should be selector, not addr
	jnc	skip
	mov	ds, ax
	assume	ds:_DATA

	mov	ax, [flags]		; See if component enabled
	and	ax, [_krInfoLevel]
	and	al, byte ptr [_Win3InfoLevel] ; See if system enabled
	cmp	ax, [flags]
	jnz	skip

	push	bx            		; Print it, so format message
	test	al, DEB_ERRORS
	mov	bx, dataoffset STR_krError
	jnz	@F
	test	al, DEB_WARNS
	mov	bx, dataoffset STR_krWarn
	jnz	@F
	test	al, DEB_TRACES
	mov	bx, dataoffset STR_krTrace
	jz	short deb_no_msg_type

@@:	push	bx
	call	KOutDSStr

deb_no_msg_type:
	mov	bx, dataoffset STR_krTable
	or	ah, ah
	jz	deb_show_it
@@:     add	bx, 2			; get next string table entry
	shr	ah, 1			; find which category
	jnz	@B

deb_show_it:
	push	[bx]			;; push parameter
	call	KOutDSStr
	pop	bx			;; restore reg

	mov	ax, [appAX]		; print message passed in
	push	ds
	mov	ds, appDS               ; restore App ds for error strings
	push	[msg]
	call	KOutDSStr
	pop	ds			; restore kernel DS

	mov	ax, [flags]		; shall we have a breakpoint?
	and	ax, [_krBreakLevel]
	and	al, byte ptr _Win3BreakLevel
	cmp	ax, [flags]
	jnz	skip

	INT3_DEBUG
skip:
	test    byte ptr [flags], DEB_FERRORS
	jz	@F

        push    0
        push    cs:MyCSDS
	push	word ptr [bp+8]
	cCall	FatalAppExit	;,<0,DGROUP,[bp+8]>
@@:
	pop	ax
	pop	ds
	pop	bp
	retf
_krDebugTest endp
```
## Description

- Source comment: myDS	equ	word ptr [bp-6]
- **Inferred:** 73 lines of masm-win assembly. The body contains 3 call/jump instructions and references 8 registers.
- Calls: KOutDSStr.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the PROC convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 9 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 9 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | MASM PROC: far, PUBLIC |
| Attributes | far, PUBLIC |
| Registers referenced | AH, AL, AX, BP, BX, CS, DS, SP |
| Push / pop | 10 / 5 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/KERNEL.INC](/files/win31-core-kernel/kernel-inc-8d8bd7a6) | 60 | import | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/KERNEL.INC, line 60

ifndef win3deb
externFP    _krDebugTest
endif
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 338 | call | confirmed |
| [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 350 | call | confirmed |
| [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 357 | call | confirmed |

## Related functions

- [FatalExit](/functions/win31-core-kernel/fatalexit-e8953619) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [_krDebugTest](/functions/win31-core-kernel/krdebugtest-a7d10aca) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [FatalExit](/functions/win31-core-kernel/fatalexit-154ec420) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [FatalExitDeath](/functions/win31-core-kernel/fatalexitdeath-1197a9b0) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [GetSymFileName](/functions/win31-core-kernel/getsymfilename-1adf57cb) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [OpenSymFile](/functions/win31-core-kernel/opensymfile-4c7ef9d7) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [GetDebugString](/functions/win31-core-kernel/getdebugstring-2c793fe6) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [GetExeHead](/functions/win31-core-kernel/getexehead-538a4084) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [LSHL](/functions/win31-core-kernel/lshl-af717070) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [FarKernelError](/functions/win31-core-kernel/farkernelerror-9f4e9e24) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [NearKernelError](/functions/win31-core-kernel/nearkernelerror-78173fb2) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [IsCodeSelector](/functions/win31-core-kernel/iscodeselector-6ee74ada) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [DebugBreak](/functions/win31-core-kernel/debugbreak-92d9fe25) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [TextMode](/functions/win31-core-kernel/textmode-b73d8b57) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [DoAbort](/functions/win31-core-kernel/doabort-93767521) — WIN31/CORE/KERNEL/RIPAUX.ASM

There are 4 more functions in [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
