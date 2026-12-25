---
title: "gbtop (KERNEL) (3GINTERF.ASM)"
description: "gbtop is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 166) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gbtop"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gbtop-7fd759de"
sidebar_label: "gbtop"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gbtop is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 166) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gbtop (KERNEL) (3GINTERF.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gbtop, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gbtop-7fd759de\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gbtop-7fd759de\",\"name\":\"gbtop\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gbtop\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gbtop

gbtop is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 166) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM#L166) |
| Lines | 166-275 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gbtop,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gbtop,<PUBLIC,NEAR>
cBegin nogen
	CheckKernelDS	fs
	ReSetKernelDS	fs
	mov	ebx, dword ptr ss:[bx]
	add	ebx, 15
	jc	short gbtop1
	and	bl, not 15	; Round to 16 byte boundary
	cmp	ebx, (16*1020*1024)	; Too big?
	jbe	short gbtop2		;  no.
gbtop1:
	mov	ebx, 07FFFFFFFh	; Make it a ridiculous value
gbtop2:
	inc	ax
	jnz	short gbtop2a
	jmp	gbtopx		; All done if called from GlobalCompact
gbtop2a:
	dec	ax

	mov	cx, [bp].savedCS
	push	eax
if ROM
	push	fs			; dammit! trashes registers!
	push	ebx
	cCall	GetOwner, <cx>
	pop	ebx
	pop	fs
	mov	si, ax
else
	cCall	get_arena_pointer32,<cx>
	mov	esi,eax
endif
	pop	eax

	mov	cx,hExeHead		; CX = KERNEL exe header
	cmp	fBooting,0		; Done booting?
	jne	short gbtop3		; No, must be KERNEL allocating then
if ROM
	cmp	cx, si
else
	cmp	cx,ds:[esi].pga_owner	; Is the KERNEL calling us?
endif
        je      short gbtop3            ; Yes, let him party

	and	ax,not GA_INTFLAGS	; No, then cant use these flags
	and	al, NOT GA_ALLOCHIGH

if ROM
	mov	es, si
else
	mov	es,ds:[esi].pga_owner	; ES -> module database
endif
        cmp	es:[di].ne_magic,NEMAGIC; Valid?
        jne	short gbtop2b           ; No, must have brains to screw this up

        test    es:[di].ne_flags,NENOTP ; Yes, is it an app?
   	jnz	short gbtop3		;  No, don't force it moveable
gbtop2b:
	or	al, GA_MOVEABLE		; Force it moveable

gbtop3:
	mov	cl,GA_SEGTYPE		; Isolate segment type bits in CL
       	and	cl,al
	mov	[di].gi_cmpflags,al	; Save flags for gcompact
	and	[di].gi_cmpflags,CMP_FLAGS
	or	[di].gi_cmpflags, COMPACT_ALLOC	; Not a call from GlobalCompact

	or	dx, dx			; ReAllocating?
	jnz	short gbtop4		;  Yes, allow low
	test	al,GA_MOVEABLE		; Is this a moveable request?
	jz	short gbtop4		; No, then go allocate low

	test	cl,GA_DISCCODE		; Yes, is this discardable code?
	jz	short gbtop4		; Yes, then allocate high
	or	al,GA_ALLOCHIGH		; No, then allocate low
	or	[di].gi_cmpflags,GA_ALLOCHIGH

gbtop4:
	push	ax			; Under Win1.0x ANY bit in 0Fh meant
	mov	al,HE_DISCARDABLE	;  make discardable.
	and	ah,al			; Under Win2.0x ONLY 01h or 0Fh means
	cmp	ah,al			;  discardable.
	pop	ax
	jnz	short gbtop4a
	and	ah,not HE_DISCARDABLE	; Yes, convert to boolean value
	or	ah,GA_DISCARDABLE
gbtop4a:
gbtop4b:
	and	ah,NOT GA_SEGTYPE	; Clear any bogus flags
	or	ah,cl			; Copy segment type bits
	test	ah,GA_SHAREABLE		; Shared memory request?
	jz	GetDefOwner		; No, default action

if ROM
	mov	cx, si			; the code below confuses me a little
else
	mov	cx,[bp].savedCS 	; Yes, make owner same as
	push	eax
	cCall	get_arena_pointer32,<cx>
	cmp	esi,eax
	je	short @F
	int 3
@@:
	pop	eax
	mov	cx,ds:[esi].pga_owner	; owner of calling code segment
endif
gbtopx:
	ret
	UnSetKernelDS	fs
cEnd nogen
```
## Description

- **Inferred:** 110 lines of masm-win assembly. The body contains 4 call/jump instructions and references 17 registers.
- Calls: GetOwner, get_arena_pointer32, GetDefOwner.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 14 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 14 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BL, BP, BX, CL, CX, DI, DS, DX, EAX, EBX, ES, ESI, SI, SS |
| Push / pop | 5 / 5 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 311 | call | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 368 | call | confirmed |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-95506ad2) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1193 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 311
	xor	dx,dx			; No handle
	lea	bx,nbytes		; Convert requested bytes to paragraphs
	call	gbtop			; ... into BX
	call	galloc
ifdef ?CHECKMEM
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 368
	;mov	ax,rflags
	lea	bx,nbytes	; Convert requested bytes to paragraphs
	call	gbtop		; ... into BX

	call	grealloc
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1193
	mov	ax,-1
	lea	bx,minBytes
	call	gbtop
	assumes	es, nothing
	clc				; galign should be called with CF = 0
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetOwner](/functions/win31-core-kernel/getowner-2f077880) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 190 | call | confirmed |
| [get_arena_pointer32](/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 195 | call | confirmed |
| [GetDefOwner](/functions/win31-core-kernel/getdefowner-c5e68a59) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 257 | tail-call | confirmed |
| [get_arena_pointer32](/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 264 | call | confirmed |

## Related functions

- [CheckMem](/functions/win31-core-kernel/checkmem-5880fa20) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-c5e68a59) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-a0f4b410) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ab6ae873) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-9df1f0e0) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fa2015e1) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-0e2e8496) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-6d0ed2ee) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-1cf8d8f3) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-476185f7) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-ece75b94) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-039ba09c) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-2fcb9ae5) — WIN31/CORE/KERNEL/3GINTERF.ASM

There are 22 more functions in [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
