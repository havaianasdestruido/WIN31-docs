---
title: "gsplice (KERNEL)"
description: "gsplice is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 947) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gsplice"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gsplice-c7cf018c"
sidebar_label: "gsplice"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gsplice is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 947) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gsplice (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gsplice, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gsplice-c7cf018c\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gsplice-c7cf018c\",\"name\":\"gsplice\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gsplice\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gsplice

gsplice is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 947) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L947) |
| Lines | 947-996 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gsplice,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gsplice,<PUBLIC,NEAR>
cBegin nogen

	push	bx
	push	dx
	mov	dx,si			; save size
	mov	bx,es:[di].ga_size
	sub	bx,dx			; get size of 2nd new block made

	push	ax
	push	bx
	push	dx
	mov	bx,si
	xor	cx,cx
	REPT	4
	shl	bx,1
	rcl	cx,1
	ENDM
	cCall	get_physical_address,<es>
	add	ax,bx
	adc	dx,cx
	cCall	alloc_data_sel,<dx,ax,1>
	mov	si,ax
	pop	dx
	pop	bx
	pop	ax
	inc	[di].hi_count		; Adding new arena entry
	push	si			; save new
	push	es			; save old
	mov	cx,si			; save old.next
	xchg	es:[di].ga_next,cx	; and old.next = new
	mov	es,cx
	mov	es:[di].ga_prev,si	; [old old.next].prev = new
	mov	es,si
	mov	es:[di].ga_next,cx	; new.next = old old.next
	mov	es:[di].ga_size,bx
	pop	cx			; new.prev = old
	mov	es:[di].ga_sig,GA_SIGNATURE
	mov	es:[di].ga_owner,di	; Zero owner & handle fields
	mov	es:[di].ga_flags,0	; For good measure.
	mov	es:[di].ga_prev,cx
	mov	es:[di].ga_handle,di
	mov	es,cx			; ES = old
	dec	dx			; get size of 1st block made
	mov	es:[di].ga_size,dx
	pop	si			; restore new
	pop	dx
	pop	bx
	ret
cEnd nogen
```
## Description

- **Inferred:** 50 lines of masm-win assembly. The body contains 2 call/jump instructions and references 7 registers.
- Calls: get_physical_address, alloc_data_sel.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DX, ES, SI |
| Push / pop | 7 / 7 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 367 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 373 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 699 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 26 | import | confirmed (ambiguous name) |
| [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 822 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 40 | import | confirmed (ambiguous name) |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 756 | call | confirmed (ambiguous name) |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 762 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 33 | import | confirmed (ambiguous name) |
| [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 792 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 367
;	 mov	 si,es			 ; Forwards.   Put extra space at end of
	mov	si,dx			; free block
	call	gsplice			; ES:DI = block we are allocating
	jmps	aexit			; SI = block to mark as free
abackward:
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 373
	sub	si,dx			; at beginning of free block.
	inc	si
	call	gsplice
	mov	es,si			; ES:DI = block we are allocating
	mov	si,es:[di].ga_prev	; SI = block to mark as free
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 699
not_during_boot_1:
endif
	call	gsplice

; ES:DI = addr of block to mark as busy, SI = addr of block to mark as free
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 26
;externW  gdtdsc

externNP gsplice
externNP gjoin
externNP gzero
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 822
					; Yes, ES:DI = cur block, SI=new block
	inc	si			; Include header in size of block
	call	gsplice			; splice new block into the arena
	mov	es,si			; ES:DI = new free block
	xor	si,si
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 40
externNP gcheckfree
externNP gdel_free
externNP gsplice
externNP gnotify
externNP genter
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 756
	cmp	bl, pga_prev
	je	short gmb_backward
	call	gsplice			; Split the block
	jmps	gmb_spliced
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 762
	neg	edx
	add	edx, ds:[esi].pga_size	; Second block will be used
	call	gsplice
	xchg	esi, edx
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 33
endif

externNP gsplice
externNP gjoin
externNP gzero
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 792
	jae	short rashrunk		; No, then no change to make

	call	gsplice			; splice new block into the arena
	mov	esi, edx
	xor	edx, edx
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 965 | call | confirmed |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 968 | call | confirmed |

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
- [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-34f1286a) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) — WIN31/CORE/KERNEL/2GALLOC.ASM

There are 8 more functions in [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
