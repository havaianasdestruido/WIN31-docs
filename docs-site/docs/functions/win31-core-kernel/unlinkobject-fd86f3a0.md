---
title: "UnlinkObject (KERNEL)"
description: "UnlinkObject is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 77) that performs a specific step of the subsystem it belongs to."
keywords:
  - "UnlinkObject"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/unlinkobject-fd86f3a0"
sidebar_label: "UnlinkObject"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"UnlinkObject is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 77) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"UnlinkObject (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"UnlinkObject, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/unlinkobject-fd86f3a0\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/unlinkobject-fd86f3a0\",\"name\":\"UnlinkObject\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"UnlinkObject\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# UnlinkObject

UnlinkObject is an assembly entry point in WIN31/CORE/KERNEL/MODULE.ASM (line 77) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/MODULE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MODULE.ASM#L77) |
| Lines | 77-114 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	UnlinkObject,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	UnlinkObject,<PUBLIC,NEAR>
cBegin	nogen
	push	di
	mov	di,dx

; keep DX = next object

	mov	dx,es:[di]

; see if the object is at the head

	push	ds
	SetKernelDS
	mov	cx,ds:[bx]		; start CX at head
	mov	ax,es			; AX = object to delete
	cmp	ax,cx
	jnz	not_at_head
	mov	ds:[bx],dx
	pop	ds
	UnSetKernelDS
	jmp	short unlink_done
not_at_head:
	pop	ds
	UnSetKernelDS

; run down the chain looking for the object

unlink_loop:
	jcxz	unlink_done
	mov	es,cx
	mov	cx,es:[di]
	cmp	ax,cx
	jnz	unlink_loop
	mov	es:[di],dx
unlink_done:
	pop	di
	ret
cEnd	nogen
```
## Description

- **Inferred:** 38 lines of masm-win assembly. The body contains 0 call/jump instructions and references 7 registers.

### Parameters

This definition takes no parameters.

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, DX, ES |
| Push / pop | 2 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 102 | import | confirmed |
| [ExitCall](/functions/win31-core-kernel/exitcall-d857fc69) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 591 | call | confirmed |
| [CloseApplEnv](/functions/win31-core-kernel/closeapplenv-b5ad86eb) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 332 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1412 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 105 | import | confirmed |
| [FarUnlinkObject](/functions/win31-core-kernel/farunlinkobject-0b6526cb) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 108 | call | confirmed |
| [DelModule](/functions/win31-core-kernel/delmodule-e6338fdc) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 389 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 108 | import | confirmed |
| [DeleteTask](/functions/win31-core-kernel/deletetask-fcd8549c) | [WIN31/CORE/KERNEL/TASK.ASM](/files/win31-core-kernel/task-asm-f0c3c3fe) | 258 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 102
externNP SetCarryRet
externNP ExitSchedule
externNP UnlinkObject
externNP final_call_for_DOS
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 591
        mov     dx,PDB_Chain
        mov     bx,dataOffset HeadPDB
        call    UnlinkObject

        xor     si,si                   ; source of zero
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 332
	mov	dx,PDB_Chain
	mov	bx,dataOffset HeadPDB	; Kernel PDB
	cCall	FarUnlinkObject
	cCall	FreeTDB
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1412
	mov	dx,ne_pnextexe
	mov	bx,dataOffset hExeHead
	call	FarUnlinkObject
	pop	bx
	jmp	abort_load_B		; clean this up
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 105


externNP UnlinkObject
cProc	FarUnlinkObject,<PUBLIC,FAR,NODATA,ATOMIC>
cBegin
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 108
cProc	FarUnlinkObject,<PUBLIC,FAR,NODATA,ATOMIC>
cBegin
	cCall	UnlinkObject
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 389
	mov	dx,ne_pnextexe
	mov	bx,dataOffset hExeHead
	call	FarUnlinkObject
	mov	es,pGlobalHeap
	xor	di,di
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 108

externNP SaveState
externNP UnlinkObject
externNP genter
externNP gleave
```

```nasm
; File: WIN31/CORE/KERNEL/TASK.ASM, line 258
	mov	bx,dataOffset headTDB
	mov	dx,TDB_next
	call	UnlinkObject		; returns AX = hTask
cEnd
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [KillLibraries](/functions/win31-core-kernel/killlibraries-59542205) — WIN31/CORE/KERNEL/MODULE.ASM
- [AddModule](/functions/win31-core-kernel/addmodule-5499de97) — WIN31/CORE/KERNEL/MODULE.ASM
- [DelModule](/functions/win31-core-kernel/delmodule-e6338fdc) — WIN31/CORE/KERNEL/MODULE.ASM
- [IFreeModule](/functions/win31-core-kernel/ifreemodule-823dd64b) — WIN31/CORE/KERNEL/MODULE.ASM
- [CalcMaxNRSeg](/functions/win31-core-kernel/calcmaxnrseg-efc596db) — WIN31/CORE/KERNEL/MODULE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
