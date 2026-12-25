---
title: "ISetHandleCount (KERNEL)"
description: "SetHandleCount -- Set the handle count in the PDB Sets the per process handle count to a new value and allocates space for these file handles ENTRY: nFiles -…"
keywords:
  - "ISetHandleCount"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/isethandlecount-f608c496"
sidebar_label: "ISetHandleCount"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"SetHandleCount -- Set the handle count in the PDB Sets the per process handle count to a new value and allocates space for these file handles ENTRY: nFiles -\\u2026\",\"headline\":\"ISetHandleCount (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ISetHandleCount, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isethandlecount-f608c496\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isethandlecount-f608c496\",\"name\":\"ISetHandleCount\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ISetHandleCount\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ISetHandleCount

SetHandleCount -- Set the handle count in the PDB Sets the per process handle count to a new value and allocates space for these file handles ENTRY: nFiles - new number of file handles required EXIT: returns new number of file handles USES: C call

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/MISCAPI.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/MISCAPI.ASM#L117) |
| Lines | 117-193 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	ISetHandleCount,<PUBLIC,FAR>,<di,si>
```
## Full definition

```nasm
cProc	ISetHandleCount,<PUBLIC,FAR>,<di,si>
	parmW	nFiles
cBegin
	SetKernelDS
	mov	si, CurTDB
	mov	ds, si
	UnSetKernelDS
	mov	ds, ds:[TDB_PDB]

        ;** We allow no more than 255.  Also, if something smaller than what
        ;**     we have, we just do nothing and respond with the number we
        ;**     already have.
	mov	ax, ds:[PDB_JFN_Length]	; How many now
        cmp     nFiles,255              ;Validate the parameter
        jbe     SHC_OK                  ;Parm OK

IF KDEBUG
	push	ax
	kerror	ERR_PARAMETER,<SetHandleCount:  Too many files requested:>,nFiles,0
	pop	ax
ENDIF
	mov     nFiles,255              ;Force it to do no more than 255
SHC_OK:	mov	bx, nFiles
	cmp	ax, bx			; Don't want more?
        jae     no_change

        ;** Allocate memory for a new file handle table
	add	bx, 2
	cCall	GlobalDOSAlloc, <0, bx>
	or	ax, ax
	jnz	ok_we_got_it
	mov	ax, ds:[PDB_JFN_Length]	; Return original number
	jmp     SHORT no_change
ok_we_got_it:

        ;** Prepare the new table and update the PDB for the new table
	cCall	SetOwner,<ax,si>	;Hide it from GlobalFreeAll
        mov     es, ax                  ;Point to new table with ES
	mov	WORD PTR ds:[PDB_JFN_Pointer][2], dx ;Save seg address
	xor	di, di
	mov	si, word ptr ds:[PDB_JFN_Pointer] ;Offset of old table
	mov	cx, ds:[PDB_JFN_Length] ;Bytes to copy (one byte per handle)
	mov	WORD PTR ds:[PDB_JFN_Pointer][0], di ;Save new offset
	mov	bx, nFiles              ;Save new number of files
	mov	ds:[PDB_JFN_Length], bx
	push	ds                      ;Save PDB selector for later

        ;** We use the PDB selector to copy if we're copying the original
        ;**     table which is always in the PDB.  Note that we only have a
        ;**     non-zero offset if the table is in the PDB.  We can't save
        ;**     the selector in the table in this case until AFTER
        or      si, si                  ;Table in PDB?
        jnz     @F                      ;Yes
	mov     ds, WORD PTR ds:[PDB_JFN_Table] ;Get old selector to copy from
@@:

        ;** Copy the existing table into the new one
	cld
	rep	movsb			;Copy existing files
	mov	al, -1
	mov	cx, nFiles
	sub	cx, di
	rep	stosb                   ;Pad new files with -1
	mov	ax, ds
	pop	bx			;Retrieve PDB selector
	mov	ds, bx
        mov     WORD PTR ds:[PDB_JFN_Table], es ;Save new selector

        ;** We only free the old table if it wasn't in the PDB
        cmp     ax, bx                  ;Were we using the PDB selector?
        je      SHC_OldTableInPDB       ;Yes.  Don't free it
	cCall	GlobalDOSFree, <ax>     ;Free old table
SHC_OldTableInPDB:

	mov	ax, nFiles
no_change:
cEnd
```
## Description

- Source comment: SetHandleCount -- Set the handle count in the PDB Sets the per process handle count to a new value and allocates space for these file handles ENTRY: nFiles - new number of file handles required EXIT: returns new number of file handles USES: C call
- **Inferred:** 77 lines of masm-win assembly. The body contains 3 call/jump instructions and references 9 registers.
- Calls: GlobalDOSAlloc, SetOwner, GlobalDOSFree.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `nFiles` | `WORD` | **Inferred:** declared with `parmW	nFiles`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 6 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 6 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AL, AX, BX, CX, DI, DS, DX, ES, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

The summary comes **from source comment**. The analysis below it is generated and labelled **Inferred** where it draws a conclusion.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GlobalDOSAlloc](/functions/win31-core-kernel/globaldosalloc-c03e2c1e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 145 | call | confirmed |
| [SetOwner](/functions/win31-core-kernel/setowner-14ee9178) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 153 | call | confirmed |
| [GlobalDOSFree](/functions/win31-core-kernel/globaldosfree-4eeb249f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 188 | call | confirmed |

## Related functions

- [A20Proc](/functions/win31-core-kernel/a20proc-03de8f48) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [NETBIOSCALL](/functions/win31-core-kernel/netbioscall-e7189fb6) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetSetKernelDOSProc](/functions/win31-core-kernel/getsetkerneldosproc-56cde3ec) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [FatalExitHook](/functions/win31-core-kernel/fatalexithook-31930671) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetLastCriticalError](/functions/win31-core-kernel/getlastcriticalerror-e30e64d9) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [GetAppCompatFlags](/functions/win31-core-kernel/getappcompatflags-883e07aa) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [MyGetAppCompatFlags](/functions/win31-core-kernel/mygetappcompatflags-c40e3d1b) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [SetAppCompatFlags](/functions/win31-core-kernel/setappcompatflags-457e1ec8) — WIN31/CORE/KERNEL/MISCAPI.ASM
- [ValidateCodeSegments](/functions/win31-core-kernel/validatecodesegments-efd9546e) — WIN31/CORE/KERNEL/MISCAPI.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
