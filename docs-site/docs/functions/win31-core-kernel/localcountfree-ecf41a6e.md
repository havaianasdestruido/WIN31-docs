---
title: "LocalCountFree (KERNEL)"
description: "LocalCountFree is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 1347) that performs a specific step of the subsystem it belongs to."
keywords:
  - "LocalCountFree"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/localcountfree-ecf41a6e"
sidebar_label: "LocalCountFree"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"LocalCountFree is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 1347) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"LocalCountFree (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"LocalCountFree, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/localcountfree-ecf41a6e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/localcountfree-ecf41a6e\",\"name\":\"LocalCountFree\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"LocalCountFree\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# LocalCountFree

LocalCountFree is an assembly entry point in WIN31/CORE/KERNEL/LINTERF.ASM (line 1347) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LINTERF.ASM#L1347) |
| Lines | 1347-1373 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	LocalCountFree,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	LocalCountFree,<PUBLIC,FAR>
cBegin nogen
	push	di
	push	si
	mov	di,pLocalHeap
	lea	si, [di].li_sig
	cCall	FarValidatePointer,<ds,si>
	or	ax, ax			; OK pointer?
	jz	countexit		;   no, just exit
	xor	ax,ax			; start with 0 bytes free
	cmp	[di].li_sig, LOCALHEAP_SIG
	jne	countexit		;   No local heap!!
	mov	si,[di].hi_last 	; sentenal block
	mov	di,[di].hi_first	; arena header
	mov	di,[di].la_free_next	; first free block
countloop:
	cmp	di,si
	jz	countexit
	add	ax,[di].la_size 	; count size of this block
	sub	ax,SIZE LocalArenaFree	; less block overhead
	mov	di,[di].la_free_next	; next free block
	jmp	countloop
countexit:
	pop	si
	pop	di
	ret
cEnd nogen
```
## Description

- **Inferred:** 27 lines of masm-win assembly. The body contains 1 call/jump instructions and references 4 registers.
- Calls: ValidatePointer.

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
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, DI, DS, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 67 | import | confirmed |
| [check_gdi_user_heap_space](/functions/win31-core-kernel/check-gdi-user-heap-space-0a63b3f7) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2739 | call | confirmed |
| [GetHeapSpaces](/functions/win31-core-kernel/getheapspaces-89d1fd62) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2791 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 67
externFP LocalAlloc
externFP LocalFree
externFP LocalCountFree
externFP LoadModule
externFP lstrlen
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2739
	cCall	FarMyLock,<ds:[bx].ns_handle>
	mov	ds,ax
	call	LocalCountFree
	sub	ax,4095
	ja	cguhs_exit
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2791
	mov	ds,ax
ghs_must_be_data:
	call	LocalCountFree
	mov	si,ax
	cCall	GlobalSize,<ds>
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ValidatePointer](/functions/win31-core-kernel/validatepointer-5b43132e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1353 | call | confirmed |

## Related functions

- [lenter](/functions/win31-core-kernel/lenter-ebbf0d6b) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lleave](/functions/win31-core-kernel/lleave-8ecaa8bb) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lhexpand](/functions/win31-core-kernel/lhexpand-68761abc) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lalign](/functions/win31-core-kernel/lalign-7c3829ac) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ldref](/functions/win31-core-kernel/ldref-725f153f) — WIN31/CORE/KERNEL/LINTERF.ASM
- [lnotify](/functions/win31-core-kernel/lnotify-dbee786d) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalAlloc](/functions/win31-core-kernel/ilocalalloc-a98e0f72) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalReAlloc](/functions/win31-core-kernel/ilocalrealloc-fa03df9c) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalFree](/functions/win31-core-kernel/ilocalfree-edcc4510) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalSize](/functions/win31-core-kernel/ilocalsize-fe548e41) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalFlags](/functions/win31-core-kernel/ilocalflags-30c6e5c1) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalLock](/functions/win31-core-kernel/ilocallock-b51ae5e1) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalLock](/functions/win31-core-kernel/ilocallock-fe961d16) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalUnlock](/functions/win31-core-kernel/ilocalunlock-9c54a027) — WIN31/CORE/KERNEL/LINTERF.ASM
- [ILocalUnlock](/functions/win31-core-kernel/ilocalunlock-1fc2080a) — WIN31/CORE/KERNEL/LINTERF.ASM
- [LocalHandle](/functions/win31-core-kernel/localhandle-61023b2b) — WIN31/CORE/KERNEL/LINTERF.ASM

There are 7 more functions in [WIN31/CORE/KERNEL/LINTERF.ASM](/files/win31-core-kernel/linterf-asm-9bc44e48).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
