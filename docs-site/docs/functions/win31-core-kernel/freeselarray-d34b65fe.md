---
title: "FreeSelArray (KERNEL) (3PROTECT.ASM)"
description: "FreeSelArray is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1049) that destroys or releases an object."
keywords:
  - "FreeSelArray"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/freeselarray-d34b65fe"
sidebar_label: "FreeSelArray"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FreeSelArray is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1049) that destroys or releases an object.\",\"headline\":\"FreeSelArray (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FreeSelArray, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/freeselarray-d34b65fe\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/freeselarray-d34b65fe\",\"name\":\"FreeSelArray\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FreeSelArray\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FreeSelArray

FreeSelArray is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1049) that destroys or releases an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L1049) |
| Lines | 1049-1084 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	FreeSelArray,<PUBLIC,NEAR>,<ax,bx>
```
## Full definition

```nasm
cProc	FreeSelArray,<PUBLIC,NEAR>,<ax,bx>

	parmW	selector
cBegin
	push	ecx

	mov	cx, 1			; In case lar, lsl fail, one sel to free
	mov	bx, selector
	Handle_To_Sel		bl
	lar	ax, bx
	jnz	short just_free_it	; I'm completely confused...

	test	ah, DSC_CODEDATA	; Code or data?
	jz	short just_free_it	;  No, assume only one selector

	test	ah, DSC_PRESENT		; Present?
	jnz	short use_limit		;  yes, calculate # sels from limit

	push	dx			; DPMI call 6 returns CX:DX
	DPMICALL 0006h			; Get physical address
	shr	cx, 8			; number of selectors
	pop	dx
	jmps	just_free_it

use_limit:
	lsl	ecx, ebx
	jnz	short just_free_it	; Not present
	Limit_To_Selectors	ecx

just_free_it:
	cCall	free_sel,<bx>		; (preserves cx)
	lea	bx, [bx+DSC_LEN]
	loop	just_free_it		; Any left to free

	pop	ecx
cEnd
```
## Description

- **Inferred:** 36 lines of masm-win assembly. The body contains 1 call/jump instructions and references 8 registers.
- Calls: free_sel.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 6 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 6 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AX, BL, BX, CX, DX, EBX, ECX |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 51 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 692 | call | confirmed (ambiguous name) |
| [gfree](/functions/win31-core-kernel/gfree-831df788) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 967 | call | confirmed (ambiguous name) |
| [free_object](/functions/win31-core-kernel/free-object-41200a70) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 1017 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 64 | import | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-5d93d661) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 264 | call | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 689 | call | confirmed (ambiguous name) |
| [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 874 | call | confirmed (ambiguous name) |
| [gfree](/functions/win31-core-kernel/gfree-2846433f) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 963 | call | confirmed (ambiguous name) |
| [free_object](/functions/win31-core-kernel/free-object-bcc1b142) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 1043 | call | confirmed (ambiguous name) |
| [gfreeall](/functions/win31-core-kernel/gfreeall-6663ebd2) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 1163 | call | confirmed (ambiguous name) |
| [IFreeSelector](/functions/win31-core-kernel/ifreeselector-3274c704) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 969 | call | confirmed |
| [mark_sel_PRESENT](/functions/win31-core-kernel/mark-sel-present-620e25d2) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1890 | call | confirmed |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-e61822ac) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 3278 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 51
externNP mark_sel_NP
externNP free_sel
externNP FreeSelArray
externNP GrowSelArray
externNP get_arena_pointer
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 692
	or	ax,ax			; figure out if we suceeded
	jz	ra_ra
	cCall	FreeSelArray,<cx>	; free the original selector
	jmps	ra_really_done
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 967

	cCall	AssociateSelector,<si,di>
	cCall	FreeSelArray,<si>
	xor	ax,ax			;!!! just for now force success
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 1017
	call	gmarkfree	; free the object
	cCall	AssociateSelector,<si,di>
	cCall	FreeSelArray,<si>
	xor	ax,ax			;!!! just for now force success
free_object_exit:
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 64
externNP mark_sel_NP
externNP free_sel
externNP FreeSelArray
externNP GrowSelArray
externNP get_arena_pointer32
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 264

gaerr1:					; Failed to page lock, free up everthing
	cCall	FreeSelArray,<bx>
gaerr2:					; Failed to get selectors
	xor	edx,edx
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 689
	jz	short free_new
	HtoS	cl
	cCall	FreeSelArray,<cx>	; Free old selector array
	jmps	no_new_handle
					; Update old selector array
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 874
	call	gzero			; zero fill extension
ranz:
	call	FreeSelArray
	pop	edx			; clear the stack
	pop	edx			; New length of block
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 963
        xor     eax,eax
        cCall   AssociateSelector32, <si,eax> ;Remove in the sel table
	cCall	FreeSelArray,<si>
	xor	ax,ax			;Force success
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 1043
	Handle_To_Sel	dl
	cCall	AssociateSelector32,<dx,edi>	; Trash sel table entry
	cCall	FreeSelArray,<dx>
	pop	dx
	xor	ax,ax			;!!! just for now force success
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 1163
	test	ebx,DSC_DISCARDABLE SHL 16	; discardable?
	jz	short free_all_handles_loop	; no, nothing to free
	cCall	FreeSelArray,<ax>
	mov	dword ptr [edi-4], 0		; Remove owner from table
	jmps	free_all_handles_loop
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 969
	xor	ax, ax
	mov	es, ax
	cCall	FreeSelArray,<selector>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1890
@@:
	cCall	AssociateSelector32,<selector,0,0>
	cCall	FreeSelArray,<selector>		; Zap old handle
	jmps	return_new_handle
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 3278
@@:
    cCall   AssociateSelector32, <bx, eax>
    cCall   FreeSelArray, <hold>

    mov     ax, bx
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1079 | call | confirmed |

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
- [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-d1516c06) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [aka](/functions/win31-core-kernel/aka-f39e099a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) — WIN31/CORE/KERNEL/3PROTECT.ASM

There are 54 more functions in [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
