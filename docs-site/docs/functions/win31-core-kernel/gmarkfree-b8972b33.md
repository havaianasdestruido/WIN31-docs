---
title: "gmarkfree (KERNEL) (3GALLOC.ASM)"
description: "gmarkfree is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 1157) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gmarkfree"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gmarkfree-b8972b33"
sidebar_label: "gmarkfree"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gmarkfree is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 1157) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gmarkfree (KERNEL) (3GALLOC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gmarkfree, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmarkfree-b8972b33\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gmarkfree-b8972b33\",\"name\":\"gmarkfree\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gmarkfree\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gmarkfree

gmarkfree is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 1157) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GALLOC.ASM#L1157) |
| Lines | 1157-1197 |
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
	or	esi,esi
	jz	short gmf_exit

; Mark this block as free by clearing the owner field.

	mov	ds:[esi].pga_sig,GA_SIGNATURE
	mov	ds:[esi].pga_owner,di	; Mark as free
	mov	ds:[esi].pga_flags,0	; For good measure.

; Remember the handle value in DX, before setting to zero.

	xor	dx,dx
	xchg	ds:[esi].pga_handle,dx

; Try to coalesce with next block, if it is free

	push	ds:[esi].pga_prev	; save previous block
	mov	esi,ds:[esi].pga_next	; ESI = next block
	cmp	ds:[esi].pga_owner,di	; Is it free?
	jne	short free2		; No, continue
	call	gjoin			; Yes, coalesce with block we are freeing
free2:
	pop	esi			; ESI = previous block
	cmp	ds:[esi].pga_owner,di	; Is it free?
	jne	short free3		; No, continue
	mov	esi,ds:[esi].pga_next	; Yes, coalesce with block we are freeing;
	call	gjoin
free3:
	cmp	ds:[esi].pga_owner,di	; Point to free block?
	je	short free4		; Yes, done
	mov	esi,ds:[esi].pga_next	; No, leave ES pointing at free block
free4:
	call	gwin386discard
gmf_exit:
	or	dx,dx
	ret
cEnd nogen
```
## Description

- **Inferred:** 41 lines of masm-win assembly. The body contains 4 call/jump instructions and references 5 registers.
- Calls: gadd_free, gjoin, gwin386discard.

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
| Registers referenced | DI, DS, DX, ES, ESI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 380 | call | confirmed |
| [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 545 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 715 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 808 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 835 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 380
	mov	esi, edx		; Free any extra space
	mov	edx, eax		; Previous free block
	call	gmarkfree
	pop	esi
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 545
	mov	esi, ebx
	xor	edx, edx
	call	gmarkfree		; To be picked up next time around
	popad
	clc
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 715
	jnz	short not_bogus
	xor	edx,edx
	call	gmarkfree
	jmp	restart
not_bogus:
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 808
	mov	esi, edx
	pop	edx			; previous free block
	call	gmarkfree		; Free any extra space
restart:
	pop	edx			; WAS pop es
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 835
	jnz	short no_bogus_block
	xor	edx,edx
	call	gmarkfree
no_bogus_block:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gadd_free](/functions/win31-core-kernel/gadd-free-408464a0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1160 | call | confirmed |
| [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1181 | call | confirmed |
| [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1187 | call | confirmed |
| [gwin386discard](/functions/win31-core-kernel/gwin386discard-0a094cee) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1193 | call | confirmed |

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
