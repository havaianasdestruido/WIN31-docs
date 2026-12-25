---
title: "_krDebugTest (KERNEL)"
description: "_krDebugTest is an assembly entry point in WIN31/CORE/KERNEL/RIPAUX.ASM (line 189) that performs a specific step of the subsystem it belongs to."
keywords:
  - "_krDebugTest"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/krdebugtest-a7d10aca"
sidebar_label: "_krDebugTest"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"_krDebugTest is an assembly entry point in WIN31/CORE/KERNEL/RIPAUX.ASM (line 189) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"_krDebugTest (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"_krDebugTest, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/krdebugtest-a7d10aca\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/krdebugtest-a7d10aca\",\"name\":\"_krDebugTest\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"_krDebugTest\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# _krDebugTest

_krDebugTest is an assembly entry point in WIN31/CORE/KERNEL/RIPAUX.ASM (line 189) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/RIPAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIPAUX.ASM#L189) |
| Lines | 189-299 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if      KDEBUG |
| Parser | asm |

## Signature

```nasm
cProc   _krDebugTest,<PUBLIC, FAR, NONWIN>,<DS>
```
## Full definition

```nasm
cProc   _krDebugTest,<PUBLIC, FAR, NONWIN>,<DS>
	ParmW   flags
	ParmW	psz
	LocalW	axSave
	LocalW	bxSave
	LocalW	esSave
	LocalB	fBreakPrint
cBegin
	assumes ds,NOTHING
	mov	axSave,ax	; save these regs before they're trashed
	mov	bxSave,bx
	mov	esSave,es

;
; If this .exe hasn't been relocated yet, just call FatalExit.
;
	mov     ax,cs:MyCSDS
	cmp     ax,1000h        ;; DATA should be selector, not addr
	jc      @F
	jmp     kdtnobreak
@@:
	mov     es,ax
assumes es,DATA
;
; First use DebugOptions to determine whether we should print anything
; and/or break with a fatalexit.
;
	errnz   low(DBF_SEVMASK)
	errnz   low(DBF_TRACE)
	errnz   low(DBF_WARNING)
	errnz   low(DBF_ERROR)
	errnz   low(DBF_FATAL)

	mov     bx,es:DebugOptions
	mov     ax,flags
	and     ah,high(DBF_SEVMASK)
	mov     al,2                ; fBreak = FALSE, fPrint = TRUE
	cmp     ah,high(DBF_TRACE)
	jnz     notrace

	push    ax
	mov     es:fKTraceOut, 1    ; Set flag for DebugWrite
	mov     ax,flags            ; if (!((flags & DBF_FILTERMASK) & DebugFilter))
	and     ax,DBF_FILTERMASK
	test    ax,es:DebugFilter
	pop     ax
	jnz     @F
	and     al,not 2            ;    fPrint = FALSE
	jmp     short kdtnobreak
@@:
	test    bx,DBO_TRACEBREAK   ; else if (DebugOptions & DBO_TRACEBREAK)
	jnz     kdtbreak            ;    fBreak = TRUE
	jmp     short kdtnobreak

notrace:
	cmp     ah,high(DBF_WARNING)
	jnz     nowarn
	test    bx,DBO_WARNINGBREAK
	jnz     kdtbreak
	jmp     short kdtnobreak
nowarn:
	cmp     ah,high(DBF_ERROR)
	jnz     dofatal
	test    bx,DBO_NOERRORBREAK
	jnz     kdtnobreak
	jmp     short kdtbreak
dofatal:
	test    bx,DBO_NOFATALBREAK
	jnz     kdtnobreak
	errn$   kdtbreak
kdtbreak:
	or      al,1            ; fBreak = TRUE
kdtnobreak:
;
; If DBO_SILENT, then fPrint = FALSE
;
	test    bx,DBO_SILENT
	jz      @F
	and     al,not 2
@@:
	mov     fBreakPrint,al
;
; if (fBreak || fPrint)
;    print out the string
;
	or      al,al           ; if !(fBreak | fPrint)
	jz      kdtnoprint

assumes es,NOTHING
	mov	es,esSave	; restore registers
	mov	ax,axSave
	mov	bx,bxSave
	push    psz
	call    KOutDSStr       ; output the string

	push    offset szCRLF
	call    KOutDSStr

kdtnoprint:
	test    fBreakPrint,1   ; if fBreak, then FatalExit
	jz      kdtexit
kdtdobreak:
	cCall   FatalExit,<flags>
kdtexit:
	SetKernelDS es
	mov	es:fKTraceOut,0 ; Clear DebugWrite flag

	mov	ax, axSave
	mov	bx, bxSave
	mov	es, esSave
cEnd
```
## Description

- **Inferred:** 111 lines of masm-win assembly. The body contains 3 call/jump instructions and references 7 registers.
- Calls: KOutDSStr, FatalExit.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `flags` | `WORD` | **Inferred:** declared with `ParmW   flags`, a stack argument. |
| `psz` | `WORD` | **Inferred:** declared with `ParmW	psz`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 17 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 17 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR, NONWIN |
| Registers referenced | AH, AL, AX, BX, CS, DS, ES |
| Push / pop | 3 / 1 |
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
| [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 282 | call | confirmed |
| [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 285 | call | confirmed |
| [FatalExit](/functions/win31-core-kernel/fatalexit-e8953619) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 291 | call | confirmed |

## Related functions

- [FatalExit](/functions/win31-core-kernel/fatalexit-e8953619) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [_krDebugTest](/functions/win31-core-kernel/krdebugtest-8cba0998) — WIN31/CORE/KERNEL/RIPAUX.ASM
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
