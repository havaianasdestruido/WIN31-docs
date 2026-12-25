---
title: "SegReloc (KERNEL)"
description: "SegReloc is an assembly entry point in WIN31/CORE/KERNEL/LDRELOC.ASM (line 116) that performs a specific step of the subsystem it belongs to."
keywords:
  - "SegReloc"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/segreloc-238b6df8"
sidebar_label: "SegReloc"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SegReloc is an assembly entry point in WIN31/CORE/KERNEL/LDRELOC.ASM (line 116) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"SegReloc (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"SegReloc, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/segreloc-238b6df8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/segreloc-238b6df8\",\"name\":\"SegReloc\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"SegReloc\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# SegReloc

SegReloc is an assembly entry point in WIN31/CORE/KERNEL/LDRELOC.ASM (line 116) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDRELOC.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDRELOC.ASM#L116) |
| Lines | 116-599 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	SegReloc,<NEAR,PUBLIC>,<si,di,ds>
```
## Full definition

```nasm
cProc	SegReloc,<NEAR,PUBLIC>,<si,di,ds>
	parmW   hexe
	parmD   prleinfo
	parmW   creloc
	parmD   pseginfo
	parmW   fdataseg
	parmW   fh
	localW  himpexe
	localW  hseg
	localW  pseg
	localW  hifileoff
	localW  lofileoff
	localV  rlerec,<SIZE NEW_RLC>
	localW  fOsfixup		;bool set if a floating-pt osfixup.
	localW	old_access
cBegin
	les	si, pseginfo
	mov	dx, es:[si].ns_handle	; Get handle to segment
	mov	hseg, dx
	test	dl, GA_FIXED
	jnz	sr_nolock
	cCall	GlobalLock,<dx>
sr_nolock:

	mov	pseg, dx
ife PMODE32
	cCall	GetAccessWord,<dx>
else
.386p
	lar	eax, edx
	shr	eax, 8
.286
endif
	mov	old_access, ax
	test	al, DSC_CODE_BIT
	jz	short access_ok
	mov	al, DSC_PRESENT+DSC_DATA
	mov	bx, dx

	push	ds
if ROM and PMODE32
	SetKernelDS
	mov	ds, gdtdsc
	UnsetKernelDS
else
	mov	ds, gdtdsc
endif
	and	bl, not 7
	mov	word ptr ds:[bx].dsc_access, ax
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	ds
access_ok:

	mov	fOsfixup,0		; set flag initially to false.
	mov	si,OFF_prleinfo
	mov	ax,SEG_prleinfo
	or	ax,ax
	jz	@F
	jmp	srloop1
@@:

	xor	dx,dx
	xor	cx,cx
	mov	bx,fh
	mov	ax,4201h
	DOSCALL				; Get current file offset
	jnc	@F
	krDebugOut <DEB_ERROR or DEB_krLoadSeg>, "Get file offset failed"
;	Debug_Out "Get file offset failed."
	jmps	srbadrle1
@@:
	mov	hifileoff,dx
	mov	lofileoff,ax
srloop:
	mov	ax,SEG_prleinfo
	or	ax,ax			; Did we get a handle to RLE?
	jnz	srloop1			; No, continue


	mov	cx,hifileoff		; OPTIMIZE this to read in more
	mov	dx,lofileoff		;  than one record at a time!!
	mov	bx,fh
	mov	ax,4200h
	DOSCALL				; Seek to current offset
	jnc	@F
	krDebugOut DEB_ERROR, "Seek failed."
;	Debug_Out "Seek failed."
srbadrle1:
	jmp	srbadrle
@@:
	push	ss
	pop	ds
	lea	dx,rlerec
	mov	cx,SIZE NEW_RLC
	add	lofileoff,cx
	adc	hifileoff,0
	mov	ah,3Fh
	DOSCALL				; Read next record
	jnc	@F
	krDebugOut DEB_ERROR, "Read record failed"
;	Debug_Out "Read record failed"
	jmps	srbadrle1
@@:
	cmp	ax,cx
	je	@F
	krDebugOut DEB_ERROR, "Read #AX bytes, expecting #CX."
	jmp	srbadrle

srosfijmp:
	jmp	srosfixup

@@:
	mov	ax,ss
	mov	si,dx

srloop1:
	mov	ds,ax
	mov	ax,ds:[si].nr_proc
	mov	cx,NRRTYP
	and	cl,ds:[si].nr_flags
	or	cx,cx
	jz	srint			; Internal Reference
	cmp	cl,OSFIXUP
	je	srosfijmp
	.errnz	NRRINT
	mov	bx,ds:[si].nr_mod	; Here if Import Ordinal/Name
	sub	bx,1
	jnc	@F
	krDebugOut DEB_ERROR, "Zero import module."
	jmps	srbadrle
@@:
	shl	bx,1
	mov	es,hexe
	add	bx,es:[ne_modtab]
	mov	bx,es:[bx]
	mov	himpexe,bx
	or	bx,bx
	jz	srbadimp
	dec	cx			; (sleaze) if cx == 2, then Import Name
	jz	srrord			; else Import Ordinal
	.errnz	NRRORD - 1
	.errnz	NRRNAM - 2

srrnam:						; Convert name to ordinal
	cCall	GetStringPtr,<hexe,fh,ax>
	cCall	FindOrdinal,<himpexe,dxax,fh>
	mov	bx,himpexe
	or	ax,ax
	jz	srbadimp
srrord:
if KDEBUG
	cCall	EntProcAddress,<bx,ax,0>; we do want to RIP for failure
else
	cCall	EntProcAddress,<bx,ax>
endif
	jcxz	srbadimp
	jmp	dorle

srbadimp:
if kdebug
	mov	dx, hExe
	mov	ax, himpexe
	krDebugOut <DEB_WARN or DEB_krLoadSeg>, "%dx1 failed implicit link to %ax0"
endif
	mov	dx,cs
	mov	ax,codeOFFSET UndefDynlink
	jmp	dorle

srbadrle:
	jmp	srfail

srdone1:
	jmp	srdone

srint:
	mov	dl,NRSTYP		; DL = fixup type
	and	dl,ds:[si].nr_stype
	mov	cl,ds:[si].nr_segno
	or	cx,cx
	jnz	@F
	krDebugOut DEB_ERROR, "NULL segment in fixup."
	jmp	srbadrle
@@:
	mov	bx,hexe
	cmp	cl,ENT_MOVEABLE
	je	srrord
	mov	es,bx
	mov	bx,cx
	dec	bx
	cmp	es:[ne_cseg],bx
	jnbe	@F
	krDebugOut DEB_ERROR, "Invalid segment in fixup."
	jmp	srbadrle		; Error if invalid segno
@@:
	push	ax			; Save offset
	shl	bx,1
	mov	ax,bx
	shl	bx,1
	shl	bx,1
	add	bx,ax			; BX *= 10
	.errnz	10 - SIZE NEW_SEG1
	add	bx,es:[ne_segtab]
	cmp	dl,NRSOFF		; Offset only fixup?
	je	srint2			; Yes, go do it then (DX ignored then)
if ROM
	test	byte ptr es:[bx].ns_flags, NSALLOCED OR NSLOADED
else
	test	byte ptr es:[bx].ns_flags, NSALLOCED
endif
	jz	srint1
	mov	ax, es:[bx].ns_handle
	or	ax,ax
	jnz	@F
	krDebugOut DEB_ERROR, "NULL handle."
	jmp	srbadrle
@@:

	test	al,GA_FIXED
	jnz	srint2
	HtoS	ax
	mov	cx,ax			; for the jcxz below
	jmps	srint2

srbadrlej:
	jmp	srbadrle

srint1:
int 3
int 3
	cCall	LoadSegment,<es,cx,fh,fh>
srint2:
	mov	dx,ax
	pop	ax
	or	cx,cx
	jnz	@F
	krDebugOut DEB_ERROR, "Can't load segment."
	jmp	srbadrlej

@@:
dorle:
	push	ax
	push	dx
	mov	ax,SEG_prleinfo
	or	ax,ax			; Did we get a handle to RLE?
	jnz	@F			; No, continue
	mov	ax,ss			; Assume reading from stack
@@:
	mov	ds,ax
	mov	bl,NRSTYP
	and	bl,ds:[si].nr_stype
	mov	cx,NRADD
	and	cl,ds:[si].nr_flags
	mov	di,ds:[si].nr_soff
	mov	ds, pseg
	pop	dx
	pop	ax
	cmp	bl,NRSSEG
	je	srsseg
	cmp	bl,NRSPTR
	je	srsptr
	cmp	bl,NRSOFF
	je	srsoff
	cmp	bl,NRSBYTE
	je	srsbyte

	krDebugOut DEB_ERROR, "Unknown fixup #BX"
ife	KDEBUG
	jmps	nextrle
endif

nextrlenz:				; if NZ at this point, something broke
	jz	nextrle
;	jnz	srfail
	jmp	srfail

nextrle:
	mov	ax,1
	add	si,SIZE NEW_RLC
	dec	creloc
	jle	srdone2
	jmp	srloop

srdone2:jmp	srdone

; Lo-byte fixup chain (always additive)



beg_fault_trap	srfailGP
srsbyte:
	add	ds:[di],al
	jmp	nextrle

; Offset fixup chain
srsoff:
	cmp	fOsfixup,0		; is it a floating-pt. osfixup?
	jnz	srsosfixup		; yes, goto special case code.

	mov	dx, ax			; fall through into segment fixup

; Segment fixup chain
srsseg:
	jcxz	srsseg1
	add	ds:[di],dx
	jmp	nextrle

srsseg1:
	or	cx, -1
srsseg2:
	mov	bx,dx
	xchg	ds:[di],bx
	mov	di,bx
	inc	bx
	loopnz	srsseg2			; if CX == 0, we're broken
	jmp	nextrlenz

; Segment:Offset fixup chain
srsptr:
	jcxz	srsptr1
	add	ds:[di],ax
	add	ds:[di+2],dx
	jmp	nextrle

srsptr1:
	or	cx, -1
srsptr2:
	mov	bx,ax
	xchg	ds:[di],bx
	mov	ds:[di+2],dx
	mov	di,bx
	inc	bx
	loopnz	srsptr2
	jmp	nextrlenz

; osfixup for floating-point instructions

fINT	EQU	0CDH
fFWAIT	EQU	09BH
fESCAPE EQU	0D8H
fFNOP	EQU	090H
fES	EQU	026H
fCS	EQU	02Eh
fSS	EQU	036h
fDS	EQU	03Eh
BEGINT	EQU	034h

FIARQQ	EQU	(fINT + 256*(BEGINT + 8)) - (fFWAIT + 256*fDS)
FISRQQ	EQU	(fINT + 256*(BEGINT + 8)) - (fFWAIT + 256*fSS)
FICRQQ	EQU	(fINT + 256*(BEGINT + 8)) - (fFWAIT + 256*fCS)
FIERQQ	EQU	(fINT + 256*(BEGINT + 8)) - (fFWAIT + 256*fES)
FIDRQQ	EQU	(fINT + 256*(BEGINT + 0)) - (fFWAIT + 256*fESCAPE)
FIWRQQ	EQU	(fINT + 256*(BEGINT + 9)) - (fFNOP  + 256*fFWAIT)
FJARQQ	EQU	256*(((0 shl 6) or (fESCAPE and 03Fh)) - fESCAPE)
FJSRQQ	EQU	256*(((1 shl 6) or (fESCAPE and 03Fh)) - fESCAPE)
FJCRQQ	EQU	256*(((2 shl 6) or (fESCAPE and 03Fh)) - fESCAPE)

osfixuptbl  label word                  ; table has 12 entries - six for int
	DW	FIARQQ, FJARQQ
	DW	FISRQQ, FJSRQQ
	DW	FICRQQ, FJCRQQ
	DW	FIERQQ, 0h
	DW	FIDRQQ, 0h
	DW	FIWRQQ, 0h
osfixuptbllen = $-osfixuptbl            ; six to convert FWAIT to NOP
        DW      fFNOP - fFWAIT, 0
	DW	fFNOP - fFWAIT, 0
	DW	fFNOP - fFWAIT, 0
	DW	fFNOP - fFWAIT, 0
	DW	fFNOP - fFWAIT, 0
        DW      FIWRQQ, 0h              ; leave this one in for emulator

srsosfixup:
	add	ds:[di][0],ax
	add	ds:[di][1],dx
	mov	fOsfixup,0		; clear flag for next record.
	jmp	nextrle
end_fault_trap

srfailGP:
;	fault_fix_stack
	pop	ax
	pop	dx
	krDebugOut DEB_ERROR, "Fault in SegReloc #AX #DX"
srfail:
if KDEBUG
	mov	bx,hexe
;	xor	bx,bx
	krDebugOut DEB_ERROR, "%BX1 has invalid relocation record"
;	kerror	ERR_LDRELOC,<Invalid relocation record in >,es,bx
endif
	xor	ax,ax
	jmps	srdone


; OSFIXUPs for floating-point instructions.
;
; The fixup is applied by adding the first word (ax) to the
; coprocessor intruction, and for fixups 1-3 also adding the
; second word (dx) to the instruction+1. Generalize, by having
; dx=0 for fixups 4-6 and always adding dx to instruction+1.
;
; Note: the relocation type is marked NRSOFF by the linker,
; but we must apply these fixups differently.  Here we know
; it is an osfixup, so set the flag fOsfixup so that later
; when we test the type, we can apply the fixup correctly.
;
; 06-Oct-1987. davidhab.

; Wed 10-May-1989 19:28:50  -by-  David N. Weise  [davidw]
;
; Actually, due to the way the emulator does fwait polling
; of exceptions we must send the NOP FWAIT pairs to the
; emulator even if a math coprocessor is available.

srosfixup:
	mov	es,hexe
	test	es:[ne_flags],NEPROT	; OS/2 app
	jnz	srosf_skip		;  then never fix up!
	SetKernelDS	es
	mov	bx,ds:[si].nr_mod	; get OSFIXUP id
	cmp	bx,6			; is it NOP, FWAIT?
	jz	srosfixup1		;  if so always fix up!
	cmp	f8087,94		; 8087 installed?
	jnz	srosfixup1		; No, do OSFIXUP processing
	cmp	fastFP,0
	je	srosf_skip
	dec	bx
	shl	bx, 2
	cmp	bx, osfixuptbllen
	jae	srosfixup2
	add	bx, osfixuptbllen
	jmps	fast


srosf_skip:
	jmp	nextrle			; Yes, skip OSFIXUP processing

srosfixup1:
	dec	bx			; offset into table is (n-1) * 4
	shl	bx,1
	shl	bx,1
	cmp	bx,osfixuptbllen	; Make sure it is within table bounds
	jae	srosfixup2		; No, bad relocation
fast:	mov	ax,osfixuptbl[bx+0]	; Yes, get relocation value from table
	mov	dx,osfixuptbl[bx+2]	; get second part of fixup
	mov	fOsfixup,1		; set flag to mark our special type.
	jmp	dorle			; Go apply relocation

srosfixup2:
	jmp	srbadrle
	UnSetKernelDS	es

srdone:
	push	ax
	mov	cx, old_access
	test	cl, DSC_CODE_BIT
	jz	short no_reset_access
	mov	bx, pseg

	push	ds
if ROM and PMODE32
	SetKernelDS
	mov	ds, gdtdsc
	UnsetKernelDS
else
	mov	ds, gdtdsc
endif
	and	bl, not 7
	mov	word ptr ds:[bx].dsc_access, cx
if 0 ;;ROM and KDEBUG
	call	CheckROMSelector
endif
	pop	ds

no_reset_access:
	mov	ax, hseg
	test	al, 1
	jnz	srdone_nounlock
	cCall	GlobalUnLock,<ax>
srdone_nounlock:
	pop	ax
cEnd
```
## Description

- **Inferred:** 484 lines of masm-win assembly. The body contains 8 call/jump instructions and references 17 registers.
- Calls: GetAccessWord, CheckROMSelector, GetStringPtr, FindOrdinal, EntProcAddress, LoadSegment.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hexe` | `WORD` | **Inferred:** declared with `parmW   hexe`, a stack argument. |
| `prleinfo` | `DWORD` | **Inferred:** declared with `parmD   prleinfo`, a stack argument. |
| `creloc` | `WORD` | **Inferred:** declared with `parmW   creloc`, a stack argument. |
| `pseginfo` | `DWORD` | **Inferred:** declared with `parmD   pseginfo`, a stack argument. |
| `fdataseg` | `WORD` | **Inferred:** declared with `parmW   fdataseg`, a stack argument. |
| `fh` | `WORD` | **Inferred:** declared with `parmW   fh`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 72 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 72 conditional jumps and 2 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | NEAR, PUBLIC |
| Registers referenced | AH, AL, AX, BL, BX, CL, CS, CX, DI, DL, DS, DX, EAX, EDX, ES, SI, SS |
| Push / pop | 7 / 9 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 72 | import | confirmed |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 504 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 72

;externNP MyFree
externNP SegReloc
externNP MyAlloc
externNP MyAllocLinear			; MyAlloc with useful parameters
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 504
lm2:
				; Pass pseginfo, not hseg
	cCall	SegReloc,<hexe,essi,creloc,pseginfo,fdataseg,myfh>
lm2a:
	mov	cx,hrleseg
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetAccessWord](/functions/win31-core-kernel/getaccessword-ed210cd2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 142 | call | confirmed |
| [CheckROMSelector](/functions/win31-core-kernel/checkromselector-d689faaf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 166 | call | confirmed |
| [GetStringPtr](/functions/win31-core-kernel/getstringptr-f5029b7b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 262 | call | confirmed |
| [FindOrdinal](/functions/win31-core-kernel/findordinal-0910faa2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 263 | call | confirmed |
| [EntProcAddress](/functions/win31-core-kernel/entprocaddress-20a4056c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 269 | call | confirmed |
| [EntProcAddress](/functions/win31-core-kernel/entprocaddress-20a4056c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 271 | call | confirmed |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 347 | call | confirmed |
| [CheckROMSelector](/functions/win31-core-kernel/checkromselector-d689faaf) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 588 | call | confirmed |

## Related functions

- [UndefDynlink](/functions/win31-core-kernel/undefdynlink-ae5472f8) — WIN31/CORE/KERNEL/LDRELOC.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
