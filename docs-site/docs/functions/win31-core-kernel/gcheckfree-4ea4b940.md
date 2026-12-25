---
title: "gcheckfree (KERNEL)"
description: "gcheckfree is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 860) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gcheckfree"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gcheckfree-4ea4b940"
sidebar_label: "gcheckfree"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gcheckfree is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 860) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gcheckfree (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gcheckfree, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcheckfree-4ea4b940\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcheckfree-4ea4b940\",\"name\":\"gcheckfree\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gcheckfree\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gcheckfree

gcheckfree is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 860) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L860) |
| Lines | 860-914 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gcheckfree,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gcheckfree,<PUBLIC,NEAR>
cBegin nogen
	push	si
	mov	ax,es:[di].ga_size	; Compute size of free block
	inc	ax
	test	byte ptr [di].gi_cmpflags,GA_DISCCODE
	jnz	short gcftest		; Discardable code not restricted

; Due to recent changes in the way disccode is allocated, we must make
;  sure that non-disccode in never allocated above a disccode block.

	push	es
might_be_code_below:
	mov	es,es:[di].ga_prev
	cmp	es:[di].ga_owner,GA_NOT_THERE
	jz	short might_be_code_below
	cmp	es:[di].ga_owner,di	; Free block?
	jz	short might_be_code_below
	test	es:[di].ga_flags,GA_DISCCODE
	pop	es
	jnz	short gcfrsrv1

	push	bx
	push	cx
	push	ax
	push	dx
	mov	cx,word ptr [di].gi_disfence_hi ; See if begin of reserve area
	mov	bx,word ptr [di].gi_disfence_lo ;  is above end of free block
	cCall	get_physical_address,<es:[di].ga_next>
	sub	bx,ax
	sbb	cx,dx			; used as cmp ONLY CARRYY is VALID
	pop	dx
	pop	ax
	jae	short gcftest1		; Yes, return actual size of free block
	REPT	4
	shr	cx,1
	rcr	bx,1
	ENDM
	neg	bx
	sub	ax,bx			; No, Reduce apparent size of free block
	ja	short gcftest1		; Is it more than what is free?

	xor	ax,ax			; Yes, then apparent size is zero
					; Nothing left, set apparent size to 0
gcftest1:
	pop	cx
	pop	bx
	jmps	gcftest
gcfrsrv1:				; Yes, then apparent size is zero
	xor	ax,ax			; Nothing left, set apparent size to 0
gcftest:
	cmp	ax,dx			; Return results of the comparison
	pop	si
	ret
cEnd nogen
```
## Description

- **Inferred:** 55 lines of masm-win assembly. The body contains 1 call/jump instructions and references 7 registers.
- Calls: get_physical_address.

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

**Inferred:** 7 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DX, ES, SI |
| Push / pop | 6 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 187 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 208 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 610 | call | confirmed |
| [gfindfree](/functions/win31-core-kernel/gfindfree-a1521ce8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 805 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 187
	test	al,GA_MOVEABLE
	jz	short alloc_fixed
	call	gcheckfree		; Room for requested size?
	jb	short were_hosed
	jmp	afound
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 208
	call	can_we_clear_this_space
	jz	short anext1
	call	gcheckfree		; Yes, room for requested size?
	jb	short anext1
					; Now we have enough free space,
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 610
check_this_out:
	push	ax
	call	gcheckfree
	push	cx
	jb	short inopportune_free_space
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 805
	cmp	es:[di].ga_owner,di	; Free block?
	jne	short gffnext		; No, continue
	call	gcheckfree		; Yes, is it big enough?
	mov	ax,es
	jae	short gffexit		; Yes, return
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 888 | call | confirmed |

## Related functions

- [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_high](/functions/win31-core-kernel/alloc-high-97f6e036) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_low](/functions/win31-core-kernel/alloc-low-105dba69) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-600660ff) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [space_not_found](/functions/win31-core-kernel/space-not-found-a8be9448) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [do_compact](/functions/win31-core-kernel/do-compact-3d0f5d33) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-092ab291) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-2fca3f95) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2ada17df) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [is_there_hope](/functions/win31-core-kernel/is-there-hope-55b1a2a7) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gfindfree](/functions/win31-core-kernel/gfindfree-a1521ce8) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-34f1286a) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) — WIN31/CORE/KERNEL/2GALLOC.ASM

There are 8 more functions in [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
