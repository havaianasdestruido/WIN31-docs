---
title: "IPrestoChangoSelector (KERNEL) (3PROTECT.ASM)"
description: "IPrestoChangoSelector is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1223) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IPrestoChangoSelector"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/iprestochangoselector-d1516c06"
sidebar_label: "IPrestoChangoSelector"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IPrestoChangoSelector is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1223) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IPrestoChangoSelector (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IPrestoChangoSelector, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iprestochangoselector-d1516c06\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iprestochangoselector-d1516c06\",\"name\":\"IPrestoChangoSelector\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IPrestoChangoSelector\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IPrestoChangoSelector

IPrestoChangoSelector is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 1223) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L1223) |
| Lines | 1223-1252 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IPrestoChangoSelector,<PUBLIC,FAR>,<di,si>
```
## Full definition

```nasm
cProc	IPrestoChangoSelector,<PUBLIC,FAR>,<di,si>
	parmW	sourcesel
	parmW	destsel
	localV	DscBuf,DSC_LEN
cBegin
	push	bx

	push	ds
if ROM
	SetKernelDS
	mov	es, gdtdsc
	mov	ds, gdtdsc
	assumes ds, nothing
else
	mov	ds, gdtdsc
	mov	es, gdtdsc
endif
	mov	si, sourcesel
	and	si, not 7
	mov	di, destsel
	and	di, not 7
	MovsDsc
	lea	bx,[di-DSC_LEN]
	xor	ds:[bx].dsc_access,DSC_CODE_BIT ; Toggle CODE/DATA
	pop	ds
	or	bl, SEG_RING
	mov	ax, bx
	pop	bx
	smov	es,0
cEnd
```
## Description

- **Inferred:** 30 lines of masm-win assembly. The body contains 0 call/jump instructions and references 7 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `sourcesel` | `WORD` | **Inferred:** declared with `parmW	sourcesel`, a stack argument. |
| `destsel` | `WORD` | **Inferred:** declared with `parmW	destsel`, a stack argument. |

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
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BL, BX, DI, DS, ES, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1377 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 95 | import | confirmed (ambiguous name) |
| [ReplacePatchTable](/functions/win31-core-kernel/replacepatchtable-b7e1e3ff) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 3027 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 31 | import | confirmed (ambiguous name) |
| [IMakeProcInstance](/functions/win31-core-kernel/imakeprocinstance-9d35fdd7) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 692 | call | confirmed (ambiguous name) |
| [IMakeProcInstance](/functions/win31-core-kernel/imakeprocinstance-9d35fdd7) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 707 | call | confirmed (ambiguous name) |
| [IFreeProcInstance](/functions/win31-core-kernel/ifreeprocinstance-96c1b28c) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 792 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 86 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1060 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1377
	jz	short aca_nope
	or	si, SEG_RING
	cCall	IPrestoChangoSelector,<selector,si>
aca_nope:
	; WhiteWater Resource Toolkit (shipped with Borland's Turbo
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 95
externFP UndefDynLink
externFP GetProcAddress
externFP IPrestoChangoSelector
externFP far_alloc_data_sel16
externFP far_free_temp_sel
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 3027
rpt_ent_done:
	pop	ds
	cCall   IPrestoChangoSelector, <hCodeSeg,hCodeSeg>
	mov	es, selROMHdr
	mov	bx, es:[ne_cseg]
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 31
externFP FarGetOwner
externFP AllocSelector
externFP IPrestoChangoSelector
externFP FreeSelector
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 692
@@:	mov	di,ax
	push	es
	cCall	IPrestoChangoSelector,<di,es>
	cCall	FreeSelector,<di>
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 707
	mov	bx, kr1dsc
	or	bl, SEG_RING
	cCall	IPrestoChangoSelector,<es,bx>
	mov	es,ax
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 792
	mov	ax, kr1dsc
	or	al, SEG_RING
	cCall	IPrestoChangoSelector,<es,ax>
	mov	es,ax
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 86
externFP FlushCachedFileHandle
externFP SetHandleCount
externFP IPrestoChangoSelector
externFP GPFault
externFP StackFault
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1060
	push	es
	cCall	free_sel,<ax>			; Free old CS selector
	cCall	IPrestoChangoSelector,<cs,MyCSAlias>	; Change our CS Alias

	mov	es,MyCSAlias			; Change MyCSDS to new DS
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
- [aka](/functions/win31-core-kernel/aka-f39e099a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) — WIN31/CORE/KERNEL/3PROTECT.ASM

There are 54 more functions in [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
