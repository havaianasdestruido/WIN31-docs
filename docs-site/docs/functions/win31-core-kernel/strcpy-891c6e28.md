---
title: "strcpy (KERNEL)"
description: "strcpy is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 382) that performs a specific step of the subsystem it belongs to."
keywords:
  - "strcpy"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/strcpy-891c6e28"
sidebar_label: "strcpy"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"strcpy is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 382) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"strcpy (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"strcpy, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/strcpy-891c6e28\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/strcpy-891c6e28\",\"name\":\"strcpy\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"strcpy\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# strcpy

strcpy is an assembly entry point in WIN31/CORE/KERNEL/LDINT.ASM (line 382) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDINT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDINT.ASM#L382) |
| Lines | 382-389 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
strcpy	proc	near
```
## Full definition

```nasm
strcpy	proc	near
	lodsb
	stosb
	or	al, al
	jnz	strcpy
	dec	di			; Ignore Null
	ret
strcpy	endp
```
## Description

- **Inferred:** 8 lines of masm-win assembly. The body contains 0 call/jump instructions and references 2 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the PROC convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 1 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 1 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | MASM PROC: near, PUBLIC |
| Attributes | near, PUBLIC |
| Registers referenced | AL, DI |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 289 | call | confirmed |
| [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 291 | call | confirmed |
| [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 293 | call | confirmed |
| [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 333 | call | confirmed |
| [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 342 | call | confirmed |
| [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 352 | call | confirmed |
| [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 355 | call | confirmed |
| [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 352 | call | confirmed |
| [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 363 | call | confirmed |
| [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 383 | call | confirmed |
| [ProcessArguments](/functions/win31-core-kernel-swappro/processarguments-71f76ce8) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 389 | call | confirmed |
| [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 514 | call | confirmed |
| [GetSegNum](/functions/win31-core-kernel-swappro/getsegnum-8bc91b48) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 524 | call | confirmed |
| [GetSymbolString](/functions/win31-core-kernel-swappro/getsymbolstring-becf44ed) | [WIN31/CORE/KERNEL/SWAPPRO/SWAP.C](/files/win31-core-kernel-swappro/swap-c-423ea220) | 612 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 289
	call	CurApName
	lea	si, szSnoozer		; " has caused an error in Windows"
	call	strcpy
	mov	si, pStr		; Copy the fault string
	call	strcpy
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 291
	call	strcpy
	mov	si, pStr		; Copy the fault string
	call	strcpy
	lea	si, szInModule		; "in Module: <unknown>"
	call	strcpy
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 293
	call	strcpy
	lea	si, szInModule		; "in Module: <unknown>"
	call	strcpy

	push	es
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 333
	sub	di, 9			; Get rid of <unknown>

	call	strcpy
	SetKernelDS
	jmps	GotOwner
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 342
GotOwner:
	lea	si, szAt
	call	strcpy
	cCall	htoa,<es,di,seg_csip>
	mov	di, ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 352
	mov	di, ax
	lea	si, szNukeApp
	call	strcpy
	call	CurApName
	lea	si, szWillClose
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 355
	call	CurApName
	lea	si, szWillClose
	call	strcpy
cEnd
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 352

					/* create symbol file spec */
					strcpy(path_buffer, &argv[i][2]);

					if (!*path_buffer)
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 363

						/* get all symbol file path names from next arg */
						strcpy (path_buffer, argv[i]);
					}
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 383
               bModule = TRUE;

               strcpy(module_buffer, &argv[i][2]);

               if (!*module_buffer)
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 389
                  i++;
                  nNumArgs--;
                  strcpy(module_buffer, argv[i]);

               }
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 514


	strcpy(symfile, szModule);
	strcat(symfile, ".SYM");
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 524
      for (pathcnt=0; pathcnt <num_paths; pathcnt++)
      {
         strcpy(buf, path_table[pathcnt]);
         strcat(buf, "\\");
         strcat(buf, symfile);
```

```c
// File: WIN31/CORE/KERNEL/SWAPPRO/SWAP.C, line 612
      for (pathcnt=0; pathcnt <num_paths; pathcnt++)
      {
         strcpy(symfile, path_table[pathcnt]);
         strcat(symfile, "\\");
         strcat(symfile, pchOut);
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [Display_Box_of_Doom](/functions/win31-core-kernel/display-box-of-doom-66b22bdc) — WIN31/CORE/KERNEL/LDINT.ASM
- [IFatalAppExit](/functions/win31-core-kernel/ifatalappexit-6bcdb88a) — WIN31/CORE/KERNEL/LDINT.ASM
- [FormatFaultString](/functions/win31-core-kernel/formatfaultstring-2239f489) — WIN31/CORE/KERNEL/LDINT.ASM
- [CurApName](/functions/win31-core-kernel/curapname-77ccfa4e) — WIN31/CORE/KERNEL/LDINT.ASM
- [KillApp](/functions/win31-core-kernel/killapp-f938aa19) — WIN31/CORE/KERNEL/LDINT.ASM
- [FaultFilter](/functions/win31-core-kernel/faultfilter-3c7b89b4) — WIN31/CORE/KERNEL/LDINT.ASM
- [Set_GO_BP](/functions/win31-core-kernel/set-go-bp-02d451d0) — WIN31/CORE/KERNEL/LDINT.ASM
- [ExitFault](/functions/win31-core-kernel/exitfault-83da21da) — WIN31/CORE/KERNEL/LDINT.ASM
- [BUNNY_351](/functions/win31-core-kernel/bunny-351-3fc3cf69) — WIN31/CORE/KERNEL/LDINT.ASM
- [MY_RETF](/functions/win31-core-kernel/my-retf-2f2191a1) — WIN31/CORE/KERNEL/LDINT.ASM
- [NestedFault](/functions/win31-core-kernel/nestedfault-19fdfd0a) — WIN31/CORE/KERNEL/LDINT.ASM
- [HandleFault](/functions/win31-core-kernel/handlefault-c8d4378f) — WIN31/CORE/KERNEL/LDINT.ASM
- [ExceptionHandlerProc](/functions/win31-core-kernel/exceptionhandlerproc-b755123f) — WIN31/CORE/KERNEL/LDINT.ASM
- [SegLoaderFailure](/functions/win31-core-kernel/segloaderfailure-ab56f823) — WIN31/CORE/KERNEL/LDINT.ASM
- [default_sig_handler](/functions/win31-core-kernel/default-sig-handler-49ed2010) — WIN31/CORE/KERNEL/LDINT.ASM
- [Panic](/functions/win31-core-kernel/panic-e11a2826) — WIN31/CORE/KERNEL/LDINT.ASM

There are 3 more functions in [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
