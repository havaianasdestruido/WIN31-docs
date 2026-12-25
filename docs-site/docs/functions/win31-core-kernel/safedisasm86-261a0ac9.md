---
title: "SafeDisAsm86 (KERNEL)"
description: "SafeDisAsm86 is an assembly entry point in WIN31/CORE/KERNEL/GPCONT.ASM (line 139) that performs a specific step of the subsystem it belongs to."
keywords:
  - "SafeDisAsm86"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/safedisasm86-261a0ac9"
sidebar_label: "SafeDisAsm86"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SafeDisAsm86 is an assembly entry point in WIN31/CORE/KERNEL/GPCONT.ASM (line 139) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"SafeDisAsm86 (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SafeDisAsm86, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/safedisasm86-261a0ac9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/safedisasm86-261a0ac9\",\"name\":\"SafeDisAsm86\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SafeDisAsm86\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SafeDisAsm86

SafeDisAsm86 is an assembly entry point in WIN31/CORE/KERNEL/GPCONT.ASM (line 139) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/GPCONT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/GPCONT.ASM#L139) |
| Lines | 139-156 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if SHERLOCK |
| Parser | asm |

## Signature

```nasm
cProc	SafeDisAsm86,<NEAR,PUBLIC>
```
## Full definition

```nasm
cProc	SafeDisAsm86,<NEAR,PUBLIC>
	parmD	cp
cBegin
	ReSetKernelDS
	mov	[gpSafe], 0		; assume unsafe

	mov	bx, cp.off		; make sure we can disassemble
	add	bx, 10			; at least a 10-byte instruction
	jc	sda_exit		; offset wrap-around - failed

	cCall	IsBadCodePtr,<seg_cp, bx>
	or	ax, ax
	jnz	sda_exit

	cCall	DisAsm86,<cp>
	mov	[gpInsLen], ax
sda_exit:
cEnd
```
## Description

- **Inferred:** 18 lines of masm-win assembly. The body contains 2 call/jump instructions and references 2 registers.
- Calls: IsBadCodePtr, DisAsm86.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `cp` | `DWORD` | **Inferred:** declared with `parmD	cp`, a stack argument. |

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
| Attributes | NEAR, PUBLIC |
| Registers referenced | AX, BX |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GPContinue](/functions/win31-core-kernel/gpcontinue-61857d6e) | [WIN31/CORE/KERNEL/GPCONT.ASM](/files/win31-core-kernel/gpcont-asm-b638b51a) | 179 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/GPCONT.ASM, line 179
	jz	s_fail

	cCall	SafeDisAsm86,<[bp].fsf_faulting_CS,[bp].fsf_faulting_IP>
	test	[gpSafe], 1
	jz	s_fail
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IsBadCodePtr](/functions/win31-core-kernel/isbadcodeptr-76923ce4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 149 | call | confirmed |
| [DisAsm86](/functions/win31-core-kernel/disasm86-7603d9c2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 153 | call | confirmed |

## Related functions

- [PrepareToParty](/functions/win31-core-kernel/preparetoparty-62cb0b45) — WIN31/CORE/KERNEL/GPCONT.ASM
- [FindSegName](/functions/win31-core-kernel/findsegname-119122f2) — WIN31/CORE/KERNEL/GPCONT.ASM
- [GPContinue](/functions/win31-core-kernel/gpcontinue-61857d6e) — WIN31/CORE/KERNEL/GPCONT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
