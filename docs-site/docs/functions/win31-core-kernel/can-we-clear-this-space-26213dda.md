---
title: "can_we_clear_this_space (KERNEL)"
description: "can_we_clear_this_space is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 557) that tests a condition and returns a boolean."
keywords:
  - "can_we_clear_this_space"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/can-we-clear-this-space-26213dda"
sidebar_label: "can_we_clear_this_space"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"can_we_clear_this_space is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 557) that tests a condition and returns a boolean.\",\"headline\":\"can_we_clear_this_space (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"can_we_clear_this_space, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/can-we-clear-this-space-26213dda\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/can-we-clear-this-space-26213dda\",\"name\":\"can_we_clear_this_space\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"can_we_clear_this_space\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# can_we_clear_this_space

can_we_clear_this_space is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 557) that tests a condition and returns a boolean.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L557) |
| Lines | 557-761 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	can_we_clear_this_space,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	can_we_clear_this_space,<PUBLIC,NEAR>
cBegin nogen

	push	cx
	push	es
	mov	ax, es			; Beginning of space we want.
	cmp	di,es:[di].ga_owner	; Is it free?
	jnz	short can_we_move_it
	mov	cx,dx
	dec	cx
	cmp	cx,es:[di].ga_size
	ja	short asdf
	or	ax,ax			; return ZF = 0
	pop	es
	pop	cx
	ret

asdf:	mov	es,es:[di].ga_next

	public can_we_move_it
can_we_move_it:
	push	bx
	push	cx
	push	dx
	push	es
	cmp	es:[di].ga_owner,GA_BOGUS_BLOCK
	jnz	short not_bogus
	xor	si,si
	call	gmarkfree
	jmp	restart
not_bogus:
	push	ax
	cCall	alloc_data_sel_above,<ax,dx>
	mov	si, ax			; End of space we want.
	pop	ax
	or	si, si
	jnz	got_marker_sel
	pop	cx			; Trash es saved on stack
	jmp	no_clear
got_marker_sel:
	mov	cx,[di].gi_free_count
	jcxz	forget_it		; Nothing is free, so don't bother
	mov	dx,es:[di].ga_size	; Yes, try to find a place for the
	mov	es,[di].hi_first	;  moveable block
look_loop:
	mov	es,es:[di].ga_freenext
	mov	bx,es
	cCall	cmp_sel_address,<bx,ax>	; It defeats our purpose to move the
	jb	short check_this_out	;  block to a free space we want.
	cCall	cmp_sel_address,<bx,si>
	jb	short is_there_hope
check_this_out:
	push	ax
	call	gcheckfree
	push	cx
	jb	short inopportune_free_space
	cCall	free_sel,<si>
	pop	cx
	pop	ax

	pop	si			; SI = moveable block for gmovebusy
	mov	bx,ga_next
	call	gmovebusy		; Move moveable block out of the way
	pop	dx
	pop	cx
	pop	bx
	pop	cx			; WAS pop es but es destroyed below
	pop	cx
	mov	es,si			; Replace the ES on the stack,
					;  the free block may have grown
					;  downward with the gmovebusy.
	jmp	can_we_clear_this_space

inopportune_free_space:
	pop	cx
	pop	ax
	loop	look_loop
forget_it:
	jmp	couldnt_clear_it

	public is_there_hope
is_there_hope:
	push	ax
	push	cx
	push	dx
	cCall	get_physical_address,<es:[di].ga_next>
	mov	cx, dx
	mov	bx, ax
	cmp	cx, [di].gi_disfence_hi
	jb	below_reserved
	ja	above_reserved
	cmp	bx, [di].gi_disfence_lo
	jbe	short below_reserved
above_reserved:
	mov	cx, [di].gi_disfence_hi
	mov	bx, [di].gi_disfence_lo

below_reserved:
	cCall	get_physical_address,<si>
	sub	bx, ax
	sbb	cx, dx			; Check the overlap.

	jae	short overlap
	pop	dx
	jmps inopportune_free_space
overlap:
REPT 4
	shr	cx, 1
	rcr	bx, 1
ENDM
	mov	cx, dx
	pop	dx
	cmp	bx,dx
	jbe	short inopportune_free_space

	mov	bx, ax
	cCall	get_physical_address,<es>
	sub	bx, ax
	sbb	cx, dx
REPT 4
	shr	cx, 1
	rcr	bx, 1
ENDM
	cCall	free_sel,<si>
	mov	si, bx
	pop	cx
	pop	ax

; cut off the first piece for the original alloc

	push	es:[di].ga_freeprev
	call	gdel_free
if KDEBUG
	push	ds
	SetKernelDS
	cmp	fCheckFree,0
	pop	ds
	UnSetKernelDS
	jnz	short not_during_boot_1
	call	check_this_space
not_during_boot_1:
endif
	call	gsplice

; ES:DI = addr of block to mark as busy, SI = addr of block to mark as free

	mov	es:[di].ga_owner,GA_BOGUS_BLOCK
	mov	es:[di].ga_lruprev,di
	mov	es:[di].ga_lrunext,di
	mov	es,si			; Free any extra space
	pop	si			; previous free block
	dec	si			; make it RING 0 for gmarkfree
	call	gmarkfree
restart:
	pop	dx			; WAS pop es
	pop	dx
	pop	cx
	pop	bx
	pop	es
	pop	cx
	jmp	can_we_clear_this_space

; If here then failure! see if we made a bogus block!

couldnt_clear_it:
	pop	es			; recover block we wanted moved
check_again:
	mov	dx,es:[di].ga_next
	cCall	cmp_sel_address,<dx,si>	; SI points to where bogus block
	ja	short no_bogus_block	;   would be.
	je	short is_it_bogus
	mov	es,dx
	cmp	dx, es:[di].ga_next
	je	short no_bogus_block
	jmp	check_again
is_it_bogus:
	cmp	es:[di].ga_owner,GA_BOGUS_BLOCK
	jnz	short no_bogus_block
	push	si
	xor	si,si
	call	gmarkfree
	pop	si
no_bogus_block:

if KDEBUG
	mov	cx,[di].hi_count
	mov	es,[di].hi_first
bogus_all:
	cmp	es:[di].ga_owner,GA_BOGUS_BLOCK
	jnz	short not_me
	INT3_ANCIENT
not_me:	mov	es,es:[di].ga_next
	loop	bogus_all
endif
	cCall	free_sel,<si>

no_clear:
	pop	dx
	pop	cx
	pop	bx
	pop	es
	pop	cx
	xor	ax,ax			; return ZF = 1
	ret
cEnd nogen
```
## Description

- **Inferred:** 205 lines of masm-win assembly. The body contains 19 call/jump instructions and references 8 registers.
- Calls: can_we_move_it, gmarkfree, alloc_data_sel_above, cmp_sel_address, gcheckfree, free_sel, gmovebusy, get_physical_address, gdel_free, check_this_space.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 26 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 26 conditional jumps and 2 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 15 / 33 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 206 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 206
	pop	es
	pop	cx
	call	can_we_clear_this_space
	jz	short anext1
	call	gcheckfree		; Yes, room for requested size?
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2ada17df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 564 | tail-call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 585 | call | confirmed |
| [alloc_data_sel_above](/functions/win31-core-kernel/alloc-data-sel-above-63e1f190) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 589 | call | confirmed |
| [cmp_sel_address](/functions/win31-core-kernel/cmp-sel-address-6f243867) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 604 | call | confirmed |
| [cmp_sel_address](/functions/win31-core-kernel/cmp-sel-address-6f243867) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 606 | call | confirmed |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-4ea4b940) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 610 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 613 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 619 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 642 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 655 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 673 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 680 | call | confirmed |
| [gdel_free](/functions/win31-core-kernel/gdel-free-82cbc5bc) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 688 | call | confirmed |
| [check_this_space](/functions/win31-core-kernel/check-this-space-d7db3395) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 696 | call | confirmed |
| [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 699 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 709 | call | confirmed |
| [cmp_sel_address](/functions/win31-core-kernel/cmp-sel-address-6f243867) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 725 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 737 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 751 | call | confirmed |

## Related functions

- [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_high](/functions/win31-core-kernel/alloc-high-97f6e036) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_low](/functions/win31-core-kernel/alloc-low-105dba69) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-600660ff) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [space_not_found](/functions/win31-core-kernel/space-not-found-a8be9448) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [do_compact](/functions/win31-core-kernel/do-compact-3d0f5d33) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-092ab291) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-2fca3f95) — WIN31/CORE/KERNEL/2GALLOC.ASM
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
