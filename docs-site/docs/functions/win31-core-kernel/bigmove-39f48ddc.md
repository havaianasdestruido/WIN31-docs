---
title: "BigMove (KERNEL)"
description: "BigMove is an assembly entry point in WIN31/CORE/KERNEL/LDFASTB.ASM (line 217) that performs a specific step of the subsystem it belongs to."
keywords:
  - "BigMove"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/bigmove-39f48ddc"
sidebar_label: "BigMove"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"BigMove is an assembly entry point in WIN31/CORE/KERNEL/LDFASTB.ASM (line 217) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"BigMove (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"BigMove, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/bigmove-39f48ddc\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/bigmove-39f48ddc\",\"name\":\"BigMove\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"BigMove\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# BigMove

BigMove is an assembly entry point in WIN31/CORE/KERNEL/LDFASTB.ASM (line 217) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDFASTB.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDFASTB.ASM#L217) |
| Lines | 217-267 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | ife ROM; ife PMODE32 |
| Parser | asm |

## Signature

```nasm
cProc	BigMove,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	BigMove,<PUBLIC,NEAR>
cBegin nogen
if PMODE32
	movzx	ecx, dx
	shl	ecx, 2
	xor	esi, esi
	xor	edi, edi
	cld
	rep	movsd
	ret
else
	mov	bx,dx
	mov	cl,12
	add	bx,0FFFh
	shr	bx,cl			; count +1 of 10000h byte moves
	xor	si,si			; ds:0 is source
	xor	di,di			; es:0 is dest
	cld
	jmps	BM2
BM1:
	int 3				; IF WE HIT THIS, KRNL286.EXE IS
	int 3				; TOO BIG, FIX THE FOLLOWING!!!
	sub	dx,1000h
;;;ife PMODE32
	mov	cx,8000h
	rep	movsw			; si,di are 0
;;;else
;;;	mov	cx, 4000h
;;;	rep	movsd
;;;endif
	mov	ax,ds
	add	ax,__ahincr
	mov	ds,ax
	mov	ax,es
	add	ax,__ahincr
	mov	es,ax
BM2:	dec	bx
	jnz	BM1
;;;ife PMODE32
	mov	cl,3			; convert to words
	shl	dx,cl
	mov	cx,dx
	rep	movsw			; si,di are 0
;;;else
;;;	shl	dx, 2			; dwords
;;;	mov	cx, dx
;;;	rep	movsd
;;;endif
endif
	ret
cEnd nogen
```
## Description

- **Inferred:** 51 lines of masm-win assembly. The body contains 0 call/jump instructions and references 12 registers.

### Parameters

This definition takes no parameters.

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

**Inferred:** 2 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CL, CX, DI, DS, DX, ECX, EDI, ES, ESI, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [Shrink](/functions/win31-core-kernel/shrink-ddd60417) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 156 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 156
	cCall	set_physical_address,<ds>
	pop	dx
	call	BigMove			; move it on down

endif	; PMODE32
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [Shrink](/functions/win31-core-kernel/shrink-ddd60417) — WIN31/CORE/KERNEL/LDFASTB.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
