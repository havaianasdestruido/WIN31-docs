---
title: "GlobalAllocHuge (KERNEL)"
description: "GlobalAllocHuge is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 1563) that performs a specific step of the subsystem it belongs to."
keywords:
  - "GlobalAllocHuge"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/globalallochuge-1836e8aa"
sidebar_label: "GlobalAllocHuge"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GlobalAllocHuge is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 1563) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"GlobalAllocHuge (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GlobalAllocHuge, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globalallochuge-1836e8aa\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globalallochuge-1836e8aa\",\"name\":\"GlobalAllocHuge\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GlobalAllocHuge\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GlobalAllocHuge

GlobalAllocHuge is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 1563) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GINTERF.ASM#L1563) |
| Lines | 1563-1604 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if ALIASES |
| Parser | asm |

## Signature

```nasm
cProc	GlobalAllocHuge,<PUBLIC,FAR>,<di,si>
```
## Full definition

```nasm
cProc	GlobalAllocHuge,<PUBLIC,FAR>,<di,si>

	parmW	flags
	parmD	nbytes
	parmW	maxsegs 		; !!! check for maxsegs = 0

	localW	hMem
	localW	hAlias
cBegin
	cCall	GlobalAlloc,<0,nbytes>
	or	ax,ax
	jz	gah_exit
	mov	hMem,ax
	cCall	get_physical_address,<ax>
	mov	cx,maxsegs
	cmp	cx,0Fh
	jb	@F
	mov	cx,0Fh
@@:	shl	cx,12
	or	cx,0FFFh
	cCall	alloc_data_sel,<dx,ax,cx>
	or	ax,ax
	jz	gah_error_return
	mov	hAlias,ax
	mov	bx,hMem
	call	add_alias		; the key point!
	mov	bx,ax
	mov	ax,maxsegs		; the only way to remember
	call	add_alias		;  the number of selectors
	mov	cx,nbytes.hi
	mov	bx,nbytes.lo
	cCall	set_sel_limit,<hAlias>
	mov	ax,hAlias
	jmps	gah_exit

gah_error_return:
	cCall	GlobalFree,<hMem>
	xor	ax,ax

gah_exit:

cEnd
```
## Description

- **Inferred:** 42 lines of masm-win assembly. The body contains 5 call/jump instructions and references 6 registers.
- Calls: get_physical_address, alloc_data_sel, add_alias, set_sel_limit.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `flags` | `WORD` | **Inferred:** declared with `parmW	flags`, a stack argument. |
| `nbytes` | `DWORD` | **Inferred:** declared with `parmD	nbytes`, a stack argument. |
| `maxsegs` | `WORD` | **Inferred:** declared with `parmW	maxsegs`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 4 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, CX, DI, DX, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1576 | call | confirmed |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1583 | call | confirmed |
| [add_alias](/functions/win31-core-kernel/add-alias-d0220cfe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1588 | call | confirmed |
| [add_alias](/functions/win31-core-kernel/add-alias-d0220cfe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1591 | call | confirmed |
| [set_sel_limit](/functions/win31-core-kernel/set-sel-limit-86e99525) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1594 | call | confirmed |

## Related functions

- [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-3184899b) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ea1c12cb) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fdfc08d0) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-49d20a37) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-a0030dad) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-10d8508d) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-9ff1d17e) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-68372b0e) — WIN31/CORE/KERNEL/2GINTERF.ASM

There are 20 more functions in [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
