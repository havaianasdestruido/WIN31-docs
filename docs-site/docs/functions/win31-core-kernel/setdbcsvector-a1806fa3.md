---
title: "SetDBCSVector (KERNEL)"
description: "SetDBCSVector is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 825) that stores a value. Signature, definition, callers and call sites for…"
keywords:
  - "SetDBCSVector"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/setdbcsvector-a1806fa3"
sidebar_label: "SetDBCSVector"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetDBCSVector is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 825) that stores a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"SetDBCSVector (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SetDBCSVector, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setdbcsvector-a1806fa3\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setdbcsvector-a1806fa3\",\"name\":\"SetDBCSVector\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SetDBCSVector\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SetDBCSVector

SetDBCSVector is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 825) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/DOSINIT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DOSINIT.ASM#L825) |
| Lines | 825-842 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | ifdef DBCS |
| Parser | asm |

## Signature

```nasm
cProc	SetDBCSVector,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	SetDBCSVector,<PUBLIC,NEAR>

cBegin	nogen

	mov	bl, al		;
	xor	bh, bh		;
idr2:
	mov	byte ptr fDBCSLeadTable[bx], 1	; set "DBCS lead byte"
	inc	bl
	cmp	bl, ah		; end of range?
	jle	idr2		; jump if not
ifdef	JAPAN
;ifdef	KOREA
	mov	fFarEast,1	; I am in DBCS world. 071191 Yukini.
endif
	ret

cEnd	nogen
```
## Description

- **Inferred:** 18 lines of masm-win assembly. The body contains 0 call/jump instructions and references 5 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, BH, BL, BX |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [InitFwdRef](/functions/win31-core-kernel/initfwdref-4dd6029d) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 488 | call | confirmed |
| [InitDosVarP](/functions/win31-core-kernel/initdosvarp-da4bfd6e) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 755 | call | confirmed |
| [InitDosVarP](/functions/win31-core-kernel/initdosvarp-da4bfd6e) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 771 | call | confirmed |
| [InitDosVarP](/functions/win31-core-kernel/initdosvarp-da4bfd6e) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 773 | call | confirmed |
| [InitDosVarP](/functions/win31-core-kernel/initdosvarp-da4bfd6e) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 779 | call | confirmed |
| [InitDosVarP](/functions/win31-core-kernel/initdosvarp-da4bfd6e) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 788 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 488
	cmp	al, ah		; end of range info?
	ja	idr3		; jump if so.
	call	SetDBCSVector
	loop	idr1		; try another range
idr3:
```

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 755
	test	ax,ax			; end of table?
	jz	dbDOS_x			; jump if so
	call	SetDBCSVector
	add	si,2
	jmp	dbDOS_3
```

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 771
	jnz	dbDOS_NoJapan
	mov	ax,9f81h		; set DBCS Range 0x81-0x9f
	call	SetDBCSVector
	mov	ax,0fce0h		; set DBCS Range 0xe0-0xfc
	call	SetDBCSVector
```

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 773
	call	SetDBCSVector
	mov	ax,0fce0h		; set DBCS Range 0xe0-0xfc
	call	SetDBCSVector
	jmps	dbDOS_x
dbDOS_NoJapan:
```

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 779
	jnz	dbDOS_NoKorea
	mov	ax,0fd81h		; set DBCS Range 0x81-0xfd
	call	SetDBCSVector
	jmps	dbDOS_x
dbDOS_NoKorea:
```

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 788
;Big-5 code range
	mov	ax,0fe81h
	call	SetDBCSVector
dbDOS_x:
	mov	ax, -1
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [InitFwdRef](/functions/win31-core-kernel/initfwdref-4dd6029d) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [InitDosVarP](/functions/win31-core-kernel/initdosvarp-da4bfd6e) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GetFileSize](/functions/win31-core-kernel/getfilesize-8016d069) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GetFileSize1](/functions/win31-core-kernel/getfilesize1-96e238a8) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [AddParaToBase](/functions/win31-core-kernel/addparatobase-c8f92cd9) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GrowSFTToMax](/functions/win31-core-kernel/growsfttomax-cefc2c99) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [SetSelectorBaseLim64k](/functions/win31-core-kernel/setselectorbaselim64k-cf0af137) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GetSelectorSegment](/functions/win31-core-kernel/getselectorsegment-fd24290a) — WIN31/CORE/KERNEL/DOSINIT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
