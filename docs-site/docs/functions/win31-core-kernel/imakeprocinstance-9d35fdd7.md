---
title: "IMakeProcInstance (KERNEL)"
description: "IMakeProcInstance is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 593) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IMakeProcInstance"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/imakeprocinstance-9d35fdd7"
sidebar_label: "IMakeProcInstance"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IMakeProcInstance is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 593) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IMakeProcInstance (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IMakeProcInstance, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/imakeprocinstance-9d35fdd7\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/imakeprocinstance-9d35fdd7\",\"name\":\"IMakeProcInstance\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IMakeProcInstance\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IMakeProcInstance

IMakeProcInstance is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 593) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDAUX.ASM#L593) |
| Lines | 593-731 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IMakeProcInstance,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	IMakeProcInstance,<PUBLIC,FAR>,<si,di>
	parmD	pproc
	parmW	hinstance
cBegin
	SetKernelDSMisc

; We try to prohibit tasks from calling into each other.
;  One way to do this is to not allow one app to MPI for
;  another.

	mov	bx,[bp-2]		; Warning - assume DS pushed here!
	mov	ax,hinstance		; if hInstance == NULL,
	or	ax,ax			; use caller's DS
	jz	mpi1
	push	bx
	cCall	GlobalHandle,<ax>
	pop	bx
	cmp	dx,bx
	jz	mpi1
	xor	cx,cx
	krDebugOut	DEB_FERROR, "%dx2 MakeProcInstance only for current instance. "
mpi1:	mov	hinstance,bx

; If this is a library DS then it makes absolutely no sense to make a
;  ProcInstance because library prologs setup DS already!  In addition
;  it is assumed in TestDSAX that only task DS's are in ProcInstances.

	cCall	FarGetOwner,<bx>
	mov	es, ax
	NE_check_ES
	mov	dx,pproc.sel
	mov	ax,pproc.off
	test	es:[ne_flags],NENOTP
	jz	@F
	jmp	mpexit			; It's a library - return its address
@@:

; now try to get a thunklet

	mov	ax,curTDB
	mov	si,TDB_MPI_Thunks
	mov	es,ax
	mov	ax,es:[TDB_MPI_Sel]
mp2:	mov	es,ax
	mov	bx,es:[si].THUNKSIZE-2
	or	bx,bx
	jz	@F
	jmp	got_a_thunk
@@:	mov	ax,es:[si]		; Is there another block linked in?
	xor	si,si
	or	ax,ax
	jnz	mp2			; Yes, look at it.

; No thunks available, make a block.

	mov	bx,THUNKSIZE * THUNKELEM
	mov	cx,GA_ZEROINIT
	cCall	GlobalAlloc,<cx,ax,bx>
	or	ax,ax
;	jnz	mpx
;	cwd
	jz	mpfail
;mpx:
	mov	bx,ax
	mov	es,curTDB
	xchg	es:[TDB_MPI_Thunks],bx	; Link the new block in.
	mov	es,ax

; Initialize the new block.

	mov	es:[0],bx
	mov	es:[2],MPIT_SIGNATURE
	mov	bx,THUNKSIZE-2
	mov	cx,THUNKELEM-1
mp1:	lea	dx,[bx+THUNKSIZE]
	.errnz	THUNKELEM and 0FF00h
	mov	es:[bx],dx
	mov	bx,dx
	loop	mp1
	mov	es:[bx],cx
	push	es			; make the block into a code segment
	cCall	AllocSelector,<es>
	pop	es
	or	ax, ax
	jnz	@F
					; AllocSelector Failed! Back out.
	mov	bx, es:[0]		; this is the old thunk val
	mov	ax, es			; this is the segment just allocated
	mov     es, curTDB
	mov	es:[TDB_MPI_Thunks], bx ; restore old value
	cCall	GlobalFree,<ax>
mpfail:
	krDebugOut DEB_IERROR, "MakeProcInstance failed.  Did you check return values?"
	xor	ax, ax
	cwd
	jmps	mpexit

@@:	mov	di,ax
	push	es
	cCall	IPrestoChangoSelector,<di,es>
	cCall	FreeSelector,<di>
	pop	ax
	xor	bx,bx
	jmp	mp2

got_a_thunk:

	push	es

; we need a data alias so we can write into this thing

	push	bx
	mov	bx, kr1dsc
	or	bl, SEG_RING
	cCall	IPrestoChangoSelector,<es,bx>
	mov	es,ax
	pop	bx
	mov	ax,es:[bx]
	mov	es:[si].THUNKSIZE-2,ax
	lea	di,[bx-THUNKSIZE+2]

	cld
	mov	dx,di			; save offset of thunk
	mov	al,0B8h			; mov ax,#
	stosb
	mov	ax,hInstance
	stosw
	mov	al,0EAh			; jmp far seg:off
	stosb
	mov	ax,pproc.off
	stosw
	mov	ax,pproc.sel
	stosw
	mov	ax,dx			; recover offset of thunk
	pop	dx			; recover sel of thunk
mpexit:
	mov	cx,ax
	or	cx,dx
cEnd
```
## Description

- **Inferred:** 139 lines of masm-win assembly. The body contains 4 call/jump instructions and references 11 registers.
- Calls: GetOwner, AllocSelector, IPrestoChangoSelector.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `pproc` | `DWORD` | **Inferred:** declared with `parmD	pproc`, a stack argument. |
| `hinstance` | `WORD` | **Inferred:** declared with `parmW	hinstance`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 11 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 11 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BL, BP, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 5 / 5 |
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
| [GetOwner](/functions/win31-core-kernel/getowner-2f077880) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 620 | call | confirmed |
| [AllocSelector](/functions/win31-core-kernel/allocselector-a0e57bbe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 674 | call | confirmed |
| [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-d1516c06) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 692 | call | confirmed |
| [IPrestoChangoSelector](/functions/win31-core-kernel/iprestochangoselector-d1516c06) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 707 | call | confirmed |

## Related functions

- [GetSegPtr](/functions/win31-core-kernel/getsegptr-3c8de193) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetCodeInfo](/functions/win31-core-kernel/igetcodeinfo-90dde7fd) — WIN31/CORE/KERNEL/LDAUX.ASM
- [GetCodeHandle](/functions/win31-core-kernel/getcodehandle-fbddd3e5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [CallProcInstance](/functions/win31-core-kernel/callprocinstance-da458f5e) — WIN31/CORE/KERNEL/LDAUX.ASM
- [CopyName](/functions/win31-core-kernel/copyname-5f8738c9) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetProcAddress](/functions/win31-core-kernel/igetprocaddress-0786d14f) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleFileName](/functions/win31-core-kernel/igetmodulefilename-97df8357) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleUsage](/functions/win31-core-kernel/igetmoduleusage-d5bdcc99) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetInstanceData](/functions/win31-core-kernel/igetinstancedata-f771a8a5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IFreeProcInstance](/functions/win31-core-kernel/ifreeprocinstance-96c1b28c) — WIN31/CORE/KERNEL/LDAUX.ASM
- [DefineHandleTable](/functions/win31-core-kernel/definehandletable-b25760e3) — WIN31/CORE/KERNEL/LDAUX.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
