---
title: "GlobalFreeAll (KERNEL)"
description: "GlobalFreeAll is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 517) that performs a specific step of the subsystem it belongs to."
keywords:
  - "GlobalFreeAll"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/globalfreeall-8899d121"
sidebar_label: "GlobalFreeAll"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GlobalFreeAll is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 517) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"GlobalFreeAll (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GlobalFreeAll, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globalfreeall-8899d121\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globalfreeall-8899d121\",\"name\":\"GlobalFreeAll\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GlobalFreeAll\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GlobalFreeAll

GlobalFreeAll is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 517) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GINTERF.ASM#L517) |
| Lines | 517-553 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GlobalFreeAll,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	GlobalFreeAll,<PUBLIC,FAR>,<si,di>
	parmW   id
cBegin
	call	genter			; About to modify memory arena
	PROFILE	GLOBALFREEALL
	mov	cx,1
	push	cx
	mov	dx,id			; Get id to match with
	or	dx,dx			; Is it zero?
	jnz	all1			; No, continue
	call	GetDefOwner		; Yes, CX = default task owner to free
	mov	dx,cx
all1:
if SDEBUG
	mov	es,[di].hi_first	; ES:DI points to first arena entry
	mov	cx,[di].hi_count	; CX = #entries in the arena
all2:
	cmp	es:[di].ga_owner,dx
	jne	all3
	mov	ax, es:[di].ga_handle
	Handle_To_Sel al
	push	cx
	push	dx
	cCall	DebugFreeSegment,<ax,0>
	pop	dx
	pop	cx
all3:
	mov	es,es:[di].ga_next	; Move to next block
	loop	all2		; Back for more if there (may go extra times
				; because of coalescing, but no great whoop)
endif
	call	gfreeall
	pop	cx
	CheckHeap   GlobalFreeAll
	call	gleave
	mov	es,di
cEnd
```
## Description

- **Inferred:** 37 lines of masm-win assembly. The body contains 5 call/jump instructions and references 7 registers.
- Calls: genter, GetDefOwner, DebugFreeSegment, gfreeall, gleave.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `id` | `WORD` | **Inferred:** declared with `parmW   id`, a stack argument. |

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

**Inferred:** 2 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, CX, DI, DX, ES, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 13 | import | confirmed (ambiguous name) |
| [ExitCall](/functions/win31-core-kernel/exitcall-d857fc69) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 680 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 9 | import | confirmed (ambiguous name) |
| [DelModule](/functions/win31-core-kernel/delmodule-e6338fdc) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 396 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 13
externFP LoadModule
externFP GlobalFree,
externFP GlobalFreeAll
externFP FreeModule
externFP GlobalDOSFree
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 680
        push    es

        cCall   GlobalFreeAll,<si>      ; free up all task data
        pop     es
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 9

;externFP GlobalCompact
externFP GlobalFreeAll
externFP greserve
externFP GetExePtr
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 396
	mov	es,pExe 		; Make sure no one mistakes this for
	mov	es:[di].ne_magic,di	; an exe header anymore.
	cCall	GlobalFreeAll,<pExe>
	Call	far ptr CalcMaxNRSeg
	xor	ax,ax
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [genter](/functions/win31-core-kernel/genter-fd4a2bd4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 520 | call | confirmed |
| [GetDefOwner](/functions/win31-core-kernel/getdefowner-3184899b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 527 | call | confirmed |
| [DebugFreeSegment](/functions/win31-core-kernel/debugfreesegment-e610f3ec) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 540 | call | confirmed |
| [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 548 | call | confirmed |
| [gleave](/functions/win31-core-kernel/gleave-b0c9eb10) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 551 | call | confirmed |

## Related functions

- [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-3184899b) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ea1c12cb) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fdfc08d0) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-49d20a37) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-a0030dad) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-10d8508d) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-9ff1d17e) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-68372b0e) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalSize](/functions/win31-core-kernel/iglobalsize-3e799e71) — WIN31/CORE/KERNEL/2GINTERF.ASM

There are 20 more functions in [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
