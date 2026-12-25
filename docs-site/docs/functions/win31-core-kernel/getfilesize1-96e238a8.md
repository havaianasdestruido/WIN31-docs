---
title: "GetFileSize1 (KERNEL)"
description: "GetFileSize1 is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 933) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "GetFileSize1"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/getfilesize1-96e238a8"
sidebar_label: "GetFileSize1"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"GetFileSize1 is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 933) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"GetFileSize1 (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"GetFileSize1, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getfilesize1-96e238a8\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/getfilesize1-96e238a8\",\"name\":\"GetFileSize1\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"GetFileSize1\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# GetFileSize1

GetFileSize1 is an assembly entry point in WIN31/CORE/KERNEL/DOSINIT.ASM (line 933) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/DOSINIT.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/DOSINIT.ASM#L933) |
| Lines | 933-1086 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	GetFileSize1,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	GetFileSize1,<PUBLIC,NEAR>

cBegin nogen

	mov	dx,dataOffset name_string
	mov	cx,5
open_file_loop:			; open the console four times
	mov	ax,3D00H
	int	21h
	mov	[si],ax		; save the handle
	add	si,2
	loop	open_file_loop

	xor	di,di		; start searching from 0:0


; get a selector for searching from 0:0

	mov	ax,0			;get a free slector
	mov	cx,1			;only 1 selector to allocate
	int	31h			;ax has selector
	xor	cx,cx			;hiword of initial base
	push	dx
	xor	dx,dx			;loword of initial base
	mov	bx,ax			;get the selector
	call	SetSelectorBaseLim64k	;base is at 0:0
	pop	dx
	mov	es,bx

get_first:
	call	find_con	; find first 'CON\0'
	cmp	ax,-1
	jz	no_table

	cmp	ax,-2
	jnz	get_second
search_again:

	push	bx
	mov	bx,es		;get the slector

; add FFD paragraphs to the base to get to next segment

	mov	ax,0FFDh	;paragraphs to offset base by
	push	dx
	call	AddParaToBase	;update base
	pop	dx
	mov	es,bx		;have the updated selector
	pop	bx
	xor	di,di
	jmp	get_first

get_second:

	mov	bx,ax		; bx is location of first 'CON\0'
	and	bx,000Fh
	shr	ax,1
	shr	ax,1
	shr	ax,1
	shr	ax,1
	push	bx		;save
	mov	bx,es		;get the base
	push	dx
	call	AddParaToBase	;add AX paras to base
	pop	dx
	mov	es,bx		;have the updated base
	pop	bx		;restore
	mov	di,bx
	add	di, 3		; kludge for the size of desired string
	call	find_con	; find second 'CON\0'
	cmp	ax,-1
	jz	no_table
	cmp	ax,-2
	jz	search_again

	mov	dx,ax		; dx is location of second 'CON\0'
	sub	dx,bx
	cmp	dx,100h		; file entries are within 100h bytes of another
	ja	get_second
	mov	bx,dx		; bx is distance between the first two
	mov	dx,ax		; dx is location of second 'CON\0'
get_third:
	call	find_con
	cmp	ax,-1
	jz	no_table
	cmp	ax,-2
	jz	search_again
	mov	cx,ax		; ax & cx = location of third 'CON\0'
	sub	cx,dx		; cx is distance between the 2nd & 3rd
	sub	bx,cx		; bx = the difference in distances
	jz	found
	cmp	cx,100h		; file entries are within 100h bytes of another
	ja	get_second
	mov	bx,cx		; bx is distance between the two
	mov	dx,ax		; dx is location of the last 'CON\0'
	jmp	get_third

found:
	mov	ax,cx		; store file table entry size in ax

no_table:

; if the temp selector had been allocated free it.

	push	bx
	push	ax
	mov	bx,es
	xor	ax,ax
	mov	es,ax
	or	bx,bx		;allocated ?
	jz	@f		;no.
	mov	ax,1		;free selector
	int	31h		;free it
@@:
	pop	ax
	pop	bx		;restore
	ret

find_con:
	mov	ax,es
	push	dx			;save
	push	bx
	mov	bx,ax			;get the slector
	call	GetSelectorSegment	;DX returns segment value
	mov	ax,dx			;get the segment value
	pop	bx
	pop	dx			;restore
	cmp	ax,8000h
	ja	not_found
	xor	ax,ax
	mov	al, byte ptr [find_string]
try_again:
	mov	cx,0FFF0h
	sub	cx,di
	repnz	scasb 		; search for the first letter ('C')
	jz	continue
	mov	ax,-2
	jmps	temp_ret
;	ret
continue:
	mov	cx,3
	mov	si, dataOffset find_string+1
	repz	cmpsb		; search for the next three letters
	jnz	find_con
	lea	ax,[di-4]	; return the string's location in ax
temp_ret:
	ret

not_found:

	mov	ax,-1
	ret

cEnd nogen
```
## Description

- **Inferred:** 154 lines of masm-win assembly. The body contains 4 call/jump instructions and references 8 registers.
- Calls: SetSelectorBaseLim64k, AddParaToBase, GetSelectorSegment.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 16 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 16 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, AX, BX, CX, DI, DX, ES, SI |
| Push / pop | 9 / 9 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [GetFileSize](/functions/win31-core-kernel/getfilesize-8016d069) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 901 | call | confirmed |
| [GetFileSize](/functions/win31-core-kernel/getfilesize-8016d069) | [WIN31/CORE/KERNEL/DOSINIT.ASM](/files/win31-core-kernel/dosinit-asm-a5f87ac1) | 905 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 901

	mov	si,dataOffset handles
	cCall	GetFileSize1
	cmp	ax,-1			;did it succeed ?
	jnz	@f			;yes.
```

```nasm
; File: WIN31/CORE/KERNEL/DOSINIT.ASM, line 905
	jnz	@f			;yes.
	mov	si,dataOffset handles+10;place for another five
	cCall	GetFileSize1		;try to get it
@@:
	push	ax			;save return value
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [SetSelectorBaseLim64k](/functions/win31-core-kernel/setselectorbaselim64k-cf0af137) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 958 | call | confirmed |
| [AddParaToBase](/functions/win31-core-kernel/addparatobase-c8f92cd9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 978 | call | confirmed |
| [AddParaToBase](/functions/win31-core-kernel/addparatobase-c8f92cd9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 996 | call | confirmed |
| [GetSelectorSegment](/functions/win31-core-kernel/getselectorsegment-fd24290a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1056 | call | confirmed |

## Related functions

- [InitFwdRef](/functions/win31-core-kernel/initfwdref-4dd6029d) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [InitDosVarP](/functions/win31-core-kernel/initdosvarp-da4bfd6e) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [SetDBCSVector](/functions/win31-core-kernel/setdbcsvector-a1806fa3) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GetFileSize](/functions/win31-core-kernel/getfilesize-8016d069) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [AddParaToBase](/functions/win31-core-kernel/addparatobase-c8f92cd9) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GrowSFTToMax](/functions/win31-core-kernel/growsfttomax-cefc2c99) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [SetSelectorBaseLim64k](/functions/win31-core-kernel/setselectorbaselim64k-cf0af137) — WIN31/CORE/KERNEL/DOSINIT.ASM
- [GetSelectorSegment](/functions/win31-core-kernel/getselectorsegment-fd24290a) — WIN31/CORE/KERNEL/DOSINIT.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
