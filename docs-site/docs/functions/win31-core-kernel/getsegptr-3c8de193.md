---
title: "GetSegPtr (KERNEL)"
description: "GetSegPtr is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 82) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "GetSegPtr"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getsegptr-3c8de193"
sidebar_label: "GetSegPtr"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetSegPtr is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 82) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"GetSegPtr (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetSegPtr, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getsegptr-3c8de193\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getsegptr-3c8de193\",\"name\":\"GetSegPtr\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetSegPtr\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetSegPtr

GetSegPtr is an assembly entry point in WIN31/CORE/KERNEL/LDAUX.ASM (line 82) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDAUX.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDAUX.ASM#L82) |
| Lines | 82-164 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GetSegPtr,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	GetSegPtr,<PUBLIC,NEAR>
cBegin nogen

	xor	bx,bx			; For cheap indexed addressing
	cmp	ds:[bx].ne_magic,NEMAGIC; Is this a thunk address?
	jne	gspFixed		; No, must be fixed procedure
	dec	si			; No, see if valid segment #
	cmp	si,ds:[bx].ne_cseg
	jb	@F
	jmps	gspfail 		; No, fail
@@:	mov	cx,si			; Yes, load that segment
	inc	cx
	jmps	gspSegNo

; CX = segment number.	Convert to segment info pointer.

gspSegNo:
	push	cx
	dec	cx
	shl	cx,1
	mov	si,cx
	shl	cx,1
	shl	cx,1
	add	si,cx
	.errnz	10 - SIZE NEW_SEG1
	add	si,ds:[bx].ne_segtab
	pop	cx
	jmps	gspExit			; DS:SI -> segment info block

gspFixed:				; DS = code segment address

; check for MakeProcInstance thunk first because GetOwner in 386pmode
;  ain't robust enough

	cmp	byte ptr ds:[si].0,0B8h ; Maybe, is this a mov ax,XXXX inst?
	jnz	gsp_not_mpit
	cmp	byte ptr ds:[si].3,0EAh ; Followed by far jump inst?
	jnz	gsp_not_mpit
	cmp	ds:[2],MPIT_SIGNATURE	; Is it in a mpi table?
	jz	gsp_yes_mpit
	cmp	ds:[TDB_MPI_THUNKS].2,MPIT_SIGNATURE
	jnz	gsp_not_mpit
gsp_yes_mpit:
	lds	si,ds:[si].4		; get real procedure address
	jmp	GetSegPtr
gsp_not_mpit:

	push	ax
	mov	dx, ds			; Handle in dx
	StoH	dl			; Assume not fixed
	cCall	GetOwner,<ds>
	or	ax,ax
	mov	ds, ax
	pop	ax
	jz	gspfail

gspf1:
	cmp	ds:[bx].ne_magic,NEMAGIC; Is it a module DB?
	jnz	gspfail 		;  Nope, fail.

getting_closer:
	mov	si,ds:[bx].ne_segtab	; Yes, point to segment table
	mov	cx,ds:[bx].ne_cseg
gspLoop:
	cmp	dx,ds:[si].ns_handle	; Scan stmen
	jz	gspFound
	HtoS	dx			; May be fixed seg???
	cmp	dx,ds:[si].ns_handle	; Scan stmen
	jz	gspFound
	StoH	dx
	add	si,SIZE NEW_SEG1
	loop	gspLoop
gspfail:
	xor	cx,cx
	jmps	gspExit
gspFound:
	sub	cx,ds:[bx].ne_cseg	; Compute segment# from remainder
	neg	cx			; of loop count
	inc	cx			; 1-based segment#
gspExit:
	ret

cEnd nogen
```
## Description

- **Inferred:** 83 lines of masm-win assembly. The body contains 1 call/jump instructions and references 7 registers.
- Calls: GetOwner.

### Parameters

This definition takes no parameters.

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

**Inferred:** 15 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DL, DS, DX, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IGetCodeInfo](/functions/win31-core-kernel/igetcodeinfo-90dde7fd) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 174 | call | confirmed |
| [GetCodeHandle](/functions/win31-core-kernel/getcodehandle-fbddd3e5) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 206 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 174
cBegin
	lds	si,lpProc
	call	getsegptr
	mov	ax,cx
	jcxz	gciExit
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 206
cBegin
	lds	si,lpProc
	call	getsegptr
	mov	dx,cx
	jcxz	gchExit
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetOwner](/functions/win31-core-kernel/getowner-2f077880) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 132 | call | confirmed |

## Related functions

- [IGetCodeInfo](/functions/win31-core-kernel/igetcodeinfo-90dde7fd) — WIN31/CORE/KERNEL/LDAUX.ASM
- [GetCodeHandle](/functions/win31-core-kernel/getcodehandle-fbddd3e5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [CallProcInstance](/functions/win31-core-kernel/callprocinstance-da458f5e) — WIN31/CORE/KERNEL/LDAUX.ASM
- [CopyName](/functions/win31-core-kernel/copyname-5f8738c9) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetProcAddress](/functions/win31-core-kernel/igetprocaddress-0786d14f) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleHandle](/functions/win31-core-kernel/igetmodulehandle-95dcf8c4) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleFileName](/functions/win31-core-kernel/igetmodulefilename-97df8357) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetModuleUsage](/functions/win31-core-kernel/igetmoduleusage-d5bdcc99) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IGetInstanceData](/functions/win31-core-kernel/igetinstancedata-f771a8a5) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IMakeProcInstance](/functions/win31-core-kernel/imakeprocinstance-9d35fdd7) — WIN31/CORE/KERNEL/LDAUX.ASM
- [IFreeProcInstance](/functions/win31-core-kernel/ifreeprocinstance-96c1b28c) — WIN31/CORE/KERNEL/LDAUX.ASM
- [DefineHandleTable](/functions/win31-core-kernel/definehandletable-b25760e3) — WIN31/CORE/KERNEL/LDAUX.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
