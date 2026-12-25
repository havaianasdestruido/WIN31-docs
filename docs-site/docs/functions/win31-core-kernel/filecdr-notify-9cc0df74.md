---
title: "FileCDR_notify (KERNEL)"
description: "FileCDR_notify is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 719) that performs a specific step of the subsystem it belongs to."
keywords:
  - "FileCDR_notify"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/filecdr-notify-9cc0df74"
sidebar_label: "FileCDR_notify"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FileCDR_notify is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 719) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"FileCDR_notify (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FileCDR_notify, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/filecdr-notify-9cc0df74\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/filecdr-notify-9cc0df74\",\"name\":\"FileCDR_notify\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FileCDR_notify\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FileCDR_notify

FileCDR_notify is an assembly entry point in WIN31/CORE/KERNEL/CONTEXT.ASM (line 719) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/CONTEXT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/CONTEXT.ASM#L719) |
| Lines | 719-880 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	FileCDR_notify,<PUBLIC,FAR>,<ax,bx,cx,dx,si,di,ds,es>
```
## Full definition

```nasm
cProc	FileCDR_notify,<PUBLIC,FAR>,<ax,bx,cx,dx,si,di,ds,es>
	localW	hHunkOMemory
	localD	lpDestFile
cBegin
	mov	hHunkOMemory, 0			; Handle/flag for RENAME
	mov	SEG_lpDestFile, es
	mov	OFF_lpDestFile, di
	mov	si,dx				; DS:SI points to [source] file
	SetKernelDS	es
	cmp	word ptr shell_file_proc[2],0
	jnz	@F
fcdr_no_exitj:
	jmp	fcdr_no_exit
@@:
	mov	di,dataOffset lpszFileName	; Where we will copy filename
	cmp	ah, 56h				; RENAME?
	jne	fcdr_no_alloc

	mov	ax, 256				; Get enough for two filenames
	xor	bx, bx
	mov	cx, (GA_SHAREABLE SHL 8)+GA_MOVEABLE+GA_NOCOMPACT+GA_NODISCARD
	cCall	GlobalAlloc,<cx, bx, ax>
	or	ax, ax
	jz	fcdr_no_exitj
	mov	hHunkOMemory, ax
	cCall	GlobalLock,<ax>
	mov	es, dx
	UnSetKernelDS	es
	mov	di, ax
	mov	ah, 56h
fcdr_no_alloc:

	cld
	push	ax			; push arguments to call
	push	es
	push	di
	cmp	byte ptr ds:[si][1],':'
	jnz	nodrive
ifdef DBCS
	mov	al, byte ptr ds:[si][0]
	call	FarMyIsDBCSLeadByte
	jnc	nodrive
endif
	lodsb
	inc	si
	or	al,20h			; convert to lower case
	sub	al,'a'			; convert to number
	jmps	gotdrive
nodrive:
	mov	ah,19h
	DOSCALL
gotdrive:
	mov	dl,al
	inc	dl
	add	al,'A'			; convert to ascii
	mov	ah,':'
	stosw
	mov	bx,'/' shl 8 + '\'
	mov	al,ds:[si]

	cmp	al,bh
	jz	getpath
	cmp	al,bl
	jz	getpath
	mov	al,bl
	stosb
	mov	cx,ds
	xchg	si,di
	smov	ds,es
	mov	ah,47h
	DOSCALL
	mov	ds,cx
	xchg	si,di
	xor	al,al
ifdef DBCS
; seek pointer to final byte of path.
	xor	ah,ah			; flag to indicate last char is dbc
bsl_1:
	mov	al,es:[di]
	test	al,al			; end of string?
	jz	bsl_2			; jump if so
	inc	di
	xor	ah,ah
	call	FarMyIsDBCSLeadByte	; DBC?
	jc	bsl_1			; jump if not
	inc	ah			; indicate 'DBC'
	jmp	bsl_1
bsl_2:
	test	ah,ah			; last char is DBC?
	jnz	getpath			; yes - don't test '\/'
else
	mov	cx,-1
	repnz	scasb
	dec	di
endif
	mov	al,es:[di-1]
	cmp	al,bh
	je	getpath
	cmp	al,bl
	je	getpath
	mov	al,bl
	stosb
getpath:

@@:	lodsb
	or	al,al
	stosb
	jnz	@B

	cmp	hHunkOMemory, 0
	jz	no_second_file

	lds	si, lpDestFile			; Tack destination file name
copy_second:					; after source file name
	lodsb
	stosb
	or	al, al
	jnz	copy_second

no_second_file:
	SetKernelDS	es

if KDEBUG

	call	shell_file_proc

else	; KDEBUG
;
; The call to shell_file_proc can blow up if the variable has not
; been updated properly, and we generate an invalid call fault.
;
	beg_fault_trap	bad_shell_file_proc

	call	shell_file_proc

	jmps	good_shell_file_proc

bad_shell_file_proc:

	fault_fix_stack
;
; If shell_file_proc has a bad non-zero value, then zero it out
; so USER doesn't get confused.
;
	xor	si,si
	mov	word ptr [shell_file_proc],si
	mov	word ptr [shell_file_proc+2],si

	end_fault_trap

good_shell_file_proc:

endif	; KDEBUG

	mov	si, hHunkOMemory		; Free up memory if necessary
	or	si, si
	jz	fcdr_no_exit
	cCall	GlobalUnlock,<si>
	cCall	GlobalFree,<si>

fcdr_no_exit:
cEnd
```
## Description

- **Inferred:** 162 lines of masm-win assembly. The body contains 7 call/jump instructions and references 13 registers.
- Calls: MyIsDBCSLeadByte, GetPath.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 20 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 20 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AL, AX, BH, BL, BX, CX, DI, DL, DS, DX, ES, SI |
| Push / pop | 3 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/I21FILE.ASM](/files/win31-core-kernel/i21file-asm-6380dd56) | 11 | import | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/I21FILE.ASM, line 11
.list

externFP FileCDR_notify

DataBegin
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 759 | call | confirmed |
| [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 780 | tail-call | confirmed |
| [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 782 | tail-call | confirmed |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 802 | call | confirmed |
| [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 808 | tail-call | confirmed |
| [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 816 | tail-call | confirmed |
| [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 818 | tail-call | confirmed |

## Related functions

- [WaitEvent](/functions/win31-core-kernel/waitevent-9c337b0f) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [DirectedYield](/functions/win31-core-kernel/directedyield-dd614177) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [Yield](/functions/win31-core-kernel/yield-6b1b498a) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [OldYield](/functions/win31-core-kernel/oldyield-7c695f92) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [PostEvent](/functions/win31-core-kernel/postevent-85a809fa) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [GetTaskQueue](/functions/win31-core-kernel/gettaskqueue-938fb396) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [GetTaskQueueDS](/functions/win31-core-kernel/gettaskqueueds-a29e2b18) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [GetTaskQueueES](/functions/win31-core-kernel/gettaskqueuees-17805bea) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [SetTaskSignalProc](/functions/win31-core-kernel/settasksignalproc-915e7d9f) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [SetTaskQueue](/functions/win31-core-kernel/settaskqueue-f556aa23) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [SetPriority](/functions/win31-core-kernel/setpriority-ad34dab9) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [IsWinoldapTask](/functions/win31-core-kernel/iswinoldaptask-d45196dd) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [IsTask](/functions/win31-core-kernel/istask-e7816067) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [CVW_Hack](/functions/win31-core-kernel/cvw-hack-121ad00a) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [InitTask1](/functions/win31-core-kernel/inittask1-40bdccd6) — WIN31/CORE/KERNEL/CONTEXT.ASM
- [ISetErrorMode](/functions/win31-core-kernel/iseterrormode-ed6676ea) — WIN31/CORE/KERNEL/CONTEXT.ASM

There are 8 more functions in [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
