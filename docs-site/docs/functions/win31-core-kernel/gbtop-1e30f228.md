---
title: "gbtop (KERNEL)"
description: "gbtop is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 145) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gbtop"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gbtop-1e30f228"
sidebar_label: "gbtop"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gbtop is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 145) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gbtop (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gbtop, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gbtop-1e30f228\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gbtop-1e30f228\",\"name\":\"gbtop\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gbtop\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gbtop

gbtop is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 145) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GINTERF.ASM#L145) |
| Lines | 145-250 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gbtop,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gbtop,<PUBLIC,NEAR>
cBegin nogen
	push	dx
	mov	dx,ss:[bx][2]
	mov	bx,ss:[bx]
	mov	cx,4
	add	bx,15
	adc	dx,0
	jnc	gbtop1
	dec	dx
	dec	bx
gbtop1:
	shr	dx,1
	rcr	bx,1
	loop	gbtop1
	or	dx,dx		; Requesting more than 1 meg?
	jz	gbtop2
	mov	bx,0FFFFh	; Yes, set to bogus value - this can NEVER succeed
gbtop2:
	pop	dx
	inc	ax
	jnz	gbtop2a
	ret			; All done if called from GlobalCompact
gbtop2a:
	dec	ax

	push	ax
if ROM
	cCall	GetOwner,<[bp].savedCS>
	mov	es,ax			; ES has owner exe hdr selector
else
	cCall	get_arena_pointer,<[bp].savedCS>
	mov	es,ax			; ES has arena of calling CS (if known)
endif
	pop	ax

	push	ds
	SetKernelDS

	cmp	fBooting,0		; Done booting?
	jne	gbtop3			; No, must be KERNEL allocating then
if ROM
	mov	cx,es
	cmp	cx,hExeHead		; Is the KERNEL calling us?
else
	mov	cx,hExeHead		; CX = KERNEL exe header
	cmp	cx,es:[di].ga_owner	; Is the KERNEL calling us?
endif
        je      gbtop3                  ; Yes, let him party

	and	ax,not GA_INTFLAGS	; No, then cant use these flags
gbtop3:
	pop	ds
	UnSetKernelDS

	test	ah,GA_ALLOC_DOS 	; Dos land allocations can never ever
	jz	gbtop3b 		;   be moved once allocated--make sure
	and	al,not GA_MOVEABLE	;   caller isn't confused about this
gbtop3b:

	mov	cl,GA_SEGTYPE		; Isolate segment type bits in CL
	and	cl,al
	mov	[di].gi_cmpflags,al	; Save flags for gcompact
	and	[di].gi_cmpflags,CMP_FLAGS

	push	ds
	SetKernelDS

	test	al, GA_MOVEABLE		; Is this fixed?
	jz	gbtop4			;   yes, must go low
ife ROM
	cmp	fBooting, 1		; Booting?
	je	@F			;   yes, allocate high
endif
	test	cl, GA_DISCCODE		;   no, only discardable code goes high
	jz	gbtop4
@@:
	or	al, GA_ALLOCHIGH
gbtop4:
	pop	ds
	UnSetKernelDS

	push	ax			; Under Win1.0x ANY bit in 0Fh meant
	mov	al,HE_DISCARDABLE	;  make discardable.
	and	ah,al			; Under Win2.0x ONLY 01h or 0Fh means
	cmp	ah,al			;  discardable.
	pop	ax
	jnz	gbtop4a
	and	ah,not HE_DISCARDABLE	; Yes, convert to boolean value
	or	ah,GA_DISCARDABLE
gbtop4a:

	and	ah,NOT GA_SEGTYPE	; Clear any bogus flags
	or	ah,cl			; Copy segment type bits
	test	ah,GA_SHAREABLE		; Shared memory request?
	jz	GetDefOwner		; No, default action

	mov	cx, es			; Arena of calling CS
	jcxz	no_owner_yet

ife ROM
	mov	cx,es:[di].ga_owner	; owner of calling code segment
endif
no_owner_yet:
	ret
cEnd nogen
```
## Description

- **Inferred:** 106 lines of masm-win assembly. The body contains 3 call/jump instructions and references 13 registers.
- Calls: GetOwner, get_arena_pointer, GetDefOwner.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 12 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 12 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BP, BX, CL, CS, CX, DI, DS, DX, ES, SS |
| Push / pop | 5 / 5 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 306 | call | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 348 | call | confirmed |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-cceba647) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1094 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 306
	xor	dx,dx			; No handle
	lea	bx,nbytes		; Convert requested bytes to paragraphs
	call	gbtop			; ... into BX
	call	galloc
	CheckHeap   GlobalAlloc
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 348
	;mov	ax,rflags
	lea	bx,nbytes	; Convert requested bytes to paragraphs
	call	gbtop		; ... into BX
	call	grealloc
gr_done:
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1094
	mov	ax,-1
	lea	bx,minBytes
	call	gbtop
	assumes	es, nothing
	clc				; galign should be called with CF = 0
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetOwner](/functions/win31-core-kernel/getowner-2f077880) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 173 | call | confirmed |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 176 | call | confirmed |
| [GetDefOwner](/functions/win31-core-kernel/getdefowner-3184899b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 240 | tail-call | confirmed |

## Related functions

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
- [IGlobalSize](/functions/win31-core-kernel/iglobalsize-3e799e71) — WIN31/CORE/KERNEL/2GINTERF.ASM

There are 20 more functions in [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
