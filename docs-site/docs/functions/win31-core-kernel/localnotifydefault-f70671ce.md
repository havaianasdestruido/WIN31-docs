---
title: "LocalNotifyDefault (KERNEL)"
description: "LocalNotifyDefault is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 954) that performs a specific step of the subsystem it belongs to."
keywords:
  - "LocalNotifyDefault"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/localnotifydefault-f70671ce"
sidebar_label: "LocalNotifyDefault"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LocalNotifyDefault is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 954) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"LocalNotifyDefault (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LocalNotifyDefault, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/localnotifydefault-f70671ce\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/localnotifydefault-f70671ce\",\"name\":\"LocalNotifyDefault\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LocalNotifyDefault\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LocalNotifyDefault

LocalNotifyDefault is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 954) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LINTERF.ASM#L954) |
| Lines | 954-1059 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	LocalNotifyDefault,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	LocalNotifyDefault,<PUBLIC,FAR>,<si,di>
	parmW   msg
	parmW	handle		; or largest free block
	parmW   arg1
cBegin
	mov	ax,msg
	or	ax,ax
	jnz	dlnexit1
	cCall	GlobalHandle,<ds>
	or	ax,ax
	jz	dlnexit1
			; Fix for FORMBASE who uses a fixed
			; segment for a local heap.  This blows
			; up if we cause the calling segment
			; to be discarded since the DS saved by
			; Local???? is a fixed segment which
			; SearchStack can't handle.  Confused?
			; This was not a problem in 2.x because
			; 2.x failed to grow a fixed object.
			; Using a fixed segment for a local heap
			; is not valid and this is really a problem
			; with FORMBASE.
	mov	si,ax
	cCall	GlobalFlags,<si>	; Get flags
	xchg	ah, al
	push	ax
	cCall	GlobalSize,<si>
	sub	ax, handle		; Temorarily subtract out largest free
	pop	bx			; Get flags in BX
	xor	cx,cx
	add	ax,arg1
	adc	dx,cx			; Fail if DS attempts to grow
	jnz	dln_too_large		;  beyond 64k.
	add	ax,18h			; since li_extra isn't guaranteed
	adc	dx,cx
	jnz	dln_too_large
	add	ax,[di].li_extra
	adc	dx,cx			; Fail if DS attempts to grow
	jnz	@F			;  beyond 64k.
	add	ax, handle		; add back largest free
	adc	dx, cx
	jnz	@F
	cmp	ax,0FFF0h
	jbe	dln0
@@:	mov	ax,0FFF0h
	xor	dx,dx
	jmps	dln0
dln_too_large:
	xor	ax,ax
dlnexit1:
	jmp	dlnexit
dln0:
	test	si,GA_FIXED		; Is DS fixed?
	jnz	dln1			; Yes, must grow in place
	cmp	bh,1			; No, is lock count 1?
	jne	dln1			; No must grow in place if locked
	or	cl,GA_MOVEABLE		; Yes, okay to move even though locked
dln1:
	push	bx
grow_DS:
	cCall	GlobalReAlloc,<si,dxax,cx>
	pop	bx
	jcxz	dlnexit
	push	bx
	cCall	GlobalSize,<ax>

	or	dx,dx			; Did we get rounded up >= 64K?
	jz	@F			; No, OK
	mov	ax,0FFFFh		 ; This only happens under 386pmode
@@:
	mov	bx,ax
	sub	bx,la_freefixedsize
	and	bl,LA_MASK
	mov	di,ds:[pLocalHeap]
	mov	si,[di].hi_last
	mov	[bx].la_next,bx
	mov	[bx].la_prev,si
	or	byte ptr [bx].la_prev,LA_BUSY
	mov	[si].la_next,bx

; Maintain the free list.

	mov	ax,[si].la_free_prev
	mov	[bx].la_free_prev,ax
	mov	[bx].la_free_next,bx
	mov	[bx].la_size,WORD PTR la_freefixedsize
	push	si
	mov	si,ax
	mov	[si].la_free_next,bx
	pop	si

	mov	[di].hi_last,bx
	inc	[di].hi_count
	mov	bx,si
	call	lfree

;   Don't do this... (bobgu 8/4/87)
;	stc
;	call	lalign
;	call	lcompact

	mov	ax,1
	pop	bx
	mov	ax,1
dlnexit:
cEnd
```
## Description

- **Inferred:** 106 lines of masm-win assembly. The body contains 1 call/jump instructions and references 12 registers.
- Calls: lfree.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `msg` | `WORD` | **Inferred:** declared with `parmW   msg`, a stack argument. |
| `handle` | `WORD` | **Inferred:** declared with `parmW	handle`, a stack argument. |
| `arg1` | `WORD` | **Inferred:** declared with `parmW   arg1`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 13 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 13 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AL, AX, BH, BL, BX, CL, CX, DI, DS, DX, SI |
| Push / pop | 4 / 4 |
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
| [lfree](/functions/win31-core-kernel/lfree-6860f777) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1048 | call | confirmed |

## Related functions

- [lenter](/functions/win31-core-kernel/lenter-ebbf0d6b) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lleave](/functions/win31-core-kernel/lleave-8ecaa8bb) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lhexpand](/functions/win31-core-kernel/lhexpand-68761abc) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lalign](/functions/win31-core-kernel/lalign-7c3829ac) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ldref](/functions/win31-core-kernel/ldref-725f153f) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lnotify](/functions/win31-core-kernel/lnotify-dbee786d) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalAlloc](/functions/win31-core-kernel/ilocalalloc-a98e0f72) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalFree](/functions/win31-core-kernel/ilocalfree-edcc4510) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalSize](/functions/win31-core-kernel/ilocalsize-fe548e41) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalFlags](/functions/win31-core-kernel/ilocalflags-30c6e5c1) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalLock](/functions/win31-core-kernel/ilocallock-b51ae5e1) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalLock](/functions/win31-core-kernel/ilocallock-fe961d16) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalUnlock](/functions/win31-core-kernel/ilocalunlock-9c54a027) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalUnlock](/functions/win31-core-kernel/ilocalunlock-1fc2080a) — WIN31/CORE/KERNEL/LINTERF.ASM
- [LocalHandle](/functions/win31-core-kernel/localhandle-61023b2b) — WIN31/CORE/KERNEL/LINTERF.ASM

There are 7 more functions in [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
