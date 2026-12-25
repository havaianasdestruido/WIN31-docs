---
title: "InternalDisableDOS (KERNEL)"
description: "InternalDisableDOS is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 273) that performs a specific step of the subsystem it belongs to."
keywords:
  - "InternalDisableDOS"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/internaldisabledos-4bec4f22"
sidebar_label: "InternalDisableDOS"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"InternalDisableDOS is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 273) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"InternalDisableDOS (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"InternalDisableDOS, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/internaldisabledos-4bec4f22\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/internaldisabledos-4bec4f22\",\"name\":\"InternalDisableDOS\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"InternalDisableDOS\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# InternalDisableDOS

InternalDisableDOS is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 273) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/ENABLE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ENABLE.ASM#L273) |
| Lines | 273-327 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	InternalDisableDOS,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	InternalDisableDOS,<PUBLIC,FAR>
cBegin
	SetKernelDS	es
	xor	ax,ax
	xchg	al,fInt21		; set hook count to zero
	or	al,al			; was it non zero?
	jnz	@F
	jmp	dis21			; no, just leave
@@:
	mov	bx,2			; 2 = Enable/Disable one drive logic
	mov	ax,1			; TRUE = Enable
	push	es
	cCall	pSysProc,<bx,ax>
	pop	es

	mov	ax,3301h		; disable ^C checking
	mov	dl,0
	pushf
ife PMODE32
	cli
endif
	call	[prevInt21Proc]

	mov	ax,2521h
	lds	dx,prevInt21Proc
	pushf
ife PMODE32
	cli
endif
	call	[prevInt21Proc]

	push	es
	mov	ax,352Fh
	int	21h
	mov	ax,es
	pop	es
	mov	myInt2F.sel,ax
	mov	myInt2F.off,bx

	ReSetDOSVec 00			; as a favor in win2 we restored this
	ReSetDOSVec 24
	ReSetDOSVec 2F
	ReSetDOSVec 02
	ReSetDOSVec 04
	ReSetDOSVec 06
	ReSetDOSVec 07
	ReSetDOSVec 3E
	ReSetDOSVec 75

	mov	dl,fBreak		; return state of ^C checking
	mov	ax,3301h
	int	21h

dis21:
cEnd
```
## Description

- **Inferred:** 55 lines of masm-win assembly. The body contains 0 call/jump instructions and references 6 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 2 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (2 `cli` instructions found).

### Complexity

**Inferred:** 2 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BX, DL, DX, ES |
| Push / pop | 4 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DisableKernel](/functions/win31-core-kernel/disablekernel-fd705650) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 415 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 83 | import | confirmed |
| [FatalExitDeath](/functions/win31-core-kernel/fatalexitdeath-1197a9b0) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 437 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 415
	cmp	prevInt21Proc.sel,0
	je	nodisable
	call	InternalDisableDOS
nodisable:
```

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 83
externD  prevInt21Proc
endif
externFP InternalDisableDOS

endif
```

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 437
	cmp	prevInt21Proc.sel,0
	je	fex2
	cCall	InternalDisableDOS	; Yes, disable Int 21h

fex2:
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [InternalEnableDOS](/functions/win31-core-kernel/internalenabledos-9a0086fb) — WIN31/CORE/KERNEL/ENABLE.ASM
- [DisableKernel](/functions/win31-core-kernel/disablekernel-fd705650) — WIN31/CORE/KERNEL/ENABLE.ASM
- [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) — WIN31/CORE/KERNEL/ENABLE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
