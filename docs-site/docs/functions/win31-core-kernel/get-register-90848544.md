---
title: "Get_Register (KERNEL)"
description: "Get_Register is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 485) that retrieves a value. Signature, definition, callers and call sites for…"
keywords:
  - "Get_Register"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/get-register-90848544"
sidebar_label: "Get_Register"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"Get_Register is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 485) that retrieves a value. Signature, definition, callers and call sites for\\u2026\",\"headline\":\"Get_Register (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"Get_Register, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-register-90848544\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/get-register-90848544\",\"name\":\"Get_Register\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"Get_Register\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# Get_Register

Get_Register is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 485) that retrieves a value.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDDEBUG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDDEBUG.ASM#L485) |
| Lines | 485-515 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | internal |
| Assembler dialect | masm |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
Get_Register	proc	near
```
## Full definition

```nasm
Get_Register	proc	near
	lodsw				; get next pair of letters
	mov	bx, ax
	and	bx, 2020h
	mov	[odszero], bx
	and	ax, 0dfdfh		; to upper case
	xchg	ah, al			; normal order (or change table?)
	or	bx, -1			; BH = -1
	cmp	al, 'L' 		; Q: "L" (ie AL, BL, etc)?
	jne short @F			;	 N: word reg
	mov	al, 'X' 		;	 Y: change to X for pos match
	inc	bh			; BH now 0 - will clear AH below
@@:
	xor	di, di			    ; DI = 0
	mov	cx, 12			    ; Size of a pusha + 4 seg regs

OSC1_Special_Loop:
	cmp	ax, Reg_Offset_Table[di]    ; Q: Is this the register?
	je	SHORT OSC1_Out_Reg	    ;	 Y: Output it
	add	di, 2			    ;	 N: Try the next one
	loop	OSC1_Special_Loop	    ;	    until CX = 0
	sub	si, 3			; restore pointer, clear carry
	ret

OSC1_Out_Reg:
	mov	ax, SS:[bp.6][di]	    ; AX = Value to output
	and	ah, bh			; if xL, zero out high byte
	stc
	ret

Get_Register	endp
```
## Description

- **Inferred:** 31 lines of masm assembly. The body contains 0 call/jump instructions and references 11 registers.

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

**Inferred:** 2 conditional jumps and 1 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | MASM PROC: near |
| Attributes | near |
| Registers referenced | AH, AL, AX, BH, BL, BP, BX, CX, DI, SI, SS |
| Push / pop | 0 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [KOutDebugStr](/functions/win31-core-kernel/koutdebugstr-e41b26cc) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 402 | call | confirmed |
| [KOutDebugStr](/functions/win31-core-kernel/koutdebugstr-e41b26cc) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 415 | call | confirmed |
| [KOutDebugStr](/functions/win31-core-kernel/koutdebugstr-e41b26cc) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 426 | call | confirmed |
| [KOutDebugStr](/functions/win31-core-kernel/koutdebugstr-e41b26cc) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 434 | call | confirmed |
| [KOutDebugStr](/functions/win31-core-kernel/koutdebugstr-e41b26cc) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 441 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 402

OSC1_Hex:
	call	Get_Register
	jnc	short OSC1_not_special
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 415

OSC1_Label:
	call	Get_Register
	jc	short show_label
OSC1_not_special:
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 426
	jne	short flat_offset	    ;  N:
	lodsb				    ;  Y: eat the ':'
	call	Get_Register		    ;	and attempt to get the selector
	jc	short sel_offset
flat_offset:
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 434

OSC1_Str:
	call	Get_Register
	jnc	short OSC1_not_special
	mov	cx,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 441
	lodsb
	push	cx
	call	Get_Register
	pop	cx
	xchg	ax,cx
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [DebugInit](/functions/win31-core-kernel/debuginit-213679f5) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugDebug](/functions/win31-core-kernel/debugdebug-421e1bd7) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugSysReq](/functions/win31-core-kernel/debugsysreq-fb18754b) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [KOutDebugStr](/functions/win31-core-kernel/koutdebugstr-e41b26cc) — WIN31/CORE/KERNEL/LDDEBUG.ASM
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
