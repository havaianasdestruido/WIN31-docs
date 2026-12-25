---
title: "GetAccessWord (KERNEL)"
description: "Direct GDT access is really helpful here - you are supposed to use LAR to get the high access bits, but this cannot be done on a 286 where we are STILL using…"
keywords:
  - "GetAccessWord"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getaccessword-ed210cd2"
sidebar_label: "GetAccessWord"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Direct GDT access is really helpful here - you are supposed to use LAR to get the high access bits, but this cannot be done on a 286 where we are STILL using\\u2026\",\"headline\":\"GetAccessWord (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetAccessWord, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getaccessword-ed210cd2\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getaccessword-ed210cd2\",\"name\":\"GetAccessWord\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetAccessWord\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetAccessWord

Direct GDT access is really helpful here - you are supposed to use LAR to get the high access bits, but this cannot be done on a 286 where we are STILL using these bits in a 386 compatible manner

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L2571) |
| Lines | 2571-2588 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GetAccessWord,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	GetAccessWord,<PUBLIC,NEAR>
	parmW	selector
	localV	DscBuf,DSC_LEN
cBegin
	push	bx
	push	es

	mov	es, gdtdsc			; Go grab it out of the LDT
	mov	bx, selector
	sel_check bl
	mov	ax, word ptr es:[bx].dsc_access
	jmps	gaw_exit

gaw_exit:
	pop	es
	pop	bx
gaw_exit1:
cEnd
```
## Description

- Source comment: Direct GDT access is really helpful here - you are supposed to use LAR to get the high access bits, but this cannot be done on a 286 where we are STILL using these bits in a 386 compatible manner
- **Inferred:** 18 lines of masm-win assembly. The body contains 0 call/jump instructions and references 4 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |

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
| Registers referenced | AX, BL, BX, ES |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 88 | import | confirmed (ambiguous name) |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-9ba27c9f) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 799 | call | confirmed (ambiguous name) |
| [IGlobalUnlock](/functions/win31-core-kernel/iglobalunlock-06dac6e1) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 844 | call | confirmed (ambiguous name) |
| [IGlobalUnWire](/functions/win31-core-kernel/iglobalunwire-5528c6a6) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1014 | call | confirmed (ambiguous name) |
| [IGetFreeSpace](/functions/win31-core-kernel/igetfreespace-4b45c43f) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1451 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 26 | import | confirmed (ambiguous name) |
| [glruSetup](/functions/win31-core-kernel/glrusetup-dd3d03ae) | [WIN31/CORE/KERNEL/2GLRU.ASM](/files/win31-core-kernel/2glru-asm-7db57c59) | 251 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 59 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 397 | call | confirmed (ambiguous name) |
| [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 776 | call | confirmed (ambiguous name) |
| [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 1139 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 46 | import | confirmed (ambiguous name) |
| [gavail](/functions/win31-core-kernel/gavail-6d559557) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 185 | call | confirmed (ambiguous name) |
| [gavail](/functions/win31-core-kernel/gavail-6d559557) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 205 | call | confirmed (ambiguous name) |
| [gnotify](/functions/win31-core-kernel/gnotify-0ee4d18a) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 580 | call | confirmed (ambiguous name) |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 1837 | call | confirmed |
| [SelectorAccessRights](/functions/win31-core-kernel/selectoraccessrights-22a2de15) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2540 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 43 | import | confirmed (ambiguous name) |
| [SegReloc](/functions/win31-core-kernel/segreloc-238b6df8) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 142 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 88
externNP alloc_data_sel
externFP FreeSelector
externNP GetAccessWord
externNP MyGetAppCompatFlags
if ALIASES
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 799
	mov	handle, ds
@@:
	cCall	GetAccessWord,<handle>
	test	al, DSC_PRESENT		; Is it present?
	jz	GL_exit
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 844
@@:
	xor	cx, cx			; Assume zero lock count
	cCall	GetAccessWord,<handle>
	test	al, DSC_PRESENT		; Is it present?
	jz	GU_exit			;   no, must be discarded, return 0:0
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1014
guw_go:

	cCall	GetAccessWord,<bx>
	test	ah, DSC_DISCARDABLE
	jz	guw_not_disccode
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1451
	cmp	es:[di].ga_sig, 0
	jne	gfs_loop			; skip if locked
	cCall	GetAccessWord,<bx>
	test	ah, DSC_DISCARDABLE
	jz	gfs_loop
```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 26

externW  gdtdsc
externNP GetAccessWord

```

```nasm
; File: WIN31/CORE/KERNEL/2GLRU.ASM, line 251
	jz	gsdone
	push	ax
	cCall	GetAccessWord,<bx>
	test	ah, DSC_DISCARDABLE
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 59
externNP PreallocSel
externNP AssociateSelector
externNP GetAccessWord
externNP SetAccessWord
externFP set_discarded_sel_owner
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 397
	push	bx
	mov	bx, ax
	cCall	GetAccessWord,<si>
	and	ah, not DSC_DISCARDABLE ; Clear discard bit
	test	bh, GA_DISCARDABLE
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 776

	mov	si,ax
	cCall	GetAccessWord,<si>
	mov	bl, ah
	mov	ax, si
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 1139
endif

	cCall	GetAccessWord,<bx>
	test	al,DSC_PRESENT			; segment present?
	jnz	short free_all_handles_loop	; yes, not a handle
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 46
externNP get_physical_address
externNP get_arena_pointer
externNP GetAccessWord
externFP CVWBreak
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 185
	jne	loop_for_beginning		; Yes, next block
	push	ax
	cCall	GetAccessWord,<si>
	test	ah, DSC_DISCARDABLE
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 205
	jne	end_of_bigness			; Yes, stop looking
	push	ax
	cCall	GetAccessWord,<si>
	test	ah, DSC_DISCARDABLE
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 580
	jnz	notify_exit_0		; SDK is wrong, can't free fixed.
	push	ax
	cCall	GetAccessWord,<bx>
	test	ah, DSC_DISCARDABLE
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 1837
	jz	pd_exit			; yes, return 0

	cCall	GetAccessWord,<dx>	; Get the access bits
	or	ax, ax
	jz	pd_totally_bogus
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2540
cBegin

	cCall	GetAccessWord,<selector>
	cmp	getsetflag,0
	jnz	short sar_set
```

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 43
endif

externNP GetAccessWord
externNP DPMIProc
```

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 142
	mov	pseg, dx
ife PMODE32
	cCall	GetAccessWord,<dx>
else
.386p
```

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
