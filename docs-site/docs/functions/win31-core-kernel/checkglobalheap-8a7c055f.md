---
title: "CheckGlobalHeap (KERNEL)"
description: "CheckGlobalHeap is an assembly entry point in WIN31/CORE/KERNEL/3GACHECK.ASM (line 78) that validates its input. Signature, definition, callers and call sites…"
keywords:
  - "CheckGlobalHeap"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/checkglobalheap-8a7c055f"
sidebar_label: "CheckGlobalHeap"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CheckGlobalHeap is an assembly entry point in WIN31/CORE/KERNEL/3GACHECK.ASM (line 78) that validates its input. Signature, definition, callers and call sites\\u2026\",\"headline\":\"CheckGlobalHeap (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CheckGlobalHeap, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/checkglobalheap-8a7c055f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/checkglobalheap-8a7c055f\",\"name\":\"CheckGlobalHeap\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CheckGlobalHeap\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CheckGlobalHeap

CheckGlobalHeap is an assembly entry point in WIN31/CORE/KERNEL/3GACHECK.ASM (line 78) that validates its input.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GACHECK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GACHECK.ASM#L78) |
| Lines | 78-193 |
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
	push	eax
	push	edx
	push	ebx
	push	ecx
	push	edi
	push	esi
	push	ds
	push	es
	push	fs
	push	gs

	xor	eax,eax
	xor	edx,edx
	xor	edi,edi
	SetKernelDS es
	cmp	pGlobalHeap,di
	jnz	short there_is_a_GlobalHeap
	jmp	all_done
there_is_a_GlobalHeap:
;;;	cmp	fBooting, 1
;;;	jz	no_check
	mov	ds,pGlobalHeap
;;;	UnSetKernelDS
	cmp	[di].hi_check,di
	jnz	short checking_enabled
no_check:
;;;	jmp	all_done
checking_enabled:
	mov	cx,[di].hi_count
	mov	esi,[di].phi_first
;;;	mov	es, dx
forward_ho:

	push	cx
	mov	eax, ds:[esi].pga_address
	mov	ecx, ds:[esi].pga_size
	cmp	ds:[esi].pga_owner, GA_NOT_THERE
	je	short no_limit_check
	cmp	ds:[esi].pga_owner, GA_BURGERMASTER
	je	short no_limit_check
	cmp	ds:[esi].pga_owner, di
	je	short no_limit_check
	cmp	ds:[esi].pga_handle, di
	je	short no_limit_check
	cmp	fBooting, 1
	je	short no_limit_check
	mov	bx, ds:[esi].pga_handle
	dec	ecx
	Handle_To_Sel	bl
	lsl	ebx, ebx
	jnz	short bad_limit
	cmp	ecx, ebx
	je	short ok_limit
bad_limit:
int 3
ok_limit:
no_limit_check:
	add	eax, ds:[esi].pga_size
	mov	ebx, ds:[esi].pga_next
	mov	edx, ds:[ebx].pga_address
	cmp	eax, edx
	pop	cx
	xchg	esi, ebx
	jne	short forward_size_mismatch
	cmp	ebx, ds:[esi].pga_prev
	jz	short size_and_next_match
forward_size_mismatch:
	cmp	ds:[esi].pga_owner, GA_NOT_THERE
	je	short size_and_next_match
	cmp	cx,1
	jnz	short forward_links_invalid
size_and_next_match:
	loop	xxxx
	cmp	ebx,[di].phi_last
	jz	short forward_links_okay
forward_links_invalid:
int 3
	mov	edx,ebx
	mov	ax,1
	jmps	all_done
xxxx:
	jmp	forward_ho

	UnSetKernelDS es

forward_links_okay:

	xor	ax, ax
	call	check_lru_list
	call	check_free_list
;	push	cs
;	call	near ptr ValidateFreeSpaces
clear_dx_all_done:
	xor	dx,dx
all_done:
	pop	gs
	pop	fs
	pop	es
	pop	ds
	pop	esi
	pop	edi
	pop	ecx
	pop	ebx
	or	ax,ax
	jnz	short cgh_error
	pop	edx
	pop	eax
	ret
cgh_error:
	int	3
	add	sp,8
	stc
	ret
cEnd nogen
```
## Description

- **Inferred:** 116 lines of masm-win assembly. The body contains 2 call/jump instructions and references 16 registers.
- Calls: check_lru_list, check_free_list.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 18 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 18 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, CS, CX, DI, DS, DX, EAX, EBX, ECX, EDI, EDX, ES, ESI, SP |
| Push / pop | 11 / 11 |
| Stack adjustment | 8 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 60 | import | confirmed (ambiguous name) |
| [UnlinkWin386Block](/functions/win31-core-kernel/unlinkwin386block-09ff85c9) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 1279 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 334 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 678 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 60

if KDEBUG
externNP CheckGlobalHeap
endif
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 1279

if KDEBUG
	call	CheckGlobalHeap
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 334
externNP alloc_data_sel16
if KDEBUG
externNP CheckGlobalHeap
endif
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 678

if KDEBUG
	cCall	CheckGlobalHeap
endif
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [check_lru_list](/functions/win31-core-kernel/check-lru-list-83571eef) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 168 | call | confirmed |
| [check_free_list](/functions/win31-core-kernel/check-free-list-55c4c7a4) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 169 | call | confirmed |

## Related functions

No other function shares this file.

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
