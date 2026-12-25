---
title: "MyUpper (KERNEL)"
description: "MyUpper is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 331) that performs a specific step of the subsystem it belongs to."
keywords:
  - "MyUpper"
  - "asm label"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/myupper-63cdc11c"
sidebar_label: "MyUpper"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"MyUpper is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 331) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"MyUpper (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MyUpper, asm label, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myupper-63cdc11c\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myupper-63cdc11c\",\"name\":\"MyUpper\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MyUpper\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MyUpper

MyUpper is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 331) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LSTRING.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LSTRING.ASM#L331) |
| Lines | 331-331 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm label |
| Linkage | external (global label) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
MyUpper:
```
## Full definition

```nasm
MyUpper:
```
## Description

- **Inferred:** 1 lines of masm-win assembly. The body contains 0 call/jump instructions and references 0 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the label convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 0 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 0 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | Bare exported label; the caller must set up registers itself |
| Attributes | GLOBAL |
| Registers referenced | none recorded |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/ATOM.ASM](/files/win31-core-kernel/atom-asm-c80af0c3) | 31 | import | confirmed |
| [LookupAtom](/functions/win31-core-kernel/lookupatom-144d85ac) | [WIN31/CORE/KERNEL/ATOM.ASM](/files/win31-core-kernel/atom-asm-c80af0c3) | 142 | call | confirmed |
| [LookupAtom](/functions/win31-core-kernel/lookupatom-144d85ac) | [WIN31/CORE/KERNEL/ATOM.ASM](/files/win31-core-kernel/atom-asm-c80af0c3) | 239 | call | confirmed |
| [LookupAtom](/functions/win31-core-kernel/lookupatom-144d85ac) | [WIN31/CORE/KERNEL/ATOM.ASM](/files/win31-core-kernel/atom-asm-c80af0c3) | 242 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/I21FILE.ASM](/files/win31-core-kernel/i21file-asm-6380dd56) | 30 | import | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1050 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1059 | call | confirmed |
| [FindROMExe](/functions/win31-core-kernel/findromexe-732b938d) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2271 | call | confirmed |
| [CopyName](/functions/win31-core-kernel/copyname-5f8738c9) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 283 | call | confirmed |
| [LoadExeHeader](/functions/win31-core-kernel/loadexeheader-78b75471) | [WIN31/CORE/KERNEL/LDHEADER.ASM](/files/win31-core-kernel/ldheader-asm-69048ce9) | 514 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 97 | import | confirmed |
| [ParseFile](/functions/win31-core-kernel/parsefile-8f50de5c) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1681 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 119 | import | confirmed |
| [FarMyUpper](/functions/win31-core-kernel/farmyupper-822f356e) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 122 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 39 | import | confirmed |
| [FindOrdinal](/functions/win31-core-kernel/findordinal-0910faa2) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 636 | call | confirmed |
| [CmpResStr](/functions/win31-core-kernel/cmpresstr-cfd65480) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 1281 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/ATOM.ASM, line 31

externFP <LocalAlloc,LocalFree,GlobalHandle>
externNP <MyUpper>
ifdef DBCS
externNP MyIsDBCSLeadByte
```

```nasm
; File: WIN31/CORE/KERNEL/ATOM.ASM, line 142
	jnc	loop1ax			; Yes.
endif
	call    MyUpper
ifdef DBCS
	jmp	short loop1a		; go normal
```

```nasm
; File: WIN31/CORE/KERNEL/ATOM.ASM, line 239
loop4a:
endif
	call    MyUpper
	mov     ah,al
	mov     al,es:[di]
```

```nasm
; File: WIN31/CORE/KERNEL/ATOM.ASM, line 242
	mov     ah,al
	mov     al,es:[di]
	call    MyUpper
	inc     di      		; c2 = *s2++
	cmp     ah,al
```

```nasm
; File: WIN31/CORE/KERNEL/I21FILE.ASM, line 30
externNP final_call_for_DOS
externNP real_DOS
externNP MyUpper

ifdef DBCS
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1050
	call	FarMyIsDBCSLeadByte
	jnc	@F
	call	FarMyUpper		; capitalize if SBC..
	jmps	is_a_SBC
@@:
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1059
	mov	namebuf[di],al
else
	call	FarMyUpper
	mov	namebuf[di],al
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2271
next_chr:
	mov	al, es:[di]
	call	FarMyUpper			; case insensitive
	cmp	al, ds:[si]
	jne	@f
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 283
@@:
endif
	call	FarMyUpper
cn0a:
	inc	bx
```

```nasm
; File: WIN31/CORE/KERNEL/LDHEADER.ASM, line 514
uppercaseit:
	mov	al, es:[di]
	call	farMyUpper
	stosb
	loop	uppercaseit
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 97
assumes ES,NOTHING

externNP MyUpper
externNP PathDrvDSDX
externNP real_DOS
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1681
gp2a:
endif
	call	MyUpper
gp2a1:
        cmp     cchPath,127		; DOS pathmax is 128, room for null.
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 119


externNP MyUpper
cProc	FarMyUpper,<PUBLIC,FAR,NODATA,ATOMIC>
cBegin
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 122
cProc	FarMyUpper,<PUBLIC,FAR,NODATA,ATOMIC>
cBegin
	cCall	 MyUpper
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 39
assumes ES,NOTHING

externNP MyUpper
externNP MyLock
externNP LoadNRTable
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 636
fo_find:
	mov	al,es:[di]
	call	MyUpper
	mov	bl,ds:[si]
	inc	si
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 1281
	or	al,al
	jz	crsneq
	call	FarMyUpper
	mov	ah,al
	lodsb
```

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
- [MyLower](/functions/win31-core-kernel/mylower-21249520) — WIN31/CORE/KERNEL/LSTRING.ASM
- [IsDBCSLeadByte](/functions/win31-core-kernel/isdbcsleadbyte-1e277b1e) — WIN31/CORE/KERNEL/LSTRING.ASM
- [GetDBCSEnv](/functions/win31-core-kernel/getdbcsenv-200acbac) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyIsDBCSLeadByte](/functions/win31-core-kernel/myisdbcsleadbyte-653af6df) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSLeadByte](/functions/win31-core-kernel/farmyisdbcsleadbyte-f303f0a2) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyIsDBCSTrailByte](/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSTrailByte](/functions/win31-core-kernel/farmyisdbcstrailbyte-227375f8) — WIN31/CORE/KERNEL/LSTRING.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
