---
title: "greserve (KERNEL) (3GMOREME.ASM)"
description: "greserve is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 291) that performs a specific step of the subsystem it belongs to."
keywords:
  - "greserve"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/greserve-56a6fbb2"
sidebar_label: "greserve"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"greserve is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 291) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"greserve (KERNEL) (3GMOREME.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"greserve, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/greserve-56a6fbb2\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/greserve-56a6fbb2\",\"name\":\"greserve\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"greserve\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# greserve

greserve is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 291) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMOREME.ASM#L291) |
| Lines | 291-362 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	greserve,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	greserve,<PUBLIC,FAR>		; FAR because of the gcompact below
	localD	new_size
cBegin
	GENTER32
	ReSetKernelDS	FS

	movzx	eax, ax
	shl	eax, 5			; convert to bytes and double
	cmp	eax, 020000h		; if >= 128k, THAT'S ENOUGH!
	jb	short no_extra		;   So there, Mr EXCEL!
	mov	eax, 020000h

no_extra:
	add	eax,GA_ALIGN_BYTES
	and	al,GA_MASK_BYTES

	mov	new_size,eax
	mov	ebx,eax
	mov	eax, ds:[di].phi_last
	mov	eax, ds:[eax].pga_address
	sub	eax,ebx			; Address of new gi_reserve
	cmp	ebx, [di].gi_reserve	; New value <= old?
	ja	short @F
	jmp	new_okay
@@:
if KDEBUG
	mov	ecx, ebx
	shr	ecx, 16
	krDebugOut <DEB_TRACE OR DEB_KrMemMan>, "greserve: #cx#BX bytes"
endif

	call	will_gi_reserve_fit
	jnc	short new_okay

	mov	edx, new_size
	call	GrowHeap
	jc	short try_compacting
	mov	eax, ds:[di].phi_last
	mov	eax, ds:[eax].pga_address
	sub	eax, new_size
	call	will_gi_reserve_fit
	jnc	short new_okay

try_compacting:
	push   	eax			; Must be junk in the way!
	push	edx
	mov	edx,new_size
	call	gcompact		; Try compacting to get new reserve
	mov	ecx, new_size
	call	guncompact		; slide stuff down after compact
	pop	edx
	pop	eax
	call	will_gi_reserve_fit
	jnc	short new_okay

will_not_fit:
if KDEBUG
	krDebugOut DEB_ERROR, "greserve doesn't fit"
endif
	xor	ax,ax
	jmps	gr_exit

new_okay:
	mov	word ptr [di].gi_disfence_lo,ax
	shr	eax, 16
	mov	word ptr [di].gi_disfence_hi,ax
	mov	edx,new_size
	mov	[di].gi_reserve,edx
gr_exit:
	GLEAVE32
	UnSetKernelDS	FS
cEnd
```
## Description

- **Inferred:** 72 lines of masm-win assembly. The body contains 6 call/jump instructions and references 10 registers.
- Calls: will_gi_reserve_fit, GrowHeap, gcompact, guncompact.

### Parameters

This definition takes no parameters.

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
| Registers referenced | AL, AX, BX, CX, DI, DS, EAX, EBX, ECX, EDX |
| Push / pop | 2 / 2 |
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
| [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 322 | call | confirmed |
| [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 326 | call | confirmed |
| [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 331 | call | confirmed |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 338 | call | confirmed |
| [guncompact](/functions/win31-core-kernel/guncompact-8c5eb459) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 340 | call | confirmed |
| [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 343 | call | confirmed |

## Related functions

- [genter](/functions/win31-core-kernel/genter-fd4a2bd4) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gleave](/functions/win31-core-kernel/gleave-b0c9eb10) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gavail](/functions/win31-core-kernel/gavail-79947fae) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gnotify](/functions/win31-core-kernel/gnotify-66132465) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [MemoryFreed](/functions/win31-core-kernel/memoryfreed-fd80bf71) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-19349741) — WIN31/CORE/KERNEL/3GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
