---
title: "CopyName (KERNEL)"
description: "CopyName is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 257) that performs a specific step of the subsystem it belongs to."
keywords:
  - "CopyName"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/copyname-5f8738c9"
sidebar_label: "CopyName"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CopyName is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 257) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"CopyName (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CopyName, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/copyname-5f8738c9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/copyname-5f8738c9\",\"name\":\"CopyName\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CopyName\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CopyName

CopyName is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 257) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDAUX.ASM#L257) |
| Lines | 257-294 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	CopyName,<PUBLIC,NEAR>,<si>
```
## Full definition

```nasm
cProc	CopyName,<PUBLIC,NEAR>,<si>
	parmD   pname
	parmW   pdst
	parmW   fUpper
cBegin
	les	si,pname
	mov	bx,pdst
	mov	cx,127
	mov	dx,fUpper
cn0:
	lods	byte ptr es:[si]
	or	al,al
	jz	cn1
	or	dx,dx
	jz	cn0a
ifdef DBCS
	call	FarMyIsDBCSLeadByte	; test if a char is lead byte of DBC
	jc	@F			; jump if not a DBC
	inc	bx
	mov	ss:[bx],al		; store first byte of DBC
	dec	cx
	jcxz	cn1			; pay attention for counter exhaust...
	lods	byte ptr es:[si]	; fetch a 2nd byte of DBC
	jmps	cn0a
@@:
endif
	call	FarMyUpper
cn0a:
	inc	bx
	mov	ss:[bx],al
	loop	cn0
cn1:
	mov	byte ptr ss:[bx+1],0
	mov	ax,bx
	mov	bx,pdst
	sub	ax,bx
	mov	ss:[bx],al
cEnd
```
## Description

- **Inferred:** 38 lines of masm-win assembly. The body contains 2 call/jump instructions and references 8 registers.
- Calls: MyIsDBCSLeadByte, MyUpper.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pname` | `DWORD` | **Inferred:** declared with `parmD   pname`, a stack argument. |
| `pdst` | `WORD` | **Inferred:** declared with `parmW   pdst`, a stack argument. |
| `fUpper` | `WORD` | **Inferred:** declared with `parmW   fUpper`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 5 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 5 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BX, CX, DX, ES, SI, SS |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IGetProcAddress](/functions/win31-core-kernel/igetprocaddress-0786d14f) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 336 | call | confirmed |
| [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 400 | call | confirmed |
| [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 410 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 336
	lea	bx,namebuf
	xor	dx,dx
	cCall	CopyName,<pname,bx,dx>
	lea	bx,namebuf
	mov	dx,-1
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 400
	lea	di,namebuf
	xor	dx,dx			; Try as is first
	cCall	CopyName,<pname,di,dx>
	inc	di			; point past count
	push	ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 410
	lea	di,namebuf
	mov	dx,-1			; Now force upper case
	cCall	CopyName,<pname,di,dx>
	inc	di			; point past count
	push	ax
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 273 | call | confirmed |
| [MyUpper](/functions/win31-core-kernel/myupper-63cdc11c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 283 | call | confirmed |

## Related functions

- [GetSegPtr](/functions/win31-core-kernel/getsegptr-3c8de193) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetCodeInfo](/functions/win31-core-kernel/igetcodeinfo-90dde7fd) — WIN31/CORE/KERNEL/LDAUX.ASM
- [GetCodeHandle](/functions/win31-core-kernel/getcodehandle-fbddd3e5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [CallProcInstance](/functions/win31-core-kernel/callprocinstance-da458f5e) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetProcAddress](/functions/win31-core-kernel/igetprocaddress-0786d14f) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleFileName](/functions/win31-core-kernel/igetmodulefilename-97df8357) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleUsage](/functions/win31-core-kernel/igetmoduleusage-d5bdcc99) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetInstanceData](/functions/win31-core-kernel/igetinstancedata-f771a8a5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IMakeProcInstance](/functions/win31-core-kernel/imakeprocinstance-9d35fdd7) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IFreeProcInstance](/functions/win31-core-kernel/ifreeprocinstance-96c1b28c) — WIN31/CORE/KERNEL/LDAUX.ASM
- [DefineHandleTable](/functions/win31-core-kernel/definehandletable-b25760e3) — WIN31/CORE/KERNEL/LDAUX.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
