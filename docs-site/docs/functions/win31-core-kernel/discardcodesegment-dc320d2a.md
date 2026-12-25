---
title: "DiscardCodeSegment (KERNEL)"
description: "DiscardCodeSegment is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 1282) that performs a specific step of the subsystem it belongs to."
keywords:
  - "DiscardCodeSegment"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/discardcodesegment-dc320d2a"
sidebar_label: "DiscardCodeSegment"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DiscardCodeSegment is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 1282) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"DiscardCodeSegment (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DiscardCodeSegment, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/discardcodesegment-dc320d2a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/discardcodesegment-dc320d2a\",\"name\":\"DiscardCodeSegment\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DiscardCodeSegment\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DiscardCodeSegment

DiscardCodeSegment is an assembly entry point in WIN31/CORE/KERNEL/2GCOMPAC.ASM (line 1282) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GCOMPAC.ASM#L1282) |
| Lines | 1282-1302 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	DiscardCodeSegment,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	DiscardCodeSegment,<PUBLIC,NEAR>
cBegin nogen
	push	si
	mov	bx,es:[di].ga_handle	; BX = handle
	mov	al,GN_DISCARD		; AX = GN_DISCARD
	push	es
	call	gnotify
	pop	es
	jz	cant_discard		; Skip this handle if not discardable
	call	glrudel			; Delete handle from LRU chain
	push	es:[di].ga_owner	; Save owner field
	mov	ax,es:[di].ga_size	; Save size
	xor	si,si
	call	gmarkfree		; Free the block associated with this handle
	mov	bx,si
	pop	cx			; Owner
	cCall	mark_sel_NP,<bx,cx>
cant_discard:
	pop	si
	ret
cEnd nogen
```
## Description

- **Inferred:** 21 lines of masm-win assembly. The body contains 4 call/jump instructions and references 7 registers.
- Calls: gnotify, glrudel, gmarkfree, mark_sel_NP.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BX, CX, DI, ES, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gdiscard](/functions/win31-core-kernel/gdiscard-dd6c8430) | [WIN31/CORE/KERNEL/2GCOMPAC.ASM](/files/win31-core-kernel/2gcompac-asm-42208035) | 1222 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GCOMPAC.ASM, line 1222
fence_not_in_effect:
	push	bx
	call	DiscardCodeSegment
	pop	bx
	jnz	discarded_something
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gnotify](/functions/win31-core-kernel/gnotify-0ee4d18a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1288 | call | confirmed |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1291 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1295 | call | confirmed |
| [mark_sel_NP](/functions/win31-core-kernel/mark-sel-np-e53b657c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1298 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-9bd951c4) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-1dd8d74d) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gslidecommon](/functions/win31-core-kernel/gslidecommon-50a42af5) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-bf337728) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gbestfit](/functions/win31-core-kernel/gbestfit-bc015609) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-c5ee5701) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-9a70a868) — WIN31/CORE/KERNEL/2GCOMPAC.ASM
- [gdiscard](/functions/win31-core-kernel/gdiscard-dd6c8430) — WIN31/CORE/KERNEL/2GCOMPAC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
