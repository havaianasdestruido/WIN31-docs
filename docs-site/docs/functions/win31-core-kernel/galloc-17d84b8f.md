---
title: "galloc (KERNEL)"
description: "galloc is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 159) that performs a specific step of the subsystem it belongs to."
keywords:
  - "galloc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/galloc-17d84b8f"
sidebar_label: "galloc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"galloc is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 159) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"galloc (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"galloc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/galloc-17d84b8f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/galloc-17d84b8f\",\"name\":\"galloc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"galloc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# galloc

galloc is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 159) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEM.ASM#L159) |
| Lines | 159-260 |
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

if ROM and KDEBUG
	if 1
	%out	Remove me someday
	endif
	or	cx,cx			; had trouble with owner == 0
	jnz	@f			;   too many times!
	Debug_Out "ROMKRNL: galloc with owner = 0!"
@@:
endif

if KDEBUG
        test    al,GA_DISCCODE          ; If discardable code, allow alloc
        jnz     @F
        call    CheckGAllocBreak
        jnc     @F
        jmp     gaerr
@@:
endif
	or	bx,bx			; Allocating zero size?
	jz	allocate_zero_size

	call	gsearch 		; Search for block big enough
	jnz	bleech
	mov	cx, ax
	ret				; Done, if couldn't get enough
bleech:
	mov	es,ax
	push	dx
	mov	bx,dx
	cCall	get_physical_address,<ax>
	add	ax,10h			; Calculate address of object
	adc	dx,0
	mov	cx, ax			; in DX:CX

	and	bx, ((GA_CODE_DATA+GA_DISCARDABLE) shl 8) + GA_DGROUP
	or	bl, bh
	xor	bh, bh
	shl	bx, 1
	mov	ax, cs:AccessWord[bx]	; Pick up access rights for selector
	cCall	alloc_sel,<dx,cx,es:[di].ga_size>

got_sel:
	pop	dx
	or	ax, ax
	jz	short gaerr1
	cCall	AssociateSelector,<ax,es>
	test	dl,GA_MOVEABLE		; Is this a moveable object?
	jnz	moveable
	test	dh, GA_DISCARDABLE	; We have a fixed block
	jnz	not_moveable		; Not interested in discardable blocks
	mov	bx, ax
%out THIS IS WRONG!!!
	mov	ax, 4			; Lock the WIN386 pages
	int	31h
	mov	ax, bx
	jmps	not_moveable
moveable:
	mov	es:[di].ga_count,0	; Initialize lock count to 0
	StoH	al			; Mark as moveable block
not_moveable:
	mov	es:[di].ga_handle,ax	; Set handle in arena
	mov	bx, ax			; AX and BX handle

	call	glruadd			; Yes, Add to LRU chain
	mov	cx, ax
	ret

allocate_zero_size:
	test	al,GA_MOVEABLE		; Yes, moveable?
	jz	gaerr			; No, return error (AX = 0)

	mov	bx, ax
	and	bx, ((GA_CODE_DATA+GA_DISCARDABLE) shl 8) + GA_DGROUP
	or	bl, bh			; Above bits are exclusive
	xor	bh, bh
	shl	bx, 1
	mov	ax, cs:AccessWord[bx]	; Pick up access rights for selector
	and	al, NOT DSC_PRESENT	; These are NOT present
	xor	dx, dx			; Base of zero for now
	cCall	alloc_sel,<dx,dx,cx>
	or	ax, ax
	jz	gaerr

	cCall	AssociateSelector,<ax,cx>
	StoH	al			; Handles are RING 2
	mov	bx,ax
ga_exit:
	mov	cx, ax
	ret

gaerr1:
	xor	si,si
	call	gmarkfree
gaerr:
        KernelLogError  DBF_WARNING,ERR_GALLOC,"GlobalAlloc failed"
	xor	dx,dx			; DX = 0 means NOT out of memory
	xor	ax,ax			; Return AX = 0 to indicate error
	jmps	ga_exit
cEnd	nogen
```
## Description

- **Inferred:** 102 lines of masm-win assembly. The body contains 8 call/jump instructions and references 13 registers.
- Calls: gsearch, get_physical_address, alloc_sel, AssociateSelector, glruadd, gmarkfree.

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
| Registers referenced | AL, AX, BH, BL, BX, CS, CX, DH, DI, DL, DX, ES, SI |
| Push / pop | 1 / 1 |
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
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 183 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 191 | call | confirmed |
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 201 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 207 | call | confirmed |
| [glruadd](/functions/win31-core-kernel/glruadd-5312482f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 225 | call | confirmed |
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 241 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 245 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 254 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-811a11f1) — WIN31/CORE/KERNEL/2GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) — WIN31/CORE/KERNEL/2GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) — WIN31/CORE/KERNEL/2GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-d004a345) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-831df788) — WIN31/CORE/KERNEL/2GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-41200a70) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) — WIN31/CORE/KERNEL/2GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-64c935d4) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-c69935fa) — WIN31/CORE/KERNEL/2GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
