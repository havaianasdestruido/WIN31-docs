---
title: "object_discarded (KERNEL)"
description: "When the object is discarded, we have to remove the sel table pointer to the object (this points to the >owner< of the block for discardable objects)"
keywords:
  - "object_discarded"
  - "asm label"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/object-discarded-fc16c022"
sidebar_label: "object_discarded"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"When the object is discarded, we have to remove the sel table pointer to the object (this points to the \\u003eowner\\u003c of the block for discardable objects)\",\"headline\":\"object_discarded (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"object_discarded, asm label, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/object-discarded-fc16c022\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/object-discarded-fc16c022\",\"name\":\"object_discarded\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"object_discarded\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# object_discarded

When the object is discarded, we have to remove the sel table pointer to the object (this points to the &gt;owner&lt; of the block for discardable objects)

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMEM.ASM#L959) |
| Lines | 959-959 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm label |
| Linkage | external (global label) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
object_discarded:
```
## Full definition

```nasm
object_discarded:
```
## Description

- Source comment: When the object is discarded, we have to remove the sel table pointer to the object (this points to the &gt;owner&lt; of the block for discardable objects)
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

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gfree](/functions/win31-core-kernel/gfree-831df788) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 961 | tail-call | confirmed |
| [gfree](/functions/win31-core-kernel/gfree-2846433f) | [WIN31/CORE/KERNEL/3GMEM.ASM](/files/win31-core-kernel/3gmem-asm-533ef818) | 952 | tail-call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 961

	pop	dx
	jz	object_discarded
	call	free_object
	jmps	gfree_exit
```

```nasm
; File: WIN31/CORE/KERNEL/3GMEM.ASM, line 952
	call	pdref
	pop	dx
	jz	short object_discarded
	call	free_object
	jmps	gfree_exit
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [galign](/functions/win31-core-kernel/galign-950da30e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-5d93d661) — WIN31/CORE/KERNEL/3GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-5dfaab19) — WIN31/CORE/KERNEL/3GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-4d084d21) — WIN31/CORE/KERNEL/3GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-c1de12bb) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-2846433f) — WIN31/CORE/KERNEL/3GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-bcc1b142) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-6663ebd2) — WIN31/CORE/KERNEL/3GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-66f3f12e) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-ca9c9b24) — WIN31/CORE/KERNEL/3GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
