---
title: "LKAllocSegs (KERNEL)"
description: "LKAllocSegs is an assembly entry point in WIN31/CORE/KERNEL/LDSELF.ASM (line 480) that performs a specific step of the subsystem it belongs to."
keywords:
  - "LKAllocSegs"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lkallocsegs-17abf024"
sidebar_label: "LKAllocSegs"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LKAllocSegs is an assembly entry point in WIN31/CORE/KERNEL/LDSELF.ASM (line 480) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"LKAllocSegs (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LKAllocSegs, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lkallocsegs-17abf024\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lkallocsegs-17abf024\",\"name\":\"LKAllocSegs\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LKAllocSegs\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LKAllocSegs

LKAllocSegs is an assembly entry point in WIN31/CORE/KERNEL/LDSELF.ASM (line 480) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDSELF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDSELF.ASM#L480) |
| Lines | 480-553 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | ife ROM |
| Parser | asm |

## Signature

```nasm
cProc	LKAllocSegs,<PUBLIC,NEAR>,<si,di,ds>
```
## Full definition

```nasm
cProc	LKAllocSegs,<PUBLIC,NEAR>,<si,di,ds>
	parmW	hExe

	localW	fixed_seg
	localW	SegCount
cBegin
	mov	ds,hExe
	mov	si,ds:[ne_segtab]
	mov	di,ds:[si].ns_minalloc
	xor	ax,ax
	mov	bx,(GA_ALLOC_LOW or GA_CODE_DATA) shl 8
	cCall	IGlobalAlloc,<bx,ax,di>
	or	ax,ax
	jz	lkallocfail
	mov	fixed_seg,ax
	mov	ds:[si].ns_handle,ax
	and	byte ptr ds:[si].ns_flags,not NSLOADED
	or	byte ptr ds:[si].ns_flags,NSALLOCED

	cCall	SetOwner,<ax,ds>

	add	si,SIZE NEW_SEG1	; NRES segment
	mov	di,ds:[si].ns_sector
	mov	SegCount, 0		; NRES and MISC segments

;;	  SetKernelDS	  es
;;	  cmp	  fWinX,0
;;	  UnSetKernelDS   es
;;	  je	  lk1
;;	  mov	  di,ds:[si].ns_cbseg
;;	  xchg	  ds:[si].ns_minalloc,di
;;	  xchg	  ds:[si].ns_sector,di
;;lk1:

SegLoop:
	inc	SegCount
	xor	ax,ax
	mov	bh,GA_DISCARDABLE + GA_SHAREABLE + GA_CODE_DATA
	mov	bl,GA_MOVEABLE + GA_DISCCODE
	cCall	IGlobalAlloc,<bx,ax,ax>
	or	ax,ax
	jz	lkallocfail
	mov	ds:[si].ns_handle,ax	; Handle into seg table
	and	byte ptr ds:[si].ns_flags,not NSLOADED
	or	byte ptr ds:[si].ns_flags,NSALLOCED
	mov	bx,ax			; put handle into base register
	smov	es,ds
	call	set_discarded_sel_owner
	smov	es,0
	mov	bx,ds:[si].ns_sector	; Save MiscCode sector
	add	si,SIZE NEW_SEG1	; Next segment
	cmp	SegCount, 2
	jnz	SegLoop


; Allocate fixed block for kernel's data segment

	push	bx			; Save MisCode sector
	mov	bx,ds:[si].ns_minalloc
	xor	ax,ax
	cCall	IGlobalAlloc,<ax,ax,bx>
	pop	bx
	or	ax,ax
	jz	lkallocfail
	mov	ds:[ne_pautodata], si
	mov	ds:[si].ns_handle,ax
	and	byte ptr ds:[si].ns_flags,not NSLOADED
	or	byte ptr ds:[si].ns_flags,NSALLOCED

	cCall	SetOwner,<ax,ds>

	mov	ax,di			; Return offset to NR segment
lkallocfail:
cEnd
```
## Description

- **Inferred:** 74 lines of masm-win assembly. The body contains 6 call/jump instructions and references 8 registers.
- Calls: IGlobalAlloc, SetOwner, set_discarded_sel_owner.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hExe` | `WORD` | **Inferred:** declared with `parmW	hExe`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 4 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BH, BL, BX, DI, DS, ES, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 264 | import | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 895 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 264
ife ROM
externNP SwitchToPMODE
externNP LKAllocSegs
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 895
; Allocate memory for kernel segments

	cCall	LKAllocSegs,<es>
	mov	oNRSeg,ax
	mov	oMSeg, bx		; Misc segment
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 491 | call | confirmed |
| [SetOwner](/functions/win31-core-kernel/setowner-14ee9178) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 499 | call | confirmed |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 519 | call | confirmed |
| [set_discarded_sel_owner](/functions/win31-core-kernel/set-discarded-sel-owner-2fb43639) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 527 | call | confirmed |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 540 | call | confirmed |
| [SetOwner](/functions/win31-core-kernel/setowner-14ee9178) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 549 | call | confirmed |

## Related functions

- [FarEntProcAddress](/functions/win31-core-kernel/farentprocaddress-a61eaff2) — WIN31/CORE/KERNEL/LDSELF.ASM
- [AppLoaderEntProcAddress](/functions/win31-core-kernel/apploaderentprocaddress-e1df9adf) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarFindOrdinal](/functions/win31-core-kernel/farfindordinal-9c60f4bf) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarLoadSegment](/functions/win31-core-kernel/farloadsegment-c090f7ec) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarAllocSeg](/functions/win31-core-kernel/farallocseg-be1451a4) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarDeleteTask](/functions/win31-core-kernel/fardeletetask-2069ec67) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarUnlinkObject](/functions/win31-core-kernel/farunlinkobject-0b6526cb) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyLower](/functions/win31-core-kernel/farmylower-0874c0e0) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyUpper](/functions/win31-core-kernel/farmyupper-822f356e) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyAlloc](/functions/win31-core-kernel/farmyalloc-8cfdd79c) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyAllocLinear](/functions/win31-core-kernel/farmyalloclinear-10933a43) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyLock](/functions/win31-core-kernel/farmylock-dace122d) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyFree](/functions/win31-core-kernel/farmyfree-9b803853) — WIN31/CORE/KERNEL/LDSELF.ASM
- [Far_genter](/functions/win31-core-kernel/far-genter-c610e393) — WIN31/CORE/KERNEL/LDSELF.ASM
- [Far_lalign](/functions/win31-core-kernel/far-lalign-cd46c18d) — WIN31/CORE/KERNEL/LDSELF.ASM
- [Far_lrepsetup](/functions/win31-core-kernel/far-lrepsetup-d9b73cc8) — WIN31/CORE/KERNEL/LDSELF.ASM

There are 2 more functions in [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
