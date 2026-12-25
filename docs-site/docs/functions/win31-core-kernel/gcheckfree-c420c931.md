---
title: "gcheckfree (KERNEL) (3GALLOC.ASM)"
description: "gcheckfree is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 898) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gcheckfree"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gcheckfree-c420c931"
sidebar_label: "gcheckfree"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gcheckfree is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 898) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gcheckfree (KERNEL) (3GALLOC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gcheckfree, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcheckfree-c420c931\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gcheckfree-c420c931\",\"name\":\"gcheckfree\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gcheckfree\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gcheckfree

gcheckfree is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 898) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GALLOC.ASM#L898) |
| Lines | 898-932 |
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
	mov	eax,ds:[esi].pga_size	; Compute size of free block
	test	byte ptr [di].gi_cmpflags,GA_DISCCODE
	jnz	short gcftest		; Discardable code not restricted

	push	ebx
	mov	ebx, [di].phi_last		; Last sentinel
	mov	ebx, ds:[ebx].pga_address
	cmp	ebx, ds:[esi].pga_address	; Above sentinel?
	jbe	short gcftest1			;  yes, not in reserved area!

	push	eax
	mov	bx,word ptr [di].gi_disfence_hi ; See if begin of reserve area
	shl	ebx, 16
	mov	bx,word ptr [di].gi_disfence_lo ;  is above end of free block
	add	eax, ds:[esi].pga_address	; EAX address of end of block
	sub	ebx, eax
	pop	eax
	jae	short gcftest1		; Yes, return actual size of free block
	neg	ebx
	sub	eax,ebx			; No, Reduce apparent size of free block
	ja	short gcftest1		; Is it more than what is free?

	xor	eax,eax			; Yes, then apparent size is zero
					; Nothing left, set apparent size to 0
gcftest1:
	pop	ebx
	jmps	gcftest
gcfrsrv1:				; Yes, then apparent size is zero
	xor	eax,eax			; Nothing left, set apparent size to 0
gcftest:
	cmp	eax,edx			; Return results of the comparison
	ret
cEnd nogen
```
## Description

- **Inferred:** 35 lines of masm-win assembly. The body contains 0 call/jump instructions and references 7 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 5 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 5 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | BX, DI, DS, EAX, EBX, EDX, ESI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 35 | import | confirmed (ambiguous name) |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 131 | call | confirmed (ambiguous name) |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 173 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 194 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 736 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 38 | import | confirmed (ambiguous name) |
| [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 138 | call | confirmed (ambiguous name) |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 273 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 35
externNP glrudel
externNP gmarkfree
externNP gcheckfree
externNP gdel_free
externNP gnotify
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 131
	or	ax,ax			; Did we find a free block?
	jz	gcompact2		; No, try discarding
	call	gcheckfree		; Yes, see if block big enough
	jae	gcompactx		; Yes, all done
gcompact2:				; Discarding allowed?
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 173
	test	al,GA_MOVEABLE
	jz	short alloc_fixed
	call	gcheckfree		; Room for requested size?
	jb	short space_not_found
	jmp	afound
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 194
	call	can_we_clear_this_space
	jz	short anext1
	call	gcheckfree		; Yes, room for requested size?
	jb	short anext1
					; Now we have enough free space,
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 736
	pop	esi
	push	eax
	call	gcheckfree
	push	ecx
	jb	short inopportune_free_space
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 38
externNP glrudel
externNP gmarkfree
externNP gcheckfree
externNP gdel_free
externNP gsplice
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 138
	or	eax,eax			; Did we find a free block?
	jz	short gcompact2		; No, try discarding
	call	gcheckfree		; Yes, see if block big enough
	jae	short gcompactxx	; Yes, all done
gcompact2:				; Discarding allowed?
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 273
	test	[di].gi_cmpflags,COMPACT_ALLOC
	jz	short no_hack
	call	gcheckfree		; Allocating, this big enough?
	jb	short no_hack		; yes, STOP NOW!
	cmp	bl,pga_prev		; Compacting upper heap?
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
- [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-a785b261) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2e27f732) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [is_there_hope](/functions/win31-core-kernel/is-there-hope-e79695f1) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-7a550878) — WIN31/CORE/KERNEL/3GALLOC.ASM

There are 5 more functions in [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
