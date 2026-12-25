---
title: "galloc (KERNEL) (3GMEM.ASM)"
description: "galloc is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 176) that performs a specific step of the subsystem it belongs to."
keywords:
  - "galloc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/galloc-5d93d661"
sidebar_label: "galloc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"galloc is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 176) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"galloc (KERNEL) (3GMEM.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"galloc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/galloc-5d93d661\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/galloc-5d93d661\",\"name\":\"galloc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"galloc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# galloc

galloc is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 176) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMEM.ASM#L176) |
| Lines | 176-273 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	galloc,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	galloc,<PUBLIC,NEAR>
cBegin	nogen

if KDEBUG
        test    al,GA_DISCCODE          ; if discardable code, allow alloc
        jnz     @F
        call    CheckGAllocBreak
        jc      gaerr                   ; time to fail...
@@:
endif
	cmp	ebx, (16*1024*1020)	; Too big?
	ja	gaerr			;  yes.

	or	ebx,ebx			; Allocating zero size?
	jz	allocate_zero_size

	call	gsearch 		; Search for block big enough
	jz	ga_exit			; Done, if couldn't get enough

	mov	esi,eax
	push	dx
	mov	bx,dx
	mov	edx, ds:[esi].pga_address
	mov	ecx, ds:[esi].pga_size

	and	bx, ((GA_CODE_DATA+GA_DISCARDABLE) shl 8) + GA_DGROUP
	or	bl, bh
	xor	bh, bh
	shl	bx, 1
	mov	ax, cs:AccessWord[bx]	; Pick up access rights for selector
	cCall	alloc_sel,<edx,ecx>
	pop	dx
	or	ax, ax			; Did we get the selectors?
	jz	short gaerr2		;   no, free block and return

	add	ecx, 0FFFFh		; Calculate # selectors we got
	shr	ecx, 16
	mov	ds:[esi].pga_selcount, cl
	cCall	AssociateSelector32,<ax,esi>
	test	dl,GA_MOVEABLE		; Is this a moveable object?
	jnz	short moveable
	test	dh, GA_DISCARDABLE	; We have a fixed block
	jnz	short not_moveable	; Not interested in discardable blocks
	mov	bx, ax
%OUT WRONG DPMI CALL
	mov	ax, 4			; Lock the WIN386 pages
	int	31h
	jc	short gaerr1
	inc	[esi].pga_pglock	; Mark it locked
	mov	ax, bx
	jmps	not_moveable

moveable:
	mov	ds:[esi].pga_count,0	; Initialize lock count to 0
	StoH	ax			; Mark as moveable block
not_moveable:
	mov	ds:[esi].pga_handle,ax	; Set handle in arena
	mov	bx, ax			; AX and BX handle

	call	glruadd			; Yes, Add to LRU chain
	mov	cx,ax
	ret

allocate_zero_size:
	test	al,GA_MOVEABLE		; Yes, moveable?
	jz	short gaerr		; No, return error (AX = 0)

	mov	bx, ax
	and	bx, ((GA_CODE_DATA+GA_DISCARDABLE) shl 8) + GA_DGROUP
	or	bl, bh			; Above bits are exclusive
	xor	bh, bh
	shl	bx, 1
	mov	ax, cs:AccessWord[bx]	; Pick up access rights for selector
	and	al, NOT DSC_PRESENT	; These are NOT present
	xor	edx, edx		; Base of zero for now
	cCall	alloc_sel,<edx,dx,cx>
	or	ax, ax
	jz	short gaerr

	cCall	AssociateSelector32,<ax,0,cx>	; Save owner in selector table

	StoH	al			; Handles are RING 2
	mov	bx,ax
ga_exit:
	mov	cx,ax
	ret

gaerr1:					; Failed to page lock, free up everthing
	cCall	FreeSelArray,<bx>
gaerr2:					; Failed to get selectors
	xor	edx,edx
	call	gmarkfree
gaerr:
        KernelLogError  DBF_WARNING,ERR_GALLOC,"GlobalAlloc failed"
	xor	dx,dx			; DX = 0 means NOT out of memory
	xor	ax,ax			; Return AX = 0 to indicate error
	jmps	ga_exit
cEnd	nogen
```
## Description

- **Inferred:** 98 lines of masm-win assembly. The body contains 8 call/jump instructions and references 17 registers.
- Calls: gsearch, alloc_sel, AssociateSelector32, glruadd, FreeSelArray, gmarkfree.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 13 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 13 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BH, BL, BX, CL, CS, CX, DH, DL, DS, DX, EAX, EBX, ECX, EDX, ESI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 60 | import | confirmed (ambiguous name) |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 307 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 55 | import | confirmed (ambiguous name) |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 312 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 60
endif

externNP galloc
externNP grealloc
externNP gfree
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 307
	lea	bx,nbytes		; Convert requested bytes to paragraphs
	call	gbtop			; ... into BX
	call	galloc
	CheckHeap   GlobalAlloc
	call	gleave
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 55
endif

externNP galloc
externNP grealloc
externNP gfree
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 312
	lea	bx,nbytes		; Convert requested bytes to paragraphs
	call	gbtop			; ... into BX
	call	galloc
ifdef ?CHECKMEM
if KDEBUG
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 192 | call | confirmed |
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 206 | call | confirmed |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 214 | call | confirmed |
| [glruadd](/functions/win31-core-kernel/glruadd-5312482f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 235 | call | confirmed |
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 251 | call | confirmed |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 255 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 264 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 267 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-950da30e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) — WIN31/CORE/KERNEL/3GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) — WIN31/CORE/KERNEL/3GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-2846433f) — WIN31/CORE/KERNEL/3GMEM.ASM
- [object_discarded](/functions/win31-core-kernel/object-discarded-fc16c022) — WIN31/CORE/KERNEL/3GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-bcc1b142) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-6663ebd2) — WIN31/CORE/KERNEL/3GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-66f3f12e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-ca9c9b24) — WIN31/CORE/KERNEL/3GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
