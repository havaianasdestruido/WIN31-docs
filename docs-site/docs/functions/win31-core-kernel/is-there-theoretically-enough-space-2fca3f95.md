---
title: "is_there_theoretically_enough_space (KERNEL)"
description: "is_there_theoretically_enough_space is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 455) that tests a condition and returns a boolean."
keywords:
  - "is_there_theoretically_enough_space"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/is-there-theoretically-enough-space-2fca3f95"
sidebar_label: "is_there_theoretically_enough_space"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"is_there_theoretically_enough_space is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 455) that tests a condition and returns a boolean.\",\"headline\":\"is_there_theoretically_enough_space (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"is_there_theoretically_enough_space, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/is-there-theoretically-enough-space-2fca3f95\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/is-there-theoretically-enough-space-2fca3f95\",\"name\":\"is_there_theoretically_enough_space\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"is_there_theoretically_enough_space\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# is_there_theoretically_enough_space

is_there_theoretically_enough_space is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 455) that tests a condition and returns a boolean.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L455) |
| Lines | 455-521 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	is_there_theoretically_enough_space,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	is_there_theoretically_enough_space,<PUBLIC,NEAR>
cBegin nogen

	xor	ax,ax
ittes:
	cmp	es:[di].ga_owner,di
	jne	short is_it_moveable
	add	ax,es:[di].ga_size
	push	bx
	push	cx
	push	ax
	push	dx
	mov	cx,word ptr [di].gi_disfence_hi ; See if begin of reserve area
	mov	bx,word ptr [di].gi_disfence_lo ;  is above end of free block
	cCall	get_physical_address,<es:[di].ga_next>
	sub	bx,ax
	sbb	cx,dx			; used as cmp ONLY CARRY is VALID
	pop	dx
	pop	ax
	jb	short ittes_above_fence	; All below fence?
	pop	cx
	pop	bx
	jmps	this_ones_free
ittes_above_fence:
	REPT	4
	shr	cx,1
	rcr	bx,1
	ENDM
	add	ax,bx			; No, Reduce apparent size of free block
	pop	cx
	pop	bx
	inc	ax
	cmp	ax,dx
	jae	short theoretically_enough
	jmps	absolutely_not
is_it_moveable:
	test	es:[di].ga_flags,GA_DISCCODE
	jnz	short absolutely_not
	test	es:[di].ga_handle,GA_FIXED	; See if movable.
	jnz	short theoretically_not
	cmp	es:[di].ga_count,0
	jne	short theoretically_not		; See if locked.
	add	ax,es:[di].ga_size
this_ones_free:
	inc	ax
	cmp	ax,dx
	jae	short theoretically_enough
	mov	es,es:[ga_next]
	loop	ittes

; For the case of gsearch we should never get here for two reasons.
;  1) It should be impossible to have no discardable code loaded, in
;  this case we would have failed in the above loop.  2) We checked
;  at the very start for a free block somewhere that could have
;  satisfied the request.  In our mucking around to load as low as
;  possible we destroyed this free block and we did not produce a free
;  block we could use.	However we know from debugging code in 2.03
;  that this happens extremely rarely.	Because of the rareness of
;  this event we will not try to recover, instead we simply fail the call.

absolutely_not:
	mov	ax,-1			; return AX = 0
theoretically_not:
	inc	ax			; DX is even, => cmp the same.
theoretically_enough:
	ret
cEnd nogen
```
## Description

- **Inferred:** 67 lines of masm-win assembly. The body contains 1 call/jump instructions and references 6 registers.
- Calls: get_physical_address.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 9 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 9 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DX, ES |
| Push / pop | 4 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 201 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 201
	push	cx
	push	es
	call	is_there_theoretically_enough_space
	cmp	ax,dx
	jb	short nope
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 469 | call | confirmed |

## Related functions

- [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_high](/functions/win31-core-kernel/alloc-high-97f6e036) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_low](/functions/win31-core-kernel/alloc-low-105dba69) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-600660ff) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [space_not_found](/functions/win31-core-kernel/space-not-found-a8be9448) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [do_compact](/functions/win31-core-kernel/do-compact-3d0f5d33) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-092ab291) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2ada17df) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [is_there_hope](/functions/win31-core-kernel/is-there-hope-55b1a2a7) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gfindfree](/functions/win31-core-kernel/gfindfree-a1521ce8) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gcheckfree](/functions/win31-core-kernel/gcheckfree-4ea4b940) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-34f1286a) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) — WIN31/CORE/KERNEL/2GALLOC.ASM

There are 8 more functions in [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
