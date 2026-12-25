---
title: "PreallocArena (KERNEL)"
description: "PreallocArena is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2587) that performs a specific step of the subsystem it belongs to."
keywords:
  - "PreallocArena"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/preallocarena-86fd9e8d"
sidebar_label: "PreallocArena"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"PreallocArena is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2587) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"PreallocArena (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"PreallocArena, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/preallocarena-86fd9e8d\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/preallocarena-86fd9e8d\",\"name\":\"PreallocArena\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"PreallocArena\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# PreallocArena

PreallocArena is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2587) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L2587) |
| Lines | 2587-2600 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	PreallocArena,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	PreallocArena,<PUBLIC,NEAR>
cBegin nogen
	push	ds
	push	eax
	cCall	alloc_arena_header,<eax>
	call	SetKernelDSProc
	ReSetKernelDS
	mov	temp_arena, eax
	or	eax, eax			; Set flags for caller
	pop	eax
	pop	ds
	UnSetKernelDS
	ret
cEnd nogen
```
## Description

- **Inferred:** 14 lines of masm-win assembly. The body contains 2 call/jump instructions and references 2 registers.
- Calls: alloc_arena_header, SetKernelDSProc.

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
| Registers referenced | DS, EAX |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 40 | import | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 201 | call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 327 | call | confirmed |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 724 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 57 | import | confirmed |
| [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 298 | call | confirmed |
| [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 596 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 80 | import | confirmed |
| [gwire](/functions/win31-core-kernel/gwire-da64450f) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1042 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 74 | import | confirmed |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 610 | call | confirmed |
| [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 756 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 40
externNP free_arena_header
externNP get_blotto
externNP PreallocArena

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 201
	push	edx			; the growth of moveable blocks.
	push	ebx			; AND to keep pagelocked code together
	call	PreallocArena
	jz	short no_sliding
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 327
	sub	ecx,edx			; (found size - requested size)
	jecxz	no_arena_needed
	call	PreallocArena
	jnz	short no_arena_needed
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 724
	mov	esi,[di].phi_first	;  moveable block
look_loop:
	call	PreAllocArena		; Needed for gmovebusy or gsplice
	jz	couldnt_clear_it
	mov	esi,ds:[esi].pga_freenext
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 57
externNP free_arena_header
externNP mark_sel_NP
externNP PreAllocArena

if KDEBUG
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 298
	test	byte ptr WinFlags[1], WF1_PAGING	; Paging?
	jnz	short best_it				;  yes, don't slide
	call	PreAllocArena
	jz	short gchmaxfree
	push	edx
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 596

gbfrestart:
	call	PreAllocArena		; Abort if no free arenas
	jz	short gbfabort
	mov	eax,ds:[edx].pga_size	; Compute max size to look for
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 80
externNP alloc_arena_header
externNP free_arena_header
externNP PreAllocArena
externNP MyGetAppCompatFlags
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1042
	cmp	ebx, ds:[esi].pga_address
	jbe	short ok_to_move	; Let's not move it up in memory!!
	cCall	PreAllocArena
	jz	short lock_in_place
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 74
externNP UnlinkWin386Block
externNP gwin386discard
externNP PreAllocArena

if KDEBUG
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 610
	jz	short racantmove	; Cant find one, grow in place now?
	mov	esi, eax		; ESI = destination arena
	call	PreAllocArena		; Required for gmovebusy
	jz	short ramove2a
	mov	cx, pgLockSel		; Do we have to page lock it?
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 756
cBegin nogen

	call	PreAllocArena		; Make sure we can do it
	jz	short rashrunk
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [alloc_arena_header](/functions/win31-core-kernel/alloc-arena-header-60d8a037) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2591 | call | confirmed |
| [SetKernelDSProc](/functions/win31-core-kernel/setkerneldsproc-be2ff1fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2592 | call | confirmed |

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-a8d9f8a0) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-9c25f130) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-2cf2eb8a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [far_alloc_data_sel16](/functions/win31-core-kernel/far-alloc-data-sel16-bbae5508) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_data_sel16](/functions/win31-core-kernel/alloc-data-sel16-496116a9) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-95f0f998) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-d0cd36d9) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [IFreeSelector](/functions/win31-core-kernel/ifreeselector-3274c704) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-d1516c06) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [aka](/functions/win31-core-kernel/aka-f39e099a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) — WIN31/CORE/KERNEL/3PROTECT.ASM

There are 54 more functions in [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
