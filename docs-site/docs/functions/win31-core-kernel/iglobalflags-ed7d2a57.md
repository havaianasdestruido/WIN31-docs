---
title: "IGlobalFlags (KERNEL) (3GINTERF.ASM)"
description: "IGlobalFlags is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 787) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IGlobalFlags"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/iglobalflags-ed7d2a57"
sidebar_label: "IGlobalFlags"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGlobalFlags is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 787) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IGlobalFlags (KERNEL) (3GINTERF.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGlobalFlags, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalflags-ed7d2a57\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalflags-ed7d2a57\",\"name\":\"IGlobalFlags\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGlobalFlags\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGlobalFlags

IGlobalFlags is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 787) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM#L787) |
| Lines | 787-803 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGlobalFlags,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	IGlobalFlags,<PUBLIC,FAR>
;	parmW   handle
cBegin	nogen
	call	xhandle			; Call ghandle with handle in DX
	xchg	cl,ch			; Return lock count in low half
	mov	ax,cx			; Let caller do jcxz to test failure
xhandlex:
	call	gleave
	mov	es, di			; don't return arbitrary selector
	mov	fs, di
	pop	esi
	pop	edi
	pop	ds
	pop	bp
	dec	bp
	ret	2
cEnd	nogen
```
## Description

- **Inferred:** 17 lines of masm-win assembly. The body contains 2 call/jump instructions and references 11 registers.
- Calls: xhandle, gleave.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BP, CH, CL, CX, DI, DS, DX, EDI, ES, ESI |
| Push / pop | 0 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 49 | import | confirmed (ambiguous name) |
| [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 499 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 136 | import | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 49
extrn GlobalUnFix:FAR
extrn IGlobalFix:FAR                    ;Far calls in this segment
extrn IGlobalFlags:FAR
IF KDEBUG
extrn GlobalHandleNorip:FAR
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 499
        push    ax                      ;Save returned selector
        push    ax                      ;Use as parameter
        call    IGlobalFlags            ;Returns lock count if any
        or      al, al                  ;Non-zero lock count?
        pop     ax                      ;Get selector back
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 136
extrn IGlobalFix:FAR                    ;Far calls in this segment
extrn GlobalHandleNorip:FAR
extrn IGlobalFlags:FAR
extrn IGlobalHandle: FAR
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [xhandle](/functions/win31-core-kernel/xhandle-fa2015e1) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 790 | call | confirmed |
| [gleave](/functions/win31-core-kernel/gleave-b0c9eb10) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 794 | call | confirmed |

## Related functions

- [CheckMem](/functions/win31-core-kernel/checkmem-5880fa20) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-c5e68a59) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-a0f4b410) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ab6ae873) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-9df1f0e0) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fa2015e1) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-0e2e8496) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-6d0ed2ee) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-1cf8d8f3) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-476185f7) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-ece75b94) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-039ba09c) — WIN31/CORE/KERNEL/3GINTERF.ASM

There are 22 more functions in [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
