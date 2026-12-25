---
title: "GlobalPigAll (KERNEL)"
description: "GlobalPigAll Allocates all the DPMI memory in the system as blocks of 1 Meg. Signature, definition, callers and call sites for GlobalPigAll in the documented…"
keywords:
  - "GlobalPigAll"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/globalpigall-9e286ddc"
sidebar_label: "GlobalPigAll"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GlobalPigAll Allocates all the DPMI memory in the system as blocks of 1 Meg. Signature, definition, callers and call sites for GlobalPigAll in the documented\\u2026\",\"headline\":\"GlobalPigAll (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GlobalPigAll, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globalpigall-9e286ddc\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/globalpigall-9e286ddc\",\"name\":\"GlobalPigAll\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GlobalPigAll\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GlobalPigAll

GlobalPigAll Allocates all the DPMI memory in the system as blocks of 1 Meg.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEMINI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEMINI.ASM#L65) |
| Lines | 65-116 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GlobalPigAll,<NEAR,PUBLIC>,<ds,es,di,si,ax,bx,cx,dx>
```
## Full definition

```nasm
cProc	GlobalPigAll,<NEAR,PUBLIC>,<ds,es,di,si,ax,bx,cx,dx>
	localV	MemInfo,30h
	localW	saveCX
cBegin
	smov	es, ss
	SetKernelDS
	mov	si,dataOffset DPMI_memory	; DS:SI -> first DPMI_block
	mov	cx,NUM_DPMI_BLOCKS
idb_getblock:
	mov	word ptr saveCX,cx
	lea	di, MemInfo
	DPMICALL 0500h			; Get Free Memory Info
	mov	cx, es:[di]		; BX:CX gets largest free block
	mov	bx, es:[di+2]
	mov	ax,cx
	or	ax,bx
	jz	idb_gotblocks		; None to be had!

	cmp	bx,0010h		; 1 Meg. or more available?
	jb	@F			; No, use what is available
	mov	bx,0010h
	xor	cx,cx
@@:					; BX:CX is bytes to allocate
	mov	dx,bx			; copy to DX:AX
	mov	ax,cx
rept 4
	shr	dx,1
	rcr	ax,1
endm
	mov	[si].blksize,ax		; Size is #paragraphs we hope to get

;
; This call returns an address in BX:CX, and a handle in SI:DI.  We don't
; use the handle for anything, but we do use SI here.
;
	push	si
	DPMICALL 0501h			; allocate the block
	pop	si

	jc	idb_gotblocks
	mov	[si].addr_lo,cx
	mov	[si].addr_hi,bx
	add	si,SIZE DPMI_block

	mov	cx,word ptr saveCX
	loop	idb_getblock

idb_gotblocks:
	mov	[top_block],si

	UnsetKernelDS
cEnd
```
## Description

- Source comment: GlobalPigAll								 Allocates all the DPMI memory in the system as blocks of 1 Meg. or smaller.  Stores the addresses and sizes in the DPMI_memory array.
- **Inferred:** 52 lines of masm-win assembly. The body contains 0 call/jump instructions and references 9 registers.

### Parameters

This definition takes no parameters.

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

**Inferred:** 3 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | NEAR, PUBLIC |
| Registers referenced | AX, BX, CX, DI, DS, DX, ES, SI, SS |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 337 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 337
; grab it.
;
	cCall	GlobalPigAll

GI_add_DPMI_block:
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [Find_DPMI_block](/functions/win31-core-kernel/find-dpmi-block-e4fb5a7a) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [gi_set_size](/functions/win31-core-kernel/gi-set-size-86381685) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [ginit](/functions/win31-core-kernel/ginit-9726e472) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [init_alias_list](/functions/win31-core-kernel/init-alias-list-bf653d8d) — WIN31/CORE/KERNEL/2GMEMINI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
