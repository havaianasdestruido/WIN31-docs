---
title: "Find_DPMI_block (KERNEL)"
description: "Find_DPMI_block is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 131) that searches for an entry. Signature, definition, callers and call…"
keywords:
  - "Find_DPMI_block"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/find-dpmi-block-e4fb5a7a"
sidebar_label: "Find_DPMI_block"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Find_DPMI_block is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 131) that searches for an entry. Signature, definition, callers and call\\u2026\",\"headline\":\"Find_DPMI_block (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Find_DPMI_block, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/find-dpmi-block-e4fb5a7a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/find-dpmi-block-e4fb5a7a\",\"name\":\"Find_DPMI_block\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"Find_DPMI_block\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# Find_DPMI_block

Find_DPMI_block is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 131) that searches for an entry.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEMINI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEMINI.ASM#L131) |
| Lines | 131-189 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	Find_DPMI_block,<PUBLIC,NEAR>,<ds,si,es,di,bx,dx>
```
## Full definition

```nasm
cProc	Find_DPMI_block,<PUBLIC,NEAR>,<ds,si,es,di,bx,dx>
	localV	MemInfo,30h
	localW	SizeOfBlock
cBegin
	SetKernelDS
	smov	es, ds
	xor	ax,ax				; AX = 0
	mov	si,dataOffset DPMI_memory	; DS:SI -> first DPMI_block

adb_findfirstblock:
	cmp	si,[top_block]
	jnb	adb_ret
	mov	cx,[si].addr_lo
	mov	bx,[si].addr_hi
	or	bx,cx
	jnz	adb_foundfirstblock
	add	si,SIZE DPMI_block		; SI -> next block
	jmp	adb_findfirstblock

adb_foundfirstblock:
	mov	di,si				; SI -> first block

adb_nextblock:
	add	di,SIZE DPMI_block		; DI -> next block
	cmp	di,[top_block]
	jnb	adb_foundblock

	mov	dx,[si].addr_lo			; which block is lower?
	cmp	dx,[di].addr_lo
	mov	dx,[si].addr_hi
	sbb	dx,[di].addr_hi

	jb	adb_nextblock	; block at si is lower than block at di

	mov	dx,[si].addr_lo
	xchg	dx,[di].addr_lo
	xchg	dx,[si].addr_lo

	mov	dx,[si].addr_hi
	xchg	dx,[di].addr_hi
	xchg	dx,[si].addr_hi

	mov	dx,[si].blksize
	xchg	dx,[di].blksize
	xchg	dx,[si].blksize

	jmp	adb_nextblock

adb_foundblock:					; DS:SI -> block to use
	mov	bx,ax
	mov	cx,ax
	xchg	bx,[si].addr_hi
	xchg	cx,[si].addr_lo
	cCall	alloc_data_sel,<bx,cx,1>; Get selector for start of block
						; (return result)
	mov	cx,[si].blksize
adb_ret:
	UnsetKernelDS
cEnd
```
## Description

- **Inferred:** 59 lines of masm-win assembly. The body contains 1 call/jump instructions and references 8 registers.
- Calls: alloc_data_sel.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 6 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 6 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 341 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 341
GI_add_DPMI_block:

	cCall	Find_DPMI_block

	or	ax,ax
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 184 | call | confirmed |

## Related functions

- [GlobalPigAll](/functions/win31-core-kernel/globalpigall-9e286ddc) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [gi_set_size](/functions/win31-core-kernel/gi-set-size-86381685) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [ginit](/functions/win31-core-kernel/ginit-9726e472) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [init_alias_list](/functions/win31-core-kernel/init-alias-list-bf653d8d) — WIN31/CORE/KERNEL/2GMEMINI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
