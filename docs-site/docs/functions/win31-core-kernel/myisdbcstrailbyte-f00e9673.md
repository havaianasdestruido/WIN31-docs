---
title: "MyIsDBCSTrailByte (KERNEL)"
description: "MyIsDBCSTrailByte is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 562) that performs a specific step of the subsystem it belongs to."
keywords:
  - "MyIsDBCSTrailByte"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673"
sidebar_label: "MyIsDBCSTrailByte"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"MyIsDBCSTrailByte is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 562) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"MyIsDBCSTrailByte (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MyIsDBCSTrailByte, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673\",\"name\":\"MyIsDBCSTrailByte\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MyIsDBCSTrailByte\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MyIsDBCSTrailByte

MyIsDBCSTrailByte is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 562) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LSTRING.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LSTRING.ASM#L562) |
| Lines | 562-597 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | ifdef DBCS |
| Parser | asm |

## Signature

```nasm
MyIsDBCSTrailByte   proc    near
```
## Full definition

```nasm
MyIsDBCSTrailByte   proc    near
;----------------------------------------------------------
; IsDBCSTrailByte
; Check if the indexed byte is a DBCS char trailing byte.
;
; Input:
; ES:SI = char	*ach[]
; ES:DI -> position of character of interested.
;
; Output:
; Carry flag clear if it is a DBCS trailing byte
; Carry flag set if it is a SBCS or DBCS leading byte
;
; Use:
; flags
;
;----------------------------------------------------------
	cmp	si,di			    ;if beginning >= index?
	jae	IDTB_Exit		    ;yes, SBCS or DBCS 1st (CF=1)

	push	si
	push	ax
	cld				    ;no chance
@@:
	lods	byte ptr es:[si]	    ;
	call	MyIsDBCSLeadByte
	cmc
	adc	si,0			    ;si++ if DBCS
	cmp	di,si			    ;hit the target yet?
	ja	@B			    ;go to loop if not yet
	pop	ax			    ;di=si, we have a SBCS or DBCS 1st
	pop	si			    ;di < si, we have a DBCS 2nd
IDTB_Exit:
	cmc
	ret
MyIsDBCSTrailByte   endp
```
## Description

- **Inferred:** 36 lines of masm-win assembly. The body contains 1 call/jump instructions and references 4 registers.
- Calls: MyIsDBCSLeadByte.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the PROC convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 2 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 2 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | MASM PROC: near, PUBLIC |
| Attributes | near, PUBLIC |
| Registers referenced | AX, DI, ES, SI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [check_TEMP](/functions/win31-core-kernel/check-temp-a99dc104) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2499 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 103 | import | confirmed |
| [GetPath](/functions/win31-core-kernel/getpath-5dca52a9) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 630 | call | confirmed |
| [SearchPath](/functions/win31-core-kernel/searchpath-661429b4) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1075 | call | confirmed |
| [ParseFile](/functions/win31-core-kernel/parsefile-8f50de5c) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1495 | call | confirmed |
| [FarMyIsDBCSTrailByte](/functions/win31-core-kernel/farmyisdbcstrailbyte-227375f8) | [WIN31/CORE/KERNEL/LSTRING.ASM](/files/win31-core-kernel/lstring-asm-1cb5695f) | 602 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2499
	push	si
	mov	si,pMyBuf
	call	FarMyIsDBCSTrailByte	;is that '\' a DBCS trailing byte?
	cmc
	adc	di,0			;skip it if yes.
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 103
ifdef DBCS
externNP MyIsDBCSLeadByte
externNP MyIsDBCSTrailByte
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 630
	mov	si,word ptr lpDest[0]	    ;es:si -> string address
	dec	di			    ;di points to the last valid byte
	call	MyIsDBCSTrailByte	    ;the last byts a DBCS trailing byte?
	pop	di
	pop	si
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1075
	mov	si,word ptr pBuffer	; buffer address
	dec	di			; point di to the byte before ';'
	call	MyIsDBCSTrailByte	; is it a DBCS trailing byte?
	pop	di
	pop	si
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1495
	sub	si,cx			;es:si->string address
	dec	di			;es:di->last byte
	call	MyIsDBCSTrailByte	;is the last byte a DBCS trailing byte?
	pop	di
	pop	si
```

```nasm
; File: WIN31/CORE/KERNEL/LSTRING.ASM, line 602
	public	FarMyIsDBCSTrailByte
FarMyIsDBCSTrailByte proc far
	call	MyIsDBCSTrailByte
	ret
FarMyIsDBCSTrailByte endp
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 587 | call | confirmed |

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
- [GetDBCSEnv](/functions/win31-core-kernel/getdbcsenv-200acbac) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSLeadByte](/functions/win31-core-kernel/farmyisdbcsleadbyte-f303f0a2) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSTrailByte](/functions/win31-core-kernel/farmyisdbcstrailbyte-227375f8) — WIN31/CORE/KERNEL/LSTRING.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
