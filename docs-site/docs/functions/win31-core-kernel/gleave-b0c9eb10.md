---
title: "gleave (KERNEL) (3GMOREME.ASM)"
description: "gleave is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 107) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gleave"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gleave-b0c9eb10"
sidebar_label: "gleave"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gleave is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 107) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gleave (KERNEL) (3GMOREME.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gleave, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gleave-b0c9eb10\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gleave-b0c9eb10\",\"name\":\"gleave\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gleave\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gleave

gleave is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 107) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMOREME.ASM#L107) |
| Lines | 107-116 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gleave,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gleave,<PUBLIC,NEAR>
cBegin nogen
	dec	ds:[gi_lrulock]
	jnz	short gl_ret
	test	ds:[gi_flags],GIF_INT2
	jz	short gl_ret
	and	ds:[gi_flags],NOT GIF_INT2
	int	02h
gl_ret: ret
cEnd nogen
```
## Description

- **Inferred:** 10 lines of masm-win assembly. The body contains 0 call/jump instructions and references 1 registers.

### Parameters

This definition takes no parameters.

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | DS |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 71 | import | confirmed (ambiguous name) |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 309 | call | confirmed (ambiguous name) |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 352 | call | confirmed (ambiguous name) |
| [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 364 | call | confirmed (ambiguous name) |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 484 | call | confirmed (ambiguous name) |
| [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 551 | call | confirmed (ambiguous name) |
| [IGlobalFlags](/functions/win31-core-kernel/iglobalflags-25775fad) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 782 | call | confirmed (ambiguous name) |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-cceba647) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1107 | call | confirmed (ambiguous name) |
| [IGetFreeSpace](/functions/win31-core-kernel/igetfreespace-4b45c43f) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1474 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751) | 43 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 66 | import | confirmed (ambiguous name) |
| [IGlobalFlags](/functions/win31-core-kernel/iglobalflags-ed7d2a57) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 794 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 133 | import | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 240 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1241 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 110 | import | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 71
externNP gsearch
externNP genter
externNP gleave
externNP gavail
externNP glrutop
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 309
	call	galloc
	CheckHeap   GlobalAlloc
	call	gleave
	mov	es,di
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 352
gr_done:
	CheckHeap   GlobalReAlloc
	call	gleave
	mov	es,di
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 364
	INT3_TEST
	call	gcompact
	call	gleave
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 484
nothing_to_free:
	CheckHeap   GlobalFree
	call	gleave
	mov	es,di
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 551
	pop	cx
	CheckHeap   GlobalFreeAll
	call	gleave
	mov	es,di
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 782
	mov	ax,cx			; Let caller do jcxz to test failure
xhandlex:
	call	gleave
	mov	es,di			; don't return arbitrary selector
	pop	di
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1107
	pop	cx			; Let caller do jcxz to test failure.

	call	gleave
	mov	es,di
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1474
ENDM

	call	gleave
	mov	es,di
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/3GCOMPAC.ASM, line 43
externNP gnotify
externNP genter
externNP gleave
externNP Enter_gmove_stack
externNP Leave_gmove_stack
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 66
externNP gsearch
externNP genter
externNP gleave
externNP gavail
externNP glrutop
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 794
	mov	ax,cx			; Let caller do jcxz to test failure
xhandlex:
	call	gleave
	mov	es, di			; don't return arbitrary selector
	mov	fs, di
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 133

externNP genter
externNP gleave
extrn IGlobalFix:FAR                    ;Far calls in this segment
extrn GlobalHandleNorip:FAR
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 240
externNP LoadSegment
externNP genter
externNP gleave
externNP GlobalInit
externNP DeleteTask
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1241
	pop	es
	mov	ds,pGlobalHeap
	call	gleave
	UnSetKernelDS	es
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 110
externNP UnlinkObject
externNP genter
externNP gleave

nullcomline	DB  0,0Dh
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [genter](/functions/win31-core-kernel/genter-fd4a2bd4) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gavail](/functions/win31-core-kernel/gavail-79947fae) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gnotify](/functions/win31-core-kernel/gnotify-66132465) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [MemoryFreed](/functions/win31-core-kernel/memoryfreed-fd80bf71) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-19349741) — WIN31/CORE/KERNEL/3GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
