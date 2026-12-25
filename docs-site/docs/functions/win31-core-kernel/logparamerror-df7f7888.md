---
title: "LogParamError (KERNEL)"
description: "void WINAPI LogParamError(UINT err, FARPROC lpfn, void FAR* param) Signature, definition, callers and call sites for LogParamError in the documented Windows…"
keywords:
  - "LogParamError"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/logparamerror-df7f7888"
sidebar_label: "LogParamError"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"void WINAPI LogParamError(UINT err, FARPROC lpfn, void FAR* param) Signature, definition, callers and call sites for LogParamError in the documented Windows\\u2026\",\"headline\":\"LogParamError (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LogParamError, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/logparamerror-df7f7888\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/logparamerror-df7f7888\",\"name\":\"LogParamError\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LogParamError\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LogParamError

void WINAPI LogParamError(UINT err, FARPROC lpfn, void FAR* param)

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/RIPAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIPAUX.ASM#L1032) |
| Lines | 1032-1064 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   LogParamError,<PUBLIC, FAR, PASCAL, NONWIN>
```
## Full definition

```nasm
cProc   LogParamError,<PUBLIC, FAR, PASCAL, NONWIN>
ParmW   err
ParmD   lpfn
ParmD   param
cBegin
assumes ds,NOTHING
        SAVEREGS

        ; Call debugger hook (note the reversed parameter order)
	;
	cCall   DebugLogParamError,<param, lpfn, err>

if KDEBUG
	push    ds
	SetKernelDS
assumes ds,DATA
	mov	bx, [bp+0]		; address of faulting code
	mov	bx, ss:[bx+0]
;	mov	bx, ss:[bx+0]
	mov	bx, ss:[bx+4]
	cCall   LogParamError2,<err, lpfn, param, bx>
	UnsetKernelDS
	pop     ds
assumes ds,NOTHING
        or      ax,ax               ; test break flag
endif
	RESTOREREGS
if KDEBUG
        jz      @F                  ; break if needed
        INT3_DEBUG
@@:
endif
cEnd
```
## Description

- Source comment: void WINAPI LogParamError(UINT err, FARPROC lpfn, void FAR* param)
- **Inferred:** 33 lines of masm-win assembly. The body contains 2 call/jump instructions and references 5 registers.
- Calls: DebugLogParamError, LogParamError2.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `err` | `WORD` | **Inferred:** declared with `ParmW   err`, a stack argument. |
| `lpfn` | `DWORD` | **Inferred:** declared with `ParmD   lpfn`, a stack argument. |
| `param` | `DWORD` | **Inferred:** declared with `ParmD   param`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR, PASCAL, NONWIN |
| Registers referenced | AX, BP, BX, DS, SS |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DebugLogParamError](/functions/win31-core-kernel/debuglogparamerror-badc04a2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1042 | call | confirmed |
| [LogParamError2](/functions/win31-core-kernel/logparamerror2-4e6a495f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1052 | call | confirmed |

## Related functions

- [FatalExit](/functions/win31-core-kernel/fatalexit-e8953619) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [_krDebugTest](/functions/win31-core-kernel/krdebugtest-a7d10aca) — WIN31/CORE/KERNEL/RIPAUX.ASM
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

There are 4 more functions in [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
