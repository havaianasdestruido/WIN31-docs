---
title: "ResAlloc (KERNEL)"
description: "ResAlloc is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 224) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ResAlloc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/resalloc-32fda479"
sidebar_label: "ResAlloc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ResAlloc is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 224) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ResAlloc (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ResAlloc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/resalloc-32fda479\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/resalloc-32fda479\",\"name\":\"ResAlloc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ResAlloc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ResAlloc

ResAlloc is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 224) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/RESAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RESAUX.ASM#L224) |
| Lines | 224-283 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	ResAlloc,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	ResAlloc,<PUBLIC,FAR>,<si,di>
	parmD   pResInfo
	parmW   fh
	parmW   isfh
	localW  hres
cBegin
	xor	ax,ax
	cCall	IAllocResource,<pResInfo,ax,ax>
	les	si,pResInfo
	mov	hres,ax			; Returns handle in AX
	mov	ax,dx			; Segment address in DX
	mov	bx,es:[ne_rsrctab]
	mov	cx,es:[bx].rs_align
	mov	dx,es:[si].rn_length
	xor	bx,bx
	cmp	hres,bx
;	jnz	ra1
	jz	rax

ra1:	shl	dx,1
	rcl	bx,1
	loop	ra1
if ROM
	test	es:[si].rn_flags,RNCOMPR	; is this a compressed ROM res?
	jz	not_rom_comp
	xor	si,si
	cCall	LZDecode,<ax,fh,si,si>		; ax=dest, fh=src
	or	ax,ax
	jz	rafail2
	jmps	ra4
not_rom_comp:
endif
	push	ds
	mov	cx,dx
	mov	si, bx			; Save hi word of length
	mov	bx,fh
	cmp	isfh,bx			; is bx a file handle?
	je	ra2			; if so, load from file
	cCall	CopyResource,<ax,bx,si,cx>
	jmps	ra3
ra2:
	cCall	ReadResource,<ax,bx,si,cx>
	jc	rafail
ra3:
	pop	ds
ra4:
	mov	ax,hres
	jmps	rax
rafail:
	mov	bx,ds
	pop	ds
rafail2:
	cCall	GlobalFree,<hres>
if KDEBUG
	xor	bx,bx
	kerror	ERR_BADRESREAD,<Unable to read resource from >,SEG_pResInfo,bx
endif
	xor	ax,ax
rax:
cEnd
```
## Description

- **Inferred:** 60 lines of masm-win assembly. The body contains 4 call/jump instructions and references 8 registers.
- Calls: IAllocResource, LZDecode, CopyResource, ReadResource.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pResInfo` | `DWORD` | **Inferred:** declared with `parmD   pResInfo`, a stack argument. |
| `fh` | `WORD` | **Inferred:** declared with `parmW   fh`, a stack argument. |
| `isfh` | `WORD` | **Inferred:** declared with `parmW   isfh`, a stack argument. |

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

**Inferred:** 8 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 1 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DefaultResourceHandler](/functions/win31-core-kernel/defaultresourcehandler-ef8ad38d) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 732 | call | confirmed |
| [DefROMResHandler](/functions/win31-core-kernel/defromreshandler-afd202d4) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 814 | call | confirmed |
| [PreloadResources](/functions/win31-core-kernel/preloadresources-49b32d66) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 1668 | call | confirmed |
| [PreloadResources](/functions/win31-core-kernel/preloadresources-49b32d66) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 1688 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 732
	inc	ax
	jz	drhx
	cCall	ResAlloc,<si,hResInfo,di,di>
	push	ax
;;;	cCall	_lclose,<di>
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 814
res_to_ram:

	cCall	ResAlloc,<es,hResInfo,ax,-1>	; has to be loaded into ram...

	push	ax
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 1668
	pop	es
	dec	cx
	cCall	ResAlloc,<essi,dx,cx>
	pop	cx
	push	ax
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 1688
	mov	bx,fh
	DOSFCALL
	cCall	ResAlloc,<essi,bx,bx>

PL_loaded:
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IAllocResource](/functions/win31-core-kernel/iallocresource-4b24283b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 231 | call | confirmed |
| [LZDecode](/functions/win31-core-kernel/lzdecode-32fa09a7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 250 | call | confirmed |
| [CopyResource](/functions/win31-core-kernel/copyresource-0aad4717) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 262 | call | confirmed |
| [ReadResource](/functions/win31-core-kernel/readresource-76ce7964) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 265 | call | confirmed |

## Related functions

- [DirectResAlloc](/functions/win31-core-kernel/directresalloc-a9a37bb2) — WIN31/CORE/KERNEL/RESAUX.ASM
- [MyResAlloc](/functions/win31-core-kernel/myresalloc-d4060a7b) — WIN31/CORE/KERNEL/RESAUX.ASM
- [IAllocResource](/functions/win31-core-kernel/iallocresource-4b24283b) — WIN31/CORE/KERNEL/RESAUX.ASM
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
- [CmpResStr](/functions/win31-core-kernel/cmpresstr-cfd65480) — WIN31/CORE/KERNEL/RESAUX.ASM

There are 3 more functions in [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
