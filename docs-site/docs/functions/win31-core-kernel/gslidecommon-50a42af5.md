---
title: "gslidecommon (KERNEL)"
description: "Enter here from gbestfit Signature, definition, callers and call sites for gslidecommon in the documented Windows 3.1 source tree."
keywords:
  - "gslidecommon"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gslidecommon-50a42af5"
sidebar_label: "gslidecommon"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Enter here from gbestfit Signature, definition, callers and call sites for gslidecommon in the documented Windows 3.1 source tree.\",\"headline\":\"gslidecommon (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gslidecommon, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gslidecommon-50a42af5\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gslidecommon-50a42af5\",\"name\":\"gslidecommon\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gslidecommon\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gslidecommon

Enter here from gbestfit

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GCOMPAC.ASM#L383) |
| Lines | 383-624 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gslidecommon,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gslidecommon,<PUBLIC,NEAR>
cBegin nogen
					; moving non-contiguous blocks
	push	es:[di].ga_freeprev
	push	es:[di].ga_freenext

	mov	si,ax			; Source is busy block
	inc	dx			; DX = busy.ga_size + 1
	cmp	bl,ga_next
	je	gslidedown

; Here to slide moveable block up to high end of free block.
;
; Free and busy block adjacent
;     0000:0	|	    |		    |		|
;		|-----------|	     a ->   |-----------|
;		|   busy    |		    |	free  ? |
;		|-----------|		    |		|
;		|   free    |	     b ->   |-----------|
;		|	    |		    | ? busy  ? |
;		|-----------|	     c ->   |-----------|
;     FFFF:0	|	    |		    | ?		|
;
;
;	a = busy
;	b = free.ga_next - busy.ga_size - 1
;	c = free.ga_next
;	destination = b
;
; Free and busy block NOT adjacent
;     0000:0	|	    |		    |		|
;		|-----------|		    |-----------|
;		|   busy    |		    |	free	|
;		|-----------|		    |-----------|
;		|	    |		    |		|
;		|-----------|	     a ->   |-----------|
;		|   free    |		    |	free  ? |
;		|	    |	     b ->   |-----------|
;		|	    |		    | ? busy  ? |
;		|-----------|	     c ->   |-----------|
;     FFFF:0	|	    |		    | ?		|
;
;
;	a = free
;	b = free.ga_next - busy.ga_size - 1
;	c = free.ga_next
;	destination = b
;
gslideup:
	mov	ax,es:[di].ga_next
	push	ax			; Save c
	cCall	alloc_data_sel_below, <ax, dx>	; Bogus arena header
	push	ax			; Save b
	cmp	es:[bx],si		; Are blocks adjacent?
	je	gslideup1
	push	es			; No, a = free
	jmps	gslideup2
gslideup1:
	push	si			; Yes, a = busy
gslideup2:

	mov	es,ax			; Destination is b
	xor	ax,ax			; a.ga_prev will remain valid
	jmps	gslidemove

; Here to slide moveable block down to low end of free block.
;
; Free and busy block adjacent
;     0000:0	|	    |		    |		|
;		|-----------|	     a ->   |-----------|
;		|   free    |		    | ? busy  ? |
;		|	    |	     b ->   |-----------|
;		|-----------|		    | ? free  ? |
;		|   busy    |		    |		|
;		|-----------|	     c ->   |-----------|
;     FFFF:0	|	    |		    | ?		|
;
;	a = free
;	b = free + busy.ga_size + 1
;	c = busy.ga_next
;	destination = free
;
; Free and busy block NOT adjacent
;     0000:0	|	    |		    |		|
;		|-----------|	     a ->   |-----------|
;		|   free    |		    | ? busy  ? |
;		|	    |	     b ->   |-----------|
;		|	    |		    | ? free  ? |
;		|-----------|	     c ->   |-----------|
;		|	    |		    | ?		|
;		|-----------|		    |-----------|
;		|   busy    |		    |	free	|
;		|-----------|		    |-----------|
;     FFFF:0	|	    |		    |		|
;
;
;	a = free
;	b = free + busy.ga_size + 1
;	c = free.ga_next
;	destination = free
;

gslidedown:
	cmp	es:[bx],si		; Are blocks adjacent?
	je	gslidedn1
	push	es:[di].ga_next		; No, c = free.ga_next
	jmps	gslidedn2
gslidedn1:

	push	es
	mov	es,si
	mov	ax,es:[di].ga_next
	pop	es
	push	ax
gslidedn2:
	cCall	alloc_data_sel_above, <es, dx>
	push	ax			; Save b
	push	es			; Save a
	mov	ax,es:[di].ga_prev	; a.ga_prev must be restored after move
gslidemove:

	push	ax
	push	si			; Source arena

	mov	ax, es
	mov	es, si			; Save source arena contents

	push	word ptr es:[di]
	push	word ptr es:[di+2]
	push	word ptr es:[di+4]
	push	word ptr es:[di+6]
	push	word ptr es:[di+8]
	push	word ptr es:[di+10]
	push	word ptr es:[di+12]
	push	word ptr es:[di+14]
	mov	es, ax

	call	gmove

	pop	word ptr es:[di+14]	; "Copy" source arena to destination
	pop	word ptr es:[di+12]
	pop	word ptr es:[di+10]
	pop	word ptr es:[di+8]
	pop	word ptr es:[di+6]
	pop	word ptr es:[di+4]
	pop	word ptr es:[di+2]
	pop	word ptr es:[di]

	pop	si
	pop	ax

; update lruentries

	mov	dx,es:[di].ga_lruprev
	or	dx,dx
	jz	no_links
	cmp	[di].gi_lruchain,si
	jnz	didnt_slide_head
	mov	[di].gi_lruchain,es
didnt_slide_head:
	cmp	dx,si			; Did we move the only entry?
	jnz	many_entries
	mov	es:[di].ga_lrunext,es
	mov	es:[di].ga_lruprev,es
	jmps	no_links
many_entries:
	push	ds
	mov	ds,dx
	mov	ds:[di].ga_lrunext,es
	mov	ds,es:[di].ga_lrunext
	mov	ds:[di].ga_lruprev,es
	pop	ds
no_links:

	mov	si,es			; Save new busy block location
	pop	es			; ES = a
	or	ax,ax			; Does a.prev need to be restored?
	jz	gslide1			; No, continue
	mov	es:[di].ga_prev,ax	; Yes, do it
gslide1:

; update arena prev and next pointers

	pop	ax
	mov	es:[di].ga_next,ax	; a.ga_next = b
	mov	dx,es
	mov	es,ax
	mov	es:[di].ga_prev,dx	; b.ga_prev = a
	pop	ax
	mov	es:[di].ga_next,ax	; b.ga_next = c
	mov	dx,es
	mov	es,ax
	mov	es:[di].ga_prev,dx	; c.ga_prev = b
	mov	es,si			; ES = new busy block
	mov	si,es:[di].ga_handle	; SI = handle
	or	si,si
	jz	gslide2
	cCall	AssociateSelector,<si,es>
gslide2:
	mov	es,es:[bx]		; Move to new free block
	push	bx
	push	cx
	cCall	get_physical_address,<es:[di].ga_next>
	mov	bx,ax
	mov	cx,dx
	cCall	get_physical_address,<es>
	sub	bx,ax
	sbb	cx,dx
	REPT	4
	shr	cx,1
	rcr	bx,1
	ENDM
	mov	ax,bx
	pop	cx
	pop	bx
	mov	si,es
	dec	ax
	mov	es:[di].ga_size,ax
	mov	es:[di].ga_flags,0

; update the global free list

	pop	ax			; ga_freenext
	pop	dx			; ga_freeprev
	mov	es:[di].ga_freeprev,dx
	mov	es:[di].ga_freenext,ax
	mov	es,dx
	mov	es:[di].ga_freenext,si
	mov	es,ax
	mov	es:[di].ga_freeprev,si
	mov	es,si
if KDEBUG
	test	si, 1			; make SI odd for gmarkfree
	jnz	ok
	INT3_WARN
ok:
endif
	call	gmarkfree		; Coalesce new free block
	mov	si,es
	or	ax,ax
	ret
cEnd nogen
```
## Description

- Source comment: Enter here from gbestfit
- **Inferred:** 242 lines of masm-win assembly. The body contains 7 call/jump instructions and references 9 registers.
- Calls: alloc_data_sel_below, alloc_data_sel_above, gmove, AssociateSelector, get_physical_address, gmarkfree.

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
| Registers referenced | AX, BL, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 24 / 19 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 29 | import | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 229 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 993 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 998 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 29
externNP gmovebusy
externNP gmoveable
externNP gslidecommon
externNP galign
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 229
	mov	bx, ga_prev		; Sliding backwards
	push	es			; gslide will invalidate this block
	call	gslidecommon		; C - calling convention
	call	free_sel		; free the pushed selector
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 993
	push	es			; gslide will invalidate this block
gmb_slide:
	call	gslidecommon		; C - calling convention
	call	free_sel		; free the pushed selector
	jmp	gmbexit
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 998
not_adjacent:
	push	si			; Save busy block address
	call	gslidecommon		; Call common code to do the move
	inc	[di].hi_count		; Just created a new arena entry
	mov	ax,es			; Save new free block address
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [alloc_data_sel_below](/functions/win31-core-kernel/alloc-data-sel-below-ca0536f9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 434 | call | confirmed |
| [alloc_data_sel_above](/functions/win31-core-kernel/alloc-data-sel-above-63e1f190) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 498 | call | confirmed |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 520 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 580 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 585 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 588 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 620 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-1dd8d74d) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-bf337728) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gbestfit](/functions/win31-core-kernel/gbestfit-bc015609) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-9a70a868) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gdiscard](/functions/win31-core-kernel/gdiscard-dd6c8430) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) — WIN31/CORE/KERNEL/2GCOMPAC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
