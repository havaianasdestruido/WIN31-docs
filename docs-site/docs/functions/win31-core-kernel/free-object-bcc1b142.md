---
title: "free_object (KERNEL) (3GMEM.ASM)"
description: "free_object is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 1000) that destroys or releases an object. Signature, definition, callers and call…"
keywords:
  - "free_object"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/free-object-bcc1b142"
sidebar_label: "free_object"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"free_object is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 1000) that destroys or releases an object. Signature, definition, callers and call\\u2026\",\"headline\":\"free_object (KERNEL) (3GMEM.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"free_object, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/free-object-bcc1b142\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/free-object-bcc1b142\",\"name\":\"free_object\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"free_object\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# free_object

free_object is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 1000) that destroys or releases an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMEM.ASM#L1000) |
| Lines | 1000-1048 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	free_object,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	free_object,<PUBLIC,NEAR>
cBegin	nogen
	or	dx,dx
	jz	short free_it
	cmp	ds:[esi].pga_owner,dx
	je	short free_it
	mov	ax,-1
	jmps	free_object_exit
free_it:
	call	glrudel				; delete object from LRU chain
	movzx	cx, ds:[esi].pga_pglock
	jcxz	fo_notpglocked
	mov	bx, ds:[esi].pga_handle
unpagelock:
	mov	ax, 5
	int	31h
	loop	unpagelock
	mov	ds:[esi].pga_pglock, 0
fo_notpglocked:
	push	dx
	xor	edx,edx
	call	gmarkfree			; free the object

	mov	ebx, ds:[esi].pga_prev		; See if block can be
	cmp	ds:[ebx].pga_owner, GA_NOT_THERE; returned to win386
	jne	short fo_no_return
	mov	ecx, ds:[esi].pga_next
	cmp	ds:[ecx].pga_owner, GA_NOT_THERE
	jne	short fo_no_return
	push	ecx
	mov	ecx, ds:[ecx].pga_next
	cmp	ecx, ds:[ecx].pga_next		; Sentinel?
	pop	ecx
	je	short fo_no_return		;  yes, keep this block

	cCall	UnlinkWin386Block
	jmps	fo_no_discard

fo_no_return:
	call	gwin386discard
fo_no_discard:
	Handle_To_Sel	dl
	cCall	AssociateSelector32,<dx,edi>	; Trash sel table entry
	cCall	FreeSelArray,<dx>
	pop	dx
	xor	ax,ax			;!!! just for now force success
free_object_exit:
	ret
cEnd	nogen
```
## Description

- **Inferred:** 49 lines of masm-win assembly. The body contains 6 call/jump instructions and references 11 registers.
- Calls: glrudel, gmarkfree, UnlinkWin386Block, gwin386discard, AssociateSelector32, FreeSelArray.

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

**Inferred:** 8 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DL, DS, DX, EBX, ECX, EDI, EDX, ESI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gfree](/functions/win31-core-kernel/gfree-2846433f) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 953 | call | confirmed |
| [gfreeall](/functions/win31-core-kernel/gfreeall-6663ebd2) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 1129 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 953
	pop	dx
	jz	short object_discarded
	call	free_object
	jmps	gfree_exit
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 1129
free_all_objects:
	push	cx
	call	free_object		; Free object if matches owner
	pop	cx
	mov	esi,ds:[esi].pga_next	; Move to next block
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1009 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1021 | call | confirmed |
| [UnlinkWin386Block](/functions/win31-core-kernel/unlinkwin386block-09ff85c9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1035 | call | confirmed |
| [gwin386discard](/functions/win31-core-kernel/gwin386discard-0a094cee) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1039 | call | confirmed |
| [AssociateSelector32](/functions/win31-core-kernel/associateselector32-44bf9080) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1042 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1043 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-950da30e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-5d93d661) — WIN31/CORE/KERNEL/3GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) — WIN31/CORE/KERNEL/3GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) — WIN31/CORE/KERNEL/3GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-2846433f) — WIN31/CORE/KERNEL/3GMEM.ASM
- [object_discarded](/functions/win31-core-kernel/object-discarded-fc16c022) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-6663ebd2) — WIN31/CORE/KERNEL/3GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-66f3f12e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-ca9c9b24) — WIN31/CORE/KERNEL/3GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
