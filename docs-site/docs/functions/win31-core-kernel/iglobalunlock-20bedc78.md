---
title: "IGlobalUnlock (KERNEL) (3GINTERF.ASM)"
description: "IGlobalUnlock is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 878) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IGlobalUnlock"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/iglobalunlock-20bedc78"
sidebar_label: "IGlobalUnlock"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGlobalUnlock is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 878) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IGlobalUnlock (KERNEL) (3GINTERF.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGlobalUnlock, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalunlock-20bedc78\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/iglobalunlock-20bedc78\",\"name\":\"IGlobalUnlock\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGlobalUnlock\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGlobalUnlock

IGlobalUnlock is an assembly entry point in WIN31/CORE/KERNEL/3GINTERF.ASM (line 878) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GINTERF.ASM#L878) |
| Lines | 878-942 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGlobalUnlock,<PUBLIC,FAR>,<ds>
```
## Full definition

```nasm
cProc	IGlobalUnlock,<PUBLIC,FAR>,<ds>
	parmW 	handle
cBegin
	cmp	handle, -1
	jne	short @F
	mov	handle, ds
@@:
;
; Does this thing have any ring bits or LDT bit?  If not, then it
; could be a selector incorrectly converted to a handle.
;
	test	byte ptr handle,7
	jnz	SHORT @F
if KDEBUG
	Trace_Out "GlobalUnlock:"
	push	seg ThisIsForTurboPascal
	push	offset ThisIsForTurboPascal
	cCall	OutputDebugString
	int	3
endif
	dec	handle
@@:
	xor	cx, cx			; Assume zero lock count
	lar	eax, dword ptr handle
	shr	eax, 8
	test	al, DSC_PRESENT		; Is it present?
	jz	short GU_exit		;   no, must be discarded, return 0:0
	test	ah, DSC_DISCARDABLE	; Is it discardable
	jz	short GU_exit		;   no, Lock is a nop

	SetKernelDS es
	mov	ds, pGlobalHeap
	cCall	get_arena_pointer32,<handle> ; Discardable, get its arena
	or	eax, eax
	jz	short GU_exit		; No arena, assume an alias

	mov	cl, ds:[eax].pga_count	; Get current count
	dec	cl
	cmp	cl, 0FEh
	jae	short @F
	dec	ds:[eax].pga_count	; Finally, do the unlock
	jmps	GU_Exit
@@:
if KDEBUG
	push	bx			;  then the count is wrong.
	push	dx
	mov	bx, handle
	xor	cx,cx
	kerror	ERR_GMEMUNLOCK,<GlobalUnlock: Object usage count underflow>,cx,bx
	pop	dx
	pop	bx
endif
	xor	cx, cx
	UnSetKernelDS es

GU_exit:
	xor	ax, ax
	mov	es, ax			; Clean out ES
	mov	ax, cx

        ; Smalltalk V version 1.1 has a bug where they depend on dx containing
        ; the handle as it did in 3.0. Sinc STalk is a 386 only app, this is
        ; only put into the 386 kernel
        mov     dx, handle
cEnd
```
## Description

- **Inferred:** 65 lines of masm-win assembly. The body contains 2 call/jump instructions and references 10 registers.
- Calls: OutputDebugString, get_arena_pointer32.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `handle` | `WORD` | **Inferred:** declared with `parmW 	handle`, a stack argument. |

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
| Registers referenced | AH, AL, AX, BX, CL, CX, DS, DX, EAX, ES |
| Push / pop | 4 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 29 | import | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 221 | call | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 475 | call | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 827 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 14 | import | confirmed (ambiguous name) |
| [LKExeHeader](/functions/win31-core-kernel/lkexeheader-c2f6c232) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 308 | call | confirmed (ambiguous name) |
| [LockBuffer](/functions/win31-core-kernel/lockbuffer-1bd238a7) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1515 | call | confirmed (ambiguous name) |
| [PackBuffer](/functions/win31-core-kernel/packbuffer-126150e8) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1690 | call | confirmed (ambiguous name) |
| [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1885 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 29

externFP IGlobalLock
externFP IGlobalUnLock

sBegin	NRESCODE
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 221
	pop	ax
	push	dx
	cCall	IGlobalUnlock,<ax>
	pop	ax
	sub	di,nchars
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 475
;	pop	si
;	pop	ds
	cCall	IGlobalUnlock,<hBlock>
	cCall	IGlobalFree,<hBlock>
	mov	hBlock, 0
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 827
	je	noUnlock		; No block to unlock
	push	ax
	cCall	IGlobalUnlock,<bx>
	push	ss
	pop	ds			; might be freeing DS
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 14
externFP IGlobalAlloc
externFP IGlobalLock
externFP IGlobalUnlock

DataBegin
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 308
	pop	ax
	push	dx
	cCall	IGlobalUnlock,<ax>
	pop	ax
	mov	es,ax			; ES:DI -> new header location
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1515
         */
        pProInfo->lpBuffer = IGlobalLock(pProInfo->hBuffer);
        IGlobalUnlock(pProInfo->hBuffer);
    }
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1690
	*pdst++ = 0;

	IGlobalUnlock(pProInfo->hBuffer);
	IGlobalReAlloc(pProInfo->hBuffer, (long)((LPSTR)pdst - Buffer), 0);
	Buffer = LockBuffer(pProInfo);
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1885
			/* Grow the buffer if necessary */
		if ( nchars > 0 ) {
			IGlobalUnlock(pProInfo->hBuffer);

			fp = nchars + (long)pProInfo->BufferLen;
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 895 | call | confirmed |
| [get_arena_pointer32](/functions/win31-core-kernel/get-arena-pointer32-0ef1e5d7) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 910 | call | confirmed |

## Related functions

- [CheckMem](/functions/win31-core-kernel/checkmem-5880fa20) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-c5e68a59) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [gbtop](/functions/win31-core-kernel/gbtop-7fd759de) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-1ce79cd8) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-3fd8465f) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-a0f4b410) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ab6ae873) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFree](/functions/win31-core-kernel/iglobalfree-d5bf0f50) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-9df1f0e0) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fa2015e1) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-0e2e8496) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-6d0ed2ee) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-1cf8d8f3) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-476185f7) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-ece75b94) — WIN31/CORE/KERNEL/3GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-039ba09c) — WIN31/CORE/KERNEL/3GINTERF.ASM

There are 22 more functions in [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
