---
title: "guncompact (KERNEL)"
description: "guncompact is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 1501) that performs a specific step of the subsystem it belongs to."
keywords:
  - "guncompact"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/guncompact-8c5eb459"
sidebar_label: "guncompact"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"guncompact is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 1501) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"guncompact (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"guncompact, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/guncompact-8c5eb459\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/guncompact-8c5eb459\",\"name\":\"guncompact\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"guncompact\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# guncompact

guncompact is an assembly entry point in WIN31/CORE/KERNEL/3GCOMPAC.ASM (line 1501) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GCOMPAC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GCOMPAC.ASM#L1501) |
| Lines | 1501-1548 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	guncompact, <NEAR, PUBLIC>
```
## Full definition

```nasm
cProc	guncompact, <NEAR, PUBLIC>

cBegin <nogen>

    mov     edx, [di].phi_last			; point to last block
    mov     ebx, pga_prev

    sub     ecx, ds:[edx].pga_address		; find desired code fence
    neg     ecx

guc_trymovingblock:
    mov     esi, ds:[edx+ebx]			; block under current one...
    cmp     ds:[esi].pga_owner, 0		; don't move free blocks
    jz	    short guc_skipblock
    test    ds:[esi].pga_flags, GA_DISCCODE	; don't move discardable code
    jnz     short guc_skipblock
    cmp     ds:[esi].pga_owner, GA_NOT_THERE	; ignore not-there's
    jz	    short guc_skipblock

    call    gmoveable				; can this block be moved?
    jz	    short guc_error			; if not, swap area toast
    push    edx
    call    guc_findfree			; find a block to move it into
    pop     eax
    jc	    short guc_error			; error if didn't find one
    push    eax
    xchg    edx, esi
    call    gmovebusy				; move it
    xchg    edx, esi
    pop     edx

    ;;; can we just fall thru the block ought to be free now...
    jmp     short guc_trymovingblock		; move what's there now

guc_skipblock:
    mov     edx, esi				; this block now first cleared
    cmp     ds:[edx].pga_address, ecx		; big enough?
    ja	    short guc_trymovingblock

guc_done:
    clc 					; success-o-mundo!!
    ret

guc_error:
    stc 					; if not, we could not
    ret 					; clear swap area

cEnd   <nogen>
```
## Description

- **Inferred:** 48 lines of masm-win assembly. The body contains 3 call/jump instructions and references 7 registers.
- Calls: gmoveable, guc_findfree, gmovebusy.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 7 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 7 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | NEAR, PUBLIC |
| Registers referenced | DI, DS, EAX, EBX, ECX, EDX, ESI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 43 | import | confirmed |
| [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) | [WIN31/CORE/KERNEL/3GMOREME.ASM](/files/win31-core-kernel/3gmoreme-asm-0c50d751) | 340 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 43
externNP GrowHeap

externNP guncompact

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/3GMOREME.ASM, line 340
	call	gcompact		; Try compacting to get new reserve
	mov	ecx, new_size
	call	guncompact		; slide stuff down after compact
	pop	edx
	pop	eax
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gmoveable](/functions/win31-core-kernel/gmoveable-c67805b5) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1520 | call | confirmed |
| [guc_findfree](/functions/win31-core-kernel/guc-findfree-eef9c51f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1523 | call | confirmed |
| [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1528 | call | confirmed |

## Related functions

- [gcompact](/functions/win31-core-kernel/gcompact-cb41606a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gcmpheap](/functions/win31-core-kernel/gcmpheap-184a4a86) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gslide](/functions/win31-core-kernel/gslide-cd9ad729) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmove](/functions/win31-core-kernel/gmove-8656e537) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gfirstfit](/functions/win31-core-kernel/gfirstfit-bc9100be) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmovebusy](/functions/win31-core-kernel/gmovebusy-2e4c94d2) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmb_gmove](/functions/win31-core-kernel/gmb-gmove-99081675) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gmoveable](/functions/win31-core-kernel/gmoveable-c67805b5) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gdiscard](/functions/win31-core-kernel/gdiscard-d5ada713) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [DiscardCodeSegment](/functions/win31-core-kernel/discardcodesegment-dc0910c7) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [ShrinkHeap](/functions/win31-core-kernel/shrinkheap-3f5f73a2) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [InnerShrinkHeap](/functions/win31-core-kernel/innershrinkheap-8ebda59a) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [UnlinkWin386Block](/functions/win31-core-kernel/unlinkwin386block-09ff85c9) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gpagingcandidate](/functions/win31-core-kernel/gpagingcandidate-5475dbeb) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [gwin386discard](/functions/win31-core-kernel/gwin386discard-0a094cee) — WIN31/CORE/KERNEL/3GCOMPAC.ASM
- [DiscardFreeBlocks](/functions/win31-core-kernel/discardfreeblocks-b535bd37) — WIN31/CORE/KERNEL/3GCOMPAC.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/3GCOMPAC.ASM](/files/win31-core-kernel/3gcompac-asm-96c81751).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
