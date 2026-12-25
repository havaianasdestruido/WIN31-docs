---
title: "IFreeResource (KERNEL)"
description: "IFreeResource is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 606) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IFreeResource"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/ifreeresource-e1d30ba3"
sidebar_label: "IFreeResource"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IFreeResource is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 606) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IFreeResource (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IFreeResource, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ifreeresource-e1d30ba3\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ifreeresource-e1d30ba3\",\"name\":\"IFreeResource\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IFreeResource\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IFreeResource

IFreeResource is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 606) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/RESAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RESAUX.ASM#L606) |
| Lines | 606-679 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IFreeResource,<PUBLIC,FAR>,<ds,si>
```
## Full definition

```nasm
cProc	IFreeResource,<PUBLIC,FAR>,<ds,si>
	parmW   hres
cBegin
	mov	ax,hres			; Get segment address of resource
	or	ax,ax
	jz	frxj
	cCall	MyLock,<ax>
	or	ax,ax			; Discarded or invalid handle?
	jnz	fr0a			; No, continue
	mov	bx,hres

	test	bl,GA_FIXED
	jnz	fr2			; Return NULL
	HtoS	bx			; Fix RPL so we can do LAR
	lar	cx, bx
	jnz	fr2			; LAR failed, return NULL
	test	ch, 80h			; Present?
	jnz	fr2			;  yes, return NULL
	lsl	cx, bx			; Get owner
	mov	ds, cx
	jmps	fr0b
frxj:
	jmps	frx

fr0a:
	cCall	GetOwner,<ax>
	mov	ds,ax
	xor	ax,ax

fr0b:
	cmp	ds:[ne_magic],NEMAGIC	; Is it an exe header?
	jne	fr1			; No, just free the handle
	mov	bx,ds:[ne_rsrctab]
	cmp	ds:[ne_restab],bx	; Is there a resource table?
	je	fr1			; No, just free the handle
	mov	dx,hres
	add	bx,SIZE NEW_RSRC	; Point to first resource type
frloop0:
	cmp	ds:[bx].rt_id,ax	; End of table?
	je	fr1			; Yes, just free the handle
	mov	cx,ds:[bx].rt_nres
	add	bx,SIZE RSRC_TYPEINFO	; Point to first resource of this type
frloop:
	cmp	ds:[bx].rn_handle,dx	; Is this the one?
	je	fr0			; Yes, go decrement usage count
	add	bx,SIZE RSRC_NAMEINFO	; No, point to next resource
	loop	frloop			; Any more resources for this type?
	jmps	frloop0			; No, advance to next type
fr0:
	cmp	ds:[bx].rn_usage,ax	; Already zero?
	je	fr1a			; Yes, then free this resource now
	dec	ds:[bx].rn_usage	; Decrement use count
	jg	frx			; Positive means still in use
	test	ds:[bx].rn_flags,RNDISCARD  ; Discardable?
	jnz	fr2			; Yes, let discard logic toss it
fr1a:
	mov	ds:[bx].rn_handle,ax	; o.w. free memory now
	and	byte ptr ds:[bx].rn_flags,not RNLOADED	; Mark not loaded
if ROM
	mov	ax,ds:[bx].rn_flags		; If the resource is in ROM,
	and	ax,RNINROM OR RNPURE OR RNCOMPR ;   uncompressed, and pure,
	cmp	ax,RNINROM OR RNPURE		;   only it's selector needs
	jnz	fr1				;   to be freed
	cCall	FreeSelector,<hres>
	jmps	frxx
endif
fr1:
	cCall	GlobalFree,<hres>	; Free global object
fr2:
	mov	hres,ax
frx:
	mov	ax,hres 		; Return zero if freed, hres o.w.
frxx:
cEnd
```
## Description

- **Inferred:** 74 lines of masm-win assembly. The body contains 2 call/jump instructions and references 8 registers.
- Calls: MyLock, GetOwner.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hres` | `WORD` | **Inferred:** declared with `parmW   hres`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 17 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 17 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BL, BX, CH, CX, DS, DX, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 612 | call | confirmed |
| [GetOwner](/functions/win31-core-kernel/getowner-2f077880) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 631 | call | confirmed |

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
- [ISizeofResource](/functions/win31-core-kernel/isizeofresource-75370919) — WIN31/CORE/KERNEL/RESAUX.ASM
- [DefaultResourceHandler](/functions/win31-core-kernel/defaultresourcehandler-ef8ad38d) — WIN31/CORE/KERNEL/RESAUX.ASM
- [DefROMResHandler](/functions/win31-core-kernel/defromreshandler-afd202d4) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ILoadResource](/functions/win31-core-kernel/iloadresource-ee079cf4) — WIN31/CORE/KERNEL/RESAUX.ASM
- [GetResOrd](/functions/win31-core-kernel/getresord-f4ef41d4) — WIN31/CORE/KERNEL/RESAUX.ASM
- [OrdinalOrString](/functions/win31-core-kernel/ordinalorstring-422e77db) — WIN31/CORE/KERNEL/RESAUX.ASM
- [CmpResStr](/functions/win31-core-kernel/cmpresstr-cfd65480) — WIN31/CORE/KERNEL/RESAUX.ASM

There are 3 more functions in [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
