---
title: "DisableKernel (KERNEL)"
description: "DisableKernel is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 408) that performs a specific step of the subsystem it belongs to."
keywords:
  - "DisableKernel"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/disablekernel-fd705650"
sidebar_label: "DisableKernel"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DisableKernel is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 408) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"DisableKernel (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DisableKernel, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/disablekernel-fd705650\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/disablekernel-fd705650\",\"name\":\"DisableKernel\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DisableKernel\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DisableKernel

DisableKernel is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 408) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/ENABLE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ENABLE.ASM#L408) |
| Lines | 408-501 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	DisableKernel,<PUBLIC,FAR>,<si,di>
```
## Full definition

```nasm
cProc	DisableKernel,<PUBLIC,FAR>,<si,di>
cBegin

	SetKernelDS
	or	Kernel_flags[2],KF2_WIN_EXIT	; prevent int 24h dialogs
	cmp	prevInt21Proc.sel,0
	je	nodisable
	call	InternalDisableDOS
nodisable:

	SetKernelDS
	mov	ax,0203h		; Reset not present fault.
	mov	bl,0Bh
	mov	cx,prevInt3Fproc.sel
	mov	dx,prevInt3Fproc.off
	int	31h

	mov	ax,0203h		; Reset stack fault.
	mov	bl,0Ch
	mov	cx,prevInt0Cproc.sel
	mov	dx,prevInt0Cproc.off
	int	31h

	mov	ax,0203h		; Reset GP fault.
	mov	bl,0Dh
	mov	cx,prevInt0Dproc.sel
	mov	dx,prevInt0Dproc.off
	int	31h

	mov	ax,0203h		; Reset invalid op-code exception.
	mov	bl,06h
	mov	cx,prevIntx6proc.sel
	mov	dx,prevIntx6proc.off
	int	31h

	mov	ax,0203h		; Reset page fault.
	mov	bl,0Eh
	mov	cx,prevInt0Eproc.sel
	mov	dx,prevInt0Eproc.off
	int	31h

	mov	dx, [HeadPDB]
	SetKernelDS	es
	UnSetKernelDS
exk1:
	mov	ds,dx
	cmp	dx, [topPDB]		; Skip KERNEL, he is about to get
	je	exk3			; a 4C stuffed down his throat

	push	ds
	call	TerminatePDB
	pop	ds

exk3:
	mov	dx,ds:[PDB_Chain]	; move to next PDB in chain
	or	dx,dx
	jnz	exk1

	mov	bx,[topPDB]		; set to initial DOS task PDB
	mov	ah,50h			; set PDB function
	int	21h
	and	Kernel_flags[2],NOT KF2_WIN_EXIT	; prevent int 24h dialogs
;
; Close all files on Kernel's PSP, 'cause we're gonna shrink the SFT and
; quit ourselves afterwards.
;
	mov	ds,[topPDB]
	mov	cx,ds:[PDB_JFN_Length]
exk4:	mov	bx,cx			; close all file handles
	dec	bx
	cmp	bx,5			; console-related handle?
	jb	exk5			; yup, don't close it (AUX, etc.)
	mov	ah,3eh
	int	21h
exk5:	loop	exk4

; kernel could have added some nodes to the SFT. Delink them by removing
; the link from the last DOS link in the chain. We need to remember the
; current pointer there so that InternalEnableDOS can put it back.

	lds	bx,[pSftLink]		;place where we hooked new entry
	assumes ds,nothing
	mov	cx,ds			;this could have been unitialized too
	jcxz	exk6			;if unitialized, nothing to do
	mov	dx,ds:[bx].off		;get the current offset
	mov	cx,ds:[bx].sel		;get the current segment
	mov	ds:[bx].off,-1		;remove windows SFT link
	mov	ds:[bx].sel, 0		;remove windows SFT link
	mov	lpWinSftLink.off,dx	;save the offset
	mov	lpWinSftLink.sel,cx    	;save the segment
exk6:

	UnSetKernelDS	es
cEnd
```
## Description

- **Inferred:** 94 lines of masm-win assembly. The body contains 2 call/jump instructions and references 10 registers.
- Calls: InternalDisableDOS, TerminatePDB.

### Parameters

This definition takes no parameters.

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

**Inferred:** 5 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AX, BL, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 1 / 1 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 553 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 553
	call	Enter_gmove_stack

	cCall	DisableKernel
	CheckKernelDS
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [InternalDisableDOS](/functions/win31-core-kernel/internaldisabledos-4bec4f22) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 415 | call | confirmed |
| [TerminatePDB](/functions/win31-core-kernel/terminatepdb-d8d6340e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 458 | call | confirmed |

## Related functions

- [InternalEnableDOS](/functions/win31-core-kernel/internalenabledos-9a0086fb) — WIN31/CORE/KERNEL/ENABLE.ASM
- [InternalDisableDOS](/functions/win31-core-kernel/internaldisabledos-4bec4f22) — WIN31/CORE/KERNEL/ENABLE.ASM
- [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) — WIN31/CORE/KERNEL/ENABLE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
