---
title: "do_compact (KERNEL) (3GALLOC.ASM)"
description: "do_compact is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 260) that performs a specific step of the subsystem it belongs to."
keywords:
  - "do_compact"
  - "asm label"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/do-compact-5b7cb5f8"
sidebar_label: "do_compact"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"do_compact is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 260) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"do_compact (KERNEL) (3GALLOC.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"do_compact, asm label, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/do-compact-5b7cb5f8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/do-compact-5b7cb5f8\",\"name\":\"do_compact\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"do_compact\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# do_compact

do_compact is an assembly entry point in WIN31/CORE/KERNEL/3GALLOC.ASM (line 260) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GALLOC.ASM#L260) |
| Lines | 260-260 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm label |
| Linkage | external (global label) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
do_compact:
```
## Full definition

```nasm
do_compact:
```
## Description

- **Inferred:** 1 lines of masm-win assembly. The body contains 0 call/jump instructions and references 0 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the label convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | Bare exported label; the caller must set up registers itself |
| Attributes | GLOBAL |
| Registers referenced | none recorded |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 282 | tail-call | confirmed |
| [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) | [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c) | 345 | tail-call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 282

	call	InnerShrinkHeap 	; try to give back DPMI blocks so DPMI
	jz	short do_compact	;   mmgr can defragment its memory

	push	edx			; gave some back, try to get it again
```

```nasm
; File: WIN31/CORE/KERNEL/3GALLOC.ASM, line 345
	or	ds:[di].gi_cmpflags, COMPACT_ALLOC
	mov	edx, -1			; Discard the world!
	jmp	do_compact

no_arena_needed:
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [gsearch](/functions/win31-core-kernel/gsearch-ffd88d48) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_high](/functions/win31-core-kernel/alloc-high-11c1d4c3) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_low](/functions/win31-core-kernel/alloc-low-b8b0f822) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-6e4b581a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [space_not_found](/functions/win31-core-kernel/space-not-found-02e51628) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [grow_heap](/functions/win31-core-kernel/grow-heap-434e6444) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-2cd65686) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [GrowHeap](/functions/win31-core-kernel/growheap-bfd398c0) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-a785b261) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-e62b64d8) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2e27f732) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [is_there_hope](/functions/win31-core-kernel/is-there-hope-e79695f1) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gcheckfree](/functions/win31-core-kernel/gcheckfree-c420c931) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gsplice](/functions/win31-core-kernel/gsplice-4696bc2a) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-c6bf1bf5) — WIN31/CORE/KERNEL/3GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-7a550878) — WIN31/CORE/KERNEL/3GALLOC.ASM

There are 5 more functions in [WIN31/CORE/KERNEL/3GALLOC.ASM](/files/win31-core-kernel/3galloc-asm-3f5d620c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
