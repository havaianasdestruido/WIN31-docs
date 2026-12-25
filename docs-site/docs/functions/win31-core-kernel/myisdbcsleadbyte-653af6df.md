---
title: "MyIsDBCSLeadByte (KERNEL)"
description: "MyIsDBCSLeadByte is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 516) that performs a specific step of the subsystem it belongs to."
keywords:
  - "MyIsDBCSLeadByte"
  - "asm label"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/myisdbcsleadbyte-653af6df"
sidebar_label: "MyIsDBCSLeadByte"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"MyIsDBCSLeadByte is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 516) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"MyIsDBCSLeadByte (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MyIsDBCSLeadByte, asm label, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myisdbcsleadbyte-653af6df\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/myisdbcsleadbyte-653af6df\",\"name\":\"MyIsDBCSLeadByte\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MyIsDBCSLeadByte\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MyIsDBCSLeadByte

MyIsDBCSLeadByte is an assembly entry point in WIN31/CORE/KERNEL/LSTRING.ASM (line 516) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LSTRING.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LSTRING.ASM#L516) |
| Lines | 516-516 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm label |
| Linkage | external (global label) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
MyIsDBCSLeadByte:
```
## Full definition

```nasm
MyIsDBCSLeadByte:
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
| import (assembly) | [WIN31/CORE/KERNEL/ATOM.ASM](/files/win31-core-kernel/atom-asm-c80af0c3) | 33 | import | confirmed |
| [LookupAtom](/functions/win31-core-kernel/lookupatom-144d85ac) | [WIN31/CORE/KERNEL/ATOM.ASM](/files/win31-core-kernel/atom-asm-c80af0c3) | 139 | call | confirmed |
| [LookupAtom](/functions/win31-core-kernel/lookupatom-144d85ac) | [WIN31/CORE/KERNEL/ATOM.ASM](/files/win31-core-kernel/atom-asm-c80af0c3) | 221 | call | confirmed |
| [FileCDR_notify](/functions/win31-core-kernel/filecdr-notify-9cc0df74) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 759 | call | confirmed |
| [FileCDR_notify](/functions/win31-core-kernel/filecdr-notify-9cc0df74) | [WIN31/CORE/KERNEL/CONTEXT.ASM](/files/win31-core-kernel/context-asm-06a952fc) | 802 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/I21FILE.ASM](/files/win31-core-kernel/i21file-asm-6380dd56) | 33 | import | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 988 | call | confirmed |
| [ILoadModule](/functions/win31-core-kernel/iloadmodule-32597634) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 1048 | call | confirmed |
| [NResGetPureName](/functions/win31-core-kernel/nresgetpurename-ff97ff6b) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2564 | call | confirmed |
| [CopyName](/functions/win31-core-kernel/copyname-5f8738c9) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 273 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 102 | import | confirmed |
| [GetPureName](/functions/win31-core-kernel/getpurename-d520c12f) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1357 | call | confirmed |
| [ParseFile](/functions/win31-core-kernel/parsefile-8f50de5c) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1590 | call | confirmed |
| [ParseFile](/functions/win31-core-kernel/parsefile-8f50de5c) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1672 | call | confirmed |
| [IGetTempFileName](/functions/win31-core-kernel/igettempfilename-b0f5a1de) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 1978 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 60 | import | confirmed |
| [ResidentFindExeFile](/functions/win31-core-kernel/residentfindexefile-0c39b709) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 873 | call | confirmed |
| [FarMyIsDBCSLeadByte](/functions/win31-core-kernel/farmyisdbcsleadbyte-f303f0a2) | [WIN31/CORE/KERNEL/LSTRING.ASM](/files/win31-core-kernel/lstring-asm-1cb5695f) | 556 | call | confirmed |
| [MyIsDBCSTrailByte](/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673) | [WIN31/CORE/KERNEL/LSTRING.ASM](/files/win31-core-kernel/lstring-asm-1cb5695f) | 587 | call | confirmed |
| [KRebootProc](/functions/win31-core-kernel/krebootproc-43523d84) | [WIN31/CORE/KERNEL/REBOOT.ASM](/files/win31-core-kernel/reboot-asm-dda16a05) | 170 | call | confirmed |
| [GetProfileString](/functions/win31-core-kernel/getprofilestring-d6c8bf53) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 418 | call | confirmed |
| [GetKeys](/functions/win31-core-kernel/getkeys-e18f93fb) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 501 | call | confirmed |
| [GetKeys](/functions/win31-core-kernel/getkeys-e18f93fb) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 534 | call | confirmed |
| [strcmpi](/functions/win31-core-kernel/strcmpi-79a493b9) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 992 | call | confirmed |
| [ForcePrivatePro](/functions/win31-core-kernel/forceprivatepro-a3197f4a) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1546 | call | confirmed |
| [ForcePrivatePro](/functions/win31-core-kernel/forceprivatepro-a3197f4a) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1562 | call | confirmed |
| [IGetWindowsDirectory](/functions/win31-core-kernel/igetwindowsdirectory-041e59b2) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1649 | call | confirmed |
| [IGetWindowsDirectory](/functions/win31-core-kernel/igetwindowsdirectory-041e59b2) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1669 | call | confirmed |
| [IGetSystemDirectory](/functions/win31-core-kernel/igetsystemdirectory-49afd0f5) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1712 | call | confirmed |
| [IGetSystemDirectory](/functions/win31-core-kernel/igetsystemdirectory-49afd0f5) | [WIN31/CORE/KERNEL/USERPRO.ASM](/files/win31-core-kernel/userpro-asm-cac75c41) | 1732 | call | confirmed |
| [IWinExec](/functions/win31-core-kernel/iwinexec-358fb1ba) | [WIN31/CORE/KERNEL/WINEXEC.ASM](/files/win31-core-kernel/winexec-asm-1f52a51b) | 81 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/ATOM.ASM, line 33
externNP <MyUpper>
ifdef DBCS
externNP MyIsDBCSLeadByte
endif
```

```nasm
; File: WIN31/CORE/KERNEL/ATOM.ASM, line 139
	jz      fail1   		; if (size > 255) fail
ifdef DBCS
	call	MyIsDBCSLeadByte	; Is first of 2byte DBCS char ?
	jnc	loop1ax			; Yes.
endif
```

```nasm
; File: WIN31/CORE/KERNEL/ATOM.ASM, line 221
	lodsb   			; c1 = *s1++
ifdef DBCS
	call	MyIsDBCSLeadByte	; first byte of 2byte ?
	jc	loop4a			; No, go normal
	mov	ah, al			; save char
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 759
ifdef DBCS
	mov	al, byte ptr ds:[si][0]
	call	FarMyIsDBCSLeadByte
	jnc	nodrive
endif
```

```nasm
; File: WIN31/CORE/KERNEL/CONTEXT.ASM, line 802
	inc	di
	xor	ah,ah
	call	FarMyIsDBCSLeadByte	; DBC?
	jc	bsl_1			; jump if not
	inc	ah			; indicate 'DBC'
```

```nasm
; File: WIN31/CORE/KERNEL/I21FILE.ASM, line 33

ifdef DBCS
externNP MyIsDBCSLeadByte		    ;near call is fine
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 988
	cmp	al,":"
	jz	found_delinator_DBC
	call	FarMyIsDBCSLeadByte	; see if char is DBC...
	jc	delinator_loop_DBC
	inc	si			; skip 2nd byte of DBC
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 1048
; Do not capitalize if a character is DBC.
;
	call	FarMyIsDBCSLeadByte
	jnc	@F
	call	FarMyUpper		; capitalize if SBC..
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2564
	cmp	al,':'
	jz	iup1
	call	FarMyIsDBCSLeadByte	; see if char is DBC
	jc	iup0			; jump if not a DBC
	inc	di			; skip to detemine 2nd byte of DBC
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 273
	jz	cn0a
ifdef DBCS
	call	FarMyIsDBCSLeadByte	; test if a char is lead byte of DBC
	jc	@F			; jump if not a DBC
	inc	bx
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 102

ifdef DBCS
externNP MyIsDBCSLeadByte
externNP MyIsDBCSTrailByte
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1357
	cmp	al,':'
	jz	iup1
	call	MyIsDBCSLeadByte	; see if char is DBC
	jc	iup0			; jump if not a DBC
	inc	di			; skip to detemine 2nd byte of DBC
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1590
	cmp	al, bl
	jz	gp1c
	call	MyIsDBCSLeadByte
	jc	gp1bb
	inc	di
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1672
	inc	cl			; one more char
ifdef DBCS
	call	MyIsDBCSLeadByte	; First byte of 2 byte character?
	jc	gp2a			; No, convert to upper case
	stosb				; Yes, copy 1st byte
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 1978
	mov	al,[si]
	mov	ah,0
	call	FarMyIsDBCSLeadByte
	jnc	stmpnodrive
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 60

ifdef	DBCS			;declare it.
externNP MyIsDBCSLeadByte	;Use near one as we are in the same seg
endif
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 873
delineator_loop:
	lods	byte ptr es:[si]
	call	MyIsDBCSLeadByte
	jc	delineator_notlead	; if not DBCS lead byte
	dec	cx
```

```nasm
; File: WIN31/CORE/KERNEL/LSTRING.ASM, line 556
	public	FarMyIsDBCSLeadByte
FarMyIsDBCSLeadByte proc far
	call	MyIsDBCSLeadByte
	ret
FarMyIsDBCSLeadByte endp
```

```nasm
; File: WIN31/CORE/KERNEL/LSTRING.ASM, line 587
@@:
	lods	byte ptr es:[si]	    ;
	call	MyIsDBCSLeadByte
	cmc
	adc	si,0			    ;si++ if DBCS
```

```nasm
; File: WIN31/CORE/KERNEL/REBOOT.ASM, line 170
        lodsb                           ;Get this char
IFDEF DBCS
        call    FarMyIsDBCSLeadByte
        jc      SHORT RP_NoDBCSChar
        lodsb
```

<details>
<summary>11 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 418
gps_dbcs_l1:
	mov	al,es:[si]
	call	FarMyIsDBCSLeadByte
	cmc
	adc	si,1
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 501
	mov	al,es:[di]
ifdef DBCS				;Apr.26,1990 by AkiraK
	call	FarMyIsDBCSLeadByte
	cmc				;if the char is lead byte of DBCS,
	adc	di,1			; then di += 2 else di += 1
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 534
GK3f:
ifdef DBCS				;Apr.26,1990 by AkiraK
	call	FarMyIsDBCSLeadByte
	jc	GK3_s1
	mov	al,es:[di]
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 992
	jnz	sti_exit

	call	FarMyIsDBCSLeadByte
	jc	sti_l1
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1546
	mov	cx,si
	mov	al,ds:[si]
	call	FarMyIsDBCSLeadByte
	jnc	fpp_s1
	cmp	byte ptr ds:[si].1,':'	; is it qualified with a drive?
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1562
	jz	fpp_qualified
fpp_s2:
	call	FarMyIsDBCSLeadByte
	jc	fpp_l1
	inc	si
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1649
ifdef DBCS				;Apr.26,1990 by AkiraK
	mov	al,ds:[si+0]		;Make sure the 1st byte is not
	call	FarMyIsDBCSLeadByte	; DBCS lead byte.
	jnc	gwd_notroot
endif
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1669
ifdef DBCS				;Apr.26,1990 by AkiraK
	mov	al,ds:[di+0]		;Make sure the 1st byte is not
	call	FarMyIsDBCSLeadByte	; DBCS lead byte.
	jnc	gwd_exit
endif
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1712
ifdef DBCS				;Apr.26,1990 by AkiraK
	mov	al,ds:[si+0]		;Make sure the 1st byte is not
	call	FarMyIsDBCSLeadByte	; DBCS lead byte.
	jnc	gsd_notroot
endif
```

```nasm
; File: WIN31/CORE/KERNEL/USERPRO.ASM, line 1732
ifdef DBCS				;Apr.26,1990 by AkiraK
	mov	al,ds:[di+0]		;Make sure the 1st byte is not
	call	FarMyIsDBCSLeadByte	; DBCS lead byte.
	jnc	gsd_exit
endif
```

```nasm
; File: WIN31/CORE/KERNEL/WINEXEC.ASM, line 81
	stosb
ifdef DBCS				;Apr.26,1990 by AkiraK
	call	FarMyIsDBCSLeadByte
	jc	WELoop1
	movsb
```

</details>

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
- [GetDBCSEnv](/functions/win31-core-kernel/getdbcsenv-200acbac) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSLeadByte](/functions/win31-core-kernel/farmyisdbcsleadbyte-f303f0a2) — WIN31/CORE/KERNEL/LSTRING.ASM
- [MyIsDBCSTrailByte](/functions/win31-core-kernel/myisdbcstrailbyte-f00e9673) — WIN31/CORE/KERNEL/LSTRING.ASM
- [FarMyIsDBCSTrailByte](/functions/win31-core-kernel/farmyisdbcstrailbyte-227375f8) — WIN31/CORE/KERNEL/LSTRING.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
