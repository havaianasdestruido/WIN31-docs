---
title: "GetDBCSEnv (KERNEL)"
description: "GetDBCSEnv is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 441) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "GetDBCSEnv"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getdbcsenv-200acbac"
sidebar_label: "GetDBCSEnv"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetDBCSEnv is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 441) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"GetDBCSEnv (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetDBCSEnv, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getdbcsenv-200acbac\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getdbcsenv-200acbac\",\"name\":\"GetDBCSEnv\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetDBCSEnv\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetDBCSEnv

GetDBCSEnv is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 441) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LSTRING.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LSTRING.ASM#L441) |
| Lines | 441-502 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | ifdef DBCS |
| Parser | asm |

## Signature

```nasm
cProc	GetDBCSEnv,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	GetDBCSEnv,<PUBLIC,FAR>
;	parmD	ss:[bx+6]		    ;lpsz
;	parmW	ss:[bx+4]		    ;cbMax
cBegin	nogen
	mov	bx,sp			    ;frame ptr
	push	es
	push	di
	push	si
;;; 12 bytes should be enough to accumulate our result.
;;; However, if fDBCSLeadTable corrupt then we are dead!!!!
	sub	sp,12			    ;temp private storage
	mov	si,sp			    ;
	SetKernelDS	es		    ;
	mov	di, offset fDBCSLeadTable   ;
	cld
	mov	al,1			    ;
	mov	cx,256			    ;256 bytes in table
GDE_loop:
	xor	al,1			    ;toggle the match pattern (0/1)
	repe	scasb			    ;
	jz	GDE_done		    ;not found then CX must be 0
	mov	ah,cl			    ;calc the index
	sub	ah,255
	neg	ah
	sub	ah,al			    ;
	mov	ss:[si],ah		    ;save it
	inc	si
	jmps	GDE_loop
GDE_done:
	mov	word ptr ss:[si],0	    ;terminated with 0,0
	mov	ax,si
	sub	ax,sp			    ;how many bytes we got?
	jz	GDE_Exit		    ;none, return
	add	ax,2			    ;count the terminated bytes
	inc	si			    ;and advance ptr to the last 0
	mov	cx,ss:[bx+4]		    ;get cbMax
	jcxz	GDE_Exit		    ;return if inquire buffer size
	cmp	cx,ax			    ;enough buffer provided ?
	jge	@F
	xor	ax,ax			    ;no, return error
	jmps	GDE_Exit

@@:
beg_fault_trap	GDE_gp
	les	di, ss:[bx+6]		    ;lpsz
	mov	cx,ax			    ;how many bytes to copy
	add	di,ax
	dec	di			    ;offset started from 0
	std
rep	movs	byte ptr [di],ss:[si]

end_fault_trap

GDE_Exit:
	cld
	UnSetKernelDS	es
	add	sp, 12
	pop	si
	pop	di
	pop	es
	ret	6
cEnd	nogen
```
## Description

- **Inferred:** 62 lines of masm-win assembly. The body contains 0 call/jump instructions and references 11 registers.

### Parameters

This definition takes no parameters.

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
| Registers referenced | AH, AL, AX, BX, CL, CX, DI, ES, SI, SP, SS |
| Push / pop | 3 / 3 |
| Stack adjustment | 12, 12 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [lstrfinish](/functions/win31-core-kernel/lstrfinish-671d6ef0) — WIN31/CORE/KERNEL/LSTRING.ASM
- [lstrcpyn](/functions/win31-core-kernel/lstrcpyn-c69eae87) — WIN31/CORE/KERNEL/LSTRING.ASM
- [lstrncpy](/functions/win31-core-kernel/lstrncpy-81c072eb) — WIN31/CORE/KERNEL/LSTRING.ASM
- [AnsiUpper](/functions/win31-core-kernel/ansiupper-c7b15f3d) — WIN31/CORE/KERNEL/LSTRING.ASM
- [AnsiLower](/functions/win31-core-kernel/ansilower-47b8c354) — WIN31/CORE/KERNEL/LSTRING.ASM
- [AnsiPrev](/functions/win31-core-kernel/ansiprev-febd8e24) — WIN31/CORE/KERNEL/LSTRING.ASM
- [AnsiNext](/functions/win31-core-kernel/ansinext-6dc598b9) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyUpper](/functions/win31-core-kernel/myupper-63cdc11c) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyLower](/functions/win31-core-kernel/mylower-21249520) — WIN31/CORE/KERNEL/LSTRING.ASM
- [IsDBCSLeadByte](/functions/win31-core-kernel/isdbcsleadbyte-1e277b1e) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSLeadByte](/functions/win31-core-kernel/farmyisdbcsleadbyte-f303f0a2) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyIsDBCSTrailByte](/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSTrailByte](/functions/win31-core-kernel/farmyisdbcstrailbyte-227375f8) — WIN31/CORE/KERNEL/LSTRING.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
