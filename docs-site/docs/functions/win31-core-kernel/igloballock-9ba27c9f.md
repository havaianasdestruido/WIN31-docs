---
title: "IGlobalLock (KERNEL)"
description: "IGlobalLock is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 791) that performs a specific step of the subsystem it belongs to."
keywords:
  - "IGlobalLock"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/igloballock-9ba27c9f"
sidebar_label: "IGlobalLock"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IGlobalLock is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 791) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"IGlobalLock (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IGlobalLock, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igloballock-9ba27c9f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/igloballock-9ba27c9f\",\"name\":\"IGlobalLock\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IGlobalLock\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IGlobalLock

IGlobalLock is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 791) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GINTERF.ASM#L791) |
| Lines | 791-819 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	IGlobalLock,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	IGlobalLock,<PUBLIC,FAR>
	parmW	handle
cBegin
	xor	dx, dx			; Assume failure
	cmp	handle, -1
	jne	@F
	mov	handle, ds
@@:
	cCall	GetAccessWord,<handle>
	test	al, DSC_PRESENT		; Is it present?
	jz	GL_exit
	mov	dx, handle		; OK, will return something
	Handle_To_Sel	dl		; Turn parameter into a selector
	test	ah, DSC_DISCARDABLE	; Is it discardable
	jz	GL_exit			;   no, Lock is a nop

	cCall	get_arena_pointer,<dx>	; Discardable, get its arena
	or	ax, ax
	jz	GL_exit			; No arena, assume an alias

	mov	es, ax
	inc	es:[ga_count]		; Finally, do the lock
;;;	jz	GL_rip			; Rip if we overflow

GL_exit:
	xor	ax, ax
	mov	es, ax			; Clean out ES
	mov	cx, dx			; HISTORY - someone probably does a jcxz
cEnd
```
## Description

- **Inferred:** 29 lines of masm-win assembly. The body contains 2 call/jump instructions and references 8 registers.
- Calls: GetAccessWord, get_arena_pointer.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `handle` | `WORD` | **Inferred:** declared with `parmW	handle`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 4 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 4 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AL, AX, CX, DL, DS, DX, ES |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 28 | import | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 218 | call | confirmed (ambiguous name) |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 414 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 26 | import | confirmed (ambiguous name) |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 479 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 13 | import | confirmed (ambiguous name) |
| [LKExeHeader](/functions/win31-core-kernel/lkexeheader-c2f6c232) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 305 | call | confirmed (ambiguous name) |
| [LockBuffer](/functions/win31-core-kernel/lockbuffer-1bd238a7) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1514 | call | confirmed (ambiguous name) |
| [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1892 | call | confirmed (ambiguous name) |
| [WriteString](/functions/win31-core-kernel/writestring-ca5a2a15) | [WIN31/CORE/KERNEL/UP.C](/files/win31-core-kernel/up-c-cd9a1109) | 1895 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 28
DataEnd

externFP IGlobalLock
externFP IGlobalUnLock
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 218
@@:
	push	ax
	cCall	IGlobalLock,<ax>
	pop	ax
	push	dx
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 414
	mov	hBlock, ax		; Have memory to read file into
	push	es
	cCall	IGlobalLock,<ax>
	pop	es
	mov	pBlock, dx
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 26
externFP IGlobalAlloc
externFP IGlobalReAlloc
externFP IGlobalLock
externFP MyOpenFile
externFP FlushCachedFileHandle
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 479
	jz	lm1a		; No, then read one at a time

	cCall	IGlobalLock,<ax> ; Get the address of the relocation info
	mov	si, ax
	mov	es, dx
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 13

externFP IGlobalAlloc
externFP IGlobalLock
externFP IGlobalUnlock
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 305
	cCall	IGlobalAlloc,<GA_MOVEABLE,ax,di>
	push	ax
	cCall	IGlobalLock,<ax>
	pop	ax
	push	dx
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1514
         *  IGlobalLock() really does.
         */
        pProInfo->lpBuffer = IGlobalLock(pProInfo->hBuffer);
        IGlobalUnlock(pProInfo->hBuffer);
    }
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1892
			if ( fp > MAXBUFLEN || !IGlobalReAlloc(pProInfo->hBuffer, fp, 0) ) {
				/* Undo above Unlock */
				IGlobalLock(pProInfo->hBuffer);
                                goto GrodyError;
			}
```

```c
// File: WIN31/CORE/KERNEL/UP.C, line 1895
                                goto GrodyError;
			}
			pProInfo->lpBuffer = IGlobalLock(pProInfo->hBuffer);
			BufferSeg = (SEGMENT)pProInfo->lpBuffer;
		}
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetAccessWord](/functions/win31-core-kernel/getaccessword-ed210cd2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 799 | call | confirmed |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 807 | call | confirmed |

## Related functions

- [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-3184899b) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ea1c12cb) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fdfc08d0) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-49d20a37) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [MyLock](/functions/win31-core-kernel/mylock-4ad7b048) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-a0030dad) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-10d8508d) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-9ff1d17e) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-68372b0e) — WIN31/CORE/KERNEL/2GINTERF.ASM

There are 20 more functions in [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
