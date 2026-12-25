---
title: "AddParaToBase (KERNEL)"
description: "AddParaToBase is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 1095) that performs a specific step of the subsystem it belongs to."
keywords:
  - "AddParaToBase"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/addparatobase-c8f92cd9"
sidebar_label: "AddParaToBase"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"AddParaToBase is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 1095) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"AddParaToBase (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"AddParaToBase, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/addparatobase-c8f92cd9\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/addparatobase-c8f92cd9\",\"name\":\"AddParaToBase\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"AddParaToBase\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# AddParaToBase

AddParaToBase is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 1095) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/DOSINIT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DOSINIT.ASM#L1095) |
| Lines | 1095-1122 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | internal |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
AddParaToBase  proc near
```
## Full definition

```nasm
AddParaToBase  proc near
	push	ax		;save
	mov	ax,6		;get base address code
	int	31h		;cx:dx has current base address
	pop	ax		;get back the offset in para
	push	bx		;use as work register
	xor	bx,bx		;zero out
	shl	ax,1		;shift out a bit
	rcl	bx,1		;gather into bx
	shl	ax,1		;shift out a bit
	rcl	bx,1		;gather into bx
	shl	ax,1		;shift out a bit
	rcl	bx,1		;gather into bx
	shl	ax,1		;shift out a bit
	rcl	bx,1		;gather into bx
	add	dx,ax		;add low word of offset
	adc	cx,0		;update hiword
	add	cx,bx		;update hiword of offset
	pop	bx		;get back selector
	mov	ax,7		;set selector base code
	int	31h		;the base of the selector has been set
	inc	ax		;set selector limit code
	mov	dx,-1		;64-1k limit
	xor	cx,cx		;cx:dx=64-1k
	int	31h		;limit set to 64-1k
	ret

AddParaToBase	endp
```
## Description

- **Inferred:** 28 lines of masm-win assembly. The body contains 0 call/jump instructions and references 4 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the PROC convention used by this file.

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
| Convention | MASM PROC: near |
| Attributes | near |
| Registers referenced | AX, BX, CX, DX |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetFileSize1](/functions/win31-core-kernel/getfilesize1-96e238a8) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 978 | call | confirmed |
| [GetFileSize1](/functions/win31-core-kernel/getfilesize1-96e238a8) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 996 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 978
	mov	ax,0FFDh	;paragraphs to offset base by
	push	dx
	call	AddParaToBase	;update base
	pop	dx
	mov	es,bx		;have the updated selector
```

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 996
	mov	bx,es		;get the base
	push	dx
	call	AddParaToBase	;add AX paras to base
	pop	dx
	mov	es,bx		;have the updated base
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [InitFwdRef](/functions/win31-core-kernel/initfwdref-4dd6029d) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [InitDosVarP](/functions/win31-core-kernel/initdosvarp-da4bfd6e) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [SetDBCSVector](/functions/win31-core-kernel/setdbcsvector-a1806fa3) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GetFileSize](/functions/win31-core-kernel/getfilesize-8016d069) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GetFileSize1](/functions/win31-core-kernel/getfilesize1-96e238a8) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GrowSFTToMax](/functions/win31-core-kernel/growsfttomax-cefc2c99) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [SetSelectorBaseLim64k](/functions/win31-core-kernel/setselectorbaselim64k-cf0af137) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GetSelectorSegment](/functions/win31-core-kernel/getselectorsegment-fd24290a) — WIN31/CORE/KERNEL/DOSINIT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
