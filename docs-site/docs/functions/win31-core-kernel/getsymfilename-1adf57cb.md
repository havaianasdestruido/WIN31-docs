---
title: "GetSymFileName (KERNEL)"
description: "GetSymFileName is an assembly entry point in WIN31/CORE/KERNEL/RIPAUX.ASM (line 518) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "GetSymFileName"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getsymfilename-1adf57cb"
sidebar_label: "GetSymFileName"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetSymFileName is an assembly entry point in WIN31/CORE/KERNEL/RIPAUX.ASM (line 518) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"GetSymFileName (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetSymFileName, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getsymfilename-1adf57cb\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getsymfilename-1adf57cb\",\"name\":\"GetSymFileName\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetSymFileName\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetSymFileName

GetSymFileName is an assembly entry point in WIN31/CORE/KERNEL/RIPAUX.ASM (line 518) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/RIPAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RIPAUX.ASM#L518) |
| Lines | 518-572 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | else(ife KDEBUG) |
| Parser | asm |

## Signature

```nasm
cProc GetSymFileName,<PUBLIC,NEAR>,<ds,si,di>
```
## Full definition

```nasm
cProc GetSymFileName,<PUBLIC,NEAR>,<ds,si,di>

ParmW hExe
ParmD lpName

cBegin
	cld
	les	di,lpName
	SetKernelDS
;;	cmp	fWinX,0
;;	je	slowboot
;;	mov	ax,hExe
;;	cmp	hExeHead,ax
;;	mov	ds,ax
;;	UnSetKernelDS
;;	je	makename
;;	mov	si,ds:[ne_pfileinfo]
;;	or	si,si
;;	jnz	havename
;;makename:
;;	mov	si,ds:[ne_restab]
;;	xor	ax,ax
;;	lodsb
;;	mov	cx,ax
;;	rep	movsb
;;appendext:
;;	mov	ax,'S.'
;;	stosw
;;	mov	ax,'MY'
;;	stosw
;;	xor	ax,ax
;;	stosb
;;	jmps	namedone
;;
;;slowboot:
	mov	ds,hExe
	mov	si,ds:[ne_pfileinfo]
havename:
	add	si,opFile
nameloop:
	lodsb
	cmp	al,'.'
	je	appendext
	stosb
	jmp	nameloop
appendext:
	mov	ax,'S.'
	stosw
	mov	ax,'MY'
	stosw
	xor	ax,ax
	stosb
	les	ax,lpName
	mov	dx,es
cEnd
```
## Description

- **Inferred:** 55 lines of masm-win assembly. The body contains 0 call/jump instructions and references 8 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hExe` | `WORD` | **Inferred:** declared with `ParmW hExe`, a stack argument. |
| `lpName` | `DWORD` | **Inferred:** declared with `ParmD lpName`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 2 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 2 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, CX, DI, DS, DX, ES, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [FindSegSyms](/functions/win31-core-kernel/findsegsyms-78aa8d43) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 274 | call | confirmed |
| [FindSegSyms](/functions/win31-core-kernel/findsegsyms-78aa8d43) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 312 | call | confirmed |

## Usage examples

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 274
				{
					lpRipInfo->pSymName = (LPSTR)lpRipInfo->symName;
					GetSymFileName(hExe, lpRipInfo->pSymName);
					if ((lpRipInfo->symFH = OpenSymFile(lpRipInfo->pSymName)) != -1)
					{
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 312
ModName:
					/* Put Module on line:  USER(0033)XXXX:XXXX */
					GetSymFileName(hExe, lpRipInfo->symName);
					lpRipInfo->pSymName = GetModName(lpRipInfo->symName);
					*lpRipInfo->pSymName++ = '(';
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [FatalExit](/functions/win31-core-kernel/fatalexit-e8953619) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [_krDebugTest](/functions/win31-core-kernel/krdebugtest-a7d10aca) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [_krDebugTest](/functions/win31-core-kernel/krdebugtest-8cba0998) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [FatalExit](/functions/win31-core-kernel/fatalexit-154ec420) — WIN31/CORE/KERNEL/RIPAUX.ASM
- [FatalExitDeath](/functions/win31-core-kernel/fatalexitdeath-1197a9b0) — WIN31/CORE/KERNEL/RIPAUX.ASM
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
