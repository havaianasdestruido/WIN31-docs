---
title: "is_there_theoretically_enough_space (KERNEL) (3GALLOC.ASM)"
description: "is_there_theoretically_enough_space is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 584) that tests a condition and returns a boolean."
keywords:
  - "is_there_theoretically_enough_space"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/is-there-theoretically-enough-space-a785b261"
sidebar_label: "is_there_theoretically_enough_space"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"is_there_theoretically_enough_space is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 584) that tests a condition and returns a boolean.\",\"headline\":\"is_there_theoretically_enough_space (KERNEL) (3GALLOC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"is_there_theoretically_enough_space, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/is-there-theoretically-enough-space-a785b261\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/is-there-theoretically-enough-space-a785b261\",\"name\":\"is_there_theoretically_enough_space\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"is_there_theoretically_enough_space\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# is_there_theoretically_enough_space

is_there_theoretically_enough_space is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 584) that tests a condition and returns a boolean.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GALLOC.ASM#L584) |
| Lines | 584-647 |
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

	xor	eax,eax
ittes:
	cmp	ds:[esi].pga_owner,di
	jne	short is_it_moveable
	add	eax,ds:[esi].pga_size
	push	ebx
	push	eax
	mov	bx,word ptr [di].gi_disfence_hi ; See if begin of reserve area
	shl	ebx, 16
	mov	bx,word ptr [di].gi_disfence_lo ;  is above end of free block
	mov	eax, ds:[esi].pga_address
	add	eax, ds:[esi].pga_size		; Address of end of free block
	sub	eax,ebx
	ja	short ittes_above_fence	; All below fence?
ittes_below_fence:
	pop	eax			;  yes, we can use it
	pop	ebx
	jmps	this_ones_free

ittes_above_fence:
	cmp	eax, ds:[di].gi_reserve
	jae	ittes_below_fence
	mov	ebx, eax		; portion above the fence
	pop	eax			; Total size so far
	sub	eax,ebx			; No, Reduce apparent size of free block
	pop	ebx
	cmp	eax,edx
	jae	short theoretically_enough
	jmps	absolutely_not

is_it_moveable:
	cmp	ds:[esi].pga_owner,GA_NOT_THERE	; Against end of heap partition?
	je	short theoretically_not		;   no room here.
	test	ds:[esi].pga_handle,GA_FIXED	; See if movable.
	jnz	short theoretically_not
	cmp	ds:[esi].pga_count,0
	jne	short theoretically_not		; See if locked.
	add	eax,ds:[esi].pga_size
this_ones_free:
	cmp	eax,edx
	jae	short theoretically_enough
	mov	esi,ds:[esi].pga_next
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
	mov	eax,-1			; return EAX = 0
theoretically_not:
	inc	eax			; DX is even, => cmp the same.
theoretically_enough:
	ret
cEnd nogen
```
## Description

- **Inferred:** 64 lines of masm-win assembly. The body contains 0 call/jump instructions and references 8 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 10 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 10 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | BX, DI, DS, DX, EAX, EBX, EDX, ESI |
| Push / pop | 2 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 39 | import | confirmed (ambiguous name) |
| [ragrow](/functions/win31-core-kernel/ragrow-d004a345) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 877 | call | confirmed (ambiguous name) |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 187 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 46 | import | confirmed (ambiguous name) |
| [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 849 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 39
externNP gnotify
externNP henum
externNP is_there_theoretically_enough_space
externNP can_we_clear_this_space
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 877
	push	cx
	push	es
	call	is_there_theoretically_enough_space
	pop	es
	pop	cx
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 187
	push	cx
	push	esi
	call	is_there_theoretically_enough_space
	cmp	eax,edx
	jb	short nope
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 46
externNP glrutop
externNP gnotify
externNP is_there_theoretically_enough_space
externNP can_we_clear_this_space
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 849
	push	cx
	push	esi
	call	is_there_theoretically_enough_space
	pop	esi
	pop	cx
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_high](/functions/win31-core-kernel/alloc-high-11c1d4c3) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_low](/functions/win31-core-kernel/alloc-low-b8b0f822) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-6e4b581a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [space_not_found](/functions/win31-core-kernel/space-not-found-02e51628) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [do_compact](/functions/win31-core-kernel/do-compact-5b7cb5f8) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [grow_heap](/functions/win31-core-kernel/grow-heap-434e6444) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-2cd65686) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2e27f732) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [is_there_hope](/functions/win31-core-kernel/is-there-hope-e79695f1) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-7a550878) — WIN31/CORE/KERNEL/3GALLOC.ASM

There are 5 more functions in [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
