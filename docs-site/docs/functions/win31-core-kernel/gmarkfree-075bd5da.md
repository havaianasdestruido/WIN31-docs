---
title: "gmarkfree (KERNEL)"
description: "gmarkfree is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1228) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gmarkfree"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gmarkfree-075bd5da"
sidebar_label: "gmarkfree"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gmarkfree is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1228) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gmarkfree (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gmarkfree, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmarkfree-075bd5da\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmarkfree-075bd5da\",\"name\":\"gmarkfree\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gmarkfree\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gmarkfree

gmarkfree is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1228) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L1228) |
| Lines | 1228-1274 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gmarkfree,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gmarkfree,<PUBLIC,NEAR>
cBegin nogen

	call	gadd_free
	mov	si,es
	or	si,si
	jz	short gmf_exit

; Mark this block as free by clearing the owner field.

	mov	es:[di].ga_sig,GA_SIGNATURE
	mov	es:[di].ga_owner,di	; Mark as free
	mov	es:[di].ga_flags,0	; For good measure.

; Remember the handle value in DX, before setting to zero.

	push	dx
	xor	dx,dx
	xchg	es:[di].ga_handle,dx

; Try to coalesce with next block, if it is free

	push	es:[di].ga_prev		; save previous block
	mov	es,es:[di].ga_next	; ES = next block
	cmp	es:[di].ga_owner,di	; Is it free?
	jne	short free2		; No, continue
	call	gjoin			; Yes, coalesce with block we are freeing
free2:
	pop	es			; ES = previous block
	cmp	es:[di].ga_owner,di	; Is it free?
	jne	short free3		; No, continue
	mov	es,es:[di].ga_next	; Yes, coalesce with block we are freeing;
	call	gjoin
free3:
	mov	si,dx			; Return 0 or handle in SI
	pop	dx			; restore handle
	cmp	es:[di].ga_owner,di	; Point to free block?
	je	short free4		; Yes, done
	mov	es,es:[di].ga_next	; No, leave ES pointing at free block
free4:
if KDEBUG
	call	CCCC
endif
gmf_exit:
	or	si,si
	ret
cEnd nogen
```
## Description

- **Inferred:** 47 lines of masm-win assembly. The body contains 4 call/jump instructions and references 4 registers.
- Calls: gadd_free, gjoin, CCCC.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 4 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | DI, DX, ES, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 416 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 585 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 709 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 737 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 34 | import | confirmed (ambiguous name) |
| [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 620 | call | confirmed (ambiguous name) |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 1003 | call | confirmed (ambiguous name) |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 1042 | call | confirmed (ambiguous name) |
| [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc320d2a) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 1295 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 77 | import | confirmed (ambiguous name) |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-2486a780) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 979 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 30 | import | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-17d84b8f) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 254 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 348 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 489 | call | confirmed (ambiguous name) |
| [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 825 | call | confirmed (ambiguous name) |
| [free_object](/functions/win31-core-kernel/free-object-41200a70) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 1015 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 37 | import | confirmed (ambiguous name) |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 770 | call | confirmed (ambiguous name) |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 782 | call | confirmed (ambiguous name) |
| [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc0910c7) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 1074 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 72 | import | confirmed (ambiguous name) |
| [gwire](/functions/win31-core-kernel/gwire-da64450f) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1048 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 37 | import | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-5d93d661) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 267 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 367 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 489 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 618 | call | confirmed (ambiguous name) |
| [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 795 | call | confirmed (ambiguous name) |
| [free_object](/functions/win31-core-kernel/free-object-bcc1b142) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 1021 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 416
	pop	si			; previous free block
	dec	si			; make it RING 0 for gmarkfree
	call	gmarkfree

	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 585
	jnz	short not_bogus
	xor	si,si
	call	gmarkfree
	jmp	restart
not_bogus:
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 709
	pop	si			; previous free block
	dec	si			; make it RING 0 for gmarkfree
	call	gmarkfree
restart:
	pop	dx			; WAS pop es
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 737
	push	si
	xor	si,si
	call	gmarkfree
	pop	si
no_bogus_block:
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 34

externNP glrudel
externNP gmarkfree
externNP gcheckfree
externNP gdel_free
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 620
ok:
endif
	call	gmarkfree		; Coalesce new free block
	mov	si,es
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 1003
	pop	es			; Get old busy block address
	xor	si,si
	call	gmarkfree		; Mark as free and coalesce
	mov	si,es
	mov	es,ax			; Restore new free block address
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 1042
	mov	es, si
	xor	si,si
	call	gmarkfree		; Free old block
	mov	cx,es
	mov	es,ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 1295
	mov	ax,es:[di].ga_size	; Save size
	xor	si,si
	call	gmarkfree		; Free the block associated with this handle
	mov	bx,si
	pop	cx			; Owner
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 77
externNP glrudel
externNP glruadd
externNP gmarkfree
;externNP gdiscard
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 979
	mov	es, ax
	xor	si, si
	call	gmarkfree
	pop	es
	jmp	lock_in_place
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 30
externNP gzero
externNP gsearch
externNP gmarkfree
;externNP gcheckfree
externNP gmovebusy
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 254
gaerr1:
	xor	si,si
	call	gmarkfree
gaerr:
        KernelLogError  DBF_WARNING,ERR_GALLOC,"GlobalAlloc failed"
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 348

	xor	si,si
	call	gmarkfree		; Free client data
	mov	ax,0			; don't change flags
	jz	@F			; Return NULL if freed a fixed block
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 489
	mov	es,bx			; Free block if no handles available.
	xor	si,si
	call	gmarkfree

racre_fail:
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 825
	mov	es,si			; ES:DI = new free block
	xor	si,si
	call	gmarkfree		; Mark it as free
rashrunk:
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 1015
	call	glrudel		; delete object from LRU chain
	xor	si,si
	call	gmarkfree	; free the object
	cCall	AssociateSelector,<si,di>
	cCall	FreeSelArray,<si>
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 37

externNP glrudel
externNP gmarkfree
externNP gcheckfree
externNP gdel_free
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 770
	mov	esi, edx		; Block to free
	mov	edx, eax
	call	gmarkfree
	pop	esi			; New free block
	pop	edx			; Source for copy
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 782
	mov	esi, edx
	xor	edx, edx
	call	gmarkfree		; Free old block
	mov	ecx,esi			; New free block
	mov	esi,eax			; New block
```

<details>
<summary>10 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 1074
	mov	eax,ds:[esi].pga_size	; Save size
	xor	edx,edx
	call	gmarkfree		; Free the block associated with this handle
	mov	bx,dx
	pop	cx			; Owner
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 72
externNP glrudel
externNP glruadd
externNP gmarkfree
externNP ShrinkHeap
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1048
	mov	esi, eax
	xor	edx, edx
	call	gmarkfree
	pop	esi
	jmp	short lock_in_place
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 37
externNP gzero
externNP gsearch
externNP gmarkfree
;externNP gdel_free
;externNP gcheckfree
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 267
gaerr2:					; Failed to get selectors
	xor	edx,edx
	call	gmarkfree
gaerr:
        KernelLogError  DBF_WARNING,ERR_GALLOC,"GlobalAlloc failed"
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 367
	cCall	mark_sel_NP,<ds:[esi].pga_handle,ds:[esi].pga_owner>
	xor	edx,edx
	call	gmarkfree		; Free client data
	jz	short rafixed		; Return NULL if freed a fixed block
	jmp	rasame			; Return original handle, except
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 489
	mov	esi, eax		; Free block if selectors not available
	xor	edx, edx
	call	gmarkfree

        KernelLogError  DBF_WARNING,ERR_GREALLOC,"GlobalReAlloc failed"
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 618
ramove2a:
	xor	edx, edx		;  no, free memory block
	call	gmarkfree
	jmps	racantmove
ramove3:
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 795
	mov	esi, edx
	xor	edx, edx
	call	gmarkfree		; Mark it as free
rashrunk:
	ret
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 1021
	push	dx
	xor	edx,edx
	call	gmarkfree			; free the object

	mov	ebx, ds:[esi].pga_prev		; See if block can be
```

</details>

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gadd_free](/functions/win31-core-kernel/gadd-free-b7f55528) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1231 | call | confirmed |
| [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1254 | call | confirmed |
| [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1260 | call | confirmed |
| [CCCC](/functions/win31-core-kernel/cccc-0a13cd10) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1269 | call | confirmed |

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
- [gcheckfree](/functions/win31-core-kernel/gcheckfree-4ea4b940) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-34f1286a) — WIN31/CORE/KERNEL/2GALLOC.ASM

There are 8 more functions in [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
