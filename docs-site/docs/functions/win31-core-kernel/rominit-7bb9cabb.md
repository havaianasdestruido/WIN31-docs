---
title: "ROMInit (KERNEL)"
description: "ROMInit is an assembly entry point in WIN31/CORE/KERNEL/ROM.ASM (line 97) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ROMInit"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/rominit-7bb9cabb"
sidebar_label: "ROMInit"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ROMInit is an assembly entry point in WIN31/CORE/KERNEL/ROM.ASM (line 97) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ROMInit (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ROMInit, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/rominit-7bb9cabb\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/rominit-7bb9cabb\",\"name\":\"ROMInit\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ROMInit\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ROMInit

ROMInit is an assembly entry point in WIN31/CORE/KERNEL/ROM.ASM (line 97) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/ROM.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ROM.ASM#L97) |
| Lines | 97-277 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if ROM |
| Parser | asm |

## Signature

```nasm
cProc	ROMInit,<PUBLIC,NEAR>,<es>
```
## Full definition

```nasm
cProc	ROMInit,<PUBLIC,NEAR>,<es>
	localW	selNewDS
	localW	selBaseMem
	localD	lpProc
if PMODE32
	localD	romhilinear
	localD	 linDOSBlock
	localD	 cbDOSBlock
endif
cBegin
if PMODE32
	mov	word ptr romhilinear[0], dx
	mov	word ptr romhilinear[2], cx
endif

; On entry we do not have a RAM copy of our data segment, set up a
; selector for on in the conventional memory block.  This will become
; the first block in the global heap...

	mov	cx,1			;allocate 1 selector to use for DS
	DPMICall 0000h
;;;	jc	RIFailed		; worry about this?

	mov	selNewDS,ax		;save new selector

	DPMICall 0000h			;and another for base memory ptr
;;;	jc	RIFailed		; worry about this?

	mov	selBaseMem,ax

	mov	bx,ds			;get base of conventional memory blk
	DPMICall 0006h			;  and PSP

if PMODE32
	mov	word ptr linDOSBlock[0], dx
	mov	word ptr linDOSBlock[2], cx
endif

	add	dx,100h+GA_ALIGN_BYTES	;point selBaseMem past PSP and
	adc	cx,0			;  align for initial heap sentinal
	and	dl,GA_MASK_BYTES
	mov	bx,selBaseMem
	DPMICall 0007h

ife PMODE32
	add	dx,10h+GA_ALIGN_BYTES	;align DS selector and leave room
	adc	cx,0			;  for heap sentinel & arena
	and	dl,GA_MASK_BYTES	;  (where DS arena goes)
	add	dx,10h
	adc	cx,0			;  (where DS goes)
endif

	push	cx			;save RAM DS base on stack
	push	dx

	mov	bx,selNewDS		;set base of new DS selector
	DPMICall 0007h

	xor	cx,cx			;set limit of new DS selector
	xor	dx,dx			;  to 64k for now
	dec	dx
	DPMICall 0008h


	xor	ax,ax
	mov	si,seg _DATA
	mov	dx,0E000h		;ASSUMES kernel ds < E000 & uncompress
					;  buffer < 2000 bytes
	push	es
	cCall	LZDecode,<bx,si,bx,dx>	; uncompress our DS
	pop	es

	mov	dx,ax			;ax = # expanded bytes, make this
	dec	dx			;  the new limit for selNewDS
	xor	cx,cx
	mov	bx,selNewDS
	DPMICall 0008h

	mov	ds,bx
	ReSetKernelDS


; Update the original data selector to point to the RAM copy

	mov	bx,seg _DATA		;orig DS selector
	pop	dx			;base of RAM data seg
	pop	cx
	DPMICall 0007h

	push	cx
	push	dx
	mov	cx,ds
	lsl	dx,cx			;increase limit of DS selector
	add	dx,ROMEXTRASTACKSZ	;  to include extra stack space
	xor	cx,cx
	DPMICall 0008h

	mov	cl,DSC_PRESENT OR DSC_DATA	; and make sure it's writable
	DPMICall 0009h

	pop	dx
	pop	cx

	mov	ds,bx			;use orig DS selector and free temp
	ReSetKernelDS

	mov	bx,selNewDS
	DPMICall 0001h

	mov	bx,cx			;convert RAM DS base to segment & save
	mov	cx,4
@@:	shr	bx,1
	rcr	dx,1
	loop	@b

	mov	MyDSSeg,dx

if PMODE32
.386p
	; now that we're looking at our ds, set the linear address of the
	; high ROM
	mov	eax, romhilinear
	or	eax, eax
	jnz	@F
	mov	eax, lmaHiROM
@@:	mov	linHiROM, eax
endif

; Set WinFlags to have the CPU type

	DPMICall 0400h			;returns CPU type in CL

	mov	ax,WF_CPU286
	cmp	cl,2
	jbe	@f
	mov	al,WF_CPU386
	cmp	cl,3
	je	@f
	mov	al,WF_CPU486
@@:
	mov	WinFlags,ax

if PMODE32
	push	es
	mov	ax, 168Ah		; See if we have MS-DOS extensions
	mov	si, dataoffset MS_DOS_Name_String
	int	2Fh			; DS:SI -> MS-DOS string
	cmp	al, 8Ah			; Have extensions?
	je	short NoLDTParty	;  no extensions, screwed

	mov	word ptr [lpProc][0], di	 ; Save CallBack address
	mov	word ptr [lpProc][2], es

	mov	ax, 0100h		; Get base of LDT
	call	[lpProc]
	jc	short NoLDTParty
	verw	ax			; Writeable?
	jnz	short NoLDTParty	;  nope, don't bother with it yet

	mov	gdtdsc, ax

NoLDTParty:
	pop	es

	;; now page-unlock the DOS block
	;;
	mov	bx, es:[PDB_Block_Len]
	DPMICALL    0006h
	mov	si, cx
	mov	di, dx
	mov	cx, word ptr linDOSBlock[0]
	mov	bx, word ptr linDOSBlock[2]
	sub	di, cx
	sbb	si, bx
	DPMICALL    0602h
endif

	xor	bx,bx			;return 0 in BX (for LDT_Init)
	mov	si,selBaseMem		;return selector to memory base in SI

cEnd
```
## Description

- **Inferred:** 181 lines of masm-win assembly. The body contains 1 call/jump instructions and references 12 registers.
- Calls: LZDecode.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 6 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 6 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BX, CL, CX, DI, DL, DS, DX, EAX, ES, SI |
| Push / pop | 6 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 329 | import | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 413 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 329

if ROM
externNP ROMInit
externNP SetOwner
externNP SetROMOwner
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 413

if ROM
	call	ROMInit 	; BX -> LDT, DS -> RAM DGROUP, SI -> start mem

else
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LZDecode](/functions/win31-core-kernel/lzdecode-32fa09a7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 166 | call | confirmed |

## Related functions

No other function shares this file.

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
