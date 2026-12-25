---
title: "gmovebusy (KERNEL)"
description: "gmovebusy is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 968) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gmovebusy"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gmovebusy-c5ee5701"
sidebar_label: "gmovebusy"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gmovebusy is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 968) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gmovebusy (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gmovebusy, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmovebusy-c5ee5701\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmovebusy-c5ee5701\",\"name\":\"gmovebusy\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gmovebusy\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gmovebusy

gmovebusy is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 968) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GCOMPAC.ASM#L968) |
| Lines | 968-1056 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gmovebusy,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gmovebusy,<PUBLIC,NEAR>
cBegin nogen
	push	cx
	push	dx
	mov	ax,es
	mov	cx,es:[di].ga_size	; CX = size of destination
	cmp	es:[di].ga_owner,di	; Is destination busy?
	mov	es,si
	mov	dx,es:[di].ga_size	; DX = size of source
	jne	gmbexactfit		; Yes, then dont create extra block
	cmp	cx,dx			; No, are source and destination same size?
	je	gmbexactfit		; Yes, then dont create extra block

	mov	es,ax			; ES = destination
	cmp	es:[di].ga_next,si	; Are the two blocks adjacent?
					;  If so we want to do a gslide.
	mov	ax,si			; AX = source
	jnz	not_adjacent
	cmp	bx,ga_next
	jnz	gmb_sliding_up
	push	es:[bx]			; gslide will invalidate this block
	jmps	gmb_slide
gmb_sliding_up:
	push	es			; gslide will invalidate this block
gmb_slide:
	call	gslidecommon		; C - calling convention
	call	free_sel		; free the pushed selector
	jmp	gmbexit
not_adjacent:
	push	si			; Save busy block address
	call	gslidecommon		; Call common code to do the move
	inc	[di].hi_count		; Just created a new arena entry
	mov	ax,es			; Save new free block address
	pop	es			; Get old busy block address
	xor	si,si
	call	gmarkfree		; Mark as free and coalesce
	mov	si,es
	mov	es,ax			; Restore new free block address
	or	ax,ax			; Return with Z flag clear.
	jmps	gmbexit

gmbexactfit:
	mov	ch,es:[di].ga_count
	mov	cl,es:[di].ga_flags
	push	es:[di].ga_owner
	push	es:[di].ga_lruprev
	push	es:[di].ga_lrunext
	mov	es,ax
	jne	it_wasnt_free
	call	gdel_free
it_wasnt_free:
	pop	es:[di].ga_lrunext	; Copy client words to new header
	pop	es:[di].ga_lruprev
	pop	es:[di].ga_owner
	mov	es:[di].ga_flags,cl
	mov	es:[di].ga_count,ch
	cmp	es:[di].ga_lruprev,di
	jz	no_link
	cmp	[di].gi_lruchain,si
	jnz	didnt_move_head
	mov	[di].gi_lruchain,es
didnt_move_head:
	push	ds
	mov	ds,es:[di].ga_lruprev
	mov	[di].ga_lrunext,ax	; Update the lru list
	mov	ds,es:[di].ga_lrunext
	mov	[di].ga_lruprev,ax	; Update the lru list
	pop	ds
no_link:
	mov	es, ax				; ES is destination of copy

	call	gmove			; Move the client data
	mov	es, si
	xor	si,si
	call	gmarkfree		; Free old block
	mov	cx,es
	mov	es,ax
	or	si,si
	jz	gmb1
	mov	es:[di].ga_handle,si	; Set back link to handle in new block
	cCall	AssociateSelector,<si,es> ; and associate with new arena
	xor	dx,dx			; Set Z flag
gmb1:
	mov	si,cx
gmbexit:
	pop	dx
	pop	cx
	ret
cEnd nogen
```
## Description

- **Inferred:** 89 lines of masm-win assembly. The body contains 8 call/jump instructions and references 10 registers.
- Calls: gslidecommon, free_sel, gmarkfree, gdel_free, gmove, AssociateSelector.

### Parameters

This definition takes no parameters.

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

**Inferred:** 11 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CH, CL, CX, DI, DS, DX, ES, SI |
| Push / pop | 9 / 7 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 27 | import | confirmed (ambiguous name) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 619 | call | confirmed (ambiguous name) |
| [gbestfit](/functions/win31-core-kernel/gbestfit-bc015609) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 920 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 68 | import | confirmed (ambiguous name) |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-2486a780) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 956 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 32 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 606 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 28 | import | confirmed (ambiguous name) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 744 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 63 | import | confirmed (ambiguous name) |
| [gwire](/functions/win31-core-kernel/gwire-da64450f) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1056 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 40 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 626 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 27

externNP gcompact
externNP gmovebusy
externNP gmoveable
externNP gslidecommon
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 619
	pop	si			; SI = moveable block for gmovebusy
	mov	bx,ga_next
	call	gmovebusy		; Move moveable block out of the way
	pop	dx
	pop	cx
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 920
	or	si,si			; Did we find a block?
	jz	gbestfit1		; No, return with Z flag
	call	gmovebusy		; Yes, move it into free block
gbestfit1:
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 68
externNP galign
externNP gcompact
externNP gmovebusy
externNP gsearch
externNP genter
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 956
	pop	es
;	mov	bx,ga_next		; This is always an exact fit.
	call	gmovebusy		; Wire it on down.
lock_in_place:
	pop	bx			; Handle
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 32
externNP gmarkfree
;externNP gcheckfree
externNP gmovebusy
externNP gcompact
externNP glruadd
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 606
	pop	es			; ES = destination arena

	call	gmovebusy		; Call common code to move busy block
					; (AX destroyed)
	push	bx
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 28

externNP gcompact
externNP gmovebusy
externNP gslide
externNP galign
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 744
	pop	edx			; EDX = moveable block for gmovebusy
	mov	ebx,pga_next
	call	gmovebusy		; Move moveable block out of the way
	mov	esi,edx			; Replace the ESI on the stack,
					;  the free block may have grown
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 63
externNP galign
externNP gcompact
externNP gmovebusy
externNP gsearch
externNP genter
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1056
	mov	esi, eax
	mov	ebx,ga_next		; This is always an exact fit.
	call	gmovebusy		; Wire it on down.

lock_in_place:
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 40
;externNP gdel_free
;externNP gcheckfree
externNP gmovebusy
externNP gcompact
externNP glruadd
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 626
	mov	edx,eax

	call	gmovebusy		; Call common code to move busy block
					; (AX destroyed)
	cCall	set_selector_limit32,<ds:[esi].pga_handle,ds:[esi].pga_size>
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 993 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 994 | call | confirmed |
| [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 998 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1003 | call | confirmed |
| [gdel_free](/functions/win31-core-kernel/gdel-free-82cbc5bc) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1017 | call | confirmed |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1039 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1042 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1048 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-1dd8d74d) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-bf337728) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gbestfit](/functions/win31-core-kernel/gbestfit-bc015609) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-9a70a868) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gdiscard](/functions/win31-core-kernel/gdiscard-dd6c8430) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) — WIN31/CORE/KERNEL/2GCOMPAC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
