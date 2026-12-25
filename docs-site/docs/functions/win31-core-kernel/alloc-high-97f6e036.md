---
title: "alloc_high (KERNEL)"
description: "alloc_high is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 166) that creates or allocates an object. Signature, definition, callers and call…"
keywords:
  - "alloc_high"
  - "asm label"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/alloc-high-97f6e036"
sidebar_label: "alloc_high"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"alloc_high is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 166) that creates or allocates an object. Signature, definition, callers and call\\u2026\",\"headline\":\"alloc_high (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"alloc_high, asm label, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/alloc-high-97f6e036\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/alloc-high-97f6e036\",\"name\":\"alloc_high\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"alloc_high\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# alloc_high

alloc_high is an assembly entry point in WIN31/CORE/KERNEL/2GALLOC.ASM (line 166) that creates or allocates an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GALLOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GALLOC.ASM#L166) |
| Lines | 166-166 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm label |
| Linkage | external (global label) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
alloc_high:
```
## Full definition

```nasm
alloc_high:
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

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [gsearch](/functions/win31-core-kernel/gsearch-dcb2a2d8) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_low](/functions/win31-core-kernel/alloc-low-105dba69) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [alloc_fixed](/functions/win31-core-kernel/alloc-fixed-600660ff) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [space_not_found](/functions/win31-core-kernel/space-not-found-a8be9448) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [do_compact](/functions/win31-core-kernel/do-compact-3d0f5d33) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gsearch_fail](/functions/win31-core-kernel/gsearch-fail-092ab291) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [is_there_theoretically_enough_space](/functions/win31-core-kernel/is-there-theoretically-enough-space-2fca3f95) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [can_we_clear_this_space](/functions/win31-core-kernel/can-we-clear-this-space-26213dda) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [can_we_move_it](/functions/win31-core-kernel/can-we-move-it-2ada17df) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [is_there_hope](/functions/win31-core-kernel/is-there-hope-55b1a2a7) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gfindfree](/functions/win31-core-kernel/gfindfree-a1521ce8) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gcheckfree](/functions/win31-core-kernel/gcheckfree-4ea4b940) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gsplice](/functions/win31-core-kernel/gsplice-c7cf018c) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gjoin](/functions/win31-core-kernel/gjoin-1df5adef) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gzero](/functions/win31-core-kernel/gzero-34f1286a) — WIN31/CORE/KERNEL/2GALLOC.ASM
- [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) — WIN31/CORE/KERNEL/2GALLOC.ASM

There are 8 more functions in [WIN31/CORE/KERNEL/2GALLOC.ASM](/files/win31-core-kernel/2galloc-asm-6579d2d8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
