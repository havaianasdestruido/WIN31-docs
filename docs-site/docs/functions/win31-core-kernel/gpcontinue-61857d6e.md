---
title: "GPContinue (KERNEL)"
description: "GPContinue is an assembly entry point in WIN31/CORE/KERNEL/GPCONT.ASM (line 174) that performs a specific step of the subsystem it belongs to."
keywords:
  - "GPContinue"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gpcontinue-61857d6e"
sidebar_label: "GPContinue"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GPContinue is an assembly entry point in WIN31/CORE/KERNEL/GPCONT.ASM (line 174) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"GPContinue (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GPContinue, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gpcontinue-61857d6e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gpcontinue-61857d6e\",\"name\":\"GPContinue\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GPContinue\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GPContinue

GPContinue is an assembly entry point in WIN31/CORE/KERNEL/GPCONT.ASM (line 174) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/GPCONT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/GPCONT.ASM#L174) |
| Lines | 174-242 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if SHERLOCK |
| Parser | asm |

## Signature

```nasm
GPContinue proc	near
```
## Full definition

```nasm
GPContinue proc	near
	push	si			; instruction length
	test	[gpEnable], 1
	jz	s_fail

	cCall	SafeDisAsm86,<[bp].fsf_faulting_CS,[bp].fsf_faulting_IP>
	test	[gpSafe], 1
	jz	s_fail

	push	ds
	push	dataoffset szDrWatson
	push	8
	Call	FarFindExeInfo
	or	ax, ax
	jnz	s_fail

	cCall   FindSegName,<[bp].fsf_faulting_CS>
	jz	s_fail
	push	dx
	push	ax

	cCall	FindSegName,<[bp].fsf_SS>
	jz	s_fail4
	push	dx
	push	ax

	cCall   PrepareToParty
	or	ax, ax
	jz	s_fail

; Perform side-effects

	mov	ax, [gpRegs]		; Invalid value to DS?
	test	ax, segDS
	jz	@F
	mov	[bp].fsf_DS, 0

@@:	test	ax, segES               ; Invalid value to ES?
	jz	@F
	mov	[bp].fsf_ES, 0

if PMODE32
	.386p
@@:	xor	bx, bx                  ; Invalid value to FS?
	test	ax, segFS
	jz	short @F
	mov	fs, bx

@@:	test	ax, segGS               ; Invalid value to GS?
	jz	short @F
	mov	gs, bx
	.286p
endif
@@:
	test	ax, 0
; check other reg side effects
	mov	bx, [gpInsLen]		; Fixup IP for instruction length
	add	[bp].fsf_faulting_IP, bx
	mov	ax, 1
	jmps	s_end

s_fail4:
	add	sp, 4
s_fail:
	xor	ax, ax
s_end:
	pop	si
	ret
GPContinue endp
```
## Description

- **Inferred:** 69 lines of masm-win assembly. The body contains 5 call/jump instructions and references 8 registers.
- Calls: SafeDisAsm86, FindExeInfo, FindSegName, PrepareToParty.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the PROC convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 11 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 11 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | MASM PROC: near, PUBLIC |
| Attributes | near, PUBLIC |
| Registers referenced | AX, BP, BX, DS, DX, ES, SI, SP |
| Push / pop | 8 / 1 |
| Stack adjustment | 4 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 114 | import | confirmed |
| [FaultFilter](/functions/win31-core-kernel/faultfilter-3c7b89b4) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 477 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 114

if SHERLOCK
externNP GPContinue
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 477
ff_real_fault:
if	SHERLOCK
	cCall	GPContinue			; We know BP points to
	or	ax, ax				; the fault frame!
	jnz	ff_ret
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SafeDisAsm86](/functions/win31-core-kernel/safedisasm86-261a0ac9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 179 | call | confirmed |
| [FindExeInfo](/functions/win31-core-kernel/findexeinfo-2d0b4584) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 186 | call | confirmed |
| [FindSegName](/functions/win31-core-kernel/findsegname-119122f2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 190 | call | confirmed |
| [FindSegName](/functions/win31-core-kernel/findsegname-119122f2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 195 | call | confirmed |
| [PrepareToParty](/functions/win31-core-kernel/preparetoparty-62cb0b45) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 200 | call | confirmed |

## Related functions

- [PrepareToParty](/functions/win31-core-kernel/preparetoparty-62cb0b45) — WIN31/CORE/KERNEL/GPCONT.ASM
- [SafeDisAsm86](/functions/win31-core-kernel/safedisasm86-261a0ac9) — WIN31/CORE/KERNEL/GPCONT.ASM
- [FindSegName](/functions/win31-core-kernel/findsegname-119122f2) — WIN31/CORE/KERNEL/GPCONT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
