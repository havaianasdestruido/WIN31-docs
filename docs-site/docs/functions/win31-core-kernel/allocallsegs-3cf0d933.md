---
title: "AllocAllSegs (KERNEL)"
description: "AllocAllSegs is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 1405) that creates or allocates an object. Signature, definition, callers and…"
keywords:
  - "AllocAllSegs"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/allocallsegs-3cf0d933"
sidebar_label: "AllocAllSegs"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"AllocAllSegs is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 1405) that creates or allocates an object. Signature, definition, callers and\\u2026\",\"headline\":\"AllocAllSegs (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"AllocAllSegs, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/allocallsegs-3cf0d933\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/allocallsegs-3cf0d933\",\"name\":\"AllocAllSegs\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"AllocAllSegs\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# AllocAllSegs

AllocAllSegs is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 1405) that creates or allocates an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDSEG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDSEG.ASM#L1405) |
| Lines | 1405-1626 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	AllocAllSegs,<NEAR,PUBLIC>,<si,di,ds>
```
## Full definition

```nasm
cProc	AllocAllSegs,<NEAR,PUBLIC>,<si,di,ds>
	parmW   hexe
	localW  cSegs
	localD	hugeLen			; cum length of huge segment
	localW	hugeIndex		; index of first segment of huge
	localW	hugeOffs		; offset of first segment desc of huge
	localW	hugeCnt			; segments making up huge seg
	localW	hugeFlags		; flags of huge segment (needed?)

cBegin
	call	MapDStoDATA
	ReSetKernelDS
	mov	es,hexe
	mov	si,es:[ne_segtab]
	xor	di,di
	mov	cSegs,di
	inc	di
	cmp     es:[ne_usage],di
	je	paloop
	mov	si,es:[ne_pautodata]
	and	byte ptr es:[si].ns_flags,not NSALLOCED+NSLOADED
	mov     di,es:[si].ns_handle
	cCall	FarAllocSeg,<essi>
	or	ax,ax
	jz	aa_nomem
	inc	cSegs
outahere:
	jmp	pagood

aa_nomem:
	mov	es,hexe
	or      byte ptr es:[si].ns_flags,NSALLOCED+NSLOADED
	mov     es:[si].ns_handle,di
	jmp	pafail3

paloop:
	cmp	di,es:[ne_cseg]
	jbe	more_to_go
	jmp	pagood

more_to_go:

	mov	bx,es:[si].ns_flags
	test	bl,NSPRELOAD		; Are we preloading?
	jz	not_preload
	test	bl,NSDATA		; Preload data although moveable
	jnz	paalloc
if ROM
	test	bh,(NSINROM SHR 8)	; Segment in ROM?
	jz	@f
	test	bl,NSLOADED		;   Yes, is it already 'loaded'?
	jnz	set_rom_owner		;   Yes, just need to set owner
@@:
endif
	test	bl,NSMOVE		; Fixed segment?
	jz	paalloc			; Yes, allocate segment
not_preload:

if ROM
	test	bh,(NSINROM SHR 8)	; Segment in ROM?
	jz	@f
if KDEBUG
	test	bl,NSDATA		; (non-preload data segments in ROM
	jz	not_rom_data		;   haven't been tested)
int 3
not_rom_data:
endif
	test	bl,NSLOADED		;   Yes, already 'loaded'?
	jnz	set_rom_owner		;   Yes, just need to set owner
@@:
endif
	test	bl,NSALLOCED		; Already allocated?
	jnz	panext			; Yes, then nothing to do
	test	bl,NSMOVE		; Fixed segment?
	jz	panext			; Yes, then nothing to do

	xor	cx,cx			; No, allocate zero length
	push	es			; object so that we guarantee
	cCall	FarMyAlloc,<bx,cx,cx>	; we will have a handle.
	pop	es
	or	dx,dx			; Fail if we cant get a handle
	jz	pafail
if ROM

; If this segment gets loaded from ROM, change the segment handle
; to be the one that was used to fix-up the ROM code segments.	This
; is the value of ns_sector in the segment table.

	test	byte ptr es:[si].ns_flags+1,(NSINROM SHR 8)
	jz	not_a_rom_seg
	mov	bx,es:[si].ns_sector
	test	dl,GA_FIXED
	jnz	sa_fixed
	StoH	bx
sa_fixed:
	cCall	ChangeROMHandle,<dx,bx>
	mov	dx,bx
not_a_rom_seg:
endif
	mov	es:[si].ns_handle,dx	; Handle into seg table
	and	byte ptr es:[si].ns_flags,not NSLOADED
	or	byte ptr es:[si].ns_flags,NSALLOCED

	mov	bx,dx			; put handle into base register
	call	set_discarded_sel_owner
	jmps	panext

if ROM
set_rom_owner:
	cCall	FarSetROMOwner,<es:[si].ns_handle,es>
	jmps	panext
endif

paalloc:

	cmp	es:[si].ns_minalloc, 0
	jnz	paalloc_fer_shure
	jmps	PAHugeAlloc

paalloc_fer_shure:
	cCall	FarAllocSeg,<essi>
	or	ax,ax
	jz	pafail
	inc	cSegs
panext:
	add	si,size NEW_SEG1
	inc	di
	jmp	paloop

; only gets here if not enough memory, free up all previous segments

pafail:
	mov	si,es:[ne_segtab]
	mov	cx,es:[ne_cseg]
pafail1:
	push	cx
	mov	cx,es:[si].ns_handle
	jcxz	pafail2
	push	es
				;Need to handle freeing huge segments!!!
	cCall	FarMyFree,<cx>
	pop	es
	mov	es:[si].ns_handle, 0	; Necessary for EntProcAddress
pafail2:
	and	byte ptr es:[si].ns_flags,not (NSALLOCED+NSLOADED)
	add	si,size NEW_SEG1
	pop	cx
	loop	pafail1
pafail3:
	mov	cSegs,-1
	jmp	pagood

PAHugeAlloc:
	; at this point, es:si -> current seg record
	; di is segment index (range from 1 to es:[ne_cseg])
	mov	off_hugeLen, 0
	mov	seg_hugeLen, 0		; init length to 0K

	mov	hugeOffs, si
	mov	hugeCnt, 1
	mov	ax, es:[si].ns_flags
	or      ax, NSHUGESEG
	mov	hugeFlags, ax
PAHugeLoop:
	mov	ax, es:[si].ns_minalloc	; add current segment to group
	cmp	ax, 1
	sbb	dx, dx
	neg	dx
	add	off_hugeLen, ax
	adc     seg_hugeLen, dx
	or	es:[si].ns_flags, NSHUGESEG

	cmp	es:[si].ns_minalloc, 0	;
	jnz	PAHugeEndLoop

	cmp	di, es:[ne_cseg]
	jae	PAHugeEndLoop

	mov	ax, si
	add	ax, size NEW_SEG1
	cmp	ax, es:[ne_pautodata]
	jz	PAHugeEndLoop

	mov	ax, hugeFlags		; do flags have to be identical?
	cmp	ax, es:[si].ns_flags
	jnz	PAHugeEndLoop

	inc	hugeCnt
	inc	di
	add	si, size NEW_SEG1
	jmp	PAHugeLoop

PAHugeEndLoop:
	inc	di
	push	es
	or	hugeFlags, NSMOVE
	cCall	FarMyAllocLinear, <hugeFlags, hugeLen>
	pop	es
	or	ax, ax			; check for error
	jnz	Not_pafail
	jmp	pafail
Not_pafail:

	mov	si, hugeOffs		; fix up segment(s)
	and	es:[si].ns_flags, NOT NSHUGESEG
PAHugeSegLoop:
	mov	es:[si].ns_handle, dx
	and	byte ptr es:[si].ns_flags, not NSLOADED
	or	byte ptr es:[si].ns_flags, NSALLOCED
	cCall	FarSetOwner, <ax, es>
	add	si, size NEW_SEG1
	add	dx, __AHINCR
	dec	hugeCnt
	jnz	PAHugeSegLoop

	; continue with rest of allocations

	jmp	paloop

pagood:
	mov	ax,cSegs
cEnd
```
## Description

- **Inferred:** 222 lines of masm-win assembly. The body contains 10 call/jump instructions and references 11 registers.
- Calls: MapDStoDATA, AllocSeg, MyAlloc, ChangeROMHandle, set_discarded_sel_owner, SetROMOwner, MyFree, MyAllocLinear, SetOwner.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hexe` | `WORD` | **Inferred:** declared with `parmW   hexe`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 36 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instruction found).

### Complexity

**Inferred:** 36 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | NEAR, PUBLIC |
| Registers referenced | AX, BH, BL, BX, CX, DI, DL, DS, DX, ES, SI |
| Push / pop | 4 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 133 | import | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1442 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1993 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 133
externNP IncExeUsage
externNP DecExeUsage
externNP AllocAllSegs
externNP PreloadResources
externNP StartProcAddress
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1442
	push	es
	mov	es:[ne_usage],1
	cCall	AllocAllSegs,<es>	; AX is count of segs
	pop	es
	mov	es:[ne_usage],8000h
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1993
	mov	di,ax
	cCall	IncExeUsage,<si>
	cCall	AllocAllSegs,<si>	; Can we get memory?
	inc	ax
	jnz	@F
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MapDStoDATA](/functions/win31-core-kernel/mapdstodata-6556c52a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1415 | call | confirmed |
| [AllocSeg](/functions/win31-core-kernel/allocseg-1e9ee88f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1427 | call | confirmed |
| [MyAlloc](/functions/win31-core-kernel/myalloc-d1894915) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1483 | call | confirmed |
| [ChangeROMHandle](/functions/win31-core-kernel/changeromhandle-e61822ac) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1500 | call | confirmed |
| [set_discarded_sel_owner](/functions/win31-core-kernel/set-discarded-sel-owner-2fb43639) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1509 | call | confirmed |
| [SetROMOwner](/functions/win31-core-kernel/setromowner-d92b630a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1514 | call | confirmed |
| [AllocSeg](/functions/win31-core-kernel/allocseg-1e9ee88f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1525 | call | confirmed |
| [MyFree](/functions/win31-core-kernel/myfree-59c0f13d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1545 | call | confirmed |
| [MyAllocLinear](/functions/win31-core-kernel/myalloclinear-867f7c2a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1601 | call | confirmed |
| [SetOwner](/functions/win31-core-kernel/setowner-14ee9178) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1614 | call | confirmed |

## Related functions

- [AllocSeg](/functions/win31-core-kernel/allocseg-1e9ee88f) — WIN31/CORE/KERNEL/LDSEG.ASM
- [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) — WIN31/CORE/KERNEL/LDSEG.ASM
- [SegLoad](/functions/win31-core-kernel/segload-918fd39e) — WIN31/CORE/KERNEL/LDSEG.ASM
- [badsegread](/functions/win31-core-kernel/badsegread-8c681e4e) — WIN31/CORE/KERNEL/LDSEG.ASM
- [iterated_data_seg](/functions/win31-core-kernel/iterated-data-seg-0b0158c0) — WIN31/CORE/KERNEL/LDSEG.ASM
- [PatchCodeHandle](/functions/win31-core-kernel/patchcodehandle-9b493458) — WIN31/CORE/KERNEL/LDSEG.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
