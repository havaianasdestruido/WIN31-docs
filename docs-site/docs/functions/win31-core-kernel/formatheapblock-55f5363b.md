---
title: "FormatHeapBlock (KERNEL)"
description: "FormatHeapBlock is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 460) that performs a specific step of the subsystem it belongs to."
keywords:
  - "FormatHeapBlock"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/formatheapblock-55f5363b"
sidebar_label: "FormatHeapBlock"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FormatHeapBlock is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 460) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"FormatHeapBlock (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FormatHeapBlock, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/formatheapblock-55f5363b\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/formatheapblock-55f5363b\",\"name\":\"FormatHeapBlock\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FormatHeapBlock\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FormatHeapBlock

FormatHeapBlock is an assembly entry point in WIN31/CORE/KERNEL/2GMEMINI.ASM (line 460) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEMINI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEMINI.ASM#L460) |
| Lines | 460-580 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | internal |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
FormatHeapBlock proc	near
```
## Full definition

```nasm
FormatHeapBlock proc	near

; Setup selector to first arena (the new initial sentinel)

	push	bx				;save # paragraphs
	push	si

	mov	bx,dx				;get physical address of start
	cCall	get_physical_address,<bx>

	push	ax				;save unaligned start address
	push	dx

	add	ax,GA_ALIGN_BYTES
	adc	dx,0
	and	ax,GA_MASK_BYTES

	cCall	set_physical_address,<bx>
	mov	si,bx				;si -> initial sentinel

	mov	bx,10h				;set initial selector to
	xor	cx,cx				;  be just 1 arena long
	cCall	set_sel_limit,<si>

; Setup selector to second arena (the free block)

	add	ax,10h+GA_ALIGN_BYTES
	adc	dx,0
	and	ax,GA_MASK_BYTES
	cCall	alloc_data_sel,<dx,ax,1>
	mov	di,ax				;di -> free block arena

; Setup selector to the third arena ('NOT THERE' at end of heap block)

	pop	dx				;recover unaligned start addr
	pop	ax

	pop	cx				;recover len in paragraphs
	pop	bx

	sub	bx,1
	sbb	cx, 0
rept 4
	shl	bx,1
	rcl	cx,1				;cx:bx = len in bytes
endm
	add	ax,bx
	adc	dx,cx
	and	ax,GA_MASK_BYTES		;dx:ax -> not there arena addr

	push	ax				;save not there arena address
	push	dx

	cCall	alloc_data_sel,<dx,ax,1>

; Now fill in the arenas

	mov	es,ax
	assumes es,nothing

	xor	bx,bx				;es:bx -> not there arena

	mov	es:[bx].ga_sig,GA_SIGNATURE
	mov	es:[bx].ga_owner,GA_NOT_THERE
	mov	es:[bx].ga_flags,bl
	mov	es:[bx].ga_size,bx
	mov	es:[bx].ga_prev,di
	mov	es:[bx].ga_handle,bx
	mov	es:[bx].ga_lrunext,bx
	mov	es:[bx].ga_lruprev,bx

	mov	es,di				;es:bx -> free block

	mov	es:[bx].ga_sig,GA_SIGNATURE
	mov	es:[bx].ga_owner,bx
	mov	es:[bx].ga_flags,bl
	mov	es:[bx].ga_prev,si
	mov	es:[bx].ga_next,ax
	mov	es:[bx].ga_handle,bx
	mov	es:[bx].ga_lrunext,bx
	mov	es:[bx].ga_lruprev,bx

	pop	cx				;cx:bx = address of end arena
	pop	bx
	push	ax				;save not there selector

	cCall	get_physical_address,<di>	;dx:ax = address of free arena
	sub	bx,ax
	sbb	cx,dx				;cx:bx = length in bytes
rept	4
	shr	cx,1
	rcr	bx,1
endm
	sub	bx,1
	sbb	cx,0				;cx:bx = length in paragraphs

	or	cx, cx				; Less than 1024k?
	jz	@F				;   yes, set correct size
	xor	bx, bx				;   no, set bogus size
@@:
	mov	cx,bx
	xor	bx,bx
	mov	es:[bx].ga_size,cx		;save free block size (<1024k)

	pop	ax				;recover end arena selector

	mov	es,si				;es:bx -> initial sentinel

	mov	es:[bx].ga_sig,GA_SIGNATURE
	mov	es:[bx].ga_size,GA_ALIGN
	mov	es:[bx].ga_owner,-1
	mov	es:[bx].ga_flags,bl
	mov	es:[bx].ga_prev,si		;first.prev = self
	mov	es:[bx].ga_next,di
	mov	es:[bx].ga_handle,bx
	mov	es:[bx].ga_lrunext,bx
	mov	es:[bx].ga_lruprev,bx

	ret

FormatHeapBlock endp
```
## Description

- **Inferred:** 121 lines of masm-win assembly. The body contains 6 call/jump instructions and references 8 registers.
- Calls: get_physical_address, set_physical_address, set_sel_limit, alloc_data_sel.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the PROC convention used by this file.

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
| Convention | MASM PROC: near |
| Attributes | near |
| Registers referenced | AX, BL, BX, CX, DI, DX, ES, SI |
| Push / pop | 7 / 7 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 356 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 356
	mov	dx,ax

	call	FormatHeapBlock 	;build the arenas in the XMS block
	assume	es:NOTHING
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 468 | call | confirmed |
| [set_physical_address](/functions/win31-core-kernel/set-physical-address-4f0e9f7a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 477 | call | confirmed |
| [set_sel_limit](/functions/win31-core-kernel/set-sel-limit-86e99525) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 482 | call | confirmed |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 489 | call | confirmed |
| [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 513 | call | confirmed |
| [get_physical_address](/functions/win31-core-kernel/get-physical-address-8f416290) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 546 | call | confirmed |

## Related functions

- [GlobalPigAll](/functions/win31-core-kernel/globalpigall-9e286ddc) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [Find_DPMI_block](/functions/win31-core-kernel/find-dpmi-block-e4fb5a7a) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [gi_set_size](/functions/win31-core-kernel/gi-set-size-86381685) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [ginit](/functions/win31-core-kernel/ginit-9726e472) — WIN31/CORE/KERNEL/2GMEMINI.ASM
- [init_alias_list](/functions/win31-core-kernel/init-alias-list-bf653d8d) — WIN31/CORE/KERNEL/2GMEMINI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
