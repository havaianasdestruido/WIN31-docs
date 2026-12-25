---
title: "PatchCodeHandle (KERNEL)"
description: "PatchCodeHandle is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 1206) that performs a specific step of the subsystem it belongs to."
keywords:
  - "PatchCodeHandle"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/patchcodehandle-9b493458"
sidebar_label: "PatchCodeHandle"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"PatchCodeHandle is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 1206) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"PatchCodeHandle (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"PatchCodeHandle, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/patchcodehandle-9b493458\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/patchcodehandle-9b493458\",\"name\":\"PatchCodeHandle\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"PatchCodeHandle\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# PatchCodeHandle

PatchCodeHandle is an assembly entry point in WIN31/CORE/KERNEL/LDSEG.ASM (line 1206) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDSEG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDSEG.ASM#L1206) |
| Lines | 1206-1349 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	PatchCodeHandle,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	PatchCodeHandle,<PUBLIC,FAR>,<si,di>
	parmW   hseg
	localW  pseg
	localW  hexe
	localW  segno
	localW	segoffset
cBegin
	SetKernelDS
	cCall	MyLock,<hseg>
	mov	pseg,ax			; Save physical addresss
	or	ax,ax			; All done if discarded
	jz	pcsDone1

	xor	si,si
	mov	segoffset, si

	push	ax
	cCall	GetOwner,<pseg>
	mov	es, ax
	pop	ax


	cmp	es:[si].ne_magic,NEMAGIC
if KDEBUG
	jz	good_boy
bad_boy:
	krDebugOut DEB_ERROR "PatchCodeHandle, owner not NewExe %es2"
	jmps	pcsDone1
good_boy:
endif
	jne	pcsDone1
	mov	hexe,es
	mov	cx,es:[si].ne_cseg	; We need si to point to entry
	mov	si,es:[si].ne_segtab	;  anyway so do it the slow way
pcsLoop:
	cmp	es:[si].ns_handle,dx	; Scan table for handle
	je	pcsFound
	add	si,SIZE NEW_SEG1
	loop	pcsLoop
pcsDone1:
	jmp	pcsDone
pcsExit1:
	jmp	pcsExit
pcsFound:
	sub	cx,es:[ne_cseg]		; Compute segment# from remainder
	neg	cx			; of loop count
	inc	cx			; 1-based segment#
	mov	segno,cx

	test	es:[si].ns_flags,NSDATA
	jnz	pcsExit1
	.errnz	NSCODE

	push	si
	mov	di,es:[ne_pautodata]
	or	di,di
	jz	sa6a
	cCall	MyLock,<es:[di].ns_handle>
	mov	di,ax
sa6a:					; DI:0 points to data segment (or 0)
	mov	es,pseg			; ES:0 points to code segment
	call	get_rover_2
	mov	ds,hexe 		; DS:SI points to entry table
	assumes ds,nothing
	mov	si,ds:[ne_enttab]
	cld


	or	di, di			; Anything to do?
	jz	sa6x
sa6b:
	lods	word ptr ds:[si]
	mov	dx, ax
	lods	word ptr ds:[si]
	sub	ax, dx			; Get # entries in this block
	or	ax,ax
	jz	sa6x			; Done if zero
	push	word ptr ds:[si]	; Next block
	add	si, 2			; Skip Next
	mov	cx,ax

sa6c:
	mov	al,ds:[si].pentsegno	; Get segment# from int instruction
	cmp	byte ptr segno,al	; Does this moveable segment match ES?
	jne     sa6e                    ; No, advance to next entry

	mov	bx, ds:[si].pentoffset	; Get entry point offset
	mov	al, ds:[si].pentflags	; Get entry point flags


	cmp	byte ptr es:[bx+2],90h	; Yes, followed by nop?
	jne	sa6e			; No, can;t patch prolog then
	cmp	word ptr es:[bx],0581Eh ; Is it a push ds, pop ax?
	jne	@F			; Yes, take care of prolog
	mov	word ptr es:[bx],0D88Ch
	jmps	sa6d1
@@:
	cmp	word ptr es:[bx],0D88Ch ; Is it a mov ax,ds?
	jne	sa6e			; No, can't patch prolog then
sa6d1:
	test	al,ENT_DATA		; Valid prolog.  shared data?
	jnz	sa6d2			; Yes, patch mov ax,DGROUP into prolog
	test	byte ptr ds:[ne_flags],NEINST	 ; No, multiple instances?
	jz	sa6e			; No, do nothing
	test	al,ENT_PUBLIC		; Public entry point?
	jz	sa6e			; No, do nothing
	mov	word ptr es:[bx],09090h ; Yes, set nop, nop in prolog
	jmps	sa6e
sa6d2:
	mov	byte ptr es:[bx],0B8h	; Set mov ax,
	mov	es:[bx+1],di		;	     DGROUP
sa6e:
	add     si,SIZE PENT            ; Advance to next entry in
	loop	sa6c			; this block
	pop	si
	or	si, si
	jnz	sa6b
sa6x:
	mov	es,hexe
	pop	si
pcsExit:
	or	byte ptr es:[si].ns_flags,NSLOADED  ; Mark segment as loaded


;;;if SDEBUG				; Tell debugger about new segment
;;;	mov	bx,es:[ne_restab]
;;;	inc	bx
;;;	mov	dx,es:[si].ns_flags
;;;	mov	ax,segoffset		; tell symdeb how to fixup symbols
;;;	test	dx,NSDATA		; test to pass NSKCACHED too
;;;	jz	sa8
;;;	test	byte ptr es:[ne_flags],NEINST
;;;	jz	sa8
;;;	mov	ax,es:[ne_usage]
;;;	dec	ax
;;;sa8:
;;;	mov	cx,segno
;;;	dec	cx
;;;	cCall	DebugDefineSegment,<esbx,cx,pseg,ax,dx>
;;;endif
pcsDone:
	mov	ax,hseg
	mov	dx,pseg
cEnd
```
## Description

- **Inferred:** 144 lines of masm-win assembly. The body contains 4 call/jump instructions and references 9 registers.
- Calls: MyLock, GetOwner, get_rover_2.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hseg` | `WORD` | **Inferred:** declared with `parmW   hseg`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 21 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 21 conditional jumps and 2 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1214 | call | confirmed |
| [GetOwner](/functions/win31-core-kernel/getowner-2f077880) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1223 | call | confirmed |
| [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1263 | call | confirmed |
| [get_rover_2](/functions/win31-core-kernel/get-rover-2-96a4508b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1267 | call | confirmed |

## Related functions

- [AllocSeg](/functions/win31-core-kernel/allocseg-1e9ee88f) — WIN31/CORE/KERNEL/LDSEG.ASM
- [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) — WIN31/CORE/KERNEL/LDSEG.ASM
- [SegLoad](/functions/win31-core-kernel/segload-918fd39e) — WIN31/CORE/KERNEL/LDSEG.ASM
- [badsegread](/functions/win31-core-kernel/badsegread-8c681e4e) — WIN31/CORE/KERNEL/LDSEG.ASM
- [iterated_data_seg](/functions/win31-core-kernel/iterated-data-seg-0b0158c0) — WIN31/CORE/KERNEL/LDSEG.ASM
- [AllocAllSegs](/functions/win31-core-kernel/allocallsegs-3cf0d933) — WIN31/CORE/KERNEL/LDSEG.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
