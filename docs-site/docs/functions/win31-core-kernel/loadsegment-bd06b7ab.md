---
title: "LoadSegment (KERNEL)"
description: "LoadSegment is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 263) that loads data into memory. Signature, definition, callers and call sites…"
keywords:
  - "LoadSegment"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/loadsegment-bd06b7ab"
sidebar_label: "LoadSegment"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LoadSegment is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 263) that loads data into memory. Signature, definition, callers and call sites\\u2026\",\"headline\":\"LoadSegment (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LoadSegment, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/loadsegment-bd06b7ab\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/loadsegment-bd06b7ab\",\"name\":\"LoadSegment\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LoadSegment\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LoadSegment

LoadSegment is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 263) that loads data into memory.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDSEG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDSEG.ASM#L263) |
| Lines | 263-621 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	LoadSegment,<PUBLIC,NEAR>,<si,di>
```
## Full definition

```nasm
cProc	LoadSegment,<PUBLIC,NEAR>,<si,di>
	parmW   hExe
	parmW   segno
	parmW   fh
	parmW   isfh
	localW  myfh
	localW  hrleseg
	localD  pseginfo
	localW  creloc
	localW  hseg
	localW  fdataseg
	localW  retries
	localW	SavePDB
if ROM
	localW	selROMrle
endif
	localW	pleaseNoLock		; 1 if shouldn't lock seg
cBegin
	mov	retries, 2
	xor	ax,ax
	mov	hrleseg,ax
	mov	hseg,ax
	mov	SavePDB, ax
	mov	pleaseNoLock, ax
if ROM
	mov	selROMrle,ax
endif
	not	ax
	mov	myfh,ax
	mov	es,hexe
	mov	si,segno
	dec	si
	cmp	es:[ne_cseg],si
	jg	ls_not_done		; wish we had auto jump sizing...
	jmp	lsdone
ls_not_done:
	shl	si,1
	mov	bx,si
	shl	si,1
	shl	si,1
	add	si,bx
	.errnz	10 - SIZE NEW_SEG1
	add	si,es:[ne_segtab]
	mov	SEG_pseginfo, es	; Save segment info pointer
	mov	OFF_pseginfo, si

IFNDEF NO_APPLOADER
	test	es:[ne_flags],NEAPPLOADER
	jnz	ls_special_load
ls_not_special_load:
ENDIF ;!NO_APPLOADER

	mov	bx,es:[si].ns_flags
	mov	ax, bx
	and	ax, NSHUGESEG
	mov	pleaseNoLock, ax

if ROM
	test	bh,(NSINROM SHR 8)	; Segment in ROM?
	jz	ls0b			;   no, go load it normally

	test	bl,NSLOADED		; Alread 'loaded' in ROM?
	jnz	chk_rom_seg
	push	es
        cCall   AllocSelector,<0>
	pop	es
	cCall	CloneROMSelector,<es:[si].ns_sector,ax>
	mov	selROMrle,ax
	mov	fh,ax			; Fake parmas to indicate loading
	mov	isfh,-1 		;   from memory and go load it
	jmps	ls1b

chk_rom_seg:
	test	bl,NSALLOCED		; ROM seg allocated & loaded into RAM?
	jnz	ls0b			;   yes, treat normally

	mov	ax,es:[si].ns_handle	; later code expects this
	jmp	DefineSeg		; define seg to debugger (maybe)
ls0b:
endif ;ROM

	test	bl,NSALLOCED
	jnz	ls1
	push	bx
	cCall	AllocSeg,<essi>		; No, so try allocating the segment
	pop	bx
	or	ax,ax
	jnz	ls1b
ls1:	mov	ax,es:[si].ns_handle
	mov	hseg,ax
	test	bl,NSLOADED
	jz	ls1b
	jmp	lsexit			; so MyLock at lsexit can swap them in

IFNDEF NO_APPLOADER
ls_special_load:
	mov	ax,segno
	cmp	ax,1
	je	ls_not_special_load	;* first segment normal load
	test	es:[si].ns_flags,NSLOADED
	jnz	ls_already_loaded
	cCall	LoadApplSegment, <hExe, fh, ax>
	jmp	lsx

ls_already_loaded:
	mov	ax,es:[si].ns_handle
	mov	hseg,ax
	jmp	lsexit
endif ;!NO_APPLOADER

ls1b:
	mov	ax,fh
	inc	ax			; Already have file handle?
	jz	ls2			; No, then get one and load segment
	dec	ax
	cmp	isfh,ax			; Yes, loading from memory?
	jne	lsdoit			; Yes, load it now
	jmps	ls2b			; No, load it now
ls2:
	SetKernelDS
	mov	ax, Win_PDB		; Save what PDB is supposed to be
	mov	SavePDB, ax		; since we will set it to kernel's PDB
	mov	ax,-1
	cCall	GetCachedFileHandle,<hExe,ax,ax> ; Get file handle from cache
ls2b:
	mov	myfh,ax
	mov	isfh,ax
	inc	ax
	jnz	lsdoit0
	cmp	SavePDB, ax		; If we saved the PDB, (ax=0)
	je	@F
	push	SavePDB			; better restore it!
	pop	Win_PDB
@@:
	jmp	lsdone
lsdoit0:
	dec	ax
lsdoit:
	push	es
	cCall	SegLoad,<essi,segno,ax,isfh>
	pop	es
	mov	hseg,0
	or	ax,ax
	jz	lsexit1

	inc	ax				; Did we get a file error?
	jnz	lsloaded
	mov	bx, myfh
	inc	bx				; Reading from memory?
	jz	lsexit1				;  no, fail
	dec	bx
	cmp	bx, fh				; We opened the file?
	je	lsexit1				;  no, fail
;;;	cCall	CloseCachedFileHandle,<bx>
	mov	bx, SavePDB
	mov	Win_PDB, bx
	cCall	FlushCachedFileHandle,<hExe>	; Close it
	dec	retries
	jz	lsbadfile
	jmps	ls2				; and try to re-open it.
	UnSetKernelDS
lsbadfile:
	krDebugOut	DEB_ERROR, "%ES2 I/O error reading segment"
lsexit1:
	jmp	lsexit

lsloaded:
	mov	hseg,bx
	mov	bx,es:[si].ns_flags
	test	bx,NSRELOC
	jnz	lm1x
	jmp	lschksum
lm1x:
	and	bx,NSDATA
	mov	fdataseg,bx
	mov	bx,myfh			; Loading from memory?
	inc	bx
	jnz	lm1			; No, continue
	mov	es,dx			; Yes, point to relocation info
	mov	si,cx
	cld
	lods	word ptr es:[si]
	mov	creloc,ax
	jmps	lm2
lm1:
	dec	bx
	mov	creloc,cx
	shl	cx,1
	shl	cx,1
	shl	cx,1
	.errnz	8 - SIZE new_rlc
	push	bx
	push	cx
	mov	ax,GA_MOVEABLE+GA_NODISCARD	; DO NOT WANT FIXED!!
	xor	bx,bx
	regptr	xsize,bx,cx
if PMODE32
.386
; We don't really want to cause an attempt to grow the global arena
; table or the LDT here!
	push	ds
	SetKernelDS
	cmp	FreeArenaCount,0	; free arena?
	jz	NoFreeArenas		; No
	cmp	CountFreeSel,0		; free selector?
NoFreeArenas:
	pop	ds
	UnsetKernelDS
	jz	lm1a			; No, then read one at a time
.286
endif
	cCall	IGlobalAlloc,<ax,xsize>
	mov	hrleseg,ax	; Save handle
	or	ax,ax		; Did we get the memory
	jz	lm1a		; No, then read one at a time

	cCall	IGlobalLock,<ax> ; Get the address of the relocation info
	mov	si, ax
	mov	es, dx
	pop	cx		; Restore byte count
	pop	bx		; Restore file handle
	push	ds
	mov	ds,dx
	assumes ds,nothing
	xor	dx,dx
	mov	ah,3Fh		; Read in relocation information
	DOSCALL
	pop	ds
	assumes ds,nothing
	jc	lserr2
	cmp	ax,cx
	jne	lserr2
	jmps	lm2

lm1a:
	pop	cx		; Restore byte count
	pop	bx		; Restore file handle
	xor	si,si
	mov	es,si		; Signal no records read
lm2:
				; Pass pseginfo, not hseg
	cCall	SegReloc,<hexe,essi,creloc,pseginfo,fdataseg,myfh>
lm2a:
	mov	cx,hrleseg
	jcxz	no_hrleseg
	push	ax
	cCall	IGlobalFree,<hrleseg>
	pop	ax
no_hrleseg:
	les	si,pseginfo
	or	ax,ax
	jnz	lschksum
lsdone2:
	jmps	lsdone

lserr2:
	krDebugOut DEB_ERROR, "Error reading relocation records from %es2"
	xor	ax,ax
	jmp	lm2a

lschksum:
	mov	ax, hseg                ; in case we aren't locking
	Handle_To_Sel	al
	cmp	pleaseNoLock, 0
	jnz	lschksum1
	cCall   MyLock,<hseg>
lschksum1:

if LDCHKSUM
	push	ax
	push	si
	mov	si,ax
	cCall	ZeroSegmentChksum
	pop	si
	cCall	CheckSegChksum		; destroys ax, bx, cx, dx, es
	pop	ax
endif

	les	si, pseginfo

if ROM

DefineSeg:
if SDEBUG
	push	ax			; save segment selector
endif
endif

if SDEBUG				; Tell debugger about new segment
	cmp	pleaseNoLock, 0
	jnz	keep_secrets
	mov	bx,es:[ne_restab]
	inc	bx
	mov	dx,es:[si].ns_flags
	mov	si, ax
	xor	ax, ax
	test	dx,NSDATA		; test to pass NSKCACHED too
	jz	sa8
	test	byte ptr es:[ne_flags],NEINST
	jz	sa8
	mov	ax,es:[ne_usage]
	dec	ax
sa8:
	mov	cx,segno
	dec	cx

	cCall	DebugDefineSegment,<esbx,cx,si,ax,dx>
keep_secrets:
endif

if ROM
if SDEBUG
	pop	ax			; recover segment selector
endif
	mov	dx,ax			; in case this is a ROM code seg,
					;   MyLock doesn't get called, but we
					;   want to return AX & DX = selector
endif

lsexit:
	mov	cx,hseg
	jcxz	lsdone
	mov	ax, cx			; in case we don't lock
	mov	dx, ax
	Handle_To_Sel    al
	cmp	pleaseNoLock, 0
	jnz	lsdone
	cCall	MyLock,<cx>
lsdone:
if ROM
	mov	cx,selROMrle		; If a segment was loaded from ROM,
	jcxz	@f			;   an extra selector was allocated
	push	ax			;   to point to reloc info--free that
	cCall	IFreeSelector,<cx>	 ;   now.
	pop	ax
@@:
endif
	mov	cx,myfh
	inc	cx
	jz	lsx
	dec	cx
	cmp	fh,cx
	je	lsx
	push	ax
	SetKernelDS
;;;	cCall	CloseCachedFileHandle,<cx>
	mov	ax, SavePDB
if KDEBUG
	or	ax, ax
	jnz	@F
	int 3
@@:
endif
	mov	Win_PDB, ax
	UnSetKernelDS
	pop	ax
lsx:
	mov	cx,ax
cEnd
```
## Description

- **Inferred:** 359 lines of masm-win assembly. The body contains 15 call/jump instructions and references 12 registers.
- Calls: AllocSelector, CloneROMSelector, AllocSeg, LoadApplSegment, GetCachedFileHandle, SegLoad, FlushCachedFileHandle, IGlobalAlloc, IGlobalLock, SegReloc.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hExe` | `WORD` | **Inferred:** declared with `parmW   hExe`, a stack argument. |
| `segno` | `WORD` | **Inferred:** declared with `parmW   segno`, a stack argument. |
| `fh` | `WORD` | **Inferred:** declared with `parmW   fh`, a stack argument. |
| `isfh` | `WORD` | **Inferred:** declared with `parmW   isfh`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 53 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 53 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BH, BL, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 14 / 16 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [StartModule](/functions/win31-core-kernel/startmodule-19d4ae3a) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 397 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1691 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1698 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1732 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2023 | call | confirmed |
| [BootAppl](/functions/win31-core-kernel/bootappl-801769e6) | [WIN31/CORE/KERNEL/LDAPPL.ASM](/files/win31-core-kernel/ldappl-asm-87a9dc2e) | 97 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 41 | import | confirmed |
| [GetCodeHandle](/functions/win31-core-kernel/getcodehandle-fbddd3e5) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 213 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 238 | import | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 920 | call | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 932 | call | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1174 | call | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1193 | call | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1196 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 125 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 36 | import | confirmed |
| [SegReloc](/functions/win31-core-kernel/segreloc-238b6df8) | [WIN31/CORE/KERNEL/LDRELOC.ASM](/files/win31-core-kernel/ldreloc-asm-f18fabac) | 347 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 78 | import | confirmed |
| [FarLoadSegment](/functions/win31-core-kernel/farloadsegment-c090f7ec) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 85 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 42 | import | confirmed |
| [EntProcAddress](/functions/win31-core-kernel/entprocaddress-20a4056c) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 515 | call | confirmed |
| [StartProcAddress](/functions/win31-core-kernel/startprocaddress-5622b443) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 1249 | call | confirmed |
| [GetStackPtr](/functions/win31-core-kernel/getstackptr-f107c7d8) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 1286 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/SCHEDULE.ASM](/files/win31-core-kernel/schedule-asm-cda0a302) | 61 | import | confirmed |
| [PokeAtSegments](/functions/win31-core-kernel/pokeatsegments-7f8dddd1) | [WIN31/CORE/KERNEL/SCHEDULE.ASM](/files/win31-core-kernel/schedule-asm-cda0a302) | 639 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 397
	mov	cx,es:[ne_autodata]
	jcxz	start_it_up		; no automatic data segment
	cCall	FarLoadSegment,<es,cx,fh,fh>
	or	ax,ax
	jnz	start_it_up		; auto DS loaded OK
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1691
	push	cx
	push	es
	cCall	FarLoadSegment,<es,di,0,-1>
	jmps	lms_DoneLoad
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1698
	push	cx
	push	es
	cCall	FarLoadSegment,<es,di,fh,fh>
	jmps	lms_DoneLoad
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1732
	pop	es
	dec	cx
	cCall	FarLoadSegment,<es,di,dx,cx>
	pop	cx
	push	ax
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2023
	or	bx,-1
	push	es
	cCall	FarLoadSegment,<es,ax,bx,bx>
	pop	es
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDAPPL.ASM, line 97
	mov	es:[si].ns_flags,ax		;* update flags
	mov	ax,1				;* first segment
	cCall	FarLoadSegment,<es,ax,fh,fh>
	jcxz	bal_fail			;* not enough memory
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 41
assumes CS,CODE

externNP LoadSegment
externNP MyLock
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 213
;	 jnz	 gchExit
	mov	dx,-1
	cCall	LoadSegment,<ds,cx,dx,dx>
	cCall	MyLock,<ax>
	xchg	ax,dx
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 238
;------------------------------------------------------------------------

externNP LoadSegment
externNP genter
externNP gleave
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 920
	mov	si,1
	mov	ax,-1			; Indicate loading from memory
	cCall	LoadSegment,<es,si,cs,ax>
	or	ax,ax
	jnz	ll1
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 932
	mov	si,4
	mov	ax,-1
	cCall	LoadSegment,<hExeHead,si,ds,ax>
	or	ax,ax
	jz	fail2
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1174
	cCall	MyLock,<hLoadBlock>
	mov	bx,-1			; Indicate loading from memory
	cCall	LoadSegment,<hExeHead,si,ax,bx>
	or	ax,ax
	jnz	ll2
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1193
; which has already been done for the primary code & data segments.

	cCall	LoadSegment,<hExeHead,2,0,-1>
	cCall	SetROMOwner,<ax,hExeHead>
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1196
	cCall	SetROMOwner,<ax,hExeHead>

	cCall	LoadSegment,<hExeHead,3,0,-1>
	cCall	SetROMOwner,<ax,hExeHead>
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 125
endif

externNP LoadSegment
;externNP MyLock
externNP htoa
```

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 36
externNP FindOrdinal
externNP EntProcAddress
externNP LoadSegment
externNP GetOwner
```

```nasm
; File: WIN31/CORE/KERNEL/LDRELOC.ASM, line 347
int 3
int 3
	cCall	LoadSegment,<es,cx,fh,fh>
srint2:
	mov	dx,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 78


externNP LoadSegment
cProc	FarLoadSegment,<PUBLIC,FAR,NODATA>
    parmW   hExe
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 85
    parmW   isfh
cBegin
	cCall	LoadSegment,<hExe,segno,fh,isfh>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 42
externNP MyLock
externNP LoadNRTable
externNP LoadSegment
externNP GetOwner
externNP GetCachedFileHandle
```

<details>
<summary>5 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 515

	mov	cx,-1			; Fixed, make sure it's loaded
	cCall	LoadSegment,<es,ax,cx,cx>
	or	ax,ax
	mov	dx,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 1249
	jz	sp1
	mov	di,es:[di]
	cCall	FarLoadSegment,<es,ax,fh,fh>
	jcxz	sp1
	mov	ax,di			; DX:AX is start address of module
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 1286
	push	ax
	mov	cx,-1
	cCall	FarLoadSegment,<es,dx,cx,cx>
	pop	ax			; Handle in DX and offset in AX
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/SCHEDULE.ASM, line 61
assumes es,NOTHING

externNP LoadSegment
externNP DeleteTask
externNP InsertTask
```

```nasm
; File: WIN31/CORE/KERNEL/SCHEDULE.ASM, line 639
	UnsetKernelDS
endif
	cCall	LoadSegment,<ds,di,-1,-1>
if KDEBUG
	push	ds
```

</details>

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 327 | call | confirmed |
| [CloneROMSelector](/functions/win31-core-kernel/cloneromselector-adcad56d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 329 | call | confirmed |
| [AllocSeg](/functions/win31-core-kernel/allocseg-1e9ee88f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 347 | call | confirmed |
| [LoadApplSegment](/functions/win31-core-kernel/loadapplsegment-5ccd526d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 364 | call | confirmed |
| [GetCachedFileHandle](/functions/win31-core-kernel/getcachedfilehandle-ace6e53c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 386 | call | confirmed |
| [SegLoad](/functions/win31-core-kernel/segload-918fd39e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 402 | call | confirmed |
| [FlushCachedFileHandle](/functions/win31-core-kernel/flushcachedfilehandle-29b20da6) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 419 | call | confirmed |
| [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 474 | call | confirmed |
| [IGlobalLock](/functions/win31-core-kernel/igloballock-9ba27c9f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 479 | call | confirmed |
| [SegReloc](/functions/win31-core-kernel/segreloc-238b6df8) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 504 | call | confirmed |
| [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 509 | call | confirmed |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 528 | call | confirmed |
| [DebugDefineSegment](/functions/win31-core-kernel/debugdefinesegment-86d65612) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 569 | call | confirmed |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 590 | call | confirmed |
| [IFreeSelector](/functions/win31-core-kernel/ifreeselector-e5875439) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 596 | call | confirmed |

## Related functions

- [AllocSeg](/functions/win31-core-kernel/allocseg-1e9ee88f) — WIN31/CORE/KERNEL/LDSEG.ASM
- [SegLoad](/functions/win31-core-kernel/segload-918fd39e) — WIN31/CORE/KERNEL/LDSEG.ASM
- [badsegread](/functions/win31-core-kernel/badsegread-8c681e4e) — WIN31/CORE/KERNEL/LDSEG.ASM
- [iterated_data_seg](/functions/win31-core-kernel/iterated-data-seg-0b0158c0) — WIN31/CORE/KERNEL/LDSEG.ASM
- [PatchCodeHandle](/functions/win31-core-kernel/patchcodehandle-9b493458) — WIN31/CORE/KERNEL/LDSEG.ASM
- [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) — WIN31/CORE/KERNEL/LDSEG.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
