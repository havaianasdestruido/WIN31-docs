---
title: "SetSwapAreaSize (KERNEL)"
description: "SetSwapAreaSize is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 806) that stores a value. Signature, definition, callers and call sites for…"
keywords:
  - "SetSwapAreaSize"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/setswapareasize-b3d16ef7"
sidebar_label: "SetSwapAreaSize"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetSwapAreaSize is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 806) that stores a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"SetSwapAreaSize (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SetSwapAreaSize, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setswapareasize-b3d16ef7\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setswapareasize-b3d16ef7\",\"name\":\"SetSwapAreaSize\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SetSwapAreaSize\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SetSwapAreaSize

SetSwapAreaSize is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 806) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMOREME.ASM#L806) |
| Lines | 806-882 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   SetSwapAreaSize,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc   SetSwapAreaSize,<PUBLIC,FAR>
	parmW	nParas
	localW	MxCodeSwapArea
cBegin
	SetKernelDS
	mov	ax,nParas
	xor	bx,bx
	mov	cx,MaxCodeSwapArea
	mov	MxCodeSwapArea,cx	; avoid a segment load later
	cmp	ax,cx
	jbe	requested_size_OK
	mov	ax,cx
requested_size_OK:
	mov	ds,CurTDB
	UnSetKernelDS
	mov	ds,ds:[bx].TDB_pModule	; Get exe header address
	or	ax,ax			; just a query request?
	jz	got_it			; yes
	cmp	ax,ds:[bx].ne_swaparea
	jz	got_it			; just want what we have?
	ja	calc_it

; To restart a NP fault both caller and callee must be in memory.
;  So we cheat here, and set the minimum to be twice the rmode number.
; We have to prevent the app from setting the swap area too
;  small.  So we recalculate the minimum needed.  We should
;  do this is rmode as well, but the chance of screw up is
;  much larger in pmode, where new app writers are apt to
;  be very cavalier with lots of memory.
; We should keep another NE variable instead of always
;  recalculating the largest ne_seg BUT at this late
;  date this is simpler!

	push	ax
	xor	ax,ax				; No max yet.
	mov	cx,ds:[bx].ne_cseg
	mov	bx,ds:[bx].ne_segtab
	jcxz	no_NR_segments
get_largest_loop:
	test	ds:[bx].ns_flags,NSDATA 	; Code segment?
	jnz	not_disc_code
	.errnz	NSCODE
	test	ds:[bx].ns_flags,NSDISCARD	; Discardable?
	jz	not_disc_code			; No, ignore.
	mov	dx,ds:[bx].ns_minalloc		; Yes, get size
	add	dx,0Fh				; in paragraphs
	shr	dx,4
	cmp	ax,dx			; Biggest NR Seg?
	jae	not_disc_code
	mov	ax,dx
not_disc_code:
	add	bx,SIZE NEW_SEG1
	loop	get_largest_loop
no_NR_segments:
	shl	ax,1
	mov	cx,ax
	pop	ax
	cmp	ax,cx
	ja	calc_it
	mov	ax,cx

calc_it:
	xchg	ds:[ne_swaparea],ax
	push	ax
	call	CalcMaxNRSeg
	pop	dx
	or	ax,ax
	jnz	got_it
	mov	ds:[ne_swaparea],dx
got_it:
	mov	ax,ds:[ne_swaparea]
	mov	dx,MxCodeSwapArea
	cmp	cx,dx
	ja	cant_get_that_much
	mov	dx,cx
cant_get_that_much:
cEnd
```
## Description

- **Inferred:** 77 lines of masm-win assembly. The body contains 1 call/jump instructions and references 5 registers.
- Calls: CalcMaxNRSeg.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `nParas` | `WORD` | **Inferred:** declared with `parmW	nParas`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 11 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 11 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, CX, DS, DX |
| Push / pop | 2 / 2 |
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
| [CalcMaxNRSeg](/functions/win31-core-kernel/calcmaxnrseg-efc596db) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 870 | call | confirmed |

## Related functions

- [genter](/functions/win31-core-kernel/genter-570fa173) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gleave](/functions/win31-core-kernel/gleave-3493ee9c) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gavail](/functions/win31-core-kernel/gavail-6d559557) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [greserve](/functions/win31-core-kernel/greserve-f88cbfb6) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-29116ce5) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gnotify](/functions/win31-core-kernel/gnotify-0ee4d18a) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [MemoryFreed](/functions/win31-core-kernel/memoryfreed-d10487cf) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [SetReserve](/functions/win31-core-kernel/setreserve-6f90d37b) — WIN31/CORE/KERNEL/2GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
