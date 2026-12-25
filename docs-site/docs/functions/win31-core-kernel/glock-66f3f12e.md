---
title: "glock (KERNEL) (3GMEM.ASM)"
description: "glock is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 1209) that performs a specific step of the subsystem it belongs to."
keywords:
  - "glock"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/glock-66f3f12e"
sidebar_label: "glock"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"glock is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 1209) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"glock (KERNEL) (3GMEM.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"glock, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glock-66f3f12e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/glock-66f3f12e\",\"name\":\"glock\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"glock\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# glock

glock is an assembly entry point in WIN31/CORE/KERNEL/3GMEM.ASM (line 1209) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMEM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMEM.ASM#L1209) |
| Lines | 1209-1219 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   glock,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc   glock,<PUBLIC,NEAR>
cBegin	nogen
	push	ax
	inc	ch			; Increment lock count
	jz	short overflow		; All done if overflow
	mov	ds:[esi].pga_count,ch	; Update lock count
glockerror:
overflow:
	pop	ax
	ret
cEnd	nogen
```
## Description

- **Inferred:** 11 lines of masm-win assembly. The body contains 0 call/jump instructions and references 4 registers.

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
| Registers referenced | AX, CH, DS, ESI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 63 | import | confirmed (ambiguous name) |
| [ILockSegment](/functions/win31-core-kernel/ilocksegment-a0030dad) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 707 | call | confirmed (ambiguous name) |
| [IGlobalFix](/functions/win31-core-kernel/iglobalfix-10d8508d) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 719 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 58 | import | confirmed (ambiguous name) |
| [ILockSegment](/functions/win31-core-kernel/ilocksegment-476185f7) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 724 | call | confirmed (ambiguous name) |
| [IGlobalFix](/functions/win31-core-kernel/iglobalfix-ece75b94) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 734 | call | confirmed (ambiguous name) |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-70b2a3f7) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 827 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 63
externNP grealloc
externNP gfree
externNP glock
externNP gunlock
externNP gfreeall
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 707
	test	cl,GA_DISCARDABLE
	jz	@F
	call	glock
@@:
	jmp	xhandlex
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 719
	PROFILE	GLOBALFIX
	jz	xhandlex		; Ignore invalid or discarded objects
	call	glock
	jmps	xhandlex
cEnd	nogen
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 58
externNP grealloc
externNP gfree
externNP glock
externNP gunlock
externNP gfreeall
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 724
	test	cl,GA_DISCARDABLE
	jz	short xhandlex
	call	glock
	jmps	xhandlex
cEnd	nogen
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 734
	call	xhandle			; Get handle
	jz	short xhandlex		; Ignore invalid or discarded objects
	call	glock
	jmps	xhandlex
cEnd	nogen
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 827
	test	cl,GA_DISCARDABLE
	jz	short lock1
	call	glock			; Increment lock count
lock1:
	xor	ax,ax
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
- [object_discarded](/functions/win31-core-kernel/object-discarded-fc16c022) — WIN31/CORE/KERNEL/3GMEM.ASM
- [free_object](/functions/win31-core-kernel/free-object-bcc1b142) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gfreeall](/functions/win31-core-kernel/gfreeall-6663ebd2) — WIN31/CORE/KERNEL/3GMEM.ASM
- [gunlock](/functions/win31-core-kernel/gunlock-ca9c9b24) — WIN31/CORE/KERNEL/3GMEM.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
