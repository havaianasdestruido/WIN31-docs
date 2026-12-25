---
title: "pdref_norip (KERNEL)"
description: "pdref_norip is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 1775) that performs a specific step of the subsystem it belongs to."
keywords:
  - "pdref_norip"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/pdref-norip-3f978b19"
sidebar_label: "pdref_norip"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"pdref_norip is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 1775) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"pdref_norip (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"pdref_norip, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/pdref-norip-3f978b19\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/pdref-norip-3f978b19\",\"name\":\"pdref_norip\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"pdref_norip\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# pdref_norip

pdref_norip is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 1775) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDDEBUG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDDEBUG.ASM#L1775) |
| Lines | 1775-1849 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm |
| Build conditions | if KDEBUG; if pmode32 |
| Parser | asm |

## Signature

```nasm
cProc	pdref_norip,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	pdref_norip,<PUBLIC,NEAR>

cBegin nogen
					; DPMI - no LDT access
	mov	si, dx
	sel_check si
	or	si, si			; Null handle?
	jnz	short OK1
	mov	ax, si			; yes, return 0
	jmps	pd_exit
OK1:
	lar	eax, edx
	jnz	short pd_totally_bogus
	shr	eax, 8

; We should beef up the check for a valid discarded sel.

	xor	cx,cx
	test	ah, DSC_DISCARDABLE
	jz	short pd_not_discardable
	or	cl, GA_DISCARDABLE
						; Discardable, is it code?
	test	al, DSC_CODE_BIT
	jz	short pd_not_code
	or	cl,GA_DISCCODE
pd_not_code:

pd_not_discardable:
	test	al, DSC_PRESENT
	jnz	short pd_not_discarded

; object discarded

	or	cl,HE_DISCARDED
	lsl	bx, dx				; get the owner
	or	si, SEG_RING-1			; Handles are RING 2
	xor	ax,ax
	jmps	pd_exit

pd_not_discarded:
	cCall	get_arena_pointer32,<dx>
	mov	esi, eax
	mov	ax, dx
	or	esi, esi			; Unknown selector
	jz	short pd_maybe_alias
	mov	dx, ds:[esi].pga_handle
	cmp	dx, ax				; Quick check - handle in header
	je	short pd_match			; matches what we were given?

	test	al, 1				; NOW, we MUST have been given
	jz	short pd_totally_bogus		; a selector address.
	push	ax
	StoH	ax				; Turn into handle
	cmp	dx, ax
	pop	ax
	jne	short pd_nomatch
pd_match:
	or	cl, ds:[esi].pga_flags
	and	cl, NOT HE_DISCARDED		; same as GA_NOTIFY!!
	mov	ax, dx				; Get address in AX
	test	dl, GA_FIXED			; DX contains handle
	jnz	short pd_fixed			; Does handle need derefencing?
	mov	ch, ds:[esi].pga_count
	HtoS	ax				; Dereference moveable handle
	jmps	pd_exit
pd_totally_bogus:
	xor	ax,ax
pd_maybe_alias:
pd_nomatch:					; Handle did not match...
	xor	dx, dx
pd_fixed:
pd_exit:
	or	ax,ax
	ret
cEnd nogen
```
## Description

- **Inferred:** 75 lines of masm assembly. The body contains 1 call/jump instructions and references 14 registers.
- Calls: get_arena_pointer32.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 13 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 13 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BX, CH, CL, CX, DL, DS, DX, EAX, EDX, ESI, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [xhandle_norip](/functions/win31-core-kernel/xhandle-norip-9b97361a) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 1915 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 1915
	push	dx
	mov	dx,ax
	call	pdref_norip

	xchg	dx,ax			; get seg address in DX
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_arena_pointer32](/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1815 | call | confirmed |

## Related functions

- [DebugInit](/functions/win31-core-kernel/debuginit-213679f5) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugDebug](/functions/win31-core-kernel/debugdebug-421e1bd7) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugSysReq](/functions/win31-core-kernel/debugsysreq-fb18754b) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [KOutDebugStr](/functions/win31-core-kernel/koutdebugstr-e41b26cc) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Get_Register](/functions/win31-core-kernel/get-register-90848544) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Out_Debug_Chr](/functions/win31-core-kernel/out-debug-chr-e03794f9) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Show_Near_Label](/functions/win31-core-kernel/show-near-label-8c64d5f2) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Show_String](/functions/win31-core-kernel/show-string-858f10c9) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [CVWBreak](/functions/win31-core-kernel/cvwbreak-57c827ff) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugDefineSegment](/functions/win31-core-kernel/debugdefinesegment-86d65612) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugMovedSegment](/functions/win31-core-kernel/debugmovedsegment-b1a379e5) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugFreeSegment](/functions/win31-core-kernel/debugfreesegment-e610f3ec) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugRead](/functions/win31-core-kernel/debugread-f9b4c84e) — WIN31/CORE/KERNEL/LDDEBUG.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
