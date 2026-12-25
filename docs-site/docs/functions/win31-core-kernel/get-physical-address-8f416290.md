---
title: "get_physical_address (KERNEL)"
description: "get_physical_address is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1131) that retrieves a value. Signature, definition, callers and call…"
keywords:
  - "get_physical_address"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/get-physical-address-8f416290"
sidebar_label: "get_physical_address"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"get_physical_address is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1131) that retrieves a value. Signature, definition, callers and call\\u2026\",\"headline\":\"get_physical_address (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"get_physical_address, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-physical-address-8f416290\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-physical-address-8f416290\",\"name\":\"get_physical_address\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"get_physical_address\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# get_physical_address

get_physical_address is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 1131) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L1131) |
| Lines | 1131-1148 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	get_physical_address,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	get_physical_address,<PUBLIC,NEAR>
	parmW	selector
cBegin
	push	bx
	push	cx
	mov	bx, selector
	CheckLDT bl

	push	ds			; Get Segment Base Address
	mov	ds, gdtdsc
	and	bl, not 7
	mov	ax, ds:[bx].dsc_lbase
	mov	dl, ds:[bx].dsc_mbase
	mov	dh, ds:[bx].dsc_hbase
	pop	ds
	pop	cx
	pop	bx
cEnd
```
## Description

- **Inferred:** 18 lines of masm-win assembly. The body contains 0 call/jump instructions and references 7 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |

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
| Registers referenced | AX, BL, BX, CX, DH, DL, DS |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 32 | import | confirmed (ambiguous name) |
| [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 247 | call | confirmed (ambiguous name) |
| [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-2fca3f95) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 469 | call | confirmed (ambiguous name) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 642 | call | confirmed (ambiguous name) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 655 | call | confirmed (ambiguous name) |
| [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 673 | call | confirmed (ambiguous name) |
| [gcheckfree](/functions/win31-core-kernel/gcheckfree-4ea4b940) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 888 | call | confirmed (ambiguous name) |
| [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 965 | call | confirmed (ambiguous name) |
| [gzero](/functions/win31-core-kernel/gzero-34f1286a) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1124 | call | confirmed (ambiguous name) |
| [CCCC](/functions/win31-core-kernel/cccc-0a13cd10) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1478 | call | confirmed (ambiguous name) |
| [check_this_space](/functions/win31-core-kernel/check-this-space-d7db3395) | [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8) | 1634 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 47 | import | confirmed (ambiguous name) |
| [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 585 | call | confirmed (ambiguous name) |
| [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 588 | call | confirmed (ambiguous name) |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 666 | call | confirmed (ambiguous name) |
| [gmove](/functions/win31-core-kernel/gmove-bf337728) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 683 | call | confirmed (ambiguous name) |
| [gdiscard](/functions/win31-core-kernel/gdiscard-dd6c8430) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 1183 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 83 | import | confirmed (ambiguous name) |
| [GlobalDOSAlloc](/functions/win31-core-kernel/globaldosalloc-1a9fc72e) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1507 | call | confirmed (ambiguous name) |
| [GlobalAllocHuge](/functions/win31-core-kernel/globalallochuge-1836e8aa) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1576 | call | confirmed (ambiguous name) |
| [GlobalReAllocHuge](/functions/win31-core-kernel/globalreallochuge-3cc8d1ea) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1644 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 42 | import | confirmed (ambiguous name) |
| [galloc](/functions/win31-core-kernel/galloc-17d84b8f) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 191 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 44 | import | confirmed (ambiguous name) |
| [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 271 | call | confirmed (ambiguous name) |
| [GlobalInit](/functions/win31-core-kernel/globalinit-d8513891) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 399 | call | confirmed (ambiguous name) |
| [gi_set_size](/functions/win31-core-kernel/gi-set-size-86381685) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 425 | call | confirmed (ambiguous name) |
| [gi_set_size](/functions/win31-core-kernel/gi-set-size-86381685) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 428 | call | confirmed (ambiguous name) |
| [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 468 | call | confirmed (ambiguous name) |
| [FormatHeapBlock](/functions/win31-core-kernel/formatheapblock-55f5363b) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 546 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 653 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 686 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 763 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 783 | call | confirmed (ambiguous name) |
| [ginit](/functions/win31-core-kernel/ginit-9726e472) | [WIN31/CORE/KERNEL/2GMEMINI.ASM](/files/win31-core-kernel/2gmemini-asm-69376ac4) | 815 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 44 | import | confirmed (ambiguous name) |
| [gavail](/functions/win31-core-kernel/gavail-6d559557) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 221 | call | confirmed (ambiguous name) |
| [greserve](/functions/win31-core-kernel/greserve-f88cbfb6) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 348 | call | confirmed (ambiguous name) |
| [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-29116ce5) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 491 | call | confirmed (ambiguous name) |
| [SetReserve](/functions/win31-core-kernel/setreserve-6f90d37b) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 901 | call | confirmed (ambiguous name) |
| [GetSelectorBase](/functions/win31-core-kernel/getselectorbase-b6520914) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1128 | call | confirmed |
| [alloc_data_sel_below](/functions/win31-core-kernel/alloc-data-sel-below-ca0536f9) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1521 | call | confirmed |
| [alloc_data_sel_above](/functions/win31-core-kernel/alloc-data-sel-above-63e1f190) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1555 | call | confirmed |
| [cmp_sel_address](/functions/win31-core-kernel/cmp-sel-address-6f243867) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1585 | call | confirmed |
| [cmp_sel_address](/functions/win31-core-kernel/cmp-sel-address-6f243867) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1588 | call | confirmed |
| [IGlobalPageLock](/functions/win31-core-kernel/iglobalpagelock-99fdc668) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2660 | call | confirmed |
| [IGlobalPageUnlock](/functions/win31-core-kernel/iglobalpageunlock-0bfdf601) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2699 | call | confirmed |
| [SelToSeg](/functions/win31-core-kernel/seltoseg-3c97a9ee) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 3109 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 35 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 76 | import | confirmed (ambiguous name) |
| [GlobalDOSAlloc](/functions/win31-core-kernel/globaldosalloc-c03e2c1e) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1754 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 53 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 27 | import | confirmed (ambiguous name) |
| [get_selector_address32](/functions/win31-core-kernel/get-selector-address32-2da65cc6) | [WIN31/CORE/KERNEL/3GMEMINI.ASM](/files/win31-core-kernel/3gmemini-asm-edc1f8fe) | 50 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 40 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/GACHECK.ASM](/files/win31-core-kernel/gacheck-asm-c0f5c00a) | 23 | import | confirmed (ambiguous name) |
| [CheckGlobalHeap](/functions/win31-core-kernel/checkglobalheap-17072001) | [WIN31/CORE/KERNEL/GACHECK.ASM](/files/win31-core-kernel/gacheck-asm-c0f5c00a) | 108 | call | confirmed (ambiguous name) |
| [CheckGlobalHeap](/functions/win31-core-kernel/checkglobalheap-17072001) | [WIN31/CORE/KERNEL/GACHECK.ASM](/files/win31-core-kernel/gacheck-asm-c0f5c00a) | 157 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 253 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 548 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 620 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 960 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 988 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1153 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1156 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 55 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 54 | import | confirmed (ambiguous name) |
| [Shrink](/functions/win31-core-kernel/shrink-ddd60417) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 146 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 32
externNP galign

externNP get_physical_address
externNP set_physical_address
externNP alloc_data_sel
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 247
	push	ax			    ;  we found is below the 1 meg
	push	dx			    ;  boundry, or fail the request
	cCall	get_physical_address,<es>
	cmp	dx,0010h		    ;  (0010:0000 = 1024k = 1 meg)
	pop	dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 469
	mov	cx,word ptr [di].gi_disfence_hi ; See if begin of reserve area
	mov	bx,word ptr [di].gi_disfence_lo ;  is above end of free block
	cCall	get_physical_address,<es:[di].ga_next>
	sub	bx,ax
	sbb	cx,dx			; used as cmp ONLY CARRY is VALID
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 642
	push	cx
	push	dx
	cCall	get_physical_address,<es:[di].ga_next>
	mov	cx, dx
	mov	bx, ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 655

below_reserved:
	cCall	get_physical_address,<si>
	sub	bx, ax
	sbb	cx, dx			; Check the overlap.
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 673

	mov	bx, ax
	cCall	get_physical_address,<es>
	sub	bx, ax
	sbb	cx, dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 888
	mov	cx,word ptr [di].gi_disfence_hi ; See if begin of reserve area
	mov	bx,word ptr [di].gi_disfence_lo ;  is above end of free block
	cCall	get_physical_address,<es:[di].ga_next>
	sub	bx,ax
	sbb	cx,dx			; used as cmp ONLY CARRYY is VALID
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 965
	rcl	cx,1
	ENDM
	cCall	get_physical_address,<es>
	add	ax,bx
	adc	dx,cx
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1124
next_64k:
	push	es
	cCall	get_physical_address,<es>	;update selector to next
	inc	dl				;  64k block
	cCall	set_physical_address,<es>
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1478
CC_next_64k:
	push	es
	cCall	get_physical_address,<es>	;update selector to next
	inc	dl				;  64k block
	cCall	set_physical_address,<es>
```

```nasm
; File: WIN31/CORE/KERNEL/2GALLOC.ASM, line 1634
cts_next_64k:
	push	es
	cCall	get_physical_address,<es>	;update selector to next
	inc	dl				;  64k block
	cCall	set_physical_address,<es>
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 47

externNP get_arena_pointer
externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 585
	push	bx
	push	cx
	cCall	get_physical_address,<es:[di].ga_next>
	mov	bx,ax
	mov	cx,dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 588
	mov	bx,ax
	mov	cx,dx
	cCall	get_physical_address,<es>
	sub	bx,ax
	sbb	cx,dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 666
	pusha

	cCall	get_physical_address,<es>	; Destination arena address
	add	ax, 10h				; Destination is one paragraph
	adc	dx, 0				; past the arena header
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 683
	pop	cx
	pop	bx				; CX:BX has address of dest
	cCall	get_physical_address,<si>	; Source address
	cmp	dx, cx				; cmp src, dest
	jne	@F
```

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 1183
	jz	gdloop0a		; No, ignore
	mov	ax,es
	cCall	get_physical_address,<ax>
	cmp	word ptr [di].gi_disfence_hi,dx ; Yes, is this code fenced off?
	ja	gdloop0b
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 83
externNP pdref
externNP cmp_sel_address
externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1507
	jz	short gda_exit
	push	ax
	cCall	get_physical_address,<ax>
REPT 4
	shr	dx,1
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1576
	jz	gah_exit
	mov	hMem,ax
	cCall	get_physical_address,<ax>
	mov	cx,maxsegs
	cmp	cx,0Fh
```

<details>
<summary>48 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1644
	jz	grh_exit
	mov	es:[di].sae_sel,ax
	cCall	get_physical_address,<ax>
	cCall	set_physical_address,<handle>
	mov	ax,handle
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 42
externNP can_we_clear_this_space

externNP get_physical_address
externNP set_physical_address
externNP alloc_sel
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 191
	push	dx
	mov	bx,dx
	cCall	get_physical_address,<ax>
	add	ax,10h			; Calculate address of object
	adc	dx,0
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 44
externW gdtdsc

externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 271
	mov	[di].gi_reserve,di	; No discardable code reserve area yet

	cCall	get_physical_address, <dx>
	mov	word ptr [di].gi_disfence,ax		; gi_disfence = hi_last
	mov	word ptr [di].gi_disfence_hi,dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 399
	mov	es:[bx].ga_freenext,ax

	cCall	get_physical_address,<ax>	;gi_disfence = hi_last
	mov	word ptr [bx].gi_disfence,ax
	mov	word ptr [bx].gi_disfence_hi,dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 425
gi_set_size	proc	near

	cCall	get_physical_address, <es:[di].ga_next>
	mov	bx, ax
	mov	cx, dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 428
	mov	bx, ax
	mov	cx, dx
	cCall	get_physical_address, <es>
	sub	bx, ax
	sbb	cx, dx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 468

	mov	bx,dx				;get physical address of start
	cCall	get_physical_address,<bx>

	push	ax				;save unaligned start address
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 546
	push	ax				;save not there selector

	cCall	get_physical_address,<di>	;dx:ax = address of free arena
	sub	bx,ax
	sbb	cx,dx				;cx:bx = length in bytes
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 653
	push	dx

	cCall	get_physical_address,<bx>	; Start of our memory

%OUT Is alignment necessary???
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 686
	add	cx,10h
	adc	bx,0				; BX:CX better -> DS
	cCall	get_physical_address,<ds>
	cmp	ax,cx
	jne	rom_oh_no
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 763
if ROM
	pop	dx
	cCall	get_physical_address,<dx>	; End of our world
else
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 783

	pop	ax			; Allocated Block
	cCall	get_physical_address, <ax>
	sub	ax, 10h			; Make room for arena
	sbb	dx, 0
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEMINI.ASM, line 815
endif ;ROM	---------------------------------------------------------

	cCall	get_physical_address, <di>
	sub	bx, ax
	sbb	cx, dx			; Length in bytes of free block
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 44
externNP real_dos
externNP gcompact
externNP get_physical_address
externNP get_arena_pointer
externNP GetAccessWord
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 221
	push	ax
	push	dx
	cCall	get_physical_address,<si>
	sub	ax,word ptr [di].gi_disfence_lo
	sbb	dx,word ptr [di].gi_disfence_hi
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 348
	rcl	cx, 1
ENDM
	cCall	get_physical_address,<[di].hi_last>
	sub	ax, bx
	sbb	dx, cx			; Address of gi_reserve
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 491
	push	bx
	push	cx
	cCall	get_physical_address,<fence_block>
	mov	bx, fence_offset
	xor	cx, cx
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 901
	mov	ds:[di].gi_reserve, bx
	shl	bx, 4
	cCall	get_physical_address,<ds:[di].hi_last>
	sub	ax, bx
	sbb	dx, di
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1128
	parmW	selector
cBegin
	cCall	get_physical_address,<selector>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1521
	rcl	cx, 1
endm
	cCall	get_physical_address,<selector>
	sub	ax, bx
	sbb	dx, cx
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1555
	rcl	cx, 1
endm
	cCall	get_physical_address,<selector>
	add	ax, bx
	adc	dx, cx
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1585
	parmW	sel2
cBegin
	cCall	get_physical_address,<sel1>
	mov	cx, dx
	mov	bx, ax
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1588
	mov	cx, dx
	mov	bx, ax
	cCall	get_physical_address,<sel2>
	cmp	cx, dx
	jne	csa_done
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2660
	mov	si, dx
	mov	di, ax
	cCall	get_physical_address,<handle>
	mov	bx, dx
	mov	cx, ax
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2699
	mov	si, dx
	mov	di, ax
	cCall	get_physical_address,<handle>
	mov	bx, dx
	mov	cx, ax
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 3109
	parmW	selector
cBegin
	cCall	get_physical_address,<selector>
	div	OneParaBytes			; Smaller than rotates
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 35
externNP InnerShrinkHeap

externNP get_physical_address
externNP set_physical_address
externNP alloc_arena_header
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 76

externNP get_arena_pointer32
externNP get_physical_address
externNP pdref
externNP alloc_arena_header
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1754
	jz	short gda_exit
	push	ax
	cCall	get_physical_address,<ax>
REPT 4
	shr	dx, 1
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 53
endif

externNP get_physical_address
externNP alloc_sel
externNP alloc_data_sel
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 27
assumes CS,CODE

externNP get_physical_address
externNP set_physical_address
externNP set_selector_address32
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEMINI.ASM, line 50
cBegin
	push	dx
	cCall	get_physical_address,<selector>
	shl	eax, 16
	mov	ax, dx
```

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 40


externNP get_physical_address
externNP GrowHeap
```

```nasm
; File: WIN31/CORE/KERNEL/GACHECK.ASM, line 23
externNP check_lru_list
externNP check_free_list
externNP get_physical_address

;externFP ValidateFreeSpaces
```

```nasm
; File: WIN31/CORE/KERNEL/GACHECK.ASM, line 108
forward_ho:
	push	cx
	cCall	get_physical_address, <es>
	add	ax, 10h
	adc	dx, 0
```

```nasm
; File: WIN31/CORE/KERNEL/GACHECK.ASM, line 157
	add	bx, ax
	adc	cx, dx
	cCall	get_physical_address, <es:[di].ga_next>
	cmp	cx, dx
	pop	cx
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 253
externNP LDT_Init
externNP alloc_data_sel
externNP get_physical_address
externNP set_physical_address
externNP set_sel_limit
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 548
	mov	bx,sp			; SS:SP -> new EXE header

	cCall	get_physical_address,<ss>
	add	ax,bx
	adc	dx,0
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 620
	mov	initSP,si

	cCall	get_physical_address,<ds>
	add	ax,bx
	adc	dx,0
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 960


	cCall	get_physical_address,<ax>
	add	ax,initSSbias
	adc	dx,0
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 988
	push	ax

	cCall	get_physical_address,<ax>
	add	ax,initTDBbias
	adc	dx,0
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1153
	mov	bx,ax
	xchg	segLoadBlock,ax
	cCall	get_physical_address,<ax>
	mov	cx,dx
	xchg	bx,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1156
	mov	cx,dx
	xchg	bx,ax
	cCall	get_physical_address,<ax>
	sub	bx,ax
	sbb	cx,dx
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 55
externNP GetOwner
externNP genter
externNP get_physical_address
externNP ValidatePointer
```

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 54
externNP get_arena_pointer
endif
externNP get_physical_address
externNP set_physical_address
externNP get_rover_2
```

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 146
	rcl	cx,1
	ENDM
	cCall	get_physical_address,<es>
	add	ax,bx
	adc	dx,cx
```

</details>

## Calls

No call to another indexed function was detected in the body.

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
