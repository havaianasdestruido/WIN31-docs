---
title: "genter (KERNEL) (3GMOREME.ASM)"
description: "genter is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 72) that performs a specific step of the subsystem it belongs to."
keywords:
  - "genter"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/genter-fd4a2bd4"
sidebar_label: "genter"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"genter is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 72) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"genter (KERNEL) (3GMOREME.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"genter, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/genter-fd4a2bd4\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/genter-fd4a2bd4\",\"name\":\"genter\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"genter\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# genter

genter is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 72) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMOREME.ASM#L72) |
| Lines | 72-80 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	genter,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	genter,<PUBLIC,NEAR>
cBegin nogen
	SetKernelDS	FS
	mov	ds,pGlobalHeap
	xor	edi,edi
	inc	[di].gi_lrulock
	ret
	UnSetKernelDS	FS
cEnd nogen
```
## Description

- **Inferred:** 9 lines of masm-win assembly. The body contains 0 call/jump instructions and references 3 registers.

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | DI, DS, EDI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 70 | import | confirmed (ambiguous name) |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 293 | call | confirmed (ambiguous name) |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 334 | call | confirmed (ambiguous name) |
| [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 358 | call | confirmed (ambiguous name) |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 418 | call | confirmed (ambiguous name) |
| [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 520 | call | confirmed (ambiguous name) |
| [xhandle](/functions/win31-core-kernel/xhandle-fdfc08d0) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 609 | call | confirmed (ambiguous name) |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-cceba647) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1079 | call | confirmed (ambiguous name) |
| [IGetFreeSpace](/functions/win31-core-kernel/igetfreespace-4b45c43f) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1430 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 42 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 65 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 132 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 239 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1203 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 54 | import | confirmed (ambiguous name) |
| [CVWBreak](/functions/win31-core-kernel/cvwbreak-57c827ff) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 732 | call | confirmed (ambiguous name) |
| [xhandle_norip](/functions/win31-core-kernel/xhandle-norip-7e73522e) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 1945 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 160 | import | confirmed (ambiguous name) |
| [Far_genter](/functions/win31-core-kernel/far-genter-c610e393) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 163 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 109 | import | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 70
externNP gmovebusy
externNP gsearch
externNP genter
externNP gleave
externNP gavail
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 293
	parmD	nbytes
cBegin
	call	genter			; About to modify memory arena
	PROFILE GLOBALALLOC
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 334
@@:

	call	genter		; About to modify memory arena
	PROFILE GLOBALREALLOC
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 358
cProc	DiscardTheWorld,<PUBLIC,NEAR>
cBegin
	call	genter
	mov	[di].gi_cmpflags, GA_DISCCODE
	mov	dx, -1
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 418

cBegin
	call	genter			; About to modify memory arena
	PROFILE	GLOBALFREE
	xor	ax,ax			; In case handle = 0.
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 520
	parmW   id
cBegin
	call	genter			; About to modify memory arena
	PROFILE	GLOBALFREEALL
	mov	cx,1
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 609
	push	ds			; Save DS:DI
	push	di
	call	genter
	push	dx
	mov	dx,ax
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1079
	parmD   minBytes
cBegin
	call	genter			; About to modify memory arena
	PROFILE	GLOBALCOMPACT
	CheckHeap   GlobalCompact
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1430
	parmW	flags
cBegin
	call	genter
	xor	si, si
	xor	dx, dx
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 42
externNP gsplice
externNP gnotify
externNP genter
externNP gleave
externNP Enter_gmove_stack
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 65
externNP gmovebusy
externNP gsearch
externNP genter
externNP gleave
externNP gavail
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 132


externNP genter
externNP gleave
extrn IGlobalFix:FAR                    ;Far calls in this segment
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 239

externNP LoadSegment
externNP genter
externNP gleave
externNP GlobalInit
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1203
	pop	es

	call	genter
	smov	ds, es
	UnSetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 54

externNP GetOwner
externNP genter
externNP get_physical_address
externNP ValidatePointer
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 732
	.286p
endif
	call	genter			; sets FS to kernel data seg
	UnSetKernelDS
if pmode32
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 1945
	push	ds			; Save DS:DI
	push	di
	call	genter
	push	dx
	mov	dx,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 160
cEnd

externNP genter
cProc	Far_genter,<PUBLIC,FAR,NODATA,ATOMIC>
cBegin
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 163
cProc	Far_genter,<PUBLIC,FAR,NODATA,ATOMIC>
cBegin
	cCall	genter
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 109
externNP SaveState
externNP UnlinkObject
externNP genter
externNP gleave
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [gleave](/functions/win31-core-kernel/gleave-b0c9eb10) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gavail](/functions/win31-core-kernel/gavail-79947fae) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gnotify](/functions/win31-core-kernel/gnotify-66132465) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [MemoryFreed](/functions/win31-core-kernel/memoryfreed-fd80bf71) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-19349741) — WIN31/CORE/KERNEL/3GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
