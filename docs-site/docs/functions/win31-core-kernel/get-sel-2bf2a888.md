---
title: "get_sel (KERNEL) (3PROTECT.ASM)"
description: "get_sel is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 584) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "get_sel"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/get-sel-2bf2a888"
sidebar_label: "get_sel"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"get_sel is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 584) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"get_sel (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"get_sel, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-sel-2bf2a888\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-sel-2bf2a888\",\"name\":\"get_sel\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"get_sel\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# get_sel

get_sel is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 584) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L584) |
| Lines | 584-763 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	get_sel,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	get_sel,<PUBLIC,NEAR>
	localW	MySel
cBegin
	pusha
	call	SetKernelDSProc		; Must call direct in this file
	ReSetKernelDS

	mov	si, FirstFreeSel	; Pointer to head of list
	mov	ds, gdtdsc
	UnSetKernelDS
	mov	dx, cx			; Sels wanted

	mov	ax, word ptr [si]
	inc	ax			; -1 teminated
	jz	short gs_searchfailed

	cmp	cx, 1			; One selector only?
	jne	short gs_selblock

	dec	ax
	mov	di, ax
	mov	word ptr [di].dsc_access, DSC_USED	; Mark it used
	mov	di, word ptr [di]	; Unlink it
	mov	word ptr [si], di
	mov	si, ax
	jmp	got_my_sel

gs_selblock:				; Following stolen from DOSX
	mov	bx, si			; Start of list of free sels
	lea	si, [si+DSC_LEN]	; Start search here!
	mov	di, ds
	lsl	di, di			; limit of LDT
	and	di, NOT 7
gs_jail:
	mov	ax, si			; Starting selector
	mov	cx, dx			; number to check
gs_sb0:
	cmp	word ptr ds:[si].dsc_access, MY_SEL	; This one free?
	jnz	short gs_sb1	    	;   nope, keep looking

	lea	si, [si+DSC_LEN]
	cmp	si, di			; Falling off the end?
	jae	short gs_searchfailed
	loop	gs_sb0			; All we wanted?
	jmps	gs_gotblock

gs_sb1:
	lea	si, [si+DSC_LEN]	; Restart scan after this selector
	cmp	si, di
	jb	short gs_jail
	jmps	gs_searchfailed
					; Got our block, now blast them out
gs_gotblock:				; of the free list
	mov	cx, dx			; # selectors
	push	cx
	shl	dx, 3			; Length of our array of selectors
	add	dx, ax			; First selector after our array
	mov	si, [bx]		; Next selector in free list
gs_blast:
	inc	si
	jz	short gs_blasted	; Gone thru whole list
	dec	si
	cmp	si, ax			; See if in range
	jb	short gs_noblast
	cmp	si, dx
	jb	short gs_unlink
gs_noblast:
	mov	bx, si
	mov	si, [si]		; Follow the link
	jmps	gs_blast

gs_unlink:				; This one is in range
	mov	si, [si]		; Unlink it
	mov	[bx], si
	loop	gs_blast		; Stop search when unlinked them all

gs_blasted:
	pop	cx
	mov	si, ax
	lea	si, [si].dsc_access	; Now mark them used
gs_markused:
	mov	byte ptr [si], DSC_USED
	lea	si, [si+DSC_LEN]
	cmp	si, dx
	jb	short gs_markused

	mov	si, ax
	jmps	got_my_sel

gs_searchfailed:			; Failed from our list, try WIN386
	mov	cx, dx

;;;%out Take me out later
;;;	mov	ds, gdtdsc
;;;	UnSetKernelDS

gs_slow:
	xor	ax, ax
	int	31h			; Call WIN386
	and	al, NOT SEG_RING_MASK
	mov	si, ax

	or	si, si			; Did we get it?
	jnz	short got_dpmi_sel
if KDEBUG
	push	es
	pusha
	kerror	0,<Out of selectors>
	popa
	pop	es
	jmp	gs_exit
else
	jmps	gs_exit
endif

; Try to avoid running out of selectors under Enhanced mode by keeping
; 256 selectors free.  This will hopefully allow win386 to grow the
; LDT while there is still memory to do so.

got_my_sel:
	SetKernelDS
	sub	CountFreeSel, cx
	test	byte ptr WinFlags, WF_ENHANCED	; Standard mode can't grow the
	jz	got_either_sel			;   LDT so don't bother
	cmp	CountFreeSel, 256
	jae	got_either_sel
	lsl	bx, gdtdsc		; LDT already full size?
	cmp	bx, 0F000h
	ja	got_either_sel
	push	ax
	push	cx
	xor	ax, ax
	mov	cx, 256
	int	31h
	jc	gs_after_free
	mov	bx, ax
gs_free_it:
	cCall	free_sel,<bx>		; Got the selectors, put them on
	lea	bx, [bx+DSC_LEN]	;   our free list the easy way...
	loop	gs_free_it
gs_after_free:
	pop	cx
	pop	ax
	jmps	got_either_sel

got_dpmi_sel:
	SetKernelDS

got_either_sel:
	cmp	SelTableLen, 0
	je	short gs_exit		; Not set yet
	push	eax
	.ERRNZ	DSC_LEN-8
	lea	eax, [esi+ecx*DSC_LEN][-DSC_LEN] ; AX has last selector
	shr	ax, 1			; ignore high word...
	cmp	ax, SelTableLen
	pop	eax
	jb	short gs_exit		; Can associate this selector

if KDEBUG
	int 3
endif
	mov	bx, si
	xor	si, si
	or	bl, SEG_RING
as_free:
	mov	ax, 1			; Free selector
	int	31h			; Give to WIN386 since we can't use it
	lea	bx, [bx+DSC_LEN]
	loop	as_free

gs_exit:
	mov	ds, gdtdsc
	UnSetKernelDS

	mov	MySel, si
	popa
	mov	si, MySel
	or	si, si			; Set ZF for caller
cEnd
```
## Description

- **Inferred:** 180 lines of masm-win assembly. The body contains 2 call/jump instructions and references 13 registers.
- Calls: SetKernelDSProc, free_sel.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 24 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 24 conditional jumps and 4 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BL, BX, CX, DI, DS, DX, EAX, ECX, ES, ESI, SI |
| Push / pop | 7 / 7 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 414 | call | confirmed |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 417 | call | confirmed |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 419 | call | confirmed |
| [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 421 | call | confirmed |
| [AllocSelector](/functions/win31-core-kernel/allocselector-9c25f130) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 470 | call | confirmed |
| [AllocSelector](/functions/win31-core-kernel/allocselector-9c25f130) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 477 | call | confirmed |
| [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-2cf2eb8a) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 548 | call | confirmed |
| [alloc_sel](/functions/win31-core-kernel/alloc-sel-d0cd36d9) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 891 | call | confirmed |
| [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1142 | call | confirmed |
| [aka](/functions/win31-core-kernel/aka-f39e099a) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1337 | call | confirmed |
| [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) | [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc) | 1374 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 414
				; but get_sel is more efficient for just 1
	mov	cx, 1		; Argument to get_sel
	call	get_sel
	or	si, SEG_RING
	mov	kr1dsc, si
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 417
	or	si, SEG_RING
	mov	kr1dsc, si
	call	get_sel
	mov	kr2dsc, si
	call	get_sel
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 419
	call	get_sel
	mov	kr2dsc, si
	call	get_sel
	mov	blotdsc, si
	call	get_sel
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 421
	call	get_sel
	mov	blotdsc, si
	call	get_sel
	or	si, SEG_RING
	mov	DemandLoadSel, si	; for demand loading segments
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 470
	jz	short as_present

	call	get_sel			; He passed in some junk, give him
	jnz	short as_exit		; just one selector...
	jmps	as_exit1
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 477
	Limit_To_Selectors	ecx

	call	get_sel
	jz	short as_exit1
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 548
cBegin
	mov	cx, nSels
	call	get_sel
	mov	ax, si
	jz	short asa_fail
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 891

as_oneonly:
	call	get_sel
	jz	short a_s_exit		; No selectors left
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1142
	jae	short gsa_nosels

	call	get_sel			; get a new selector array
	jz	short gsa_nosels
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1337

	mov	cx, 1
	call	get_sel
	mov	ax, si			; in case it failed
	jz	short aka_nope
```

```nasm
; File: WIN31/CORE/KERNEL/3PROTECT.ASM, line 1374
cBegin
	mov	cx, 1
	call	get_sel
	jz	short aca_nope
	or	si, SEG_RING
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SetKernelDSProc](/functions/win31-core-kernel/setkerneldsproc-be2ff1fe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 588 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 721 | call | confirmed |

## Related functions

- [SwitchToPMODE](/functions/win31-core-kernel/switchtopmode-a8d9f8a0) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-9c25f130) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-2cf2eb8a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [far_alloc_data_sel16](/functions/win31-core-kernel/far-alloc-data-sel16-bbae5508) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_data_sel16](/functions/win31-core-kernel/alloc-data-sel16-496116a9) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-95f0f998) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-d0cd36d9) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [IFreeSelector](/functions/win31-core-kernel/ifreeselector-3274c704) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [FreeSelArray](/functions/win31-core-kernel/freeselarray-d34b65fe) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [GrowSelArray](/functions/win31-core-kernel/growselarray-15c66fef) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-d1516c06) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [aka](/functions/win31-core-kernel/aka-f39e099a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-4bf7ae4c) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-219fcd60) — WIN31/CORE/KERNEL/3PROTECT.ASM

There are 54 more functions in [WIN31/CORE/KERNEL/3PROTECT.ASM](/files/win31-core-kernel/3protect-asm-a0db65cc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
