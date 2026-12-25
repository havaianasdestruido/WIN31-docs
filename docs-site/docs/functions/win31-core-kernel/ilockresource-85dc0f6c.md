---
title: "ILockResource (KERNEL)"
description: "ILockResource is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 461) that locks or unlocks memory. Signature, definition, callers and call…"
keywords:
  - "ILockResource"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/ilockresource-85dc0f6c"
sidebar_label: "ILockResource"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ILockResource is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 461) that locks or unlocks memory. Signature, definition, callers and call\\u2026\",\"headline\":\"ILockResource (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ILockResource, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ilockresource-85dc0f6c\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/ilockresource-85dc0f6c\",\"name\":\"ILockResource\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ILockResource\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ILockResource

ILockResource is an assembly entry point in WIN31/CORE/KERNEL/RESAUX.ASM (line 461) that locks or unlocks memory.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/RESAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/RESAUX.ASM#L461) |
| Lines | 461-557 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	ILockResource,<PUBLIC,FAR>,<si>
```
## Full definition

```nasm
cProc	ILockResource,<PUBLIC,FAR>,<si>
	parmW   hres
	localD	lpfn
cBegin
	mov	ax,hres			; Get object handle
	or	ax,ax
	jnz	short_rel
lrfail0:
	jmp	lrfail
short_rel:
	cCall	GlobalLock,<ax>		; Attempt to lock it
	jcxz	yawn
	jmp	lrx
yawn:
if ROM
	cCall	GetROMOwner,<hres>	; GlobalLock failed, is it in ROM?
	or	ax,ax
	jz	not_in_rom
	mov	dx,hres 		; It's in ROM so just return
	xor	ax,ax			;   the pointer to it
	jmp	lrx
not_in_rom:
endif
	mov	bx,hres 		; Failed, is it fixed?
	test	bl,GA_FIXED
	jnz	lrfail0			; Yes, fail all the way

	HtoS	bx
	lsl	bx, bx			; No, get the owner
	jnz	lrfail0
	mov	es,bx
	assumes es,nothing
	cmp	es:[ne_magic],NEMAGIC	; Does owner point to EXE header?
	jne	lrfail			; No, fail.
	mov	bx,es:[ne_rsrctab]	; Yes, scan resource table
	cmp	es:[ne_restab],bx	; Is there a resource table?
	je	lrfail			; No, just free the global object
	push	ds
	SetKernelDS
	pop	ds
	assumes	ds, nothing
	mov	dx,hres			; Yes, look for this handle
	add	bx,SIZE NEW_RSRC	; Point to first resource type
lrloop0:
	cmp	es:[bx].rt_id,ax	; End of table?
	je	lrfail			; Yes, just return failure
	lea	si,[bx].rt_proc		; Remember address of type proc.
	mov	cx,es:[bx].rt_nres
	add	bx,SIZE RSRC_TYPEINFO	; Point to first resource of this type
lrloop:
	cmp	es:[bx].rn_handle,dx	; Is this the one?
	je	lr3			; Yes, go see if type proc to call
	add	bx,SIZE RSRC_NAMEINFO	; No, point to next resource
	loop	lrloop			; Any more resources for this type?
	jmps	lrloop0			; No, advance to next type
lr3:
	cmp	word ptr es:[si+2],0	; Was there a proc defined for this type
	je	lrfail			; No, return failure.

if KDEBUG
	jmp	PrintInfo
PrintedInfo:
endif
	push	ds			; preserve these registers across call
	push	es
	push	bx

	mov	ax,word ptr es:[si]	; set up proc addr to call on stack
	mov	word ptr lpfn,ax
	mov	ax,word ptr es:[si]+2
	mov	word ptr lpfn+2,ax

	mov	cx,es			; cx = es for later push

	mov	ax,ss			; Zap segment registers so he can't
	mov	es,ax			; diddle DS
	mov	ds,ax

	cCall	lpfn,<dx,cx,bx> 	; Yes, call proc to reload

	xchg	ax,cx			; cx = result
	jcxz	@F			; skip lock if NULL

	cCall	GlobalLock,<cx> 	; Attempt to lock result
@@:
	pop	bx
	pop	es
	pop	ds
	jcxz	lrfail
	or	byte ptr es:[bx].rn_flags,RNLOADED  ; Mark loaded
	jmps	lrx
lrfail:					; Here to return failure.
        KernelLogError  DBF_WARNING,ERR_LOCKRES,"LockResource failed"
	xor	ax,ax
	cwd
lrx:
cEnd
```
## Description

- **Inferred:** 97 lines of masm-win assembly. The body contains 1 call/jump instructions and references 9 registers.
- Calls: GetROMOwner.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hres` | `WORD` | **Inferred:** declared with `parmW   hres`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 18 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 18 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BL, BX, CX, DS, DX, ES, SI, SS |
| Push / pop | 4 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetResOrd](/functions/win31-core-kernel/getresord-f4ef41d4) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 1104 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 1104
	push	ds		; DS not even really used probably
	cCall	MISCMapDStoDATA ; Hack, need DS pointing to something
	cCall	ILockResource,<ax> ;  with a handle
	pop	ds
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetROMOwner](/functions/win31-core-kernel/getromowner-89b7a270) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 476 | call | confirmed |

## Related functions

- [DirectResAlloc](/functions/win31-core-kernel/directresalloc-a9a37bb2) — WIN31/CORE/KERNEL/RESAUX.ASM
- [MyResAlloc](/functions/win31-core-kernel/myresalloc-d4060a7b) — WIN31/CORE/KERNEL/RESAUX.ASM
- [IAllocResource](/functions/win31-core-kernel/iallocresource-4b24283b) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ResAlloc](/functions/win31-core-kernel/resalloc-32fda479) — WIN31/CORE/KERNEL/RESAUX.ASM
- [CopyResource](/functions/win31-core-kernel/copyresource-0aad4717) — WIN31/CORE/KERNEL/RESAUX.ASM
- [ReadResource](/functions/win31-core-kernel/readresource-76ce7964) — WIN31/CORE/KERNEL/RESAUX.ASM
- [IAccessResource](/functions/win31-core-kernel/iaccessresource-5f061914) — WIN31/CORE/KERNEL/RESAUX.ASM
- [InternalAccessResource](/functions/win31-core-kernel/internalaccessresource-572f933e) — WIN31/CORE/KERNEL/RESAUX.ASM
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
