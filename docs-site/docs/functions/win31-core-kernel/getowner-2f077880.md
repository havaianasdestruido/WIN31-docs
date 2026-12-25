---
title: "GetOwner (KERNEL)"
description: "GetOwner is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 2905) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "GetOwner"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getowner-2f077880"
sidebar_label: "GetOwner"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetOwner is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 2905) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"GetOwner (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetOwner, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getowner-2f077880\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getowner-2f077880\",\"name\":\"GetOwner\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetOwner\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetOwner

GetOwner is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 2905) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L2905) |
| Lines | 2905-2922 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GetOwner,<PUBLIC,NEAR>,<es>
```
## Full definition

```nasm
cProc	GetOwner,<PUBLIC,NEAR>,<es>
	parmW	Selector
cBegin
	cCall	get_arena_pointer,<Selector>
if ROM
	or	ax,ax				; get_arena_pointer fails on
	jnz	go_got_it			;   ROM segments so give it
	cCall	GetROMOwner,<Selector>		;   another try
	jmps	go_end
go_got_it:
else
	or	ax, ax
	jz	go_end
endif
	mov	es, ax
	mov	ax, es:[ga_owner]
go_end:
cEnd
```
## Description

- **Inferred:** 18 lines of masm-win assembly. The body contains 2 call/jump instructions and references 2 registers.
- Calls: get_arena_pointer, GetROMOwner.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `Selector` | `WORD` | **Inferred:** declared with `parmW	Selector`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 3 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 3 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 107 | import | confirmed (ambiguous name) |
| [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 173 | call | confirmed (ambiguous name) |
| [FarGetOwner](/functions/win31-core-kernel/fargetowner-4731950f) | [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748) | 2902 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 84 | import | confirmed (ambiguous name) |
| [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 190 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/GPCONT.ASM](/files/win31-core-kernel/gpcont-asm-b638b51a) | 64 | import | confirmed (ambiguous name) |
| [FindSegName](/functions/win31-core-kernel/findsegname-119122f2) | [WIN31/CORE/KERNEL/GPCONT.ASM](/files/win31-core-kernel/gpcont-asm-b638b51a) | 163 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/GPFIX.ASM](/files/win31-core-kernel/gpfix-asm-555ea1b2) | 48 | import | confirmed (ambiguous name) |
| [HasGPHandler](/functions/win31-core-kernel/hasgphandler-e6673c4f) | [WIN31/CORE/KERNEL/GPFIX.ASM](/files/win31-core-kernel/gpfix-asm-555ea1b2) | 313 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 44 | import | confirmed (ambiguous name) |
| [GetSegPtr](/functions/win31-core-kernel/getsegptr-3c8de193) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 132 | call | confirmed (ambiguous name) |
| [IMakeProcInstance](/functions/win31-core-kernel/imakeprocinstance-9d35fdd7) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 620 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 53 | import | confirmed (ambiguous name) |
| [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 235 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 128 | import | confirmed (ambiguous name) |
| [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 298 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 37 | import | confirmed (ambiguous name) |
| [UndefDynlink](/functions/win31-core-kernel/undefdynlink-ae5472f8) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 78 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 78 | import | confirmed (ambiguous name) |
| [PatchCodeHandle](/functions/win31-core-kernel/patchcodehandle-9b493458) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1223 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 43 | import | confirmed (ambiguous name) |
| [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 137 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 58 | import | confirmed (ambiguous name) |
| [IFreeResource](/functions/win31-core-kernel/ifreeresource-e1d30ba3) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 631 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 107

if ROM
externNP GetOwner
endif
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 173
	push	ax
if ROM
	cCall	GetOwner,<[bp].savedCS>
	mov	es,ax			; ES has owner exe hdr selector
else
```

```nasm
; File: WIN31/CORE/KERNEL/2PROTECT.ASM, line 2902
	parmW	Selector
cBegin
	cCall	GetOwner,<Selector>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 84

if ROM
externNP GetOwner
endif
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 190
	push	fs			; dammit! trashes registers!
	push	ebx
	cCall	GetOwner, <cx>
	pop	ebx
	pop	fs
```

```nasm
; File: WIN31/CORE/KERNEL/GPCONT.ASM, line 64

externNP DisAsm86
externNP GetOwner

;extern int far pascal SysErrorBox(char far *text, char far *caption,
```

```nasm
; File: WIN31/CORE/KERNEL/GPCONT.ASM, line 163
	parmW	segval
cBegin
	cCall	GetOwner,<segval>
	mov	dx, ax
	or	ax, ax
```

```nasm
; File: WIN31/CORE/KERNEL/GPFIX.ASM, line 48
externA __AHINCR

externNP GetOwner
externNP EntProcAddress
externFP GetExePtr
```

```nasm
; File: WIN31/CORE/KERNEL/GPFIX.ASM, line 313
ParmD	lpfn
cBegin
	cCall	GetOwner, <SEG_lpfn>	; find owner of faulting code
	or	ax, ax
        jz      to_fail ;HH_fail
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 44
externNP MyLock

externNP GetOwner

if LDCHKSUM
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 132
	mov	dx, ds			; Handle in dx
	StoH	dl			; Assume not fixed
	cCall	GetOwner,<ds>
	or	ax,ax
	mov	ds, ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 620
;  it is assumed in TestDSAX that only task DS's are in ProcInstances.

	cCall	FarGetOwner,<bx>
	mov	es, ax
	NE_check_ES
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 53


externNP GetOwner
externNP genter
externNP get_physical_address
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 235
cBegin
	push	[obj]
	call	GetOwner
	or	ax, ax
	jz	gon_exit
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 128
;externNP MyLock
externNP htoa
externNP GetOwner
externNP GetPureName
externNP TextMode
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 298
	push	di

	cCall	GetOwner,<seg_csip>	; Can we find a module to blame?
	or	ax, ax
	jz	NoOwner
```

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 37
externNP EntProcAddress
externNP LoadSegment
externNP GetOwner

ife ROM and PMODE32
```

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 78
	SetKernelDS
if KDEBUG
	cCall	GetOwner,<[bp].savedCS>
	mov	es,[bp].savedCS
	mov	bx,[bp].savedIP
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 78
externNP GetCachedFileHandle
externNP CloseCachedFileHandle
externNP GetOwner
externNP SetOwner
externNP get_selector_length16
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1223

	push	ax
	cCall	GetOwner,<pseg>
	mov	es, ax
	pop	ax
```

<details>
<summary>4 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 43
externNP LoadNRTable
externNP LoadSegment
externNP GetOwner
externNP GetCachedFileHandle
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 137
	je	gxdone

	cCall	GetOwner,<ax>
	or	ax,ax
	jz	gxfail
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 58
externNP MyAlloc
externNP MyLock
externNP GetOwner
externNP SetOwner
externNP GetCachedFileHandle
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 631

fr0a:
	cCall	GetOwner,<ax>
	mov	ds,ax
	xor	ax,ax
```

</details>

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2908 | call | confirmed |
| [GetROMOwner](/functions/win31-core-kernel/getromowner-89b7a270) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 2912 | call | confirmed |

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
