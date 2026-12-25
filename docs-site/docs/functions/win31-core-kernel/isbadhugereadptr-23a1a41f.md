---
title: "IsBadHugeReadPtr (KERNEL)"
description: "BOOL IsBadHugeReadPtr(VOID HUGE*lp, DWORD cb) Signature, definition, callers and call sites for IsBadHugeReadPtr in the documented Windows 3.1 source tree."
keywords:
  - "IsBadHugeReadPtr"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/isbadhugereadptr-23a1a41f"
sidebar_label: "IsBadHugeReadPtr"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"BOOL IsBadHugeReadPtr(VOID HUGE*lp, DWORD cb) Signature, definition, callers and call sites for IsBadHugeReadPtr in the documented Windows 3.1 source tree.\",\"headline\":\"IsBadHugeReadPtr (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IsBadHugeReadPtr, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isbadhugereadptr-23a1a41f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isbadhugereadptr-23a1a41f\",\"name\":\"IsBadHugeReadPtr\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IsBadHugeReadPtr\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IsBadHugeReadPtr

BOOL IsBadHugeReadPtr(VOID HUGE*lp, DWORD cb)

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/GPFIX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/GPFIX.ASM#L109) |
| Lines | 109-143 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   IsBadHugeReadPtr,<PUBLIC,FAR,NONWIN>
```
## Full definition

```nasm
cProc   IsBadHugeReadPtr,<PUBLIC,FAR,NONWIN>
ParmD	lp
ParmD   cb
cBegin
beg_fault_trap  hrp_trap
	les	bx,lp		; check selector

        mov     ax,off_cb
        mov     cx,seg_cb

        mov     dx,ax           ; if cb == 0, then all done.
        or      dx,cx
        jz      hrp_ok

        sub     ax,1            ; decrement the count
        sbb     cx,0

        add     bx,ax           ; adjust cx:bx by pointer offset
	adc     cx,0
	jc      hrp_bad 	; (bug #10446, pass in -1L as count)

	jcxz    hrplast         ; deal with leftover
hrploop:
        mov     al,es:[0ffffh]  ; touch complete segments.
        mov     dx,es
        add     dx,__AHINCR
        mov     es,dx
        loop    hrploop
hrplast:
        mov     al,es:[bx]
hrp_ok:
        xor     ax,ax
end_fault_trap
hrp_exit:
cEnd
```
## Description

- Source comment: BOOL IsBadHugeReadPtr(VOID HUGE*lp, DWORD cb)
- **Inferred:** 35 lines of masm-win assembly. The body contains 0 call/jump instructions and references 6 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lp` | `DWORD` | **Inferred:** declared with `ParmD	lp`, a stack argument. |
| `cb` | `DWORD` | **Inferred:** declared with `ParmD   cb`, a stack argument. |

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

**Inferred:** 3 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR, NONWIN |
| Registers referenced | AL, AX, BX, CX, DX, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [IsBadReadPtr](/functions/win31-core-kernel/isbadreadptr-eeb9d55f) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadWritePtr](/functions/win31-core-kernel/isbadwriteptr-0e47fc9a) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadHugeWritePtr](/functions/win31-core-kernel/isbadhugewriteptr-851eeec7) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadCodePtr](/functions/win31-core-kernel/isbadcodeptr-76923ce4) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsBadStringPtr](/functions/win31-core-kernel/isbadstringptr-1ec1841a) — WIN31/CORE/KERNEL/GPFIX.ASM
- [HasGPHandler](/functions/win31-core-kernel/hasgphandler-e6673c4f) — WIN31/CORE/KERNEL/GPFIX.ASM
- [IsSharedSelector](/functions/win31-core-kernel/issharedselector-486d847e) — WIN31/CORE/KERNEL/GPFIX.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
