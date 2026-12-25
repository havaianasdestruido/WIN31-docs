---
title: "gfreeall (KERNEL) (3GMEM.ASM)"
description: "gfreeall is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 1122) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gfreeall"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gfreeall-6663ebd2"
sidebar_label: "gfreeall"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gfreeall is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 1122) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gfreeall (KERNEL) (3GMEM.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gfreeall, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gfreeall-6663ebd2\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gfreeall-6663ebd2\",\"name\":\"gfreeall\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gfreeall\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gfreeall

gfreeall is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 1122) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMEM.ASM#L1122) |
| Lines | 1122-1173 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gfreeall,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gfreeall,<PUBLIC,NEAR>
cBegin	nogen

	mov	esi,[di].phi_first	; ES:DI points to first arena entry
	mov	cx,[di].hi_count	; CX = #entries in the arena
free_all_objects:
	push	cx
	call	free_object		; Free object if matches owner
	pop	cx
	mov	esi,ds:[esi].pga_next	; Move to next block
	loop	free_all_objects

; may go extra times, as CX does not track coalescing done by gfree,
;  but no big whoop


	push	ax
	push	ebx
	push	edi
	CheckKernelDS	FS
	ReSetKernelDS	FS
	movzx	ecx, SelTableLen
	shr	ecx, 2
	mov	edi, SelTableStart
	mov	esi, edi
	smov	es, ds
	UnSetKernelDS	FS
free_all_handles_loop:
	movzx	eax, dx
	repne scas	dword ptr es:[edi]	; Isn't this easy?
	jne	short we_be_done
	lea	eax, [edi-4]
	sub	eax, esi
	shl	ax, 1
	or	al, SEG_RING

	lar	ebx, eax
	test	bh,DSC_PRESENT			; segment present?
	jnz	short free_all_handles_loop	; yes, not a handle
	test	ebx,DSC_DISCARDABLE SHL 16	; discardable?
	jz	short free_all_handles_loop	; no, nothing to free
	cCall	FreeSelArray,<ax>
	mov	dword ptr [edi-4], 0		; Remove owner from table
	jmps	free_all_handles_loop
we_be_done:
	pop	edi
	pop	ebx
	pop	ax

gfreeall_done:
	ret
cEnd	nogen
```
## Description

- **Inferred:** 52 lines of masm-win assembly. The body contains 2 call/jump instructions and references 13 registers.
- Calls: free_object, FreeSelArray.

### Parameters

This definition takes no parameters.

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

**Inferred:** 4 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BH, CX, DI, DS, DX, EAX, EBX, ECX, EDI, ES, ESI |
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
| [free_object](/functions/win31-core-kernel/free-object-bcc1b142) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1129 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1163 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-950da30e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-5d93d661) — WIN31/CORE/KERNEL/3GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) — WIN31/CORE/KERNEL/3GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) — WIN31/CORE/KERNEL/3GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-2846433f) — WIN31/CORE/KERNEL/3GMEM.ASM
- [object_discarded](/functions/win31-core-kernel/object-discarded-fc16c022) — WIN31/CORE/KERNEL/3GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-bcc1b142) — WIN31/CORE/KERNEL/3GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-66f3f12e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-ca9c9b24) — WIN31/CORE/KERNEL/3GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
