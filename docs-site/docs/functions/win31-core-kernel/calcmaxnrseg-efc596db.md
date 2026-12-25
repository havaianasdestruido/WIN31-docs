---
title: "CalcMaxNRSeg (KERNEL)"
description: "CalcMaxNRSeg is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 538) that performs a specific step of the subsystem it belongs to."
keywords:
  - "CalcMaxNRSeg"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/calcmaxnrseg-efc596db"
sidebar_label: "CalcMaxNRSeg"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CalcMaxNRSeg is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 538) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"CalcMaxNRSeg (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CalcMaxNRSeg, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/calcmaxnrseg-efc596db\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/calcmaxnrseg-efc596db\",\"name\":\"CalcMaxNRSeg\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CalcMaxNRSeg\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CalcMaxNRSeg

CalcMaxNRSeg is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 538) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/MODULE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MODULE.ASM#L538) |
| Lines | 538-582 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	CalcMaxNRSeg,<PUBLIC,FAR>, <ds>
```
## Full definition

```nasm
cProc	CalcMaxNRSeg,<PUBLIC,FAR>, <ds>
cBegin
	SetKernelDSMISC
	xor	ax,ax			; No max yet.
	cmp	fBooting,al
	jnz	not_while_booting

	mov	cx,hExeHead
get_largest_NR_segment:
	jcxz	no_more_EXEs
	mov	es,cx
	NE_check_ES
	test	es:[ne_flags],NENOTP	; Library module?
	jz	lib_still_largest	; Yes, include its segments.
	mov	bx,es:[ne_swaparea]
	cmp	ax,bx
	jae	lib_still_largest
	mov	ax,bx
lib_still_largest:
	mov	cx,es:[ne_pnextexe]
	jmp	get_largest_NR_segment
no_more_EXEs:

	mov	cx,headTDB
get_task_largest:
	jcxz	no_more_tasks
	mov	es,cx
	TDB_check_ES
	mov	cx,es:[TDB_next]
	lsl	bx, es:[TDB_pModule]
	jnz	get_task_largest
	mov	es,es:[TDB_pModule]
	cmp	es:[ne_magic],NEMAGIC
	jnz	get_task_largest	; dead task or boot time
	mov	bx,es:[ne_swaparea]
	cmp	ax,bx
	jae	get_task_largest
	mov	ax,bx
	jmp	get_task_largest

no_more_tasks:
	call	greserve

not_while_booting:
cEnd
```
## Description

- **Inferred:** 45 lines of masm-win assembly. The body contains 1 call/jump instructions and references 6 registers.
- Calls: greserve.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 10 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 10 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BX, CX, DS, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 25 | import | confirmed |
| [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-b3d16ef7) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 870 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 25 | import | confirmed |
| [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-19349741) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 707 | call | confirmed |
| [AddModule](/functions/win31-core-kernel/addmodule-5499de97) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 285 | call | confirmed |
| [DelModule](/functions/win31-core-kernel/delmodule-e6338fdc) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 397 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 327 | import | confirmed |
| [InitTask](/functions/win31-core-kernel/inittask-06360e7d) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 1334 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 25
DataEnd

externFP CalcMaxNRSeg

sBegin	CODE
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 870
	xchg	ds:[ne_swaparea],ax
	push	ax
	call	CalcMaxNRSeg
	pop	dx
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 25


externFP CalcMaxNRSeg

sBegin	CODE
```

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 707
	xchg	ds:[ne_swaparea],ax
	push	ax
	call	CalcMaxNRSeg
	pop	dx
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 285
	cmp	fBooting,bl
	jne	am_done
	call	far ptr CalcMaxNRSeg	; do we have room for this one?
	or	ax,ax
	jnz	am_done
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 397
	mov	es:[di].ne_magic,di	; an exe header anymore.
	cCall	GlobalFreeAll,<pExe>
	Call	far ptr CalcMaxNRSeg
	xor	ax,ax
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 327
sEnd	CODE

externFP CalcMaxNRSeg

sBegin	NRESCODE
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 1334
	push	ax
	cCall	UnlockSegment,<ds>
        cCall   CalcMaxNRSeg            ; Yes, Enable code swap area
        xor     dx,dx
        cCall   GlobalCompact,<dx,dx>   ; Compact memory
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [greserve](/functions/win31-core-kernel/greserve-f88cbfb6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 579 | call | confirmed |

## Related functions

- [UnlinkObject](/functions/win31-core-kernel/unlinkobject-fd86f3a0) — WIN31/CORE/KERNEL/MODULE.ASM
- [KillLibraries](/functions/win31-core-kernel/killlibraries-59542205) — WIN31/CORE/KERNEL/MODULE.ASM
- [AddModule](/functions/win31-core-kernel/addmodule-5499de97) — WIN31/CORE/KERNEL/MODULE.ASM
- [DelModule](/functions/win31-core-kernel/delmodule-e6338fdc) — WIN31/CORE/KERNEL/MODULE.ASM
- [IFreeModule](/functions/win31-core-kernel/ifreemodule-823dd64b) — WIN31/CORE/KERNEL/MODULE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
