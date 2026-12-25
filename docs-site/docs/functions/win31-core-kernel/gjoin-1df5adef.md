---
title: "gjoin (KERNEL)"
description: "gjoin is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1031) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gjoin"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gjoin-1df5adef"
sidebar_label: "gjoin"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gjoin is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1031) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gjoin (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gjoin, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gjoin-1df5adef\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gjoin-1df5adef\",\"name\":\"gjoin\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gjoin\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gjoin

gjoin is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1031) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L1031) |
| Lines | 1031-1057 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gjoin,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gjoin,<PUBLIC,NEAR>
cBegin nogen
	push	ax
	push	bx
	dec	[di].hi_count
	call	gdel_free
	mov	ax,es:[di].ga_size
	mov	si,es:[di].ga_prev	; who points to this block
	mov	es,es:[di].ga_next	; Get address of block after
if KDEBUG
	mov	bx, es
	cmp	bx, es:[di].ga_prev
	jne	short ok
	INT3_FATAL
ok:
endif
	cCall	free_sel,<es:[di].ga_prev>	; Free selector being removed
	mov	es:[di].ga_prev,si	; one we are removing.
	push	es			; Change it's back link
	mov	es,si
	pop	es:[di].ga_next		; and change the forward link
	inc	ax			; Recompute size of block
	add	es:[di].ga_size,ax
	pop	bx
	pop	ax
	ret
cEnd nogen
```
## Description

- **Inferred:** 27 lines of masm-win assembly. The body contains 2 call/jump instructions and references 5 registers.
- Calls: gdel_free, free_sel.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, DI, ES, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1254 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1260 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 27 | import | confirmed (ambiguous name) |
| [ragrow](/functions/win31-core-kernel/ragrow-d004a345) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 887 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 34 | import | confirmed (ambiguous name) |
| [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 866 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1254
	cmp	es:[di].ga_owner,di	; Is it free?
	jne	short free2		; No, continue
	call	gjoin			; Yes, coalesce with block we are freeing
free2:
	pop	es			; ES = previous block
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1260
	jne	short free3		; No, continue
	mov	es,es:[di].ga_next	; Yes, coalesce with block we are freeing;
	call	gjoin
free3:
	mov	si,dx			; Return 0 or handle in SI
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 27

externNP gsplice
externNP gjoin
externNP gzero
externNP gsearch
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 887
	pop	si
	push	si
	call	gjoin			; and attach to end of current block
	pop	si			; (will free a selector)
	test	byte ptr rflags,GA_ZEROINIT ; Zero fill extension?
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 34

externNP gsplice
externNP gjoin
externNP gzero
externNP gsearch
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 866
	push	cx			; Parameter to free_sel (below)
	push	edx
	call	gjoin			; and attach to end of current block
	pop	edx
	test	byte ptr rflags,GA_ZEROINIT ; Zero fill extension?
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gdel_free](/functions/win31-core-kernel/gdel-free-82cbc5bc) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1036 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1047 | call | confirmed |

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
- [gzero](/functions/win31-core-kernel/gzero-34f1286a) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) — WIN31/CORE/KERNEL/2GALLOC.ASM

There are 8 more functions in [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
