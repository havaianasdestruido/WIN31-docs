---
title: "will_gi_reserve_fit (KERNEL)"
description: "will_gi_reserve_fit is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 399) that performs a specific step of the subsystem it belongs to."
keywords:
  - "will_gi_reserve_fit"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/will-gi-reserve-fit-29116ce5"
sidebar_label: "will_gi_reserve_fit"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"will_gi_reserve_fit is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 399) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"will_gi_reserve_fit (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"will_gi_reserve_fit, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/will-gi-reserve-fit-29116ce5\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/will-gi-reserve-fit-29116ce5\",\"name\":\"will_gi_reserve_fit\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"will_gi_reserve_fit\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# will_gi_reserve_fit

will_gi_reserve_fit is an assembly entry point in WIN31/CORE/KERNEL/2GMOREME.ASM (line 399) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMOREME.ASM#L399) |
| Lines | 399-504 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	will_gi_reserve_fit,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	will_gi_reserve_fit,<PUBLIC,NEAR>
	localB	got_half
	localW	second_block
	localW	largest_block
	localW	fence_block
	localW	fence_offset
cBegin

	xor	ax,ax
	xor	bx,bx
	mov	got_half, al
	mov	fence_block, ax
	mov	largest_block, ax
	mov	second_block, ax

	mov	es,[di].hi_last
	mov	cx,[di].hi_count

how_much_space_loop:
	mov	es,es:[di].ga_prev
how_much_space_loop1:
	cmp	di,es:[di].ga_owner		; If free then include.
	jz	include_this_one
	test	es:[di].ga_flags,GA_DISCCODE	; If disccode then include.
	jz	end_block
include_this_one:
	add	ax, es:[di].ga_size	; Total the size of this block
	inc	ax			; include arena header
	loop	how_much_space_loop

end_block:
	cmp	ax, largest_block	; Track two largest blocks
	jbe	not_largest
	push	largest_block
	mov	largest_block, ax
	pop	second_block
	jmps	not_second
not_largest:
	cmp	ax, second_block
	jbe	not_second
	mov	second_block, ax
not_second:
	cmp	fence_block, di
	jne	skip_not_there
	cmp	si, ax			; This block big enough?
	jbe	set_fence
	cmp	got_half, 0
	jne	skip_not_there		; Already split requirement
	shr	si, 1
	cmp	si, ax			; Half fits?
	ja	no_good
	mov	got_half, 1		;  yes, will use this block
	jmps	skip_not_there
set_fence:
	sub	ax, si
	mov	fence_offset, ax	; Offset from next arena
	mov	ax, es:[di].ga_next
	mov	fence_block, ax
	jmps	skip_not_there
no_good:
	shl	si, 1			;  no, keep trying for full amount
skip_not_there:
	xor	ax, ax				; zero count
	cmp	es:[di].ga_owner,GA_NOT_THERE
	jne	thats_all_folks
skip_not_there_loop:
	add	bx,es:[di].ga_size
	dec	cx
	mov	es, es:[di].ga_prev
	cmp	es:[di].ga_owner, GA_NOT_THERE	; skip all not there blocks
	je	skip_not_there_loop
	jmps	how_much_space_loop1

thats_all_folks:
	mov	cx, second_block		; Return max of twice second
	shl	cx, 1				; largest block and the largest
	jnc	not_monstrously_huge		; block
	mov	cx, 0FFFDh
	jmps	time_to_go
not_monstrously_huge:
	cmp	cx, largest_block
	jae	time_to_go
	mov	cx, largest_block
time_to_go:
	cmp	got_half, 1
	jne	si_ok
	shl	si, 1
si_ok:
	cmp	cx, si				; Set CARRY for failure
	jc	failed
	push	bx
	push	cx
	cCall	get_physical_address,<fence_block>
	mov	bx, fence_offset
	xor	cx, cx
REPT 4
	shl	bx, 1
	rcl	cx, 1
ENDM
	add	ax, bx
	adc	dx, cx				; DX:AX is new fence
	pop	cx
	pop	bx
	clc					; Success
failed:
cEnd
```
## Description

- **Inferred:** 106 lines of masm-win assembly. The body contains 1 call/jump instructions and references 8 registers.
- Calls: get_physical_address.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 19 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 19 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BX, CX, DI, DX, ES, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [greserve](/functions/win31-core-kernel/greserve-f88cbfb6) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 329 | call | confirmed |
| [greserve](/functions/win31-core-kernel/greserve-f88cbfb6) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 334 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 329
	mov	cx,[di].gi_reserve	; Get old size.
	jcxz	first_time		; Old size equal to zero?
	call	will_gi_reserve_fit
	jnc	new_okay
try_compacting:
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 334
	mov	dx,new_size
	call	gcompact		; Try compacting to get new reserve
	call	will_gi_reserve_fit
	jnc	new_okay
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 491 | call | confirmed |

## Related functions

- [genter](/functions/win31-core-kernel/genter-570fa173) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gleave](/functions/win31-core-kernel/gleave-3493ee9c) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gavail](/functions/win31-core-kernel/gavail-6d559557) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [greserve](/functions/win31-core-kernel/greserve-f88cbfb6) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [gnotify](/functions/win31-core-kernel/gnotify-0ee4d18a) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [MemoryFreed](/functions/win31-core-kernel/memoryfreed-d10487cf) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-b3d16ef7) — WIN31/CORE/KERNEL/2GMOREME.ASM
- [SetReserve](/functions/win31-core-kernel/setreserve-6f90d37b) — WIN31/CORE/KERNEL/2GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
