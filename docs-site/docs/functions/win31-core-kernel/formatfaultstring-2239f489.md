---
title: "FormatFaultString (KERNEL)"
description: "FormatFaultString is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 279) that performs a specific step of the subsystem it belongs to."
keywords:
  - "FormatFaultString"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/formatfaultstring-2239f489"
sidebar_label: "FormatFaultString"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FormatFaultString is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 279) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"FormatFaultString (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FormatFaultString, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/formatfaultstring-2239f489\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/formatfaultstring-2239f489\",\"name\":\"FormatFaultString\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FormatFaultString\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FormatFaultString

FormatFaultString is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 279) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDINT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDINT.ASM#L279) |
| Lines | 279-356 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	FormatFaultString,<PUBLIC,NEAR>,<si,di,ds,es>
```
## Full definition

```nasm
cProc	FormatFaultString,<PUBLIC,NEAR>,<si,di,ds,es>
	parmD	lpstr
	parmW	pStr			; Assumed in Kernel's DS
	parmD	csip
cBegin
	SetKernelDS
	cld
	les	di, lpstr		; Form string in ES:DI
	call	CurApName
	lea	si, szSnoozer		; " has caused an error in Windows"
	call	strcpy
	mov	si, pStr		; Copy the fault string
	call	strcpy
	lea	si, szInModule		; "in Module: <unknown>"
	call	strcpy

	push	es
	push	di

	cCall	GetOwner,<seg_csip>	; Can we find a module to blame?
	or	ax, ax
	jz	NoOwner
	mov	es, ax
	cmp	es:[ne_magic], NEMAGIC
	jne	NoOwner

	mov	bx, seg_csip		; Have the module, can we get the
	and	bl, not SEG_RING	; segment number?
	mov	di,es:[ne_segtab]
	mov	ax,1
	mov	cx, es:[ne_cseg]
getsegno:
	mov	dx, es:[di].ns_handle
	and	dl, not SEG_RING
	cmp	dx, bx
	jz	gotsegno
	add	di,SIZE NEW_SEG1
	inc	ax
	loop	getsegno
	jmps	nosegno			; No, report the selector instead
gotsegno:
	mov	seg_csip, ax		; Print Segment #
nosegno:

	mov	di, es:[ne_pfileinfo]	; Now blame the module
	add	di, opFile
	call	GetPureName
	mov	si, di
	smov	ds, es
	UnSetKernelDS
	pop	di
	pop	es
	sub	di, 9			; Get rid of <unknown>

	call	strcpy
	SetKernelDS
	jmps	GotOwner

NoOwner:
	pop	di
	pop	es
GotOwner:
	lea	si, szAt
	call	strcpy
	cCall	htoa,<es,di,seg_csip>
	mov	di, ax
	mov	es, dx
	mov	byte ptr es:[di], ':'
	inc	di
	cCall	htoa,<es,di,off_csip>
	mov	es, dx
	mov	di, ax
	lea	si, szNukeApp
	call	strcpy
	call	CurApName
	lea	si, szWillClose
	call	strcpy
cEnd
```
## Description

- **Inferred:** 78 lines of masm-win assembly. The body contains 13 call/jump instructions and references 10 registers.
- Calls: CurApName, strcpy, GetOwner, GetPureName, htoa.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpstr` | `DWORD` | **Inferred:** declared with `parmD	lpstr`, a stack argument. |
| `pStr` | `WORD` | **Inferred:** declared with `parmW	pStr`, a stack argument. |
| `csip` | `DWORD` | **Inferred:** declared with `parmD	csip`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 5 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 5 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BL, BX, CX, DI, DL, DS, DX, ES, SI |
| Push / pop | 2 / 4 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [HandleFault](/functions/win31-core-kernel/handlefault-c8d4378f) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 646 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 646
	mov	si, sp

	cCall	FormatFaultString,<ss,si,[bp].fsf_msg,[bp].fsf_faulting_CS,[bp].fsf_faulting_IP>

	push	bp
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [CurApName](/functions/win31-core-kernel/curapname-77ccfa4e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 287 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 289 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 291 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 293 | call | confirmed |
| [GetOwner](/functions/win31-core-kernel/getowner-2f077880) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 298 | call | confirmed |
| [GetPureName](/functions/win31-core-kernel/getpurename-d520c12f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 325 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 333 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 342 | call | confirmed |
| [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 343 | call | confirmed |
| [htoa](/functions/win31-core-kernel-swappro/htoa-462e8559) | [WIN31/CORE/KERNEL/SWAPPRO](/modules/win31-core-kernel-swappro) | 348 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 352 | call | confirmed |
| [CurApName](/functions/win31-core-kernel/curapname-77ccfa4e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 353 | call | confirmed |
| [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 355 | call | confirmed |

## Related functions

- [Display_Box_of_Doom](/functions/win31-core-kernel/display-box-of-doom-66b22bdc) — WIN31/CORE/KERNEL/LDINT.ASM
- [IFatalAppExit](/functions/win31-core-kernel/ifatalappexit-6bcdb88a) — WIN31/CORE/KERNEL/LDINT.ASM
- [CurApName](/functions/win31-core-kernel/curapname-77ccfa4e) — WIN31/CORE/KERNEL/LDINT.ASM
- [strcpy](/functions/win31-core-kernel/strcpy-891c6e28) — WIN31/CORE/KERNEL/LDINT.ASM
- [KillApp](/functions/win31-core-kernel/killapp-f938aa19) — WIN31/CORE/KERNEL/LDINT.ASM
- [FaultFilter](/functions/win31-core-kernel/faultfilter-3c7b89b4) — WIN31/CORE/KERNEL/LDINT.ASM
- [Set_GO_BP](/functions/win31-core-kernel/set-go-bp-02d451d0) — WIN31/CORE/KERNEL/LDINT.ASM
- [ExitFault](/functions/win31-core-kernel/exitfault-83da21da) — WIN31/CORE/KERNEL/LDINT.ASM
- [BUNNY_351](/functions/win31-core-kernel/bunny-351-3fc3cf69) — WIN31/CORE/KERNEL/LDINT.ASM
- [MY_RETF](/functions/win31-core-kernel/my-retf-2f2191a1) — WIN31/CORE/KERNEL/LDINT.ASM
- [NestedFault](/functions/win31-core-kernel/nestedfault-19fdfd0a) — WIN31/CORE/KERNEL/LDINT.ASM
- [HandleFault](/functions/win31-core-kernel/handlefault-c8d4378f) — WIN31/CORE/KERNEL/LDINT.ASM
- [ExceptionHandlerProc](/functions/win31-core-kernel/exceptionhandlerproc-b755123f) — WIN31/CORE/KERNEL/LDINT.ASM
- [SegLoaderFailure](/functions/win31-core-kernel/segloaderfailure-ab56f823) — WIN31/CORE/KERNEL/LDINT.ASM
- [default_sig_handler](/functions/win31-core-kernel/default-sig-handler-49ed2010) — WIN31/CORE/KERNEL/LDINT.ASM
- [Panic](/functions/win31-core-kernel/panic-e11a2826) — WIN31/CORE/KERNEL/LDINT.ASM

There are 3 more functions in [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
