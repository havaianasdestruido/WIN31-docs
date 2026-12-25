---
title: "IsROMModule (KERNEL)"
description: "IsROMModule is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 3055) that tests a condition and returns a boolean."
keywords:
  - "IsROMModule"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/isrommodule-12b39710"
sidebar_label: "IsROMModule"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"IsROMModule is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 3055) that tests a condition and returns a boolean.\",\"headline\":\"IsROMModule (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"IsROMModule, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isrommodule-12b39710\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/isrommodule-12b39710\",\"name\":\"IsROMModule\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"IsROMModule\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# IsROMModule

IsROMModule is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 3055) that tests a condition and returns a boolean.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LD.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LD.ASM#L3055) |
| Lines | 3055-3116 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | if ROM |
| Parser | asm |

## Signature

```nasm
cProc	IsROMModule, <FAR, PUBLIC>, <si, di>
```
## Full definition

```nasm
cProc	IsROMModule, <FAR, PUBLIC>, <si, di>
	parmD   lpModule
	parmW   fSelector

	localV   szName, 18
cBegin
	cld
	mov	cx, 13
	push	ds
	push	ss
	pop	es
	lea	di, szName
	assumes ds,nothing
	lds	si, lpModule

skip_space:			; skip leading spaces
	cmp	byte ptr [si], ' '
	jnz	find_it
	inc	si
	jmp	short skip_space

path_char:
	pop	ds
	xor	ax, ax
	jmp	short IRM_Exit

find_it:			; if : / or \, not in ROM
	lodsb
	cmp	al, ':'
	jz	path_char
	cmp	al, '\'
	jz	path_char
	cmp	al, '/'
	jz	path_char
	cmp	al, ' '		; if illegal character, end of path
	jbe	end_char
	cmp	al, '<'
	jz	end_char
	cmp	al, '>'
	jz	end_char
	cmp	al, '|'
	jz	end_char
	stosb			; store up to 13 chars
	loop	find_it

end_char:
	mov	byte ptr es:[di], 0 ; 0 terminate...
	pop	ds			; get DS back
	lea	ax, szName		; find exe header in ROMTOC
	cCall   FindROMExe, <ss, ax>
	or	ax, ax
	jz	IRM_Exit

IRM_Found:
	cmp	fSelector,0
	jnz	IRM_Exit

	cCall   FreeSelector, <ax>	; free the selector we got...
	mov	ax, 1		; return success

IRM_Exit:
cEnd
```
## Description

- **Inferred:** 62 lines of masm-win assembly. The body contains 1 call/jump instructions and references 8 registers.
- Calls: FindROMExe.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpModule` | `DWORD` | **Inferred:** declared with `parmD   lpModule`, a stack argument. |
| `fSelector` | `WORD` | **Inferred:** declared with `parmW   fSelector`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 12 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 12 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | FAR, PUBLIC |
| Registers referenced | AL, AX, CX, DI, DS, ES, SI, SS |
| Push / pop | 2 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [FindROMExe](/functions/win31-core-kernel/findromexe-732b938d) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 3104 | call | confirmed |

## Related functions

- [OpenApplEnv](/functions/win31-core-kernel/openapplenv-368140ae) — WIN31/CORE/KERNEL/LD.ASM
- [CloseApplEnv](/functions/win31-core-kernel/closeapplenv-b5ad86eb) — WIN31/CORE/KERNEL/LD.ASM
- [StartModule](/functions/win31-core-kernel/startmodule-19d4ae3a) — WIN31/CORE/KERNEL/LD.ASM
- [GetProcAddressRes](/functions/win31-core-kernel/getprocaddressres-902c1e84) — WIN31/CORE/KERNEL/LD.ASM
- [CallWEP](/functions/win31-core-kernel/callwep-cb0e0326) — WIN31/CORE/KERNEL/LD.ASM
- [ILoadLibrary](/functions/win31-core-kernel/iloadlibrary-ba5c7cf3) — WIN31/CORE/KERNEL/LD.ASM
- [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) — WIN31/CORE/KERNEL/LD.ASM
- [LMAlreadyLoaded](/functions/win31-core-kernel/lmalreadyloaded-8bc84375) — WIN31/CORE/KERNEL/LD.ASM
- [LMLoadExeFile](/functions/win31-core-kernel/lmloadexefile-61804ac1) — WIN31/CORE/KERNEL/LD.ASM
- [LMCheckHeader](/functions/win31-core-kernel/lmcheckheader-bdbec462) — WIN31/CORE/KERNEL/LD.ASM
- [LMRamNMods](/functions/win31-core-kernel/lmramnmods-79203354) — WIN31/CORE/KERNEL/LD.ASM
- [LMImports](/functions/win31-core-kernel/lmimports-71181a3a) — WIN31/CORE/KERNEL/LD.ASM
- [LMSegs](/functions/win31-core-kernel/lmsegs-8bd48990) — WIN31/CORE/KERNEL/LD.ASM
- [LMLetsGo](/functions/win31-core-kernel/lmletsgo-954125cb) — WIN31/CORE/KERNEL/LD.ASM
- [LMPrevInstance](/functions/win31-core-kernel/lmprevinstance-626279d7) — WIN31/CORE/KERNEL/LD.ASM
- [LMCleanUp](/functions/win31-core-kernel/lmcleanup-f3fd564e) — WIN31/CORE/KERNEL/LD.ASM

There are 16 more functions in [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
