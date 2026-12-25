---
title: "cmp_sel_address (KERNEL)"
description: "cmp_sel_address is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1581) that performs a specific step of the subsystem it belongs to."
keywords:
  - "cmp_sel_address"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/cmp-sel-address-6f243867"
sidebar_label: "cmp_sel_address"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"cmp_sel_address is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1581) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"cmp_sel_address (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"cmp_sel_address, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/cmp-sel-address-6f243867\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/cmp-sel-address-6f243867\",\"name\":\"cmp_sel_address\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"cmp_sel_address\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# cmp_sel_address

cmp_sel_address is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1581) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L1581) |
| Lines | 1581-1593 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	cmp_sel_address,<PUBLIC,NEAR>,<ax,bx,cx,dx>
```
## Full definition

```nasm
cProc	cmp_sel_address,<PUBLIC,NEAR>,<ax,bx,cx,dx>
	parmW	sel1
	parmW	sel2
cBegin
	cCall	get_physical_address,<sel1>
	mov	cx, dx
	mov	bx, ax
	cCall	get_physical_address,<sel2>
	cmp	cx, dx
	jne	csa_done
	cmp	bx, ax
csa_done:
cEnd
```
## Description

- **Inferred:** 13 lines of masm-win assembly. The body contains 2 call/jump instructions and references 4 registers.
- Calls: get_physical_address.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `sel1` | `WORD` | **Inferred:** declared with `parmW	sel1`, a stack argument. |
| `sel2` | `WORD` | **Inferred:** declared with `parmW	sel2`, a stack argument. |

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
| Registers referenced | AX, BX, CX, DX |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 38 | import | confirmed (ambiguous name) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 604 | call | confirmed (ambiguous name) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 606 | call | confirmed (ambiguous name) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 725 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 51 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 82 | import | confirmed (ambiguous name) |
| [IGlobalWire](/functions/win31-core-kernel/iglobalwire-2486a780) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 952 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 105 | import | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 38
externNP free_sel
externNP get_blotto
externNP cmp_sel_address
externNP alloc_data_sel_above
externNP PreallocSel
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 604
	mov	es,es:[di].ga_freenext
	mov	bx,es
	cCall	cmp_sel_address,<bx,ax>	; It defeats our purpose to move the
	jb	short check_this_out	;  block to a free space we want.
	cCall	cmp_sel_address,<bx,si>
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 606
	cCall	cmp_sel_address,<bx,ax>	; It defeats our purpose to move the
	jb	short check_this_out	;  block to a free space we want.
	cCall	cmp_sel_address,<bx,si>
	jb	short is_there_hope
check_this_out:
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 725
check_again:
	mov	dx,es:[di].ga_next
	cCall	cmp_sel_address,<dx,si>	; SI points to where bogus block
	ja	short no_bogus_block	;   would be.
	je	short is_it_bogus
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 51
externNP set_sel_limit
externNP get_rover_2
externNP cmp_sel_address
externNP get_temp_sel
externNP alloc_data_sel_above
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 82
externNP get_arena_pointer
externNP pdref
externNP cmp_sel_address
externNP get_physical_address
externNP set_physical_address
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 952
	push	ax			; New Block
	mov	bx,ax
	cCall	cmp_sel_address,<bx,si>	; Flags set as if cmp bx,si
	ja	oh_no_mr_bill		; Let's not move it up in memory!!
	pop	es
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 105
externNP final_call_for_DOS

externNP cmp_sel_address
externNP free_sel
externNP SegToSelector
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1585 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1588 | call | confirmed |

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-ee29a05a) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-fa837440) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [inner_alloc_selector](/functions/win31-core-kernel/inner-alloc-selector-fefd707e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-6e0989f5) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [get_sel](/functions/win31-core-kernel/get-sel-ae779c5c) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IFreeSelector](/functions/win31-core-kernel/ifreeselector-e5875439) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [free_sel](/functions/win31-core-kernel/free-sel-1b7b5a92) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [FreeSelArray](/functions/win31-core-kernel/freeselarray-21c9733c) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [GrowSelArray](/functions/win31-core-kernel/growselarray-b31b6990) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [far_alloc_data_sel](/functions/win31-core-kernel/far-alloc-data-sel-3ba9010e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) — WIN31/CORE/KERNEL/2PROTECT.ASM

There are 57 more functions in [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
