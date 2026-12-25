---
title: "CCCC (KERNEL)"
description: "CCCC is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1440) that performs a specific step of the subsystem it belongs to."
keywords:
  - "CCCC"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/cccc-0a13cd10"
sidebar_label: "CCCC"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CCCC is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1440) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"CCCC (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CCCC, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/cccc-0a13cd10\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/cccc-0a13cd10\",\"name\":\"CCCC\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CCCC\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CCCC

CCCC is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 1440) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L1440) |
| Lines | 1440-1507 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if KDEBUG |
| Parser | asm |

## Signature

```nasm
cProc	CCCC,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	CCCC,<PUBLIC,NEAR>
cBegin nogen
	push	ds
	SetKernelDS
	cmp	fCheckFree,0
	jnz	short dont_CCCC		; not while booting
	test	Kernel_flags,kf_check_free
	jz	short dont_CCCC
	push	ax
	push	bx
	push	cx
	push	dx
	push	di
	push	es
	mov	bx,es:[di].ga_size
	mov	ax,es
	call	get_blotto
	mov	es,ax

;;;	mov	cx,ss			; make sure we're not wiping
;;;	cmp	cx,ax			;  out the stack
;;;	jb	short by_64Kb_loop
;;;	add	ax,bx
;;;	cmp	cx,ax
;;;	ja	short by_64Kb_loop	; yes it wastes debugging bytes
;;;	jmps	no_not_the_stack	;  but it's readable

	push	bx			; Say it ain't so, Joe...
	xor	cx,cx			; force the incoming sel/descriptor to
	mov	bx,cx			;  a limit of 64k - it might be higher
	inc	cx			;  which would cause set_physical_adr
	cCall	set_sel_limit,<es>	;  to destroy following descriptors.
	pop	bx

	jmp	short CC_doit

CC_next_64k:
	push	es
	cCall	get_physical_address,<es>	;update selector to next
	inc	dl				;  64k block
	cCall	set_physical_address,<es>
	pop	es				;reload it with new base

CC_doit:
	mov	cx,1000h		; 1000h paras = 64k bytes
	cmp	bx,cx
	jae	@f
	mov	cx,bx			; less than 64k left
@@:
	sub	bx,cx			; bx = # paras left to do
	shl	cx,3			; cx = # words to CC this time
        mov     ax,(DBGFILL_FREE or (DBGFILL_FREE SHL 8))
	xor	di, di
	rep stosw

	or	bx,bx			; more to do?
	jnz	short CC_next_64k	; go do the next block
no_not_the_stack:
	pop	es
	pop	di
	pop	dx
	pop	cx
	pop	bx
	pop	ax
dont_CCCC:
	pop	ds
	ret
cEnd nogen
```
## Description

- **Inferred:** 68 lines of masm-win assembly. The body contains 4 call/jump instructions and references 9 registers.
- Calls: get_blotto, set_sel_limit, get_physical_address, set_physical_address.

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
| Registers referenced | AX, BX, CX, DI, DL, DS, DX, ES, SS |
| Push / pop | 9 / 9 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1269 | call | confirmed |
| [init_free_to_CCCC](/functions/win31-core-kernel/init-free-to-cccc-5c3c631f) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1556 | call | confirmed |
| [init_free_to_CCCC](/functions/win31-core-kernel/init-free-to-cccc-5c3c631f) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1567 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1269
free4:
if KDEBUG
	call	CCCC
endif
gmf_exit:
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1556
	mov	es,es:[di].ga_freenext
CCCC_all_loop:
	call	CCCC
	mov	es,es:[di].ga_freenext
	loop	CCCC_all_loop
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1567
	mov	es,es:[di].ga_freenext
CCCC_alt_loop:
	call	CCCC
	mov	es,es:[di].ga_freenext
	loop	CCCC_alt_loop
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_blotto](/functions/win31-core-kernel/get-blotto-63d1302a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1456 | call | confirmed |
| [set_sel_limit](/functions/win31-core-kernel/set-sel-limit-86e99525) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1471 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1478 | call | confirmed |
| [set_physical_address](/functions/win31-core-kernel/set-physical-address-4f0e9f7a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1480 | call | confirmed |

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
