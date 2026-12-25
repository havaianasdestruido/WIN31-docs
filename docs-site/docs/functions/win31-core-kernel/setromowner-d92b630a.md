---
title: "SetROMOwner (KERNEL) (3PROTECT.ASM)"
description: "SetROMOwner is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 3335) that stores a value. Signature, definition, callers and call sites for…"
keywords:
  - "SetROMOwner"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/setromowner-d92b630a"
sidebar_label: "SetROMOwner"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetROMOwner is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 3335) that stores a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"SetROMOwner (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SetROMOwner, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setromowner-d92b630a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/setromowner-d92b630a\",\"name\":\"SetROMOwner\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SetROMOwner\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SetROMOwner

SetROMOwner is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 3335) that stores a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L3335) |
| Lines | 3335-3344 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if ROM |
| Parser | asm |

## Signature

```nasm
cProc	SetROMOwner, <NEAR, PUBLIC>, <ds, ebx, es>
```
## Full definition

```nasm
cProc	SetROMOwner, <NEAR, PUBLIC>, <ds, ebx, es>

	parmW	selector
	parmW	owner

cBegin
	GENTER32
	cCall	AssociateSelector32, <selector, 0FFFFh, owner>
	GLEAVE32
cEnd
```
## Description

- **Inferred:** 10 lines of masm-win assembly. The body contains 1 call/jump instructions and references 3 registers.
- Calls: AssociateSelector32.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `selector` | `WORD` | **Inferred:** declared with `parmW	selector`, a stack argument. |
| `owner` | `WORD` | **Inferred:** declared with `parmW	owner`, a stack argument. |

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
| Attributes | NEAR, PUBLIC |
| Registers referenced | DS, EBX, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [FarSetROMOwner](/functions/win31-core-kernel/farsetromowner-b8c1bf89) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 3352 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 331 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 948 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1194 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1197 | call | confirmed (ambiguous name) |
| [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1514 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 36 | import | confirmed (ambiguous name) |
| [DefROMResHandler](/functions/win31-core-kernel/defromreshandler-afd202d4) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 808 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 3352

cBegin
	cCall	SetROMOwner, <selector, owner>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 331
externNP ROMInit
externNP SetOwner
externNP SetROMOwner
externNP alloc_data_sel16
if KDEBUG
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 948

	cCall	SetOwner,<ds,hExeHead>	  ;Who owns ya baby?
	cCall	SetROMOwner,<cs,hExeHead> ;IGROUP isn't loaded, but needs owner

; locate the stack at the end of the data segment
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1194

	cCall	LoadSegment,<hExeHead,2,0,-1>
	cCall	SetROMOwner,<ax,hExeHead>

	cCall	LoadSegment,<hExeHead,3,0,-1>
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1197

	cCall	LoadSegment,<hExeHead,3,0,-1>
	cCall	SetROMOwner,<ax,hExeHead>

endif ;ROM	---------------------------------------------------------
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1514
if ROM
set_rom_owner:
	cCall	FarSetROMOwner,<es:[si].ns_handle,es>
	jmps	panext
endif
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 36
externFP LZDecode
externFP FindROMModule
externNP SetROMOwner
externNP GetROMOwner
endif
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 808
	cCall	SetSelectorLimit,<selTemp,bx,ax>

	cCall	SetROMOwner,<selTemp,hExe>	; this EXE owns the resource
	mov	ax,selTemp
	jmps	drrx
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 3342 | call | confirmed |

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
