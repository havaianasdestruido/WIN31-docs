---
title: "free_object (KERNEL)"
description: "free_object is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 1004) that destroys or releases an object. Signature, definition, callers and call…"
keywords:
  - "free_object"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/free-object-41200a70"
sidebar_label: "free_object"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"free_object is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 1004) that destroys or releases an object. Signature, definition, callers and call\\u2026\",\"headline\":\"free_object (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"free_object, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/free-object-41200a70\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/free-object-41200a70\",\"name\":\"free_object\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"free_object\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# free_object

free_object is an assembly entry point in WIN31/CORE/KERNEL/2GMEM.ASM (line 1004) that destroys or releases an object.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GMEM.ASM#L1004) |
| Lines | 1004-1021 |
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
	jz	free_it
	cmp	es:[di].ga_owner,dx
	je	free_it
	mov	ax,-1
	jmps	free_object_exit
free_it:
	call	glrudel		; delete object from LRU chain
	xor	si,si
	call	gmarkfree	; free the object
	cCall	AssociateSelector,<si,di>
	cCall	FreeSelArray,<si>
	xor	ax,ax			;!!! just for now force success
free_object_exit:
	ret
cEnd	nogen
```
## Description

- **Inferred:** 18 lines of masm-win assembly. The body contains 4 call/jump instructions and references 5 registers.
- Calls: glrudel, gmarkfree, AssociateSelector, FreeSelArray.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 3 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 3 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, DI, DX, ES, SI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gfree](/functions/win31-core-kernel/gfree-831df788) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 962 | call | confirmed |
| [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) | [WIN31/CORE/KERNEL/2GMEM.ASM](/files/win31-core-kernel/2gmem-asm-45a8ad2c) | 1102 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 962
	pop	dx
	jz	object_discarded
	call	free_object
	jmps	gfree_exit
object_discarded:
```

```nasm
; File: WIN31/CORE/KERNEL/2GMEM.ASM, line 1102
free_all_objects:
	push	cx
	call	free_object		; Free object if matches owner
	pop	cx
	mov	es,es:[di].ga_next	; Move to next block
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [glrudel](/functions/win31-core-kernel/glrudel-2154fe4a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1013 | call | confirmed |
| [gmarkfree](/functions/win31-core-kernel/gmarkfree-075bd5da) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1015 | call | confirmed |
| [AssociateSelector](/functions/win31-core-kernel/associateselector-e13a7471) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1016 | call | confirmed |
| [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1017 | call | confirmed |

## Related functions

- [galign](/functions/win31-core-kernel/galign-811a11f1) — WIN31/CORE/KERNEL/2GMEM.ASM
- [galloc](/functions/win31-core-kernel/galloc-17d84b8f) — WIN31/CORE/KERNEL/2GMEM.ASM
- [grealloc](/functions/win31-core-kernel/grealloc-d4b578b8) — WIN31/CORE/KERNEL/2GMEM.ASM
- [rashrink](/functions/win31-core-kernel/rashrink-1db5ab12) — WIN31/CORE/KERNEL/2GMEM.ASM
- [ragrow](/functions/win31-core-kernel/ragrow-d004a345) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfree](/functions/win31-core-kernel/gfree-831df788) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-570352a9) — WIN31/CORE/KERNEL/2GMEM.ASM
- [glock](/functions/win31-core-kernel/glock-64c935d4) — WIN31/CORE/KERNEL/2GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-c69935fa) — WIN31/CORE/KERNEL/2GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
