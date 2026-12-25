---
title: "gdel_free (KERNEL)"
description: "gdel_free is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1387) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gdel_free"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gdel-free-82cbc5bc"
sidebar_label: "gdel_free"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gdel_free is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1387) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gdel_free (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gdel_free, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gdel-free-82cbc5bc\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gdel-free-82cbc5bc\",\"name\":\"gdel_free\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gdel_free\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gdel_free

gdel_free is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1387) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L1387) |
| Lines | 1387-1407 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gdel_free,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gdel_free,<PUBLIC,NEAR>
cBegin nogen
	push	ax
	push	ds
	push	es
	mov	ds,es:[di].ga_freeprev
	mov	es,es:[di].ga_freenext
	mov	ds:[di].ga_freenext,es
	mov	es:[di].ga_freeprev,ds
	pop	es
	pop	ds

	dec	[di].gi_free_count
gfx:
	pop	ax

if KDEBUG
	call	check_free_list
endif
	ret
cEnd nogen
```
## Description

- **Inferred:** 21 lines of masm-win assembly. The body contains 1 call/jump instructions and references 4 registers.
- Calls: check_free_list.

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
| Registers referenced | AX, DI, DS, ES |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 351 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 688 | call | confirmed |
| [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1036 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 36 | import | confirmed (ambiguous name) |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 1017 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 39 | import | confirmed (ambiguous name) |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 715 | call | confirmed (ambiguous name) |
| [UnlinkWin386Block](/functions/win31-core-kernel/unlinkwin386block-09ff85c9) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 1255 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 351
	mov	ax,es:[di].ga_freeprev
	xor	si,si			; Assume nothing extra to free
	call	gdel_free		; remove the alloc block from freelist
if KDEBUG
	push	ds
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 688

	push	es:[di].ga_freeprev
	call	gdel_free
if KDEBUG
	push	ds
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1036
	push	bx
	dec	[di].hi_count
	call	gdel_free
	mov	ax,es:[di].ga_size
	mov	si,es:[di].ga_prev	; who points to this block
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 36
externNP gmarkfree
externNP gcheckfree
externNP gdel_free
externNP gnotify
externNP Enter_gmove_stack
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 1017
	mov	es,ax
	jne	it_wasnt_free
	call	gdel_free
it_wasnt_free:
	pop	es:[di].ga_lrunext	; Copy client words to new header
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 39
externNP gmarkfree
externNP gcheckfree
externNP gdel_free
externNP gsplice
externNP gnotify
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 715
	jne	gmbexactfit		; Yes, then don't create extra block
	mov	eax, ds:[esi].pga_freeprev
	call	gdel_free		; Take off free list now!
	cmp	ecx,ds:[esi].pga_size	; No, source and destination same size?
	je	short gmbexactfit	; Yes, then don't create extra block
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 1255
endif
	push	esi
	call	gdel_free			; Remove from free list
	mov	esi, [ebx].pga_lrunext		; Saved WIN386 handle
	mov	di, si
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [check_free_list](/functions/win31-core-kernel/check-free-list-f2630db3) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1404 | call | confirmed |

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
