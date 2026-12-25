---
title: "PreloadResources (KERNEL)"
description: "PreloadResources is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 1523) that performs a specific step of the subsystem it belongs to."
keywords:
  - "PreloadResources"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/preloadresources-49b32d66"
sidebar_label: "PreloadResources"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"PreloadResources is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 1523) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"PreloadResources (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"PreloadResources, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/preloadresources-49b32d66\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/preloadresources-49b32d66\",\"name\":\"PreloadResources\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"PreloadResources\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# PreloadResources

PreloadResources is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 1523) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/RESAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RESAUX.ASM#L1523) |
| Lines | 1523-1702 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	PreloadResources,<PUBLIC,NEAR>,<si,di>
```
## Full definition

```nasm
cProc	PreloadResources,<PUBLIC,NEAR>,<si,di>
	parmW   hExe
	parmW   fh
	parmW	hBlock
	parmD	FileOffset
if ROM
	parmW	selROMHdr

	localW	rtid
endif

cBegin
	mov	es,hExe
	xor	bx,bx
	mov	si,es:[bx].ne_rsrctab
	cmp	es:[bx].ne_restab,si
	jne	prnotdone
prdonej:
	jmp	prdone
ife ROM
prnextj:
	jmp	prnext
endif

prnotdone:
	mov	di,es:[si].rs_align
	add	si,SIZE new_rsrc
prtype:
	cmp	es:[si].rt_id,0
	je	prdonej
	mov	cx,es:[si].rt_nres
	mov	word ptr es:[si].rt_proc[0],codeOffset DefaultResourceHandler
	mov	word ptr es:[si].rt_proc[2],codeBase
if ROM
	mov	ax, es:[si].rt_id
	mov	rtid, ax
endif
	add	si,SIZE rsrc_typeinfo
prname:
	push	cx
	mov	ax,es:[si].rn_flags
;	cmp	word ptr es:[ne_ver],4	; Produced by version 4.0 LINK?
;	ja	prname2
;	test	ah,0Fh			; Is old discard field set?
;	jz	prname1
;	or	ax,RNDISCARD		; Yes, convert to bit
;prname1:
;	and	ax,not RNUNUSED		; Clear unused bits in 4.0 LINK files
prname2:
	or	ax,NENOTP
	errnz	<NENOTP - 8000h>
	test	es:[ne_flags],NENOTP
	jnz	prname4			; Mark as EMSable if resource belongs
	xor	ax,NENOTP		;  to a task.
prname4:
if ROM
	;   don't preload yet if ROM, but make sure that if its a patch
	;   file using a resource in ROM, the resource table gets patched...
	;

	test	es:[si].rn_flags, RNINROM or RNCOMPR
	jz	PL_not_rom_res

	cmp	selROMHdr, 0
	jz	PL_no_patch

	mov	ax, es:[si].rn_id
	push	es
	mov	es, selROMHdr

	mov	bx, es:[ne_rsrctab]
	add	bx, size NEW_RSRC
PL_patch_loop1:
	cmp	es:[bx].rt_id, 0
	jz	PL_patch_fubar
	mov	cx, es:[bx].rt_nres
	mov	dx, es:[bx].rt_id
	add	bx, size RSRC_TYPEINFO
	cmp	dx, rtid
	jz	PL_right_type
	.errnz	size RSRC_NAMEINFO - 12
	shl	cx, 2
	add	bx, cx		; nres*4
	shl	cx, 1
	add	bx, cx		; + nres*8 = nres*12
	jmp	short PL_patch_loop1
PL_right_type:
PL_patch_loop2:
	cmp	es:[bx].rn_id, ax
	jz	PL_patch_foundit
	add	bx, size RSRC_NAMEINFO
	loop	PL_patch_loop2

PL_patch_fubar:
if KDEBUG
	int	3
endif
	sub	dx, dx
	sub	ax, ax
	jmp	short PL_patch_resource

PL_patch_foundit:
	mov	ax, es:[bx].rn_flags
	mov	dx, es:[bx].rn_offset

PL_patch_resource:
	pop	es
	mov	es:[si].rn_offset, dx
	mov	es:[si].rn_flags, ax

PL_no_patch:
prnextj:
	jmp	prnext
PL_not_rom_res:
endif
	mov	es:[si].rn_flags,ax
	test	al,RNPRELOAD
	jz	prnextj

	mov	cx, seg_FileOffset
	or	cx, off_FileOffset
	jcxz	PL_file

	cmp	di, 4			; Must be at least paragraph aligned
	jb	PL_file

	push	es
	cCall	GlobalLock,<hBlock>
	cCall	AllocSelector,<dx>
	pop	es
	mov	bx,es:[si].rn_offset
	xor	dx,dx
	mov	cx,di
PL_shift:
	shl	bx,1
	rcl	dx,1
	loop	PL_shift

	sub	bx, off_FileOffset
	sbb	dx, seg_FileOffset
	push	ax
	push	es
	cCall	LongPtrAdd,<ax,cx,dx,bx>	; (cx is 0)
	pop	es
	dec	cx
	cCall	ResAlloc,<essi,dx,cx>
	pop	cx
	push	ax
	cCall	FreeSelector,<cx>
	cCall	GlobalUnlock,<hBlock>
	pop	ax
	jmps	PL_loaded

PL_file:
	mov	dx,es:[si].rn_offset
	xor	ax,ax
	mov	cx,di
PL_shift1:
	shl	dx,1
	rcl	ax,1
	loop	PL_shift1
	mov	cx,ax
	mov	ax,4200h
	mov	bx,fh
	DOSFCALL
	cCall	ResAlloc,<essi,bx,bx>

PL_loaded:
	mov	es,hExe
	mov	es:[si].rn_handle,ax
prnext:
	pop	cx
	add	si,SIZE rsrc_nameinfo
	dec	cx
	jz	prtypej
	jmp	prname
prtypej:
	jmp	prtype
prdone:
cEnd
```
## Description

- **Inferred:** 180 lines of masm-win assembly. The body contains 4 call/jump instructions and references 9 registers.
- Calls: AllocSelector, LongPtrAdd, ResAlloc.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hExe` | `WORD` | **Inferred:** declared with `parmW   hExe`, a stack argument. |
| `fh` | `WORD` | **Inferred:** declared with `parmW   fh`, a stack argument. |
| `hBlock` | `WORD` | **Inferred:** declared with `parmW	hBlock`, a stack argument. |
| `FileOffset` | `DWORD` | **Inferred:** declared with `parmD	FileOffset`, a stack argument. |
| `selROMHdr` | `WORD` | **Inferred:** declared with `parmW	selROMHdr`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 20 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 20 conditional jumps and 3 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BX, CX, DI, DX, ES, SI |
| Push / pop | 6 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 134 | import | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1854 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1856 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1863 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1865 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 134
externNP DecExeUsage
externNP AllocAllSegs
externNP PreloadResources
externNP StartProcAddress
externNP StartLibrary
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1854

if ROM
	cCall	PreloadResources,<es,ax,hBlock,FileOffset,0>
else
	cCall	PreloadResources,<es,ax,hBlock,FileOffset>
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1856
	cCall	PreloadResources,<es,ax,hBlock,FileOffset,0>
else
	cCall	PreloadResources,<es,ax,hBlock,FileOffset>
endif
	jmps	lg_gotRes
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1863
	xor	dx, dx
if ROM
	cCall	PreloadResources,<es,ax,dx,dx,dx,cx>
else
	cCall	PreloadResources,<es,ax,dx,dx,dx>
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1865
	cCall	PreloadResources,<es,ax,dx,dx,dx,cx>
else
	cCall	PreloadResources,<es,ax,dx,dx,dx>
endif
lg_gotRes:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1651 | call | confirmed |
| [LongPtrAdd](/functions/win31-core-kernel/longptradd-bbf96263) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1665 | call | confirmed |
| [ResAlloc](/functions/win31-core-kernel/resalloc-32fda479) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1668 | call | confirmed |
| [ResAlloc](/functions/win31-core-kernel/resalloc-32fda479) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1688 | call | confirmed |

## Related functions

- [DirectResAlloc](/functions/win31-core-kernel/directresalloc-a9a37bb2) — WIN31/CORE/KERNEL/RESAUX.ASM
- [MyResAlloc](/functions/win31-core-kernel/myresalloc-d4060a7b) — WIN31/CORE/KERNEL/RESAUX.ASM
- [IAllocResource](/functions/win31-core-kernel/iallocresource-4b24283b) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ResAlloc](/functions/win31-core-kernel/resalloc-32fda479) — WIN31/CORE/KERNEL/RESAUX.ASM
- [CopyResource](/functions/win31-core-kernel/copyresource-0aad4717) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ReadResource](/functions/win31-core-kernel/readresource-76ce7964) — WIN31/CORE/KERNEL/RESAUX.ASM
- [IAccessResource](/functions/win31-core-kernel/iaccessresource-5f061914) — WIN31/CORE/KERNEL/RESAUX.ASM
- [InternalAccessResource](/functions/win31-core-kernel/internalaccessresource-572f933e) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ILockResource](/functions/win31-core-kernel/ilockresource-85dc0f6c) — WIN31/CORE/KERNEL/RESAUX.ASM
- [IFreeResource](/functions/win31-core-kernel/ifreeresource-e1d30ba3) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ISizeofResource](/functions/win31-core-kernel/isizeofresource-75370919) — WIN31/CORE/KERNEL/RESAUX.ASM
- [DefaultResourceHandler](/functions/win31-core-kernel/defaultresourcehandler-ef8ad38d) — WIN31/CORE/KERNEL/RESAUX.ASM
- [DefROMResHandler](/functions/win31-core-kernel/defromreshandler-afd202d4) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ILoadResource](/functions/win31-core-kernel/iloadresource-ee079cf4) — WIN31/CORE/KERNEL/RESAUX.ASM
- [GetResOrd](/functions/win31-core-kernel/getresord-f4ef41d4) — WIN31/CORE/KERNEL/RESAUX.ASM
- [OrdinalOrString](/functions/win31-core-kernel/ordinalorstring-422e77db) — WIN31/CORE/KERNEL/RESAUX.ASM

There are 3 more functions in [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
