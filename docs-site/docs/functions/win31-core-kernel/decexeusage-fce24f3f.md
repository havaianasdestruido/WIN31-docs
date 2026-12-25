---
title: "DecExeUsage (KERNEL)"
description: "DecExeUsage is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 1124) that performs a specific step of the subsystem it belongs to."
keywords:
  - "DecExeUsage"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/decexeusage-fce24f3f"
sidebar_label: "DecExeUsage"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DecExeUsage is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 1124) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"DecExeUsage (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DecExeUsage, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/decexeusage-fce24f3f\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/decexeusage-fce24f3f\",\"name\":\"DecExeUsage\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DecExeUsage\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DecExeUsage

DecExeUsage is an assembly entry point in WIN31/CORE/KERNEL/LDUTIL.ASM (line 1124) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDUTIL.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDUTIL.ASM#L1124) |
| Lines | 1124-1231 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	DecExeUsage,<PUBLIC,NEAR>,<ds,di,si>
```
## Full definition

```nasm
cProc	DecExeUsage,<PUBLIC,NEAR>,<ds,di,si>
	parmW   hexe
cBegin
	call	MapDStoDATA
	ReSetKernelDS

	xor	si,si
	mov	cx,hexe
	xor	ax,ax
	jcxz	dexj
	mov	es,cx
	cmp	es:[si].ne_magic,NEMAGIC
	jne	dexj
	test	es:[si].ne_usage,8000h
	jz	dego
dexj:
	krDebugOut	<DEB_ERROR or DEB_KRLOADMOD>, "DecExeUsage(#ES) not DLL"
	jmp	dex
dego:

		;
		; Save time and space by saving stuff on stack
		; rather than recursing.
		;

	dec	es:[si].ne_usage
	or	es:[si].ne_usage, 8000h
;if kdebug
;	push	ax
;	mov	ax, es:[si].ne_usage
;	krDebugOut <DEB_TRACE or DEB_krLoadMod>, "DecExeUsage(%ES0) #ax"
;	pop	ax
;endif
NextExe2:
	or	es:[si].ne_usage, 4000h		; Mark node visited
	mov	cx,es:[si].ne_cmod
	jcxz	NoDeps2
	mov	di,es:[si].ne_modtab
MarkLoop2:
	push	es
	cmp	si, es:[di]
	je	MarkLoop3
	lar	ax, es:[di]			; Make sure valid selector
	jnz	MarkLoop3
	mov	es, es:[di]
	cmp	es:[si].ne_magic,NEMAGIC
	jne	MarkLoop3
	test	es:[si].ne_usage, 0C000h
	jnz	MarkLoop3
	push	cx
	push	di				; Fake recursion
	jmp	NextExe2
NextExeDone2:					; Return from fake recursion
	pop	di
	pop	cx
MarkLoop3:
	pop	es
	add	di,2
	loop	MarkLoop2

NoDeps2:
	mov	cx, es
	cmp	cx, hExe
	jne	NextExeDone2

	xor     cx, cx
	push    cx				; End of list of Exes to delete
	mov	di, hExeHead			; Scan Exes once to dec them
scan_exes:
	or	di, di
	jz	de_done
	mov	es, di
	mov	di, es:[si].ne_pnextexe
	test	es:[si].ne_usage, 4000h
	jz	scan_exes
	and	es:[si].ne_usage, NOT 4000h	; Remove the mark
	test	es:[si].ne_usage, 8000h		; Skip this one?
	jnz	scan_exes
;	krDebugOut <DEB_TRACE or DEB_krLoadMod>, "DecExeUsage dependent %ES0"
	dec	es:[si].ne_usage
	jnz     scan_exes
	push    es				; We will delete this one
	jmps    scan_exes


de_done:				; Call WEP each module before
	mov	bx, sp			; we free any modules
de_done0:
	mov	cx, ss:[bx]
	add	bx, 2
	jcxz	de_done1
	push	bx
	cCall	CallWEP, <cx, 0>
	pop	bx
	jmps	de_done0


de_done1:
	pop	cx				; Get next module to delete
	jcxz    all_deleted
	cCall   DelModule,<cx>			; Delete him
	jmps    de_done1

all_deleted:
	mov	es, hExe
	and	es:[si].ne_usage,NOT 0C000h
dex:
cEnd
```
## Description

- **Inferred:** 108 lines of masm-win assembly. The body contains 3 call/jump instructions and references 9 registers.
- Calls: MapDStoDATA, CallWEP, DelModule.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hexe` | `WORD` | **Inferred:** declared with `parmW   hexe`, a stack argument. |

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

**Inferred:** 20 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AX, BX, CX, DI, DS, ES, SI, SP, SS |
| Push / pop | 6 / 5 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 132 | import | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 916 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1996 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 125 | import | confirmed |
| [IFreeModule](/functions/win31-core-kernel/ifreemodule-823dd64b) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 447 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 132
externNP GetInstance
externNP IncExeUsage
externNP DecExeUsage
externNP AllocAllSegs
externNP PreloadResources
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 916
	cmp	fLMdepth, 1		; If a recursive call, nothing
	jne	abort_load_A		; has been incremented!
	cCall	DecExeUsage,<pExe>
abort_load_A:
	cCall	My_lclose,<fh>
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1996
	inc	ax
	jnz	@F
	cCall	DecExeUsage,<si>	; AllocAllSegs failed, Dec Usage
	jmps	pi_mem			; Must have failed from no memory
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 125

externNP MapDStoDATA
externNP DecExeUsage
IFNDEF NO_APPLOADER
externNP ExitAppl
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 447
	jz	fmexit1
	mov	si,ax
	cCall	DecExeUsage,<si>	; Decrement usage count
	jnz	fmfree			; If non-zero, then just free inst.
	cCall	DelModule,<si>		; If zero, free entire module
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MapDStoDATA](/functions/win31-core-kernel/mapdstodata-6556c52a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1127 | call | confirmed |
| [CallWEP](/functions/win31-core-kernel/callwep-cb0e0326) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1216 | call | confirmed |
| [DelModule](/functions/win31-core-kernel/delmodule-e6338fdc) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1224 | call | confirmed |

## Related functions

- [SafeCall](/functions/win31-core-kernel/safecall-436fbf5c) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetExpWinVer](/functions/win31-core-kernel/getexpwinver-756f4241) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyAllocLinear](/functions/win31-core-kernel/myalloclinear-867f7c2a) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyAlloc](/functions/win31-core-kernel/myalloc-d1894915) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [MyFree](/functions/win31-core-kernel/myfree-59c0f13d) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [EntProcAddress](/functions/win31-core-kernel/entprocaddress-20a4056c) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindOrdinal](/functions/win31-core-kernel/findordinal-0910faa2) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindROMNRTable](/functions/win31-core-kernel/findromnrtable-653fdaaa) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [ResidentFindExeFile](/functions/win31-core-kernel/residentfindexefile-0c39b709) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindExeFile](/functions/win31-core-kernel/findexefile-5df34110) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FindExeInfo](/functions/win31-core-kernel/findexeinfo-2d0b4584) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [FarFindExeInfo](/functions/win31-core-kernel/farfindexeinfo-47afe019) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [IncExeUsage](/functions/win31-core-kernel/incexeusage-d1810efa) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [StartProcAddress](/functions/win31-core-kernel/startprocaddress-5622b443) — WIN31/CORE/KERNEL/LDUTIL.ASM
- [GetStackPtr](/functions/win31-core-kernel/getstackptr-f107c7d8) — WIN31/CORE/KERNEL/LDUTIL.ASM

There are 1 more functions in [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
