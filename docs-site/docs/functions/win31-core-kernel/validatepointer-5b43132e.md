---
title: "ValidatePointer (KERNEL)"
description: "ValidatePointer is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 3086) that validates its input. Signature, definition, callers and call…"
keywords:
  - "ValidatePointer"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/validatepointer-5b43132e"
sidebar_label: "ValidatePointer"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ValidatePointer is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 3086) that validates its input. Signature, definition, callers and call\\u2026\",\"headline\":\"ValidatePointer (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ValidatePointer, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/validatepointer-5b43132e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/validatepointer-5b43132e\",\"name\":\"ValidatePointer\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ValidatePointer\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ValidatePointer

ValidatePointer is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 3086) that validates its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L3086) |
| Lines | 3086-3099 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	ValidatePointer,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	ValidatePointer,<PUBLIC,NEAR>
	parmD	p
cBegin
	lsl	ax, seg_p
	jnz	short bad_p		; can we access this selector?
	cmp	ax, off_p		;  yes, is the offset valid?
	jae	short good_p
bad_p:
	xor	ax, ax
	jmps	vp_done
good_p:
	mov	ax, 1
vp_done:
cEnd
```
## Description

- **Inferred:** 14 lines of masm-win assembly. The body contains 0 call/jump instructions and references 1 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `p` | `DWORD` | **Inferred:** declared with `parmD	p`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 3 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 3 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [FarValidatePointer](/functions/win31-core-kernel/farvalidatepointer-e7ed76fc) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 3083 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 56 | import | confirmed (ambiguous name) |
| [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 980 | call | confirmed (ambiguous name) |
| [LocalCountFree](/functions/win31-core-kernel/localcountfree-ecf41a6e) | [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48) | 1353 | call | confirmed (ambiguous name) |
| [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 159 | address-taken | confirmed (ambiguous name) |
| [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 159 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 3083
	parmD	p
cBegin
	cCall	ValidatePointer,<p>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 56
externNP genter
externNP get_physical_address
externNP ValidatePointer

sEnd 	CODE
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 980
	push	WORD PTR lpBuf[2]
	push	ax
	call	ValidatePointer ;Make sure pointer is OK
	or	ax,ax
if pmode32
```

```nasm
; File: WIN31/CORE/KERNEL/LINTERF.ASM, line 1353
	mov	di,pLocalHeap
	lea	si, [di].li_sig
	cCall	FarValidatePointer,<ds,si>
	or	ax, ax			; OK pointer?
	jz	countexit		;   no, just exit
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 159
		/* Is the segment value non-NULL? */
		if ( (hExe = (WORD)((DWORD)lpmsg2 >> 16))
		     && ValidatePointer(lpmsg2) )
		{
			/* Does it point anywhere inside a New EXE Header? */
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 159
		/* Is the segment value non-NULL? */
		if ( (hExe = (WORD)((DWORD)lpmsg2 >> 16))
		     && ValidatePointer(lpmsg2) )
		{
			/* Does it point anywhere inside a New EXE Header? */
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-ee29a05a) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-fa837440) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [inner_alloc_selector](/functions/win31-core-kernel/inner-alloc-selector-fefd707e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-6e0989f5) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [get_sel](/functions/win31-core-kernel/get-sel-ae779c5c) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IFreeSelector](/functions/win31-core-kernel/ifreeselector-e5875439) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [free_sel](/functions/win31-core-kernel/free-sel-1b7b5a92) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [FreeSelArray](/functions/win31-core-kernel/freeselarray-21c9733c) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [GrowSelArray](/functions/win31-core-kernel/growselarray-b31b6990) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [far_alloc_data_sel](/functions/win31-core-kernel/far-alloc-data-sel-3ba9010e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) — WIN31/CORE/KERNEL/2PROTECT.ASM

There are 57 more functions in [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
