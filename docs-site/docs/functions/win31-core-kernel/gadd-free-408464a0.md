---
title: "gadd_free (KERNEL) (3GALLOC.ASM)"
description: "gadd_free is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 1230) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gadd_free"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gadd-free-408464a0"
sidebar_label: "gadd_free"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gadd_free is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 1230) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gadd_free (KERNEL) (3GALLOC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gadd_free, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gadd-free-408464a0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gadd-free-408464a0\",\"name\":\"gadd_free\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gadd_free\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gadd_free

gadd_free is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 1230) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GALLOC.ASM#L1230) |
| Lines | 1230-1266 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gadd_free,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gadd_free,<PUBLIC,NEAR>
cBegin nogen
	push	eax
	push	edx

	test	dl,1
	jnz	short no_update_wanted

	or	esi,esi			; this happens with gmovebusy
	jz	short no_update_wanted

	inc	[di].gi_free_count
	mov	edx, esi

need_a_home_loop:
	mov	edx, ds:[edx].pga_prev
	cmp	ds:[edx].pga_owner, di		; Found a free block?
	je	short found_a_home
	cmp	ds:[edx].pga_prev, edx		; Sentinel?
	jne	short need_a_home_loop

found_a_home:
	mov	eax, ds:[edx].pga_freenext
	mov	ds:[esi].pga_freenext, eax
	mov	ds:[esi].pga_freeprev, edx
	mov	ds:[edx].pga_freenext, esi
	mov	ds:[eax].pga_freeprev, esi

if KDEBUG
	call	check_free_list
endif
gaf_exit:
no_update_wanted:
	pop	edx
	pop	eax
	ret
cEnd nogen
```
## Description

- **Inferred:** 37 lines of masm-win assembly. The body contains 1 call/jump instructions and references 6 registers.
- Calls: check_free_list.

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
| Registers referenced | DI, DL, DS, EAX, EDX, ESI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-b8972b33) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 1160 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 1160
cBegin nogen

	call	gadd_free
	or	esi,esi
	jz	short gmf_exit
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [check_free_list](/functions/win31-core-kernel/check-free-list-55c4c7a4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1259 | call | confirmed |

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
- [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) — WIN31/CORE/KERNEL/3GALLOC.ASM

There are 5 more functions in [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
