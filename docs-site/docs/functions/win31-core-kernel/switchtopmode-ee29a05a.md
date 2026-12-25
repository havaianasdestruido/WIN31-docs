---
title: "SwitchToPMODE (KERNEL)"
description: "SwitchToPMODE is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 167) that performs a specific step of the subsystem it belongs to."
keywords:
  - "SwitchToPMODE"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/switchtopmode-ee29a05a"
sidebar_label: "SwitchToPMODE"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SwitchToPMODE is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 167) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"SwitchToPMODE (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SwitchToPMODE, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/switchtopmode-ee29a05a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/switchtopmode-ee29a05a\",\"name\":\"SwitchToPMODE\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SwitchToPMODE\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SwitchToPMODE

SwitchToPMODE is an assembly entry point in WIN31/CORE/KERNEL/2PROTECT.ASM (line 167) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2PROTECT.ASM#L167) |
| Lines | 167-323 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | ife ROM |
| Parser | asm |

## Signature

```nasm
cProc	SwitchToPMODE,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	SwitchToPMODE,<PUBLIC,NEAR>
cBegin nogen

	push	cx
	push	es			; Current PSP

	mov	ax, 1687h
	int	2Fh			; Get PMODE switch entry
	or	ax, ax			; Can we do it?
	jz	@F
NoPMODEj:
	jmp	NoPMODE
@@:
	xor	bh, bh			; Set CPU type now
	mov	bl,WF_CPU286
	cmp	cl, 2			; At least a 286?
	jb	NoPMODEj		; No, Fail
	je	@F			; It is a 286?
	mov	bl,WF_CPU386
	cmp	cl,3			; No, 386?
	je	@F
	mov	bl,WF_CPU486		; No, assume 486 for now
@@:
	mov	WinFlags, bx		; Save away CPU type
	mov	word ptr [lpProc][0], di
	mov	word ptr [lpProc][2], es
	pop	ax	  		; PSP
	add	ax, 10h			; Skip the PSP
	mov	es, ax			; Give this to the DOS extender
	add	si, ax			; Start of memory available to us
	mov	selWoaPdb, si		; PDB for WOA
	add	si, 10h			; Move start on another 256 bytes

	xor	ax, ax			; 16-bit app
	call	[lpProc]		; Switch to PROTECTED mode
	jc	short NoPMODEj		; No, still Real/Virtual mode

	mov	ax, cs
	and	al, 7			; LDT, Ring 3
	cmp	al, 7
	je	@F
	jmp	BadDPMI			; Insist on Ring 3!
@@:

	mov	bx, cs			; Allocate CS Alias
	DPMICALL 000Ah

	mov	MyCSAlias, ax		; Save CS Alias in DS

	mov	bx, ds			; Use alias to update code seg var
	mov	ds, ax
	assumes ds, CODE

	mov	MyCSDS, bx		; The DS selector

	mov	ds, bx
	ReSetKernelDS

	push	si			; Unlock all of our memory
	mov	bx, si			; Segment address of start of our memory
	mov	di, es:[PDB_block_len]	; End of our memory
	sub	di, bx			; Size of our block in paragraphs
	mov	cpLowHeap, di		; (MAY NEED INCREMENTING!!!)
	xor	si, si			; Calculate # bytes in SI:DI
	REPT 4
	shl	di, 1
	rcl	si, 1
	ENDM
	mov	cx, bx			; Convert start of block to linear
	xor	bx, bx			; address
	REPT 4
	shl	cx, 1
	rcl	bx, 1
	ENDM
	mov	ax, 0602h
	int	31h			; Mark region as pageable.

	pop	bx
	DPMICALL 0002h			; Convert start of memory to selector
	mov	si, ax
	mov	selLowHeap, ax		; Save for WOA (MAY NEED PARA LESS!!!)

	mov	bx, selWoaPdb		; Convert WOA PDB segment to selector
	DPMICALL 0002h
	mov	selWoaPdb, ax

	push	si
	push	es
	mov	ax, 168Ah		; See if we have MS-DOS extensions
	mov	si, dataOffset MS_DOS_Name_String
	int	2Fh
	cmp	al, 8Ah
	je	short BadDPMI		; No extensions, screwed

	mov	word ptr [lpProc][0], di  ; Save CallBack address
	mov	word ptr [lpProc][2], es

	mov	ax, 0100h		; Get base of LDT
	call	[lpProc]
	jc	short NoLDTParty
	verw	ax			; Writeable?
	jnz	short NoLDTParty	;  nope, don't bother with it

	mov	es, MyCSAlias
	assumes es,CODE
	mov	gdtdsc, ax
	assumes es,nothing

NoLDTParty:				; Well, we'll just have to use DPMI!
	pop	es
	pop	si
	xor	bx, bx
	pop	cx
	ret

BadDPMI:
   		;
	  	; Call real/virtual mode to whine
		;
	xor	cx, cx				; Nothing on stack to copy
	xor	bh, bh				; Flags to DPMI
	mov	ax, MyCSSeg
	mov	MyCallStruc.RMCS_DS, ax		; Real mode DS will be parent PDB
	mov	MyCallStruc.RMCS_ES, cx		; Real mode ES will be 0
	mov	MyCallStruc.RMCS_CS, ax		; Real mode CS
	mov	MyCallStruc.RMCS_IP, codeoffset RModeCode	; Real mode IP

	smov	es, ds
	mov	di, dataoffset MyCallStruc	; ES:DI points to call structure
	mov	ax, 0301h			; Call Real Mode Procedure
	int	31h
	jmps	GoodBye

RModeCode:
	mov	dx, codeoffset szInadequate
	mov	ah, 9
	int	21h
	retf

;szInadequate:
;	DB	'KRNL286: Inadequate DPMI Server',13,10,'$'
externB	<szNoPMode, szInadequate>

NoPMODE:				; NOTE: stack trashed...
	mov	dx, codeoffset szNoPMode
;	call	complain
;	DB      'KRNL286: Unable to enter Protected Mode',7,7,7,13,10,'$'
;complain:
;	pop	dx
        push    cs
        pop     ds          		; DS:DX -> error message
        mov     ah,9        		; Print error message
        int     21h
GoodBye:
	mov	ax, 4CFFh
	int	21h
cEnd nogen
```
## Description

- **Inferred:** 157 lines of masm-win assembly. The body contains 0 call/jump instructions and references 14 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 12 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 12 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BH, BL, BX, CL, CS, CX, DI, DS, DX, ES, SI |
| Push / pop | 6 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 263 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 431 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 263

ife ROM
externNP SwitchToPMODE
externNP LKAllocSegs
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 431
ife ROM
	BootTrace	'b'
	call	SwitchToPMODE	; BX -> LDT, DS -> CS(DS), SI start of memory
	BootTrace	'c'
endif
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [LDT_Init](/functions/win31-core-kernel/ldt-init-44fba8ee) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocAlias](/functions/win31-core-kernel/allocalias-fa837440) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IAllocDStoCSAlias](/functions/win31-core-kernel/iallocdstocsalias-907a62ca) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [inner_alloc_selector](/functions/win31-core-kernel/inner-alloc-selector-fefd707e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-6e0989f5) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [get_sel](/functions/win31-core-kernel/get-sel-ae779c5c) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [IFreeSelector](/functions/win31-core-kernel/ifreeselector-e5875439) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [free_sel](/functions/win31-core-kernel/free-sel-1b7b5a92) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [FreeSelArray](/functions/win31-core-kernel/freeselarray-21c9733c) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [GrowSelArray](/functions/win31-core-kernel/growselarray-b31b6990) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [PreallocSel](/functions/win31-core-kernel/preallocsel-beb38a8e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [far_alloc_data_sel](/functions/win31-core-kernel/far-alloc-data-sel-3ba9010e) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_data_sel](/functions/win31-core-kernel/alloc-data-sel-28547362) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [alloc_sel](/functions/win31-core-kernel/alloc-sel-60addac0) — WIN31/CORE/KERNEL/2PROTECT.ASM
- [fill_in_selector_array](/functions/win31-core-kernel/fill-in-selector-array-7e5cf2ab) — WIN31/CORE/KERNEL/2PROTECT.ASM

There are 57 more functions in [WIN31/CORE/KERNEL/2PROTECT.ASM](/files/win31-core-kernel/2protect-asm-36985748).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
