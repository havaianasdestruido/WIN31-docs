---
title: "SwitchToPMODE (KERNEL) (3PROTECT.ASM)"
description: "SwitchToPMODE is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 194) that performs a specific step of the subsystem it belongs to."
keywords:
  - "SwitchToPMODE"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/switchtopmode-a8d9f8a0"
sidebar_label: "SwitchToPMODE"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SwitchToPMODE is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 194) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"SwitchToPMODE (KERNEL) (3PROTECT.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SwitchToPMODE, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/switchtopmode-a8d9f8a0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/switchtopmode-a8d9f8a0\",\"name\":\"SwitchToPMODE\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SwitchToPMODE\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SwitchToPMODE

SwitchToPMODE is an assembly entry point in WIN31/CORE/KERNEL/3PROTECT.ASM (line 194) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3PROTECT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3PROTECT.ASM#L194) |
| Lines | 194-335 |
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
	jnz	NoPMODE

	xor	bh, bh			; Set CPU type now
	cmp	cl, 3			; At least a 386?
	jb	NoPMODE

	mov	bl,WF_CPU386
	je	short @F		; If 386
	mov	bl,WF_CPU486		; No, assume 486 for now
@@:
	mov	WinFlags, bx		; Save away CPU type
	mov	word ptr [lpProc][0], di
	mov	word ptr [lpProc][2], es
	pop	ax	  		; PSP
	add	ax, 10h			; Skip the PSP
	mov	es, ax			; Give this to the DOS extender
	add	si, ax			; Start of memory available to us

					; THIS IS IT FOLKS!
	xor	ax, ax			; 16-bit app
	call	[lpProc]		; Switch to PROTECTED mode
	jc	NoPMODE			; No, still Real/Virtual mode

	mov	ax, cs
	and	al, 7			; LDT, Ring 3
	cmp	al, 7
	jne	short BadDPMI		; Insist on Ring 3!

	mov	bx, cs			; Allocate CS Alias
	DPMICALL 000Ah

	mov	MyCSAlias, ax		; Save CS Alias in DS

	mov	bx, ds			; Use alias to update code seg var
	mov	ds, ax
	assumes ds, CODE

	mov	MyCSDS, bx		; The DS selector

	mov	ds, bx
	ReSetKernelDS

	push	es
	push	si
	mov	ax, 168Ah		; See if we have MS-DOS extensions
	mov	si, dataoffset MS_DOS_Name_String
	int	2Fh			; DS:SI -> MS-DOS string
	cmp	al, 8Ah			; Have extensions?
	je	short BadDPMI		;  no extensions, screwed

	mov	[lpProc][0], di		; Save CallBack address
	mov	[lpProc][2], es

	mov	ax, 0100h		; Get base of LDT
	call	[lpProc]
	jc	short NoLDTParty
	verw	ax			; Writeable?
	jnz	short NoLDTParty	;  nope, don't bother with it yet

	mov	es, MyCSAlias
	assumes es,CODE
	mov	gdtdsc, ax
	assumes es,nothing

NoLDTParty:
	pop	si
	pop	es

	push	si			; Unlock all of our memory
	movzx	ebx, si
	shl	ebx, 4			; Linear address of start of our memory
	movzx	esi, es:[PDB_block_len]	; End of our memory
	shl	esi, 4
	sub	esi, ebx		; Size of our block
	mov	di, si
	shr	esi, 10h
	mov	cx, bx
	shr	ebx, 10h
	mov	ax, 0602h
	int	31h			; Mark region as pageable.

	pop	bx
	mov	ax, 2			; Convert start of memory to selector
	int	31h
	mov	si, ax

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
	mov	di, dataOffset MyCallStruc	; ES:DI points to call structure
	mov	ax, 0301h			; Call Real Mode Procedure
	int	31h
	jmps	GoodBye

RModeCode:
	mov	dx, codeoffset szInadequate
	mov	ah, 9
	int	21h
	retf

;Inadequate:
;	DB	'KRNL386: Inadequate DPMI Server',13,10,'$'
externB	<szNoPMode, szInadequate>

NoPMODE:				; NOTE: stack trashed...
	mov	dx, codeoffset szNoPMode

;	call	complain
;        DB      'KRNL386: Unable to enter Protected Mode',13,10,'$'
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

- **Inferred:** 142 lines of masm-win assembly. The body contains 0 call/jump instructions and references 16 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 9 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 9 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BH, BL, BX, CL, CS, CX, DI, DS, DX, EBX, ES, ESI, SI |
| Push / pop | 6 / 6 |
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

- [LDT_Init](/functions/win31-core-kernel/ldt-init-c8fe8e16) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelector](/functions/win31-core-kernel/allocselector-9c25f130) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [AllocSelectorArray](/functions/win31-core-kernel/allocselectorarray-2cf2eb8a) — WIN31/CORE/KERNEL/3PROTECT.ASM
- [get_sel](/functions/win31-core-kernel/get-sel-2bf2a888) — WIN31/CORE/KERNEL/3PROTECT.ASM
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
