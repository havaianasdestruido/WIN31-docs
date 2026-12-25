---
title: "LKExeHeader (KERNEL)"
description: "LKExeHeader is an assembly entry point in WIN31/CORE/KERNEL/LDSELF.ASM (line 227) that performs a specific step of the subsystem it belongs to."
keywords:
  - "LKExeHeader"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/lkexeheader-c2f6c232"
sidebar_label: "LKExeHeader"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LKExeHeader is an assembly entry point in WIN31/CORE/KERNEL/LDSELF.ASM (line 227) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"LKExeHeader (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LKExeHeader, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lkexeheader-c2f6c232\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/lkexeheader-c2f6c232\",\"name\":\"LKExeHeader\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LKExeHeader\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LKExeHeader

LKExeHeader is an assembly entry point in WIN31/CORE/KERNEL/LDSELF.ASM (line 227) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDSELF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDSELF.ASM#L227) |
| Lines | 227-476 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	LKExeHeader,<PUBLIC,NEAR>,<si,di,ds>
```
## Full definition

```nasm
cProc	LKExeHeader,<PUBLIC,NEAR>,<si,di,ds>
	parmW	pMem
	parmD   pfilename
	localW	nchars
cBegin
	lds	si,pfilename
	xor	ax,ax
	mov	al,ds:[si].opLen
	inc	ax			; include null byte
	mov	nchars,ax

	mov	ds,pMem
	xor	si,si
	mov	di,ds:[si].ne_enttab	; Compute size of resident new header
	add	di, 6			; Room for one block of entries
	push	si
	mov	si, ds:[si].ne_enttab	; Scan current entry table

calc_next_block:
	lodsw
	xor	cx, cx
	mov	cl, al
	jcxz	calc_ent_sized

	cmp	ah, ENT_UNUSED		; 6 bytes per unused block
	jne	calc_used_block
	add	di, 6
	jmps	calc_next_block

calc_used_block:
	errnz	<5-SIZE PENT>
	mov	bx, cx
	shl	bx, 1
	add	di, bx
	add	di, bx			; 5 bytes per entry
	add	di, cx

	add	si, bx
	add	si, cx			; Skip the block
	cmp	ah, ENT_MOVEABLE
	jne	calc_next_block

calc_moveable_block:
	add	si, bx
	add	si, cx			; Skip the block
	jmps	calc_next_block

calc_ent_sized:
	pop	si
	mov	cx,ds:[si].ne_cseg	; + 3 * #segments

; Reserve space for segment reference bytes

	add	di,cx
	shl	cx,1

; Reserve space for ns_handle field in segment table

	add	di,cx
	errnz	<10-SIZE NEW_SEG1>

if LDCHKSUM

; Reserve space for segment chksum table (2 words per segment)

	add	di,cx
	add	di,cx
endif


; Reserve space for file info block at end

	add	di,16			; 16 bytes of slop
	add	di,nchars		; + size of file info block

	xor	ax,ax			; Allocate a block for header
	cCall	IGlobalAlloc,<GA_MOVEABLE,ax,di>
	push	ax
	cCall	IGlobalLock,<ax>
	pop	ax
	push	dx
	cCall	IGlobalUnlock,<ax>
	pop	ax
	mov	es,ax			; ES:DI -> new header location
	xor	di,di
	cld				; DS:SI -> old header
	mov	cx,SIZE NEW_EXE		; Copy fixed portion of header
	cld
	rep	movsb
	mov	cx,es:[ne_cseg] 	; Copy segment table
	mov	es:[ne_segtab],di
recopyseg:

if ROM

; This code assumes kernel segments will not need to be reloaded from ROM
; and so doesn't set the ns_sector field like LoadExeHeader().

	lodsw				; ns_sector has segment selector in ROM
	mov	bx,ax
	stosw
else
	movsw				; ns_sector
endif
	movsw				; ns_cbseg
	lodsw				; ns_flags
	errnz	<4-ns_flags>
	and	ax,not NS286DOS 	; Clear 286DOS bits
if ROM
	or	ax,NENOTP+4000h+NSINROM+NSLOADED  ; library code in ROM
else
	or	ax,NENOTP+4000h 	; Mark library code segments
endif
	stosw
	movsw				; ns_minalloc
	errnz	<8-SIZE NEW_SEG>
if ROM
	mov	ax,bx
else
	xor	ax,ax
endif
	stosw				; one word for ns_handle field
	errnz	<10-SIZE NEW_SEG1>
	loop	recopyseg

recopysegx:
	mov	cx,es:[ne_restab]	; Copy resource table
	sub	cx,es:[ne_rsrctab]
	mov	es:[ne_rsrctab],di
	rep	movsb
rerestab:
	mov	cx,es:[ne_modtab]	; Copy resident name table
	sub	cx,es:[ne_restab]
	mov	es:[ne_restab],di
	rep	movsb

	mov	cx,es:[ne_imptab]	; Copy module xref table
	sub	cx,es:[ne_modtab]
	mov	es:[ne_modtab],di
	rep	movsb

	mov	es:[ne_psegrefbytes],di ; Insert segment reference byte table
	mov	cx,es:[ne_cseg]
	mov	al,0FFh
	rep	stosb			; initialize to not-loaded condition

	mov	es:[ne_pretthunks],di	; Setup return thunks

if LDCHKSUM
	mov	es:[ne_psegcsum],di	; Setup segment chksum table
	mov	cx,es:[ne_cseg]
	jcxz	resetsegcsumexit
	xor	ax,ax
	shl	cx,1			; Two words per segment
	rep	stosw
resetsegcsumexit:
endif
	mov	cx,es:[ne_enttab]	; Copy imported name table
	sub	cx,es:[ne_imptab]
	mov	es:[ne_imptab],di
	jcxz	reenttab
	rep	movsb

reenttab:
	mov	es:[ne_enttab],di
					; Scan current entry table
	xor	ax, ax			; First entry in block
	mov	bx, di			; Pointer to info for this block
	stosw				; Starts at 0
	stosw				; Ends at 0
	stosw				; And is not even here!

copy_next_block:
	lodsw				; Get # entries and type
	xor	cx, cx
	mov	cl, al
	jcxz	copy_ent_done

	mov	al, ah
	cmp	al, ENT_UNUSED
	jne	copy_used_block

	mov	ax, es:[bx].PM_EntEnd	; Last entry in current block
	cmp	ax, es:[bx].PM_EntStart	; No current block?
	jne	end_used_block

int 3
	add	es:[bx].PM_EntStart, cx
	add	es:[bx].PM_EntEnd, cx
	jmps	copy_next_block

end_used_block:
	mov	es:[bx].PM_EntNext, di	; Pointer to next block
	mov	bx, di
	add	ax, cx			; Skip unused entries
	stosw				; First in new block
	stosw				; Last in new block
	xor	ax, ax
	stosw				; End of list
	jmps	copy_next_block

copy_used_block:
	add	es:[bx].PM_EntEnd, cx	; Add entries in this block
	cmp	al, ENT_MOVEABLE
	je	copy_moveable_block

copy_fixed_block:
	stosb				; Segno
	movsb				; Flag byte
	stosb				; segno again to match structure
	movsw				; Offset
	loop	copy_fixed_block
	jmps	copy_next_block

copy_moveable_block:
	stosb				; ENT_MOVEABLE
	movsb				; Flag byte
	add	si, 2			; Toss int 3Fh
	movsb				; Copy segment #
	movsw				; and offset
	loop	copy_moveable_block
	jmps	copy_next_block

copy_ent_done:


	xor	bx,bx
	mov	es:[bx].ne_usage,1
	mov	es:[bx].ne_pnextexe,bx
	mov	es:[bx].ne_pautodata,bx

	mov	cx,nchars
	mov	es:[bx].ne_pfileinfo,di
	lds	si,pfilename
	rep	movsb

	SetKernelDS
	mov	ax,winVer
	mov	es:[bx].ne_expver,ax
if ROM
	or	es:[bx].ne_flags,NENONRES OR NEMODINROM ;have disc code & in ROM
else
	or	es:[bx].ne_flags,NENONRES ; Remember that we have
						; discardable code
endif
	UnSetKernelDS
	cCall	SetOwner,<es,es>
	mov	ax,es
reexit:
cEnd
```
## Description

- **Inferred:** 250 lines of masm-win assembly. The body contains 4 call/jump instructions and references 11 registers.
- Calls: IGlobalAlloc, IGlobalLock, IGlobalUnlock, SetOwner.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pMem` | `WORD` | **Inferred:** declared with `parmW	pMem`, a stack argument. |
| `pfilename` | `DWORD` | **Inferred:** declared with `parmD   pfilename`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 15 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 15 conditional jumps and 3 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BX, CL, CX, DI, DS, DX, ES, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 247 | import | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 772 | call | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 804 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 247

externNP SaveState
externNP LKExeHeader
externNP GetPureName
externNP SegmentNotPresentFault
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 772

	mov	si,dataOffset ROMKRNL
	cCall	LKExeHeader,<segLoadBlock,ds,si>
	or	ax,ax
	jnz	hdr_ok
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 804
; Load new EXE header for KERNEL.EXE from memory

	cCall	LKExeHeader,<segLoadBlock,ssdi>
	BootTrace	't'
	add	sp,SIZE OPENSTRUC + 127
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 303 | call | confirmed |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-9ba27c9f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 305 | call | confirmed |
| [IGlobalUnlock](/functions/win31-core-kernel/iglobalunlock-20bedc78) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 308 | call | confirmed |
| [SetOwner](/functions/win31-core-kernel/setowner-14ee9178) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 473 | call | confirmed |

## Related functions

- [FarEntProcAddress](/functions/win31-core-kernel/farentprocaddress-a61eaff2) — WIN31/CORE/KERNEL/LDSELF.ASM
- [AppLoaderEntProcAddress](/functions/win31-core-kernel/apploaderentprocaddress-e1df9adf) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarFindOrdinal](/functions/win31-core-kernel/farfindordinal-9c60f4bf) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarLoadSegment](/functions/win31-core-kernel/farloadsegment-c090f7ec) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarAllocSeg](/functions/win31-core-kernel/farallocseg-be1451a4) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarDeleteTask](/functions/win31-core-kernel/fardeletetask-2069ec67) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarUnlinkObject](/functions/win31-core-kernel/farunlinkobject-0b6526cb) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyLower](/functions/win31-core-kernel/farmylower-0874c0e0) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyUpper](/functions/win31-core-kernel/farmyupper-822f356e) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyAlloc](/functions/win31-core-kernel/farmyalloc-8cfdd79c) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyAllocLinear](/functions/win31-core-kernel/farmyalloclinear-10933a43) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyLock](/functions/win31-core-kernel/farmylock-dace122d) — WIN31/CORE/KERNEL/LDSELF.ASM
- [FarMyFree](/functions/win31-core-kernel/farmyfree-9b803853) — WIN31/CORE/KERNEL/LDSELF.ASM
- [Far_genter](/functions/win31-core-kernel/far-genter-c610e393) — WIN31/CORE/KERNEL/LDSELF.ASM
- [Far_lalign](/functions/win31-core-kernel/far-lalign-cd46c18d) — WIN31/CORE/KERNEL/LDSELF.ASM
- [Far_lrepsetup](/functions/win31-core-kernel/far-lrepsetup-d9b73cc8) — WIN31/CORE/KERNEL/LDSELF.ASM

There are 2 more functions in [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
