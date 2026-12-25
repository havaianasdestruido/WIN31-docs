---
title: "PassOnThrough (KERNEL)"
description: "PassOnThrough is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 392) that performs a specific step of the subsystem it belongs to."
keywords:
  - "PassOnThrough"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/passonthrough-da3006a1"
sidebar_label: "PassOnThrough"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"PassOnThrough is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 392) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"PassOnThrough (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"PassOnThrough, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/passonthrough-da3006a1\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/passonthrough-da3006a1\",\"name\":\"PassOnThrough\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"PassOnThrough\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# PassOnThrough

PassOnThrough is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 392) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21ENTRY.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21ENTRY.ASM#L392) |
| Lines | 392-575 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	PassOnThrough,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	PassOnThrough,<PUBLIC,NEAR>
cBegin nogen

	SetKernelDS
	test	Kernel_Flags,KF_restore_disk
	jnz	maybe_restore_disk

PUBLIC final_call_for_DOS
final_call_for_DOS:
	pop	ds
	UnSetKernelDS
	push	[bp][6]
	and	[bp][-2],NOT CPUF_TRAP
	popf				; Correct input flags back in flags
	pop	bp
	dec	bp
	call	real_DOS
	push	bp			; pass back the correct flags
	mov	bp,sp
	pushf
	pop	[bp][6]
if PMODE32
	test	[bp][6], 200h		; Interrupts on?
	pop	bp
	jnz	short no_sti
else
	pop	bp
endif
	sti
no_sti:
	iret

maybe_restore_disk:

; Note, caller's DS is on stack, current DS == kernel DS

	cmp	ah,2Fh			; get DTA, don't hit disk but
	jz	OnThrough		;  DTA must be set correctly!

	cmp	ah,29h			; for system calls 29h -> 30h ....
	jb	OnThrough
	cmp	ah,30h			; don't restore directory...
	jbe	final_call_for_DOS		; ...they don't hit disk

	cmp	ah,3Fh			; file handle read
	jz	final_call_for_DOS
	cmp	ah,40h			; file handle write
	jz	final_call_for_DOS
	cmp	ah,50h			; for system calls 50h -> 51h ....
	jz	final_call_for_DOS
	cmp	ah,51h			; don't restore directory...
	jz	final_call_for_DOS		; ...they don't hit disk

; restore the DOS environment

OnThrough:
	push	ax
	push	bx
	push	dx
	push	es

	SetKernelDS	es
	cmp	[CurTDB], 0
	je	DeadTDB
	and	Kernel_Flags,NOT KF_restore_disk
	mov	ds,[CurTDB]
	cmp	ds:[TDB_sig],TDB_SIGNATURE
	jz	@F
DeadTDB:
	jmp	done_restoring_dos
@@:

; restore DTA

	mov	ax,ds:[TDB_DTA].sel
	mov	dx,ds:[TDB_DTA].off
	cmp	dx,curDTA.off
	jnz	restore_DTA
	cmp	ax,curDTA.sel
	jz	dont_restore_DTA
restore_DTA:
	mov	curDTA.sel,ax
	mov	curDTA.off,dx
	push	ds
	mov	ds,ax
	mov	ah,1Ah
	call	real_DOS
	pop	ds
dont_restore_DTA:


; restore drive and directory

;-----------------------------------------------------------------------;
; We now need to perform a little check.				;
; On DOS >= 3.20 it is possible that the phantom drive state		;
; has changed since we stored this tasks current drive and current	;
; directory in his task header. UNDER NO CIRCUMSTANCES do we want	;
; to SetDrive or CHDIR on a phantom drive if the first level of hooks	;
; are in (to allow this results in the "Please Insert Disk..." message)	;
; so we check out the SetDrive drive number.				;
; If it is phantom we will NOT restore drive or directory.		;
;-----------------------------------------------------------------------;

	xor	dx,dx
	mov	dl,ds:[TDB_Drive]
	and	dl,01111111b
	mov	bx,dx			; Index into PhantArray
	CheckKernelDS	es
	cmp	byte ptr PhantArray[bx],0
	jnz	done_restoring_dos
no_drive_check:

	mov	ax,ds
	cmp	ax,cur_drive_owner
	jz	hasnt_been_changed

	inc	InScheduler		; prevent Int 24h dialog boxes

	lar	ax, cur_drive_owner	; Ensure we have valid TDB
	jnz	restore_dos		; in cur_drive_owner
	test	ah, DSC_PRESENT
	jz	restore_dos
	lsl	ax, cur_drive_owner
	cmp	ax, TDBsize-1
	jb	restore_dos
	push	es
	mov	es, cur_drive_owner
	UnsetKernelDS	es
	cmp	es:[TDB_sig], TDB_SIGNATURE
	jne	restore_dos0		; Dead TDB, can't compare
	mov	al, es:[TDB_Drive]
	and	al,01111111b
	cmp	al, dl
	jne	restore_dos0		; Drive the same?

	push	cx			; Compare directories
	push	si
	push	di
	mov	si, TDB_Directory
	mov	di, si
	xor	al, al			; Scan for end of string
	mov	cx, size TDB_Directory
	cld
	repne	scasb
	mov	cx, di			; Calculate length
	sub	cx, si

	mov	di, si
	rep	cmpsb
	pop	di
	pop	si
	pop	cx
	pop	es
	ResetKernelDS	es
	jnz	restore_directory	; We know the drive is the same
	jmps	have_new_owner


restore_dos0:
	pop	es
restore_dos:
	mov	ah,0Eh
	call	real_DOS		; select the disk

restore_directory:
	mov	dx,TDB_Directory
	mov	ah,3Bh
	call	real_DOS		; change directory

have_new_owner:
	dec	InScheduler		; allow int 24's
	mov	cur_drive_owner,ds
hasnt_been_changed:

done_restoring_dos:
	pop	es
	UnSetKernelDS	es
	pop	dx
	pop	bx
	pop	ax
	jmp	final_call_for_DOS

cEnd nogen
```
## Description

- **Inferred:** 184 lines of masm-win assembly. The body contains 9 call/jump instructions and references 13 registers.
- Calls: real_dos, final_call_for_DOS.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 24 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 24 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BP, BX, CX, DI, DL, DS, DX, ES, SI, SP |
| Push / pop | 12 / 16 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/I21FILE.ASM](/files/win31-core-kernel/i21file-asm-6380dd56) | 27 | import | confirmed |
| [Change_Dir](/functions/win31-core-kernel/change-dir-d38d90cd) | [WIN31/CORE/KERNEL/I21FILE.ASM](/files/win31-core-kernel/i21file-asm-6380dd56) | 158 | tail-call | confirmed |
| [Xenix_Status](/functions/win31-core-kernel/xenix-status-d3a656e2) | [WIN31/CORE/KERNEL/I21FILE.ASM](/files/win31-core-kernel/i21file-asm-6380dd56) | 245 | tail-call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/I21FILE.ASM, line 27

;externNP GrowSFT
externNP PassOnThrough
externNP final_call_for_DOS
externNP real_DOS
```

```nasm
; File: WIN31/CORE/KERNEL/I21FILE.ASM, line 158
	and	ds:[TDB_Drive],01111111b	; indicate save needed
Change_Dir1:
	jmp	PassOnThrough
cEnd nogen
```

```nasm
; File: WIN31/CORE/KERNEL/I21FILE.ASM, line 245
	cmp	al,10
	jz	xs1
	jmp	PassOnThrough

xs1:	jmp	FileHandleCall
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 408 | call | confirmed |
| [final_call_for_DOS](/functions/win31-core-kernel/final-call-for-dos-1f05948e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 437 | tail-call | confirmed |
| [final_call_for_DOS](/functions/win31-core-kernel/final-call-for-dos-1f05948e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 439 | tail-call | confirmed |
| [final_call_for_DOS](/functions/win31-core-kernel/final-call-for-dos-1f05948e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 441 | tail-call | confirmed |
| [final_call_for_DOS](/functions/win31-core-kernel/final-call-for-dos-1f05948e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 443 | tail-call | confirmed |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 478 | call | confirmed |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 555 | call | confirmed |
| [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 560 | call | confirmed |
| [final_call_for_DOS](/functions/win31-core-kernel/final-call-for-dos-1f05948e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 573 | tail-call | confirmed |

## Related functions

- [DosTrap1](/functions/win31-core-kernel/dostrap1-6f447f17) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [Int21Entry](/functions/win31-core-kernel/int21entry-b6eaa509) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [not_supported](/functions/win31-core-kernel/not-supported-c4f8fcb1) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [final_call_for_DOS](/functions/win31-core-kernel/final-call-for-dos-1f05948e) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [far_real_dos](/functions/win31-core-kernel/far-real-dos-92d9176a) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [PrevROMInt21Proc](/functions/win31-core-kernel/prevromint21proc-7b99ac14) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [NoHookDOSCall](/functions/win31-core-kernel/nohookdoscall-5a75a551) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [DOS3CALL](/functions/win31-core-kernel/dos3call-0677a674) — WIN31/CORE/KERNEL/I21ENTRY.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
