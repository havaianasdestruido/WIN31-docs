---
title: "KOutDebugStr (KERNEL)"
description: "KOutDebugStr is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 364) that performs a specific step of the subsystem it belongs to."
keywords:
  - "KOutDebugStr"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/koutdebugstr-e41b26cc"
sidebar_label: "KOutDebugStr"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"KOutDebugStr is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 364) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"KOutDebugStr (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"KOutDebugStr, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/koutdebugstr-e41b26cc\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/koutdebugstr-e41b26cc\",\"name\":\"KOutDebugStr\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"KOutDebugStr\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# KOutDebugStr

KOutDebugStr is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 364) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDDEBUG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDDEBUG.ASM#L364) |
| Lines | 364-465 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
KOutDebugStr	proc	far
```
## Full definition

```nasm
KOutDebugStr	proc	far
	push	bp
	mov	bp, sp			    ; Assumes BP+6 = Pusha
	sub	sp, 84			; local 80 char line + count
odslen	equ	word ptr [bp-2]
odsbuf	equ	byte ptr [bp-82]
odszero	equ	word ptr [bp-84]	; flag - true if skip leading zero
odsflag	equ	word ptr [bp-86]	; last local var - from pushf
	mov	odslen, 0
	pushf
	push	es

	push	cs			    ; Address our own data seg
	pop	es
	assumes	ds,NOTHING
	assumes	es,code

	cld
	cli

OSC1_Loop:
	lodsb				    ; Get the next character
	test	al, al			    ; Q: End of string?
	jz	short OSC1_Done 	    ;	 Y: Return
	push	codeoffset OSC1_Loop
	cmp	al, "#" 		    ;	 N: Q: Special register out?
	je	SHORT OSC1_Hex		    ;	       Y: Find out which one
	cmp	al, "?" 		    ;	    Q: special label out?
	je	short OSC1_Label	    ;	       Y: find out which one
	cmp	al, "@" 		    ;	    Q: special string out?
	je	short OSC1_Str
	cmp	al, "%"			; Custom value?
	je	short OSC1_Custom
OSC1_out:
	xor	ah, ah			    ;	       N: Send char to COM
	jmp	Out_Debug_Chr

OSC1_Hex:
	call	Get_Register
	jnc	short OSC1_not_special

	or	bh, bh 			    ; Q: Word output?
	jz	SHORT OSC1_Out_Byte	    ;	 N: display byte
OSC1_Out_Word:
	jmp	Out_Hex_4_test		; Display AX in hex

OSC1_Out_Byte:
	xchg	al, ah			    ; swap bytes to print just
	jmps	Out_Hex_2_test		    ; the low one!

OSC1_Label:
	call	Get_Register
	jc	short show_label
OSC1_not_special:
	lodsb				    ; Get special char again
	jmp	OSC1_out		    ; display it, and continue

show_label:
	mov	cx, ax			    ; save first value
	cmp	byte ptr [si], ':'	    ;Q: selector separator?
	jne	short flat_offset	    ;  N:
	lodsb				    ;  Y: eat the ':'
	call	Get_Register		    ;	and attempt to get the selector
	jc	short sel_offset
flat_offset:
	mov	ax, cs			    ; default selector value
sel_offset:
	jmp	Show_Near_Label

OSC1_Str:
	call	Get_Register
	jnc	short OSC1_not_special
	mov	cx,ax
	cmp	byte ptr [si],':'
	jne	short no_selector
	lodsb
	push	cx
	call	Get_Register
	pop	cx
	xchg	ax,cx
	jc	short got_sel_off
	mov	cx,ax
no_selector:
	mov	ax,ds			    ; default selector for strings
got_sel_off:
	jmp	Show_String

OSC1_Done:				    ; The end
	xor	ax, ax			; flush buffer
	call	Out_Debug_Chr
	pop	es
if pmode32
	test	odsflag, 200h
	jz	short @F
	sti
@@:
endif
	popf
	leave
	ret

KOutDebugStr	endp
```
## Description

- **Inferred:** 102 lines of masm assembly. The body contains 9 call/jump instructions and references 11 registers.
- Calls: Out_Debug_Chr, Get_Register, Show_Near_Label, Show_String.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the PROC convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 20 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (1 `cli` instruction found).

### Complexity

**Inferred:** 20 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | MASM PROC: far, PUBLIC |
| Attributes | far, PUBLIC |
| Registers referenced | AH, AL, AX, BH, BP, CS, CX, DS, ES, SI, SP |
| Push / pop | 6 / 4 |
| Stack adjustment | 84 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 75 | import | confirmed |
| [KOutDSStr](/functions/win31-core-kernel/koutdsstr-d47beb1a) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 176 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 75

externFP FatalExitC
externFP KOutDebugStr
externNP DebugOutput2
externNP LogParamError2
```

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 176

	mov	si,string
	call	KOutDebugStr		; expects pusha right before call
	popa
	add	sp, 8			; don't need to restore seg regs
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [Out_Debug_Chr](/functions/win31-core-kernel/out-debug-chr-e03794f9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 399 | tail-call | confirmed |
| [Get_Register](/functions/win31-core-kernel/get-register-90848544) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 402 | call | confirmed |
| [Get_Register](/functions/win31-core-kernel/get-register-90848544) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 415 | call | confirmed |
| [Get_Register](/functions/win31-core-kernel/get-register-90848544) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 426 | call | confirmed |
| [Show_Near_Label](/functions/win31-core-kernel/show-near-label-8c64d5f2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 431 | tail-call | confirmed |
| [Get_Register](/functions/win31-core-kernel/get-register-90848544) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 434 | call | confirmed |
| [Get_Register](/functions/win31-core-kernel/get-register-90848544) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 441 | call | confirmed |
| [Show_String](/functions/win31-core-kernel/show-string-858f10c9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 449 | tail-call | confirmed |
| [Out_Debug_Chr](/functions/win31-core-kernel/out-debug-chr-e03794f9) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 453 | call | confirmed |

## Related functions

- [DebugInit](/functions/win31-core-kernel/debuginit-213679f5) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugDebug](/functions/win31-core-kernel/debugdebug-421e1bd7) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugSysReq](/functions/win31-core-kernel/debugsysreq-fb18754b) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Get_Register](/functions/win31-core-kernel/get-register-90848544) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Out_Debug_Chr](/functions/win31-core-kernel/out-debug-chr-e03794f9) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Show_Near_Label](/functions/win31-core-kernel/show-near-label-8c64d5f2) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Show_String](/functions/win31-core-kernel/show-string-858f10c9) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [CVWBreak](/functions/win31-core-kernel/cvwbreak-57c827ff) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugDefineSegment](/functions/win31-core-kernel/debugdefinesegment-86d65612) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugMovedSegment](/functions/win31-core-kernel/debugmovedsegment-b1a379e5) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugFreeSegment](/functions/win31-core-kernel/debugfreesegment-e610f3ec) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugWrite](/functions/win31-core-kernel/debugwrite-4a92353a) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugRead](/functions/win31-core-kernel/debugread-f9b4c84e) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugSwitchOut](/functions/win31-core-kernel/debugswitchout-c49c7659) — WIN31/CORE/KERNEL/LDDEBUG.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
