---
title: "gavail (KERNEL) (3GMOREME.ASM)"
description: "gavail is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 153) that performs a specific step of the subsystem it belongs to."
keywords:
  - "gavail"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/gavail-79947fae"
sidebar_label: "gavail"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"gavail is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 153) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"gavail (KERNEL) (3GMOREME.ASM)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"gavail, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gavail-79947fae\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/gavail-79947fae\",\"name\":\"gavail\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"gavail\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# gavail

gavail is an assembly entry point in WIN31/CORE/KERNEL/3GMOREME.ASM (line 153) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/3GMOREME.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/3GMOREME.ASM#L153) |
| Lines | 153-244 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	gavail,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	gavail,<PUBLIC,NEAR>
cBegin nogen
	push	esi
	push	ecx
	mov	byte ptr [di].gi_cmpflags,0
	call	gcompact

	mov	cx,word ptr [di].gi_disfence_hi	; ECX has address of fence
	shl	ecx, 16
	mov	cx,word ptr [di].gi_disfence_lo
	mov	esi,[di].phi_first
	xor	edx,edx
loop_for_beginning:
	xor	eax,eax
	mov	esi,ds:[esi].pga_next		; Next block
	cmp	ds:[esi].pga_sig,GA_ENDSIG	; End of arena?
	je	all_done
	mov	ebx, ds:[esi].pga_address
	add	ebx, ds:[esi].pga_size		; End of block
	sub	ebx, ecx			; Below fence?
	jbe	short include_it		;  yes, use it
	cmp	ebx, ds:[di].gi_reserve		; Difference > reserve?
	jb	all_done			;  no, can't use it
include_it:
	cmp	ds:[esi].pga_owner,di		; Free?
	jz	short how_big_is_it		;  Yes calculate length
	cmp	ds:[esi].pga_owner,GA_NOT_THERE	; Marker arena?
	jz	short loop_for_beginning       	;  Yes, next block
	mov	bx,ds:[esi].pga_handle
	test	bl, GA_FIXED			; Fixed?
	jnz	short loop_for_beginning	; Yes, next block
	cmp	ds:[esi].pga_count,0		; Locked?
	jne	short loop_for_beginning	; Yes, next block
	lar	ebx, ebx			; See lar docs and protect.inc
	test	ebx, DSC_DISCARDABLE SHL 16	; bit is in third byte of EBX
	jz	short loop_for_beginning	;  Not discardable, next block

how_big_is_it:
	mov	eax,ds:[esi].pga_size		; Use this size
loop_for_bigness:
	mov	esi,ds:[esi].pga_next		; Next block
	cmp	ds:[esi].pga_owner,di		; Free?
	jz	short include_his_size		;  Yes, include size
	cmp	ds:[esi].pga_owner,GA_NOT_THERE	; Marker arena?
	jz	short end_of_bigness       	;  Yes

	cmp	ds:[esi].pga_sig,GA_ENDSIG	; End of arena?
	jz	short end_of_bigness
	mov	bx,ds:[esi].pga_handle
	test	bx,GA_FIXED			; Fixed?
	jnz	short end_of_bigness		; Yes, stop looking
	cmp	ds:[esi].pga_count,0		; Locked?
	jne	short end_of_bigness		; Yes, stop looking
	lar	ebx, ebx			; See lar docs and protect.inc
	test	ebx, DSC_DISCARDABLE SHL 16	; bit is in third byte of EBX
	jz	short loop_for_bigness		; No, dont include in count then
include_his_size:     				; Free or Discardable
	add	eax,ds:[esi].pga_size		; Increase available space
	jmp	loop_for_bigness

end_of_bigness:
	mov	esi, ds:[esi].pga_prev		; Get end of useable block
	mov	ebx, ds:[esi].pga_address
	add	ebx, ds:[esi].pga_size
	mov	esi, ds:[esi].pga_next
	sub	ebx, ecx			; Subtract fence
	jbe	short all_below_fence
	cmp	ebx, ds:[di].gi_reserve
	jae	short all_below_fence

	sub	eax,ebx			; We are above the fence, subtract
					; that above the fence and say goodbye
all_below_fence:
	cmp	eax,edx			; Did we find a bigger block?
	jbe	short blech_o_rama	; No, then look again
	mov	edx,eax			; Yes, remember size
blech_o_rama:
	jmp	loop_for_beginning

all_done:
	mov	eax,edx
	sub	eax, 20h		; Dont be too exact
	or	eax,eax			; See if negative
	jns	short gcfinal
	xor	eax, eax		; Disallow negative returns
gcfinal:
	and	al,NOT 1Fh		; round down to nearest alignment
	xor	dx,dx
	pop	ecx
	pop	esi
	ret
cEnd nogen
```
## Description

- **Inferred:** 92 lines of masm-win assembly. The body contains 1 call/jump instructions and references 12 registers.
- Calls: gcompact.

### Parameters

This definition takes no parameters.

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

**Inferred:** 20 conditional jumps and 2 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AL, BL, BX, CX, DI, DS, DX, EAX, EBX, ECX, EDX, ESI |
| Push / pop | 2 / 2 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 72 | import | confirmed (ambiguous name) |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-cceba647) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 1098 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 67 | import | confirmed (ambiguous name) |
| [GlobalCompact](/functions/win31-core-kernel/globalcompact-95506ad2) | [WIN31/CORE/KERNEL/3GINTERF.ASM](/files/win31-core-kernel/3ginterf-asm-3b988f05) | 1197 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 72
externNP genter
externNP gleave
externNP gavail
externNP glrutop
externNP glrubot
```

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 1098
	clc				; galign should be called with CF = 0
	call	galign
	call	gavail			; Returns paragraphs in DX:AX
	mov	cx,4			; Convert paragraphs to bytes
	push	ax
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 67
externNP genter
externNP gleave
externNP gavail
externNP glrutop
externNP glrubot
```

```nasm
; File: WIN31/CORE/KERNEL/3GINTERF.ASM, line 1197
	clc				; galign should be called with CF = 0
	call	galign
	call	gavail			; Returns paragraphs in DX:AX

	cmp	eax, DPMIbytes		; Return max of gavail or DMPI free
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [gcompact](/functions/win31-core-kernel/gcompact-87c1e79b) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 158 | call | confirmed |

## Related functions

- [genter](/functions/win31-core-kernel/genter-fd4a2bd4) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gleave](/functions/win31-core-kernel/gleave-b0c9eb10) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [greserve](/functions/win31-core-kernel/greserve-56a6fbb2) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [will_gi_reserve_fit](/functions/win31-core-kernel/will-gi-reserve-fit-083c0cf3) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [gnotify](/functions/win31-core-kernel/gnotify-66132465) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [MemoryFreed](/functions/win31-core-kernel/memoryfreed-fd80bf71) — WIN31/CORE/KERNEL/3GMOREME.ASM
- [SetSwapAreaSize](/functions/win31-core-kernel/setswapareasize-19349741) — WIN31/CORE/KERNEL/3GMOREME.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
