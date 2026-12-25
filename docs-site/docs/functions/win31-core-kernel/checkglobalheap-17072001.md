---
title: "CheckGlobalHeap (KERNEL) (GACHECK.ASM)"
description: "CheckGlobalHeap is an assembly entry point in WIN31/CORE/KERNEL/GACHECK.ASM (line 75) that validates its input. Signature, definition, callers and call sites…"
keywords:
  - "CheckGlobalHeap"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/checkglobalheap-17072001"
sidebar_label: "CheckGlobalHeap"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CheckGlobalHeap is an assembly entry point in WIN31/CORE/KERNEL/GACHECK.ASM (line 75) that validates its input. Signature, definition, callers and call sites\\u2026\",\"headline\":\"CheckGlobalHeap (KERNEL) (GACHECK.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CheckGlobalHeap, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/checkglobalheap-17072001\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/checkglobalheap-17072001\",\"name\":\"CheckGlobalHeap\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CheckGlobalHeap\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CheckGlobalHeap

CheckGlobalHeap is an assembly entry point in WIN31/CORE/KERNEL/GACHECK.ASM (line 75) that validates its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/GACHECK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/GACHECK.ASM#L75) |
| Lines | 75-209 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if KDEBUG |
| Parser | asm |

## Signature

```nasm
cProc	CheckGlobalHeap,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	CheckGlobalHeap,<PUBLIC,NEAR>
cBegin nogen
	push	ax
	push	dx
	push	bx
	push	cx
	push	di
	push	si
	push	ds
	push	es

	xor	ax,ax
	xor	dx,dx
	xor	di,di
	SetKernelDS
	cmp	pGlobalHeap,di
	jnz	there_is_a_GlobalHeap
	jmp	all_done
there_is_a_GlobalHeap:
	cmp	fBooting, 1
	jz	no_check
	mov	ds,pGlobalHeap
	UnSetKernelDS
	cmp	[di].hi_check,di
	jnz	checking_enabled
no_check:
	jmp	all_done
checking_enabled:
	mov	cx,[di].hi_count
	mov	dx,[di].hi_first
	mov	es, dx
forward_ho:
	push	cx
	cCall	get_physical_address, <es>
	add	ax, 10h
	adc	dx, 0
	mov	bx, es:[di].ga_size
	xor	cx, cx
rept 4
	shl	bx, 1
	rcl	cx, 1
endm
	cmp	es:[di].ga_owner, di
	je	no_limit_check
	cmp	es:[di].ga_handle, di
	je	no_limit_check
	push	bx
	push	cx
	push	si
	push	ds
	smov	ds, gdtdsc
	mov	si, es:[di].ga_handle
	sel_check	si
	sub	bx, 1
	sbb	cx, 0
	or	cx, cx				; More than 1 selector?
	jz	@F
	mov	bx, -1
@@:
	cmp	[si], bx
	jne	bad_limit
	mov	ch, [si+6]
	and	cx, 0F0Fh
	cmp	ch, cl
	je	ok_limit
bad_limit:
	Debug_Out "gacheck: Bad limit for #SI"
ok_limit:
	pop	ds
	pop	si
	pop	cx
	pop	bx
no_limit_check:

	cmp	es:[di].ga_owner,GA_NOT_THERE	;286pmode has some of these
	jnz	check_size			;  with 0 size
	pop	cx
	jmp	short size_ok

check_size:
	add	bx, ax
	adc	cx, dx
	cCall	get_physical_address, <es:[di].ga_next>
	cmp	cx, dx
	pop	cx
	mov	dx, es
	xchg	ax, dx
	jne	forward_size_mismatch
	cmp	dx, bx
	jne	forward_size_mismatch

size_ok:
	mov	ax, es
	mov	dx, es:[di].ga_next
	mov	es, dx
	cmp	ax, es:[di].ga_prev
	jz	size_and_next_match
forward_size_mismatch:
	cmp	cx,1
	jnz	forward_links_invalid
size_and_next_match:
	loop	xxxx
	cmp	ax,[di].hi_last
	jz	forward_links_okay
forward_links_invalid:
	Debug_Out "gacheck: Forward links invalid"
	mov	dx,ax
	mov	ax,1
	jmp	all_done
xxxx:
	jmp	forward_ho

forward_links_okay:

	xor	ax, ax
clear_dx_all_done:
	xor	dx,dx
all_done:
	pop	es
	pop	ds
	pop	si
	pop	di
	pop	cx
	pop	bx
	or	ax,ax
	jnz	cgh_error
	pop	dx
	pop	ax
	ret
cgh_error:
	int	3
	add	sp,4
	stc
	ret
cEnd nogen
```
## Description

- **Inferred:** 135 lines of masm-win assembly. The body contains 2 call/jump instructions and references 11 registers.
- Calls: get_physical_address.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 20 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 20 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CH, CL, CX, DI, DS, DX, ES, SI, SP |
| Push / pop | 13 / 14 |
| Stack adjustment | 4 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 108 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 157 | call | confirmed |

## Related functions

No other function shares this file.

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
