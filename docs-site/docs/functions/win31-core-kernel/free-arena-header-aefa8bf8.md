---
title: "free_arena_header (KERNEL)"
description: "free_arena_header is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2722) that destroys or releases an object."
keywords:
  - "free_arena_header"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/free-arena-header-aefa8bf8"
sidebar_label: "free_arena_header"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"free_arena_header is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2722) that destroys or releases an object.\",\"headline\":\"free_arena_header (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"free_arena_header, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/free-arena-header-aefa8bf8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/free-arena-header-aefa8bf8\",\"name\":\"free_arena_header\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"free_arena_header\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# free_arena_header

free_arena_header is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 2722) that destroys or releases an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L2722) |
| Lines | 2722-2737 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	free_arena_header,<PUBLIC,NEAR>,<es>
```
## Full definition

```nasm
cProc	free_arena_header,<PUBLIC,NEAR>,<es>
	parmD	arena
cBegin
	push	eax
	push	ebx
	SetKernelDS es
	CheckDS

	mov	ebx, arena
	mov	eax, FreeArenaList
	mov	ds:[ebx.pga_next], eax
	mov	FreeArenaList, ebx
	inc	FreeArenaCount
	pop	ebx
	pop	eax
cEnd
```
## Description

- **Inferred:** 16 lines of masm-win assembly. The body contains 0 call/jump instructions and references 4 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `arena` | `DWORD` | **Inferred:** declared with `parmD	arena`, a stack argument. |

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
| Registers referenced | DS, EAX, EBX, ES |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 38 | import | confirmed |
| [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 1044 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 55 | import | confirmed |
| [UnlinkWin386Block](/functions/win31-core-kernel/unlinkwin386block-09ff85c9) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 1270 | call | confirmed |
| [UnlinkWin386Block](/functions/win31-core-kernel/unlinkwin386block-09ff85c9) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 1271 | call | confirmed |
| [UnlinkWin386Block](/functions/win31-core-kernel/unlinkwin386block-09ff85c9) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 1272 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 79 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 70 | import | confirmed |
| [alloc_arena_header](/functions/win31-core-kernel/alloc-arena-header-60d8a037) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 2690 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 38
externNP set_physical_address
externNP alloc_arena_header
externNP free_arena_header
externNP get_blotto
externNP PreallocArena
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 1044
	mov	edx,ds:[esi].pga_next	; Get address of block after
	mov	esi,ds:[esi].pga_prev	; Get address of block before
	cCall	free_arena_header,<ds:[edx].pga_prev>	; Free arena being removed
	mov	ds:[edx].pga_prev,esi	; Fix up block after
	mov	ds:[esi].pga_next, edx	; and the one before
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 55
externNP AssociateSelector32
externNP alloc_arena_header
externNP free_arena_header
externNP mark_sel_NP
externNP PreAllocArena
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 1270
	mov	[edx].pga_prev, eax

	cCall	free_arena_header,<ebx>		; Free the arena headers
	cCall	free_arena_header,<esi>
	cCall	free_arena_header,<ecx>
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 1271

	cCall	free_arena_header,<ebx>		; Free the arena headers
	cCall	free_arena_header,<esi>
	cCall	free_arena_header,<ecx>
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 1272
	cCall	free_arena_header,<ebx>		; Free the arena headers
	cCall	free_arena_header,<esi>
	cCall	free_arena_header,<ecx>

	mov	esi, eax			; For gfreeall
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 79
externNP pdref
externNP alloc_arena_header
externNP free_arena_header
externNP PreAllocArena
externNP MyGetAppCompatFlags
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 70
externNP get_blotto
externNP AssociateSelector32
externNP free_arena_header
externNP PageLockLinear
externNP UnlinkWin386Block
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 2690
	shr	cx, 5			; # arenas to add
aah_loop:
	cCall	free_arena_header,<ebx>	; Free up all our new arenas
	add	ebx, size GlobalArena32
	loop	aah_loop
```

## Calls

No call to another indexed function was detected in the body.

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
