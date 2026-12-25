---
title: "AllocSeg (KERNEL)"
description: "AllocSeg is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 139) that creates or allocates an object. Signature, definition, callers and call…"
keywords:
  - "AllocSeg"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/allocseg-1e9ee88f"
sidebar_label: "AllocSeg"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"AllocSeg is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 139) that creates or allocates an object. Signature, definition, callers and call\\u2026\",\"headline\":\"AllocSeg (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"AllocSeg, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/allocseg-1e9ee88f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/allocseg-1e9ee88f\",\"name\":\"AllocSeg\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"AllocSeg\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# AllocSeg

AllocSeg is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 139) that creates or allocates an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDSEG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDSEG.ASM#L139) |
| Lines | 139-212 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	AllocSeg,<PUBLIC,NEAR>,<si,es>
```
## Full definition

```nasm
cProc	AllocSeg,<PUBLIC,NEAR>,<si,es>
	parmD   pSegInfo
cBegin
	SetKernelDS
	les	si,pSegInfo

; Get size into AX (max of file size and minimum allocation).

	mov	bx,es:[si].ns_flags

	test	bl,NSALLOCED		; Already allocated?
	jz	as0			;  No, allocate it
	jmp	SHORT as3
as0:	mov	ax,es:[si].ns_minalloc
	xor	dx, dx			; if AX == 0
	cmp	ax, 1			; then it is really 64K
	adc	dx, dx
	add	ax, 2		; We may have a 1 byte entry point at the
	adc	dx, 0		;  very end of a segment.  PatchCodeHandle
				;  will GP trying to decipher the prolog.
				; Also allow space for reading relocation word

	cmp	si,es:[ne_pautodata]
	jne	as1
	add	ax,es:[ne_stack]	; Include stack and heap for data.
	jc	asfail			; Don't need to handle big auto segs
	add	ax,es:[ne_heap]
	jnc	as1
asfail:
	krDebugOut	DEB_ERROR, "%es2 Automatic Data Segment larger than 64K."
	xor	ax,ax
asxj:	jmp	SHORT asx
as1:

; Allocate space for segment
	push	bx
	push	es
	cCall	MyAllocLinear,<bx,dxax>
	pop	es
	pop	bx
	or	ax,ax
	jz	asxj


as2:
if ROM

; If this segment gets loaded from ROM, change the segment handle
; to be the one that was used to fix-up the ROM code segments.	This
; is the value of ns_sector in the segment table.

	test	byte ptr es:[si].ns_flags+1,(NSINROM SHR 8)
	jz	as_not_a_rom_seg
	mov	bx,es:[si].ns_sector
	test	dl,GA_FIXED
	jnz	as_fixed
	StoH	bx
as_fixed:
	cCall	ChangeROMHandle,<dx,bx>
	mov	dx,bx
as_not_a_rom_seg:
endif
	mov	es:[si].ns_handle,dx	; Handle into seg table
	and	byte ptr es:[si].ns_flags,not NSLOADED
	or	byte ptr es:[si].ns_flags,NSALLOCED

	mov	bx,dx
	cCall	SetOwner,<ax,es>

as3:	mov	ax,es:[si].ns_handle
asx:
	or	ax,ax

cEnd
```
## Description

- **Inferred:** 74 lines of masm-win assembly. The body contains 3 call/jump instructions and references 7 registers.
- Calls: MyAllocLinear, ChangeROMHandle, SetOwner.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pSegInfo` | `DWORD` | **Inferred:** declared with `parmD   pSegInfo`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 8 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instruction found).

### Complexity

**Inferred:** 8 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, DL, DX, ES, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 347 | call | confirmed |
| [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1427 | call | confirmed |
| [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1525 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 89 | import | confirmed |
| [FarAllocSeg](/functions/win31-core-kernel/farallocseg-be1451a4) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 93 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 347
	jnz	ls1
	push	bx
	cCall	AllocSeg,<essi>		; No, so try allocating the segment
	pop	bx
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1427
	and	byte ptr es:[si].ns_flags,not NSALLOCED+NSLOADED
	mov     di,es:[si].ns_handle
	cCall	FarAllocSeg,<essi>
	or	ax,ax
	jz	aa_nomem
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1525

paalloc_fer_shure:
	cCall	FarAllocSeg,<essi>
	or	ax,ax
	jz	pafail
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 89


externNP AllocSeg
cProc	FarAllocSeg,<PUBLIC,FAR,NODATA>
    parmD   pSegInfo
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 93
    parmD   pSegInfo
cBegin
	cCall	AllocSeg,<pSegInfo>
cEnd
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyAllocLinear](/functions/win31-core-kernel/myalloclinear-867f7c2a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 176 | call | confirmed |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-e61822ac) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 197 | call | confirmed |
| [SetOwner](/functions/win31-core-kernel/setowner-14ee9178) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 206 | call | confirmed |

## Related functions

- [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) — WIN31/CORE/KERNEL/LDSEG.ASM
- [SegLoad](/functions/win31-core-kernel/segload-918fd39e) — WIN31/CORE/KERNEL/LDSEG.ASM
- [badsegread](/functions/win31-core-kernel/badsegread-8c681e4e) — WIN31/CORE/KERNEL/LDSEG.ASM
- [iterated_data_seg](/functions/win31-core-kernel/iterated-data-seg-0b0158c0) — WIN31/CORE/KERNEL/LDSEG.ASM
- [PatchCodeHandle](/functions/win31-core-kernel/patchcodehandle-9b493458) — WIN31/CORE/KERNEL/LDSEG.ASM
- [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) — WIN31/CORE/KERNEL/LDSEG.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
