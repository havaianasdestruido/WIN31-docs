---
title: "SegLoad (KERNEL)"
description: "SegLoad is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 691) that performs a specific step of the subsystem it belongs to."
keywords:
  - "SegLoad"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/segload-918fd39e"
sidebar_label: "SegLoad"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SegLoad is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 691) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"SegLoad (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SegLoad, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/segload-918fd39e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/segload-918fd39e\",\"name\":\"SegLoad\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SegLoad\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SegLoad

SegLoad is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 691) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDSEG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDSEG.ASM#L691) |
| Lines | 691-1040 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	SegLoad,<NEAR,PUBLIC>,<si,di>
```
## Full definition

```nasm
cProc	SegLoad,<NEAR,PUBLIC>,<si,di>
	parmD   pseginfo
	parmW   segno
	parmW   psegsrc
	parmW   isfh
	localW  hseg
	localW  pseg
	localW  psegdest
	localD  prleinfo
	localW  retry
	localW  segoffset
	localW	pleaseNoLock		;1 if segment is 64K
	localW	allocTwice		;if first alloc fails, FreeTheWorld
cBegin
	mov	retry,1
	mov	segoffset, 0
	mov	allocTwice, 1
	les	si,pseginfo
	mov	ax,es:[si].ns_handle
	mov	hseg,ax
	Handle_To_Sel	al			; in case we don't lock
	mov	pleaseNoLock, 1
	test	es:[si].ns_flags, NSHUGESEG
	jnz	dont_touch		;big segs are always locked and present
	mov	pleaseNoLock, 0
	push    es
	cCall	MyLock,<ax>
	pop	es
	or	ax,ax
	jz	try_alloc	; wish I could "jnz saalloced"
dont_touch:
	jmps	saalloced

try_alloc:
	push	es
	xor	ax,ax
	mov	bx, es:[si].ns_minalloc
	xor	dx, dx
	cmp	bx, 1
	adc	dx, dx
	add	bx, 2		; We may have a 1 byte entry point at the
	adc	dx, 0		;  very end of a segment.  PatchCodeHandle
				;  will GP trying to decipher the prolog.
				; Allow room to read relocation word
ife PMODE32
	push	ds
	SetKernelDS

	cmp	fPadCode, 0
	je	@F
	add	bx, 14
	adc	dx, 0
@@:
	pop	ds
	UnSetKernelDS
endif
	cCall	IGlobalReAlloc,<hseg,dx,bx,ax>
	pop	es
	cmp	hseg,ax
	jz	sarealloced
saerr2:
	test	es:[si].ns_flags,NSDISCARD
	jz	dont_scream
	push	es
	cCall	DiscardTheWorld		; Maybe if we try again
	pop	es
	dec	allocTwice
	jz	try_alloc
	krDebugOut DEB_ERROR, "Out of mem loading seg %es2"
dont_scream:
	jmp	saerr1

sarealloced:				; ax == handle
	Handle_To_Sel	al
	cmp	pleaseNoLock, 0
	jnz	saalloced
	push	es
	cCall	MyLock,<hseg>
	pop	es
	or	ax,ax
	jz	saerr2

saalloced:
	mov	pseg,ax
	mov	psegdest,ax

sareread:
	push	es
	push	si
	push	ds				; We are going to trash this

	cld
	cmp	es:[si].ns_sector,0	; if sector == 0, then just init
	jnz	sa_read_from_disk	; segment to all 0's
;	mov	cx, es:[si].ns_minalloc	; convert minalloc == 0 to 64K
	GETSEGLEN pseg
	mov	cx, ax
	cmp	cx, 1			; set CF if 0000
	rcr	cx, 1			; this sets CF for odd byte of size
	xor	ax, ax
	xor	di, di
	mov	es, pseg		; start at pseg:0000
	call	get_rover_2
	rep	stosw
	adc	cx, cx
	rep	stosb			; this case now handled
	jmp	sa_after_read

sa_read_from_disk:
	mov	di,es:[si].ns_cbseg	; #bytes in segment to read

; If source segment address given then copy segment contents

	mov	bx,psegsrc		; Get source handle
	cmp	isfh,bx			; Is source a file handle?
	je	sa_read_file		; Yes, go read segment from file

; We are reading from preload buffer, bx == src seg address, di == len
	push	di			; No, set up for fast copy
	mov	OFF_prleinfo,di
	mov	SEG_prleinfo,bx
	pop	cx

if ROM
	mov	al,byte ptr es:[si].ns_flags+1	; Compressed seg in ROM?
	and	al,(NSINROM OR NSCOMPR) SHR 8
	cmp	al,(NSINROM OR NSCOMPR) SHR 8	; Both NSINROM & NSCOMPR must
	jnz	@f				;   be set
	jmp	sa_exp_seg
@@:
endif
	mov	ds,bx
	mov	es,pseg			; Writing to pseg
	call	get_rover_2
	xor	si,si
	xor	di,di
IF ROM
	clc				; HACK: 64K segs not allowed in ROM
					; because ns_sector always != 0
ELSE
	; need to handle case where seg size is 64K (cx == 0)
	cmp	cx, 1			; set carry if 0 for big/huge segs
ENDIF
ife PMODE32
	rcr	cx, 1			; set bit 15 if carry was set
	rep	movsw
	adc	cx, cx
	rep	movsb
else
.386
	mov	ax, cx
	rcr	cx, 1
	shr	cx, 1
	rep	movsd
	mov	cx, ax
	and 	cx, 3
	rep	movsb
.286
endif

	; we have now read 'cbseg' bytes from preload buffer, di == cbseg
	jmp	sa_zero_fill_rest

saerr1:
	xor	ax,ax
	jmp	sax

sa_read_file:
	; read segment contents from disk file, bx == file handle
	; ax = disk file sector

if 0	;KDEBUG
	push	ax
	push	ds
	SetKernelDS

	cmp	fPreloadSeg, 0
	jne	SHORT SkipDebugTrace

	mov	ax, segno
	krDebugOut	<DEB_TRACE or DEB_krLoadSeg>, "%ES0: reading segment #ax"
SkipDebugTrace:
	pop	ds
	UnSetKernelDS
	pop	ax
endif

; Get offset to data portion of segment in DX:AX
	mov	ax, es:[si].ns_sector
	xor	dx,dx
	mov	cx,es:[ne_align]
sa4a:
	shl	ax,1
	adc	dx, dx
	loop	sa4a			; DX:AX = file offset to segment

	mov	cx,dx			; Seek to beginning of segment data
	mov	dx,ax
	mov	ax,4200h		; lseek(bx, sector << align, SEEK_SET)
	DOSCALL
	jc	saerr
	mov	cx,di			; Get #bytes to read
	test	es:[si].ns_flags,NSRELOC
	jz	no_read_extra_word
	add	cx, 2			; Relocation word
no_read_extra_word:
	mov	ds,pseg			; Read segment from file
	xor	dx,dx
	mov	ah,3Fh
	test	es:[si].ns_flags,NSITER
	jz	@F
	call	iterated_data_seg
	jmps	sa_iter_done
@@:
	or	cx, cx			; if cx == 0 at this point, it is 64K
	jnz	not_huge_read

        cmp     es:[si].ns_minalloc,0   ; If minalloc isn't zero too, then the
        jnz     not_huge_read           ; segment is too small.  Case should't
                                        ; happen but does for dbwindow, mimic Win 3.0.

	mov	cx, 8000h
	DOSCALL				; read first 32K from disk
	jc	saerr
	add	dx, cx			; update destination address
	mov	ah, 3fh			; restore AX (doscall trashes it)
	DOSCALL				; read second 32K
	jc	saerr
	cmp	ax, cx
	jnz	saerr
	jmp	short sa_zero_fill_rest

not_huge_read:
	DOSCALL
sa_iter_done:
	jc	saerr			; Continue if no errors
	cmp	ax,cx			; Read ok, did we get what we asked for?
	jne	saerr			; No, fail
	test	es:[si].ns_flags,NSRELOC	; Relocation records?
	jz	sa_zero_fill_rest	; No, continue
	mov	ax, ds:[di]		; Extra word was read here
	mov	OFF_prleinfo, ax
	jmps	sa_zero_fill_rest
saerr:
	pop	ds
	pop	si
	pop	es
	mov	ax, -1			; File error
	jmps	sax

if ROM
sa_exp_seg:
	xor	si,si
	mov	es,pseg
	call	get_rover_2

	cCall	LZDecode,<es,bx,si,si>
	mov	di,ax
	or	ax,ax
	jnz	sa_zero_fill_rest

if KDEBUG
	Debug_Out "LZDecode of segment failed!"
endif
	pop	ds
	pop	si
	pop	es
	jmp	sax
endif

sa_zero_fill_rest:			; di == bytes written so far
	GETSEGLEN	pseg		; seg len to ax, 0 == 64K

	sub	ax,di			; Any uninitialized portion?
	jz	sa_after_read		; No, continue
	mov	es,psegdest		; Yes, set it to zero
	call	get_rover_2
	mov	cx,ax
	xor	ax,ax
	cld
	shr	cx, 1
	rep	stosw
	adc	cx, cx
	rep	stosb

sa_after_read:
	les	si, pseginfo

if LDCHKSUM
	mov	ds,psegdest
	xor	si,si
	mov	cx,di
	shr	cx,1
	xor	dx,dx
	cld
sa5b:
	lodsw
	xor	dx,ax
	loop	sa5b
endif
	cmp	pleaseNoLock, 0
	jnz	dont_patch
	push	dx
	cCall	<far ptr PatchCodeHandle>,<hseg>
	pop	dx
dont_patch:
	pop	ds			; Restore DS
	pop	si			; segment info pointer
	pop	es
	mov	ax,es:[si].ns_flags	; Are we loading a code segment?
	and	ax,NSDATA
	.errnz	NSCODE
	jnz	sa9

; Here when loading a code segment

if LDCHKSUM
	mov	cx,segno
	dec	cx
	shl	cx,1
	shl	cx,1
	mov	di,es:[ne_psegcsum]
	add	di,cx
	mov	cx,dx
	xchg	es:[di],cx
	jcxz	sa6a0
	cmp	cx,dx
	je	sa6a0
	dec	retry
	jl	sa6a1
	public	badsegread
badsegread:
	mov	ah,0Dh			; Disk Reset
	DOSCALL
	jmp	sareread
sa6a1:
	krDebugOut DEB_ERROR, "Segment contents invalid %es2"
	xor	ax,ax
	jmps	sax
sa6a0:
	mov	word ptr es:[di+2],0
endif

sa9:
	mov	dx,SEG_prleinfo
	mov	cx,OFF_prleinfo
	mov	bx,hseg
	mov	ax,pseg
sax:	or	ax,ax
cEnd
```
## Description

- **Inferred:** 350 lines of masm-win assembly. The body contains 10 call/jump instructions and references 10 registers.
- Calls: MyLock, IGlobalReAlloc, DiscardTheWorld, get_rover_2, iterated_data_seg, LZDecode.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pseginfo` | `DWORD` | **Inferred:** declared with `parmD   pseginfo`, a stack argument. |
| `segno` | `WORD` | **Inferred:** declared with `parmW   segno`, a stack argument. |
| `psegsrc` | `WORD` | **Inferred:** declared with `parmW   psegsrc`, a stack argument. |
| `isfh` | `WORD` | **Inferred:** declared with `parmW   isfh`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 43 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 43 conditional jumps and 2 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | NEAR, PUBLIC |
| Registers referenced | AH, AL, AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 12 / 18 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 402 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 402
lsdoit:
	push	es
	cCall	SegLoad,<essi,segno,ax,isfh>
	pop	es
	mov	hseg,0
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 717 | call | confirmed |
| [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 747 | call | confirmed |
| [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-a0f4b410) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 755 | call | confirmed |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 768 | call | confirmed |
| [get_rover_2](/functions/win31-core-kernel/get-rover-2-96a4508b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 793 | call | confirmed |
| [get_rover_2](/functions/win31-core-kernel/get-rover-2-96a4508b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 824 | call | confirmed |
| [iterated_data_seg](/functions/win31-core-kernel/iterated-data-seg-0b0158c0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 902 | call | confirmed |
| [get_rover_2](/functions/win31-core-kernel/get-rover-2-96a4508b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 945 | call | confirmed |
| [LZDecode](/functions/win31-core-kernel/lzdecode-32fa09a7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 947 | call | confirmed |
| [get_rover_2](/functions/win31-core-kernel/get-rover-2-96a4508b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 967 | call | confirmed |

## Related functions

- [AllocSeg](/functions/win31-core-kernel/allocseg-1e9ee88f) — WIN31/CORE/KERNEL/LDSEG.ASM
- [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) — WIN31/CORE/KERNEL/LDSEG.ASM
- [badsegread](/functions/win31-core-kernel/badsegread-8c681e4e) — WIN31/CORE/KERNEL/LDSEG.ASM
- [iterated_data_seg](/functions/win31-core-kernel/iterated-data-seg-0b0158c0) — WIN31/CORE/KERNEL/LDSEG.ASM
- [PatchCodeHandle](/functions/win31-core-kernel/patchcodehandle-9b493458) — WIN31/CORE/KERNEL/LDSEG.ASM
- [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) — WIN31/CORE/KERNEL/LDSEG.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
