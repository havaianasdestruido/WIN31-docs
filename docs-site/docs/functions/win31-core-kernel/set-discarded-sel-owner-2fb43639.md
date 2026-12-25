---
title: "set_discarded_sel_owner (KERNEL)"
description: "set_discarded_sel_owner is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 3147) that stores a value. Signature, definition, callers and call…"
keywords:
  - "set_discarded_sel_owner"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/set-discarded-sel-owner-2fb43639"
sidebar_label: "set_discarded_sel_owner"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"set_discarded_sel_owner is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 3147) that stores a value. Signature, definition, callers and call\\u2026\",\"headline\":\"set_discarded_sel_owner (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"set_discarded_sel_owner, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/set-discarded-sel-owner-2fb43639\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/set-discarded-sel-owner-2fb43639\",\"name\":\"set_discarded_sel_owner\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"set_discarded_sel_owner\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# set_discarded_sel_owner

set_discarded_sel_owner is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 3147) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L3147) |
| Lines | 3147-3164 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	set_discarded_sel_owner,<PUBLIC,FAR>,<ds,di>
```
## Full definition

```nasm
cProc	set_discarded_sel_owner,<PUBLIC,FAR>,<ds,di>
	localV	DscBuf,DSC_LEN
cBegin
	mov	cx, es
	push	ds			; Get Descriptor
	mov	ds, gdtdsc
	push	di
	mov	di, bx
	and	di, not 7
	mov	[di].dsc_owner, cx
	pop	di
	pop	ds
	SetKernelDS
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	AssociateSelector,<bx,cx>
	mov	es, cx			; Restore ES
cEnd
```
## Description

- **Inferred:** 18 lines of masm-win assembly. The body contains 1 call/jump instructions and references 5 registers.
- Calls: AssociateSelector.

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
| Attributes | PUBLIC, FAR |
| Registers referenced | BX, CX, DI, DS, ES |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 61 | import | confirmed (ambiguous name) |
| [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 415 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDAPPL.ASM](/files/win31-core-kernel/ldappl-asm-87a9dc2e) | 21 | import | confirmed (ambiguous name) |
| [MySetOwner](/functions/win31-core-kernel/mysetowner-4c01c74e) | [WIN31/CORE/KERNEL/LDAPPL.ASM](/files/win31-core-kernel/ldappl-asm-87a9dc2e) | 375 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 257 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1119 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1136 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 30 | import | confirmed (ambiguous name) |
| [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1509 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 32 | import | confirmed (ambiguous name) |
| [LKAllocSegs](/functions/win31-core-kernel/lkallocsegs-17abf024) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 527 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 64 | import | confirmed (ambiguous name) |
| [MyResAlloc](/functions/win31-core-kernel/myresalloc-d4060a7b) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 142 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 61
externNP GetAccessWord
externNP SetAccessWord
externFP set_discarded_sel_owner

if ROM
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 415
	mov	bx, si
	mov	es, dx
	call	set_discarded_sel_owner
	pop	es
	pop	bx
```

```nasm
; File: WIN31/CORE/KERNEL/LDAPPL.ASM, line 21
sBegin	CODE
externNP SetOwner
externFP set_discarded_sel_owner
sEnd	CODE
```

```nasm
; File: WIN31/CORE/KERNEL/LDAPPL.ASM, line 375
	mov	bx,selector
	mov	es,owner
	call	set_discarded_sel_owner

end_set_owner:
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 257
externNP set_sel_limit
externNP free_sel
externFP set_discarded_sel_owner
externNP SelToSeg
externNP DebugDefineSegment
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1119
	mov	ax,hExeHead
	mov	es,ax
	call	set_discarded_sel_owner
					; Set up the filename
	mov	word ptr [WinIniInfo.lpProFile], dataoffset szUserPro
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1136
	mov	ax,hExeHead
	mov	es,ax
	call	set_discarded_sel_owner
noprivate:
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 30
externFP FlushCachedFileHandle
externFP Int21Handler
externFP set_discarded_sel_owner
if KDEBUG
externFP OutputDebugString
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1509

	mov	bx,dx			; put handle into base register
	call	set_discarded_sel_owner
	jmps	panext
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 32
externNP SetOwner

externFP set_discarded_sel_owner

; extra debugging parameter for EntProcAddress to avoid RIPing if all
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 527
	mov	bx,ax			; put handle into base register
	smov	es,ds
	call	set_discarded_sel_owner
	smov	es,0
	mov	bx,ds:[si].ns_sector	; Save MiscCode sector
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 64

externFP AllocSelectorArray
externFP set_discarded_sel_owner
externNP SetResourceOwner
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 142
int 3
	mov	es, hExe		; Set limit to the owner ie. hExe.
	cCall	set_discarded_sel_owner

mysox:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 3162 | call | confirmed |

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
