---
title: "CallWEP (KERNEL)"
description: "CallWEP is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 513) that performs a specific step of the subsystem it belongs to."
keywords:
  - "CallWEP"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/callwep-cb0e0326"
sidebar_label: "CallWEP"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"CallWEP is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 513) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"CallWEP (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"CallWEP, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/callwep-cb0e0326\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/callwep-cb0e0326\",\"name\":\"CallWEP\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"CallWEP\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# CallWEP

CallWEP is an assembly entry point in WIN31/CORE/KERNEL/LD.ASM (line 513) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LD.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LD.ASM#L513) |
| Lines | 513-612 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	CallWEP, <PUBLIC,FAR>, <ds>
```
## Full definition

```nasm
cProc	CallWEP, <PUBLIC,FAR>, <ds>
	parmW	hExe
	parmW	WEPVal
	localV	szExitProc,4
	localD	pExitProc
	localW  bogusIBMAppSp
cBegin
	mov	ds, hExe		; Robustify this!

	CWErr = 1
	mov	ax, 1			; exit code
	cmp	ds:[ne_expver], 300h	; 3.0 libraries only
	jb	CW_noWEP

	CWErr = CWErr+1
	inc	ax
	test	ds:[ne_flags], NENOTP	; is it a DLL?
	jz	CW_noWEP

	CWErr = CWErr+1
	inc	ax			; Font, etc
	cmp	ds:[ne_cseg],0
	jz	CW_noWEP

	CWErr = CWErr+1
	inc	ax
	mov	bx, ds:[ne_pautodata]	; Make sure auto data loaded
	or	bx, bx
	jz	@F
	test	ds:[bx].ns_flags, NSLOADED
	jz	CW_noWEP
@@:

	CWErr = CWErr+1
	inc	ax
	NoWepErr = CWErr
	mov	[szExitProc].lo, 'EW'	; If the module has a procedure
	mov	[szExitProc].hi, 'P'	; named 'WEP', call it.
	lea	bx, szExitProc
	push	ax
	cCall	GetProcAddress, <ds, ss, bx>
	mov	[pExitProc].off, ax
	mov	[pExitProc].sel, dx
	or	ax, dx
	pop	ax
	jnz	CW_WEP
CW_noWEP:
	jmps	CW_noWEP1

CW_WEP:
	cmp	WEPVAL,2		; If I'm just looking for WEP
	jz	CW_OK			; return 0

	inc	ax
	test	ds:[ne_flags], NEWEPME	; don't call wep if libmain
	jz	CW_noWEP		; wasn't called

	and	ds:[ne_flags], NOT NEWEPME ; only call WEP once

	SetKernelDSNRES			; Save old GP chaine
	pusha
	push	lpGPChain.sel
	push	lpGPChain.off
	push	cs
	push	offset cw_BlowChunks
	mov	lpGPChain.sel, ss	; and insert self in the chain
	mov	lpGPChain.off, sp
	UnSetKernelDS

	mov	ax, ss
	mov	ds, ax
	mov	es, ax
	mov     bogusIBMAppSP,sp	; Save sp cause some apps (Hollywood)
					; don't retf 2 correctly when we
					; call their wep
	cCall	pExitProc, <WEPVal> 	; fSystemExit

	mov     sp,bogusIBMAppSp

	add	sp, 4			; remove the CS:IP for error handler
cw_BlowChunks:
	SetKernelDSNRES
	pop	lpGPChain.off	; restore GPChain
	pop	lpGPChain.sel
	popa
	UnSetKernelDS
CW_OK:
	xor	ax, ax

CW_noWEP1:
	cmp	WEPVAL, 2		; if we checked for whining
	jnz	CW_done
	or	ax, ax			; if we found, then OK
	jz	CW_done
	cmp	ax, NoWepErr		; anything other than NoWep is OK
	jz	CW_done
	xor	ax, ax

CW_done:
cEnd
```
## Description

- **Inferred:** 100 lines of masm-win assembly. The body contains 0 call/jump instructions and references 8 registers.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `hExe` | `WORD` | **Inferred:** declared with `parmW	hExe`, a stack argument. |
| `WEPVal` | `WORD` | **Inferred:** declared with `parmW	WEPVal`, a stack argument. |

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

**Inferred:** 12 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AX, BX, CS, DS, DX, ES, SP, SS |
| Push / pop | 6 / 4 |
| Stack adjustment | 4 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ILoadLibrary](/functions/win31-core-kernel/iloadlibrary-ba5c7cf3) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 724 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 32 | import | confirmed |
| [DecExeUsage](/functions/win31-core-kernel/decexeusage-fce24f3f) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 1216 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 17 | import | confirmed |
| [KillLibraries](/functions/win31-core-kernel/killlibraries-59542205) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 174 | call | confirmed |
| [DelModule](/functions/win31-core-kernel/delmodule-e6338fdc) | [WIN31/CORE/KERNEL/MODULE.ASM](/files/win31-core-kernel/module-asm-3cff7d86) | 344 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 724
	push	dx
	push	ax
	cCall	CallWEP,<ax,2>		; Just check for WEP, don't call it
	or	ax, ax
	pop	ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 32
DataEnd

externFP CallWEP

sBegin	CODE
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 1216
	jcxz	de_done1
	push	bx
	cCall	CallWEP, <cx, 0>
	pop	bx
	jmps	de_done0
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 17
externFP GetProcAddress
externFP FarUnlinkObject
externFP CallWEP

```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 174
	jcxz	kl_done
	push	cx
	cCall	CallWEP, <cx, 1>	; Call for any module (call is fast)
	pop	cx
	jmp	kl_NextExe
```

```nasm
; File: WIN31/CORE/KERNEL/MODULE.ASM, line 344
endif

	cCall	CallWEP,<pExe,0>

	mov	es, pExe
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [OpenApplEnv](/functions/win31-core-kernel/openapplenv-368140ae) — WIN31/CORE/KERNEL/LD.ASM
- [CloseApplEnv](/functions/win31-core-kernel/closeapplenv-b5ad86eb) — WIN31/CORE/KERNEL/LD.ASM
- [StartModule](/functions/win31-core-kernel/startmodule-19d4ae3a) — WIN31/CORE/KERNEL/LD.ASM
- [GetProcAddressRes](/functions/win31-core-kernel/getprocaddressres-902c1e84) — WIN31/CORE/KERNEL/LD.ASM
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
- [My_lclose](/functions/win31-core-kernel/my-lclose-6d753f5b) — WIN31/CORE/KERNEL/LD.ASM

There are 16 more functions in [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
