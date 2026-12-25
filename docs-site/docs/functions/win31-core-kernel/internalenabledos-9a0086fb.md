---
title: "InternalEnableDOS (KERNEL)"
description: "InternalEnableDOS is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 120) that performs a specific step of the subsystem it belongs to."
keywords:
  - "InternalEnableDOS"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/internalenabledos-9a0086fb"
sidebar_label: "InternalEnableDOS"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"InternalEnableDOS is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 120) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"InternalEnableDOS (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"InternalEnableDOS, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/internalenabledos-9a0086fb\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/internalenabledos-9a0086fb\",\"name\":\"InternalEnableDOS\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"InternalEnableDOS\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# InternalEnableDOS

InternalEnableDOS is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 120) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/ENABLE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ENABLE.ASM#L120) |
| Lines | 120-227 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	InternalEnableDOS,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	InternalEnableDOS,<PUBLIC,FAR>
cBegin	nogen

	push	si
	push	ds
	SetKernelDS

	mov	al,1
	xchg	al,fInt21		; set hook count to 1
	or	al,al			; was it zero?
	jz	@f
	jmp	ena21			; no, just leave
@@:

; now link back nodes to SFT if kernel had done it before. InternalDisableDOS
; saves the link in the DWORD variable lpWinSftLink. If this variable is NULL
; then either this is the first time InternalEnableDOS is being called or
; else the SFT had not been grown.

	cmp	lpWinSftLink.sel,0	;was it allocated ?
	jz	@f			;no.
	push	ds			;save
	mov	cx,lpWinSftLink.sel	;get the selector
	mov	dx,lpWinSftLink.off	;get the offset
	lds	bx,[pSftLink]		;place where we hooked new entry
	mov	word ptr ds:[bx][0],dx	;restore offset
	mov	word ptr ds:[bx][2],cx	;restore segment
	pop	ds			;restore data segment
@@:


; WARNING!! The ^C setting diddle MUST BE FIRST IN HERE......
;   If you do some other INT 21 call before this you will have
;   a "^C window", so don't do it....

	mov	ax,3301h		; disable ^C checking
	mov	dl,0
	call	real_DOS

	mov	bx,TopPDB
	mov	ah,50h
	call	real_DOS		; This way, or TDB_PDB gets set wrong

ends1:	mov	ah,6			; clean out any pending keys
	mov	dl,0FFh
	call	real_DOS
	jnz	ends1

	mov	es,curTDB
	mov	bx,es:[TDB_PDB]
	mov	ah,50h
	int	21h

	push	ds
	lds	dx,myInt2F
	mov	ax,252Fh
	int	21h

	smov	ds,cs			; Pick up executable sel/seg
	UnSetKernelDS
	SetWinVec 24
	SetWinVec 00
	SetWinVec 02
	SetWinVec 04
	SetWinVec 06
	SetWinVec 07
	SetWinVec 3E
	SetWinVec 75
	pop	ds
	ReSetKernelDS

	mov	bx,2			; 2 = Enable/Disable one drive logic
	xor	ax,ax			; FALSE = Disable
	cCall	[pSysProc],<bx,ax>	; NOTE: destroys ES if DOS < 3.20

; Set up the PhantArray by calling inquire system for each drive letter

	mov	bx,dataOffset PhantArray + 25	; Array index
	mov	cx,26				; Drive #
SetPhant:
	dec	cx
	push	cx
	push	bx
	mov	dx,1				; InquireSystem
	cCall	[pSysProc],<dx,cx>
	pop	bx
	pop	cx
	mov	byte ptr [bx],0			; Assume not Phantom
	cmp	ax,2
	jae	NotPhant			; Assumption correct
;	or	dx,dx				; Drive just invalid?
;	jz	NotPhant			; Yes, assumption correct
	mov	byte ptr [bx],dl		; Drive is phantom
NotPhant:
	dec	bx				; Next array element
	jcxz	phant_done
	jmp	SetPhant
phant_done:

	lds	dx,lpInt21
	UnSetKernelDS
	mov	ax,2521h
	int	21h
ena21:
	pop	ds
	pop	si
	ret
cEnd	nogen
```
## Description

- **Inferred:** 108 lines of masm-win assembly. The body contains 3 call/jump instructions and references 11 registers.
- Calls: real_dos.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 7 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 7 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AL, AX, BX, CS, CX, DL, DS, DX, ES, SI |
| Push / pop | 6 / 6 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 83 | import | confirmed |
| [SlowBoot](/functions/win31-core-kernel/slowboot-7a8b6217) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2008 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 83
externFP GetTempDrive
externFP ExitKernel
externFP InternalEnableDOS
externFP FlushCachedFileHandle
externFP SetHandleCount
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2008
sb4:
	cCall	InitFwdRef              ; Gets stuff we can't dynalink to
	cCall	InternalEnableDOS	; Enable int21 hooks
;sb4:
	call	check_TEMP
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 157 | call | confirmed |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 161 | call | confirmed |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 165 | call | confirmed |

## Related functions

- [InternalDisableDOS](/functions/win31-core-kernel/internaldisabledos-4bec4f22) — WIN31/CORE/KERNEL/ENABLE.ASM
- [DisableKernel](/functions/win31-core-kernel/disablekernel-fd705650) — WIN31/CORE/KERNEL/ENABLE.ASM
- [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) — WIN31/CORE/KERNEL/ENABLE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
