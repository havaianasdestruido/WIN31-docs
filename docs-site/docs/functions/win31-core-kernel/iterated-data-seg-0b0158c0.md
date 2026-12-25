---
title: "iterated_data_seg (KERNEL)"
description: "iterated_data_seg is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 1079) that performs a specific step of the subsystem it belongs to."
keywords:
  - "iterated_data_seg"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/iterated-data-seg-0b0158c0"
sidebar_label: "iterated_data_seg"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"iterated_data_seg is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 1079) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"iterated_data_seg (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"iterated_data_seg, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iterated-data-seg-0b0158c0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iterated-data-seg-0b0158c0\",\"name\":\"iterated_data_seg\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"iterated_data_seg\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# iterated_data_seg

iterated_data_seg is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 1079) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDSEG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDSEG.ASM#L1079) |
| Lines | 1079-1168 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	iterated_data_seg,<PUBLIC,NEAR>,<bx,dx,si,ds,es>
```
## Full definition

```nasm
cProc	iterated_data_seg,<PUBLIC,NEAR>,<bx,dx,si,ds,es>

	localW	temp_buf
	localW	freloc
cBegin

; deal with that extra relocation word!

	xor	ax,ax
	test	es:[si].ns_flags,NSRELOC ; Relocation records?
	jz	@F
	inc	ax
@@:	mov	freloc,ax

; first get a temp buffer

	push	bx
	push	cx
	cCall	IGlobalAlloc,<0,0,cx>
	mov	temp_buf,ax
	pop	cx
	pop	bx
	or	ax,ax
	stc				; assume failure
	jz	ids_exit
	push	dx
	push	ds

; read into the temp buffer

	mov	ds,ax
	xor	dx,dx
	mov	ah,3Fh
	DOSCALL
	pop	ds
	pop	dx
	jc	ids_exit1
	cmp	ax,cx
	jnz	ids_exit1

; expand the buffer, yes we should special case strings of length 1

	cmp	freloc,0		; was an extra word read?
	jz	@F
	sub	cx,2
@@:	mov	dx,cx
	smov	es,ds
	xor	di,di
	mov	ds,temp_buf
	xor	si,si
	cld
ids_next_group:
	lodsw				; get the # interations
	mov	cx,ax
	lodsw				; get the # bytes
@@:	push	cx
	push	si
	mov	cx,ax
	rep	movsb
	pop	si
	pop	cx
	loop	@B
	add	si,ax			; get past group
	cmp	si,dx
	jb	ids_next_group

; data segment now processed, deal with reloc word

	cmp	freloc,0		; was an extra word read?
	jz	@F
	movsw
	sub	di,2
	add	dx,2
@@:	mov	ax,dx
	mov	cx,dx
	clc

ids_exit1:
	pushf				; preserve the carry flag
	push	ax
	push	cx
	smov	ds,0
	cCall	IGlobalFree,<temp_buf>
	pop	cx
	pop	ax
	popf

ids_exit:

cEnd
```
## Description

- **Inferred:** 90 lines of masm-win assembly. The body contains 2 call/jump instructions and references 9 registers.
- Calls: IGlobalAlloc, IGlobalFree.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 7 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 7 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 8 / 9 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SegLoad](/functions/win31-core-kernel/segload-918fd39e) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 902 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 902
	test	es:[si].ns_flags,NSITER
	jz	@F
	call	iterated_data_seg
	jmps	sa_iter_done
@@:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1097 | call | confirmed |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1161 | call | confirmed |

## Related functions

- [AllocSeg](/functions/win31-core-kernel/allocseg-1e9ee88f) — WIN31/CORE/KERNEL/LDSEG.ASM
- [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) — WIN31/CORE/KERNEL/LDSEG.ASM
- [SegLoad](/functions/win31-core-kernel/segload-918fd39e) — WIN31/CORE/KERNEL/LDSEG.ASM
- [badsegread](/functions/win31-core-kernel/badsegread-8c681e4e) — WIN31/CORE/KERNEL/LDSEG.ASM
- [PatchCodeHandle](/functions/win31-core-kernel/patchcodehandle-9b493458) — WIN31/CORE/KERNEL/LDSEG.ASM
- [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) — WIN31/CORE/KERNEL/LDSEG.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
