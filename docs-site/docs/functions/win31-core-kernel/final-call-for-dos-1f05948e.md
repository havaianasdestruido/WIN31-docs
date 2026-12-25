---
title: "final_call_for_DOS (KERNEL)"
description: "final_call_for_DOS is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 400) that performs a specific step of the subsystem it belongs to."
keywords:
  - "final_call_for_DOS"
  - "asm label"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/final-call-for-dos-1f05948e"
sidebar_label: "final_call_for_DOS"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"final_call_for_DOS is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 400) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"final_call_for_DOS (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"final_call_for_DOS, asm label, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/final-call-for-dos-1f05948e\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/final-call-for-dos-1f05948e\",\"name\":\"final_call_for_DOS\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"final_call_for_DOS\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# final_call_for_DOS

final_call_for_DOS is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 400) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21ENTRY.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21ENTRY.ASM#L400) |
| Lines | 400-400 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm label |
| Linkage | external (global label) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
final_call_for_DOS:
```
## Full definition

```nasm
final_call_for_DOS:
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
| [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 437 | tail-call | confirmed |
| [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 439 | tail-call | confirmed |
| [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 441 | tail-call | confirmed |
| [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 443 | tail-call | confirmed |
| [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 573 | tail-call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/I21FILE.ASM](/files/win31-core-kernel/i21file-asm-6380dd56) | 28 | import | confirmed |
| [FileHandleCall](/functions/win31-core-kernel/filehandlecall-0ba52a31) | [WIN31/CORE/KERNEL/I21FILE.ASM](/files/win31-core-kernel/i21file-asm-6380dd56) | 203 | tail-call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 103 | import | confirmed |
| [Set_DTA](/functions/win31-core-kernel/set-dta-8c12273e) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 155 | tail-call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 437

	cmp	ah,3Fh			; file handle read
	jz	final_call_for_DOS
	cmp	ah,40h			; file handle write
	jz	final_call_for_DOS
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 439
	jz	final_call_for_DOS
	cmp	ah,40h			; file handle write
	jz	final_call_for_DOS
	cmp	ah,50h			; for system calls 50h -> 51h ....
	jz	final_call_for_DOS
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 441
	jz	final_call_for_DOS
	cmp	ah,50h			; for system calls 50h -> 51h ....
	jz	final_call_for_DOS
	cmp	ah,51h			; don't restore directory...
	jz	final_call_for_DOS		; ...they don't hit disk
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 443
	jz	final_call_for_DOS
	cmp	ah,51h			; don't restore directory...
	jz	final_call_for_DOS		; ...they don't hit disk

; restore the DOS environment
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 573
	pop	bx
	pop	ax
	jmp	final_call_for_DOS

cEnd nogen
```

```nasm
; File: WIN31/CORE/KERNEL/I21FILE.ASM, line 28
;externNP GrowSFT
externNP PassOnThrough
externNP final_call_for_DOS
externNP real_DOS
externNP MyUpper
```

```nasm
; File: WIN31/CORE/KERNEL/I21FILE.ASM, line 203
%OUT	FileHandleCall DISABLED
endif
	jmp	final_call_for_DOS
cEnd nogen
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 103
externNP ExitSchedule
externNP UnlinkObject
externNP final_call_for_DOS

externNP cmp_sel_address
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 155
Set_DTA_noTDB:
	pop     es
	jmp     final_call_for_DOS
cEnd nogen
```

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [DosTrap1](/functions/win31-core-kernel/dostrap1-6f447f17) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [Int21Entry](/functions/win31-core-kernel/int21entry-b6eaa509) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [not_supported](/functions/win31-core-kernel/not-supported-c4f8fcb1) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [far_real_dos](/functions/win31-core-kernel/far-real-dos-92d9176a) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [real_dos](/functions/win31-core-kernel/real-dos-533e4c5a) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [PrevROMInt21Proc](/functions/win31-core-kernel/prevromint21proc-7b99ac14) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [NoHookDOSCall](/functions/win31-core-kernel/nohookdoscall-5a75a551) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [DOS3CALL](/functions/win31-core-kernel/dos3call-0677a674) — WIN31/CORE/KERNEL/I21ENTRY.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
