---
title: "IGlobalFree (KERNEL) (3GINTERF.ASM)"
description: "IGlobalFree is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 434) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IGlobalFree"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/iglobalfree-d5bf0f50"
sidebar_label: "IGlobalFree"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGlobalFree is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 434) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IGlobalFree (KERNEL) (3GINTERF.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGlobalFree, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalfree-d5bf0f50\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalfree-d5bf0f50\",\"name\":\"IGlobalFree\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGlobalFree\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGlobalFree

IGlobalFree is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 434) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM#L434) |
| Lines | 434-502 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGlobalFree,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	IGlobalFree,<PUBLIC,FAR>
	parmW   handle

; if you add any local params or make this nogen or something similar,
; the references to [bp][-2] to access DS on stack will need to change!

cBegin
	GENTER32			; About to modify memory arena
	mov	es, di			; We may be freeing what is in ES
	xor	ax,ax			; In case handle = 0.
	mov	dx,handle
	or	dx,dx
	jz	short nothing_to_free
;
; Does this thing have any ring bits or LDT bit?  If not, then it
; could be a selector incorrectly converted to a handle.
;
	test	dl,7
	jnz	SHORT @F
if KDEBUG
	Trace_Out "GlobalFree:"
	push	seg ThisIsForTurboPascal
	push	offset ThisIsForTurboPascal
	cCall	OutputDebugString
	int	3
endif
	dec	dx
@@:

	push	dx
	call	pdref			; returns dx=handle, ax=selector
	pushf				; save pdref Z flag return

	cmp	ax,[bp][-2]		; Are we about to free the DS on
	jz	short yup		;  the stack and GP?
	cmp	dx,[bp][-2]
	jnz	short nope
yup:	xor	dx,dx			; Yup, zero DS image on stack...
	mov	[bp][-2],dx
nope:
	popf				; flags from pdref, Z set if discarded
	pop	dx

	jz	@f			; discarded can be freed, but has
					;   no arena pointer
	or	esi, esi		; Handle invalid if arena ptr = 0
	jz	nothing_to_free
@@:

if KDEBUG
	test	dl, GA_FIXED
	jnz	short freeo
	or	ch,ch			; Debugging check for count underflow
	jz	short freeo
	pushad
	xor	bx,bx
	kerror	ERR_GMEMUNLOCK,<GlobalFree: freeing locked object>,bx,handle
	popad
freeo:
endif

	xor	cx,cx			; Dont check owner field
	call	gfree

nothing_to_free:
	CheckHeap   GlobalFree
	GLEAVE32

cEnd
```
## Description

- **Inferred:** 69 lines of masm-win assembly. The body contains 3 call/jump instructions and references 11 registers.
- Calls: OutputDebugString, pdref, gfree.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `handle` | `WORD` | **Inferred:** declared with `parmW   handle`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 8 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 8 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BP, BX, CH, CX, DI, DL, DS, DX, ES, ESI |
| Push / pop | 5 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GlobalDOSFree](/functions/win31-core-kernel/globaldosfree-0a27cf75) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1788 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 71 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1491 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 12 | import | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 251 | call | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 476 | call | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 681 | call | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 834 | call | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 841 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 23 | import | confirmed (ambiguous name) |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 509 | call | confirmed (ambiguous name) |
| [iterated_data_seg](/functions/win31-core-kernel/iterated-data-seg-0b0158c0) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1161 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 51 | import | confirmed (ambiguous name) |
| [MyFree](/functions/win31-core-kernel/myfree-59c0f13d) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 410 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1788
	parmW	handle
cBegin
	cCall	IGlobalFree,<handle>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 71
externFP lstrlen
externFP IGlobalAlloc
externFP IGlobalFree
externFP IGlobalRealloc
externFP LoadModule
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1491

ife ROM
	cCall	IGlobalFree,<hLoadBlock>
	mov	hLoadBlock,ax
else
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 12

externFP IGlobalAlloc
externFP IGlobalFree
externFP FarSetOwner
externFP Int21Handler
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 251
	push	ax
	SetKernelDSNRes			; DS may be = pseg, prevent
	cCall	IGlobalFree,<pseg>	 ;  GP faults in pmode.
	pop	ax
	jmp	reexit
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 476
;	pop	ds
	cCall	IGlobalUnlock,<hBlock>
	cCall	IGlobalFree,<hBlock>
	mov	hBlock, 0
	jmps	no_gang_load
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 681
	cmp	ax,winVer
	jbe	@F
	cCall	IGlobalFree,<pseg>
	mov	ax, LME_VERS
	jmp	reexit
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 834
leh_slow:
	krDebugOut	DEB_WARN, "FastLoad area ignored due to incorrect segment flags"
	cCall	IGlobalFree,<hBlock>	; yes - free it, force slow-load
	mov	hBlock, 0
@@:
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 841
	jae	noFree			; Success, return memory block in bx
	push	ax
	cCall	IGlobalFree,<hBlock>
	pop	ax
noFree:
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 23


externFP IGlobalFree
externFP IGlobalAlloc
externFP IGlobalReAlloc
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 509
	jcxz	no_hrleseg
	push	ax
	cCall	IGlobalFree,<hrleseg>
	pop	ax
no_hrleseg:
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1161
	push	cx
	smov	ds,0
	cCall	IGlobalFree,<temp_buf>
	pop	cx
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 51

externFP IGlobalAlloc
externFP IGlobalFree
;externFP IGlobalLock
externFP IGlobalUnfix
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 410
endif
mf2:
	cCall	IGlobalFree,<hseg>
mf3:
cEnd
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 457 | call | confirmed |
| [pdref](/functions/win31-core-kernel/pdref-c041c1de) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 464 | call | confirmed |
| [gfree](/functions/win31-core-kernel/gfree-831df788) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 496 | call | confirmed |

## Related functions

- [CheckMem](/functions/win31-core-kernel/checkmem-5880fa20) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-c5e68a59) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-a0f4b410) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ab6ae873) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-9df1f0e0) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fa2015e1) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-0e2e8496) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-6d0ed2ee) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-1cf8d8f3) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-476185f7) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-ece75b94) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-039ba09c) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-2fcb9ae5) — WIN31/CORE/KERNEL/3GINTERF.ASM

There are 22 more functions in [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
