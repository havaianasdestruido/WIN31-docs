---
title: "HocusROMBase (KERNEL)"
description: "HocusROMBase is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 3195) that performs a specific step of the subsystem it belongs to."
keywords:
  - "HocusROMBase"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/hocusrombase-61545ab5"
sidebar_label: "HocusROMBase"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"HocusROMBase is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 3195) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"HocusROMBase (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"HocusROMBase, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/hocusrombase-61545ab5\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/hocusrombase-61545ab5\",\"name\":\"HocusROMBase\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"HocusROMBase\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# HocusROMBase

HocusROMBase is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 3195) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L3195) |
| Lines | 3195-3226 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if ROM |
| Parser | asm |

## Signature

```nasm
cProc	HocusROMBase, <PUBLIC, FAR>
```
## Full definition

```nasm
cProc	HocusROMBase, <PUBLIC, FAR>

    parmW   selector

cBegin
    push    bx
    push    cx
    push    dx
    push    ds
    SetKernelDS
    mov     bx, selector
    DPMICALL 0006h
    mov     ax, cx
    shl     eax, 16
    mov     ax, dx
    sub     eax, lmaHiROM
    jb	    not_in_hi_rom
    cmp     eax, cbHiROM
    jae     not_in_hi_rom
    add     eax, linHiROM
    mov     dx, ax
    shr     eax, 16
    mov     cx, ax
    DPMICALL 0007h
not_in_hi_rom:
    mov     ax, bx
    pop     ds
    UnsetKernelDS
    pop     dx
    pop     cx
    pop     bx
cEnd
```
## Description

- **Inferred:** 32 lines of masm-win assembly. The body contains 0 call/jump instructions and references 6 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW   selector`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 2 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 2 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, CX, DS, DX, EAX |
| Push / pop | 4 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [CloneROMSelector](/functions/win31-core-kernel/cloneromselector-adcad56d) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 3315 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 55 | import | confirmed |
| [FindROMExe](/functions/win31-core-kernel/findromexe-732b938d) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2299 | call | confirmed |
| [FindROMFile](/functions/win31-core-kernel/findromfile-3ff0f96e) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2398 | call | confirmed |
| [FindROMModule](/functions/win31-core-kernel/findrommodule-70bf8e5d) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2849 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 268 | import | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 567 | call | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 580 | call | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 597 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 13 | import | confirmed |
| [FindROMNRTable](/functions/win31-core-kernel/findromnrtable-653fdaaa) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 825 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 3315
    DPMICALL	000Ch

    cCall   HocusROMBase, <bx>

    mov     ds, ArenaSel
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 55

if ROM and PMODE32
externFP HocusROMBase
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2299
	cCall	far_alloc_data_sel16,<dx,ax,1000h>
if PMODE32
	cCall	HocusROMBase, <ax>
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2398
	mov	dx, ax			; save
anudder_sel:
	cCall	HocusROMBase, <ax>	; for each of those sels
	add	ax, 8			; next sel
	loop	anudder_sel
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2849
	cCall   far_alloc_data_sel16, <dx,ax,1000h>
if PMODE32
	cCall   HocusROMBase, <ax>
endif
	jmp	short frm_ret
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 268

if ROM and PMODE32
externFP HocusROMBase
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 567
	cCall	alloc_data_sel16,<dx,ax,1000h>
if PMODE32
	cCall	HocusROMBase, <ax>
endif
	mov	selROMTOC,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 580
	cCall	alloc_data_sel16,<dx,ax,1000h>
if PMODE32
	cCall	HocusROMBase, <ax>
endif
	mov	selROMLDT,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 597
	cCall	alloc_data_sel16,<dx,ax,1000h>
if PMODE32
	cCall	HocusROMBase, <ax>
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 13

if ROM and PMODE32
externFP HocusROMBase
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 825
	cCall	alloc_data_sel16,<bx,ax,1000h>
if PMODE32
	cCall	HocusROMBase, <ax>
endif
if KDEBUG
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
