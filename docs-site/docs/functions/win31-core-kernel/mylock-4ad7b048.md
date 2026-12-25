---
title: "MyLock (KERNEL)"
description: "MyLock is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 647) that performs a specific step of the subsystem it belongs to."
keywords:
  - "MyLock"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/mylock-4ad7b048"
sidebar_label: "MyLock"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"MyLock is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 647) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"MyLock (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"MyLock, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/mylock-4ad7b048\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/mylock-4ad7b048\",\"name\":\"MyLock\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"MyLock\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# MyLock

MyLock is an assembly entry point in WIN31/CORE/KERNEL/2GINTERF.ASM (line 647) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/2GINTERF.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/2GINTERF.ASM#L647) |
| Lines | 647-696 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	MyLock,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	MyLock,<PUBLIC,NEAR>
;	parmW	selector
cBegin nogen
	mov	bx, sp
	xor	ax, ax			; In case LAR fails
	xor	dx, dx
	lar	ax, ss:[bx+2]
        jnz     ML_End                  ; LAR failed, get out
	test	ah, DSC_PRESENT
	jz	@F

	push	ds			; Do quick conversion for present
	SetKernelDS			; selector
	mov	ds, pGlobalHeap
	UnSetKernelDS
	cCall	get_arena_pointer,<ss:[bx+2]>

        ;** Fix for bugs #9106 and (I think) #9102
        or      ax,ax                   ;Did get_arena_pointer fail?
        jnz     ml_got_arena            ;No, skip this
ife ROM
        ;** If we get here, it's only because get_arena_pointer failed.
        ;**     This happens with any non-heap selector.
        pop     ds
	jmps	ML_End			;Return NULL instead of GP faulting
else
        ;** get_arena_pointer fails when called with a ROM segment selector
        ;**     so just assume that's what happened and return the selector
	mov	ax,ss:[bx+2]		;   Assume that's what happened and
	jmps	ml_ret			;   just return the selector
endif
ml_got_arena:
	mov	ds, ax
	mov	ax, ds:[ga_handle]
ml_ret:
	pop	ds
	mov	dx, ax
	Handle_To_Sel	al
ML_End:
	ret	2

@@:
	pop	ax			; Convert to far call for xhandle
	push	cs
	push	ax
	call	xhandle			; Go around the houses
	PROFILE	GlobalHandle
	xchg	ax, dx
	jmp	xhandlex
cEnd nogen
```
## Description

- **Inferred:** 50 lines of masm-win assembly. The body contains 2 call/jump instructions and references 9 registers.
- Calls: get_arena_pointer, xhandle.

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
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BX, CS, DS, DX, SP, SS |
| Push / pop | 3 / 3 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) | [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0) | 642 | call | confirmed |
| [check_gdi_user_heap_space](/functions/win31-core-kernel/check-gdi-user-heap-space-0a63b3f7) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2737 | call | confirmed (ambiguous name) |
| [GetHeapSpaces](/functions/win31-core-kernel/getheapspaces-89d1fd62) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2781 | call | confirmed (ambiguous name) |
| [GetHeapSpaces](/functions/win31-core-kernel/getheapspaces-89d1fd62) | [WIN31/CORE/KERNEL/LD.ASM](/files/win31-core-kernel/ld-asm-5b5cd3a8) | 2788 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 42 | import | confirmed (ambiguous name) |
| [GetCodeHandle](/functions/win31-core-kernel/getcodehandle-fbddd3e5) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 214 | call | confirmed (ambiguous name) |
| [DefineHandleTable](/functions/win31-core-kernel/definehandletable-b25760e3) | [WIN31/CORE/KERNEL/LDAUX.ASM](/files/win31-core-kernel/ldaux-asm-a1661020) | 817 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 309 | import | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1150 | call | confirmed (ambiguous name) |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1172 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 47 | import | confirmed (ambiguous name) |
| [Shrink](/functions/win31-core-kernel/shrink-ddd60417) | [WIN31/CORE/KERNEL/LDFASTB.ASM](/files/win31-core-kernel/ldfastb-asm-52ea9d44) | 171 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDFILE.ASM](/files/win31-core-kernel/ldfile-asm-8d14afe1) | 16 | import | confirmed (ambiguous name) |
| [LoadNRTable](/functions/win31-core-kernel/loadnrtable-4b1fe33b) | [WIN31/CORE/KERNEL/LDFILE.ASM](/files/win31-core-kernel/ldfile-asm-8d14afe1) | 183 | call | confirmed (ambiguous name) |
| [LoadNRTable](/functions/win31-core-kernel/loadnrtable-4b1fe33b) | [WIN31/CORE/KERNEL/LDFILE.ASM](/files/win31-core-kernel/ldfile-asm-8d14afe1) | 247 | call | confirmed (ambiguous name) |
| [FreeNRTable](/functions/win31-core-kernel/freenrtable-4337e0d8) | [WIN31/CORE/KERNEL/LDFILE.ASM](/files/win31-core-kernel/ldfile-asm-8d14afe1) | 313 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 75 | import | confirmed (ambiguous name) |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 528 | call | confirmed (ambiguous name) |
| [LoadSegment](/functions/win31-core-kernel/loadsegment-bd06b7ab) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 590 | call | confirmed (ambiguous name) |
| [SegLoad](/functions/win31-core-kernel/segload-918fd39e) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 717 | call | confirmed (ambiguous name) |
| [SegLoad](/functions/win31-core-kernel/segload-918fd39e) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 768 | call | confirmed (ambiguous name) |
| [PatchCodeHandle](/functions/win31-core-kernel/patchcodehandle-9b493458) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1214 | call | confirmed (ambiguous name) |
| [PatchCodeHandle](/functions/win31-core-kernel/patchcodehandle-9b493458) | [WIN31/CORE/KERNEL/LDSEG.ASM](/files/win31-core-kernel/ldseg-asm-2629933a) | 1263 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 145 | import | confirmed (ambiguous name) |
| [FarMyLock](/functions/win31-core-kernel/farmylock-dace122d) | [WIN31/CORE/KERNEL/LDSELF.ASM](/files/win31-core-kernel/ldself-asm-00c31fe0) | 149 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 40 | import | confirmed (ambiguous name) |
| [GetExePtr](/functions/win31-core-kernel/getexeptr-df56a2cf) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 130 | call | confirmed (ambiguous name) |
| [MyAlloc](/functions/win31-core-kernel/myalloc-d1894915) | [WIN31/CORE/KERNEL/LDUTIL.ASM](/files/win31-core-kernel/ldutil-asm-5b8c7fe7) | 318 | call | confirmed (ambiguous name) |
| import (assembly) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 57 | import | confirmed (ambiguous name) |
| [IFreeResource](/functions/win31-core-kernel/ifreeresource-e1d30ba3) | [WIN31/CORE/KERNEL/RESAUX.ASM](/files/win31-core-kernel/resaux-asm-aea42837) | 612 | call | confirmed (ambiguous name) |
| [FindSegSyms](/functions/win31-core-kernel/findsegsyms-78aa8d43) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 270 | call | confirmed (ambiguous name) |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GINTERF.ASM, line 642
	parmW   selector
cBegin
	cCall	MyLock,<selector>
	xchg	ax, dx
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2737
checkit_bvakasha:
	mov	bx,ds:[ne_pautodata]
	cCall	FarMyLock,<ds:[bx].ns_handle>
	mov	ds,ax
	call	LocalCountFree
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2781
	call	MapDStoDATA
	ReSetKernelDS
	cCall	FarMyLock,<hInstance>
	or	ax,ax
	jz	ghs_exit
```

```nasm
; File: WIN31/CORE/KERNEL/LD.ASM, line 2788
	jnz	ghs_must_be_data
	mov	bx,ds:[ne_pautodata]
	cCall	FarMyLock,<ds:[bx].ns_handle>
	mov	ds,ax
ghs_must_be_data:
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 42

externNP LoadSegment
externNP MyLock

externNP GetOwner
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 214
	mov	dx,-1
	cCall	LoadSegment,<ds,cx,dx,dx>
	cCall	MyLock,<ax>
	xchg	ax,dx
	cmp	ax,dx
```

```nasm
; File: WIN31/CORE/KERNEL/LDAUX.ASM, line 817
	parmW	tblOffset
cBegin
	cCall	FarMyLock,<ds>
	or	ax,ax
	jz	dhtx
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 309
externNP GrowSFTToMax
externNP SetUserPro
externNP MyLock
externNP Shrink
externNP DebugDebug
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1150
	sub	ax,cpShrunk
	mov	cpShrink,ax		; Amount to shrink by
	cCall	MyLock,<hLoadBlock>
	mov	bx,ax
	xchg	segLoadBlock,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1172
; Load kernel code segment 2 (non-resident code)

	cCall	MyLock,<hLoadBlock>
	mov	bx,-1			; Indicate loading from memory
	cCall	LoadSegment,<hExeHead,si,ax,bx>
```

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 47
assumes ES,NOTHING

externNP MyLock

if PMODE32
```

```nasm
; File: WIN31/CORE/KERNEL/LDFASTB.ASM, line 171
	loop	il3e
	cCall	GlobalReAlloc,<hLoadBlock,dxax,cx>
	cCall	MyLock,<hLoadBlock>
	mov	[segLoadBlock],ax
	pop	di
```

```nasm
; File: WIN31/CORE/KERNEL/LDFILE.ASM, line 16
assumes CS,CODE

externNP MyLock

;-----------------------------------------------------------------------;
```

```nasm
; File: WIN31/CORE/KERNEL/LDFILE.ASM, line 183

lt_got_space:
	cCall	MyLock,<ax>
	xor	di,di
lt_share_your_space:
```

```nasm
; File: WIN31/CORE/KERNEL/LDFILE.ASM, line 247
ltdone:
	push	bx
	cCall	MyLock,<dx>
	pop	bx
	mov	dx,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDFILE.ASM, line 313
	jcxz	lfexit
	push	cx
	cCall	MyLock,<cx>
	pop	cx
	mov	es,hexe
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 75
externNP MyAlloc
externNP MyAllocLinear			; MyAlloc with useful parameters
externNP MyLock
externNP GetCachedFileHandle
externNP CloseCachedFileHandle
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 528
	cmp	pleaseNoLock, 0
	jnz	lschksum1
	cCall   MyLock,<hseg>
lschksum1:
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 590
	cmp	pleaseNoLock, 0
	jnz	lsdone
	cCall	MyLock,<cx>
lsdone:
if ROM
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 717
	mov	pleaseNoLock, 0
	push    es
	cCall	MyLock,<ax>
	pop	es
	or	ax,ax
```

<details>
<summary>11 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 768
	jnz	saalloced
	push	es
	cCall	MyLock,<hseg>
	pop	es
	or	ax,ax
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1214
cBegin
	SetKernelDS
	cCall	MyLock,<hseg>
	mov	pseg,ax			; Save physical addresss
	or	ax,ax			; All done if discarded
```

```nasm
; File: WIN31/CORE/KERNEL/LDSEG.ASM, line 1263
	or	di,di
	jz	sa6a
	cCall	MyLock,<es:[di].ns_handle>
	mov	di,ax
sa6a:					; DI:0 points to data segment (or 0)
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 145


externNP MyLock
cProc	FarMyLock,<PUBLIC,FAR,NODATA>
    parmW   h1
```

```nasm
; File: WIN31/CORE/KERNEL/LDSELF.ASM, line 149
    parmW   h1
cBegin
	cCall	MyLock,<h1>
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 40

externNP MyUpper
externNP MyLock
externNP LoadNRTable
externNP LoadSegment
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 130

last_chance:				; The problem here is that USER
	cCall	MyLock,<ax>		;  KNOWS that hinstance is but
	or	ax,ax			;  the handle to his data segment.
	jz	gxdone
```

```nasm
; File: WIN31/CORE/KERNEL/LDUTIL.ASM, line 318
	test	al,GA_FIXED
	jnz	@F
	cCall	MyLock,<ax>
@@:
	pop	dx
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 57

externNP MyAlloc
externNP MyLock
externNP GetOwner
externNP SetOwner
```

```nasm
; File: WIN31/CORE/KERNEL/RESAUX.ASM, line 612
	or	ax,ax
	jz	frxj
	cCall	MyLock,<ax>
	or	ax,ax			; Discarded or invalid handle?
	jnz	fr0a			; No, continue
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 270
			if (HIWORD(GlobalHandleNoRIP((HANDLE)pSeg->ns_handle)) == CSvalue)
#else
				if (MyLock((HANDLE)pSeg->ns_handle) == CSvalue)
#endif
				{
```

</details>

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [get_arena_pointer](/functions/win31-core-kernel/get-arena-pointer-89736660) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 662 | call | confirmed |
| [xhandle](/functions/win31-core-kernel/xhandle-fdfc08d0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 692 | call | confirmed |

## Related functions

- [gbtop](/functions/win31-core-kernel/gbtop-1e30f228) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GetDefOwner](/functions/win31-core-kernel/getdefowner-3184899b) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalAlloc](/functions/win31-core-kernel/iglobalalloc-880ffab6) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalReAlloc](/functions/win31-core-kernel/iglobalrealloc-50b48122) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [DiscardTheWorld](/functions/win31-core-kernel/discardtheworld-052d16f2) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IsKernelCalling](/functions/win31-core-kernel/iskernelcalling-ea1c12cb) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFree](/functions/win31-core-kernel/iglobalfree-e160411c) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [xhandle](/functions/win31-core-kernel/xhandle-fdfc08d0) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [GlobalHandleNorip](/functions/win31-core-kernel/globalhandlenorip-49d20a37) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalHandle](/functions/win31-core-kernel/iglobalhandle-b64f57aa) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [ILockSegment](/functions/win31-core-kernel/ilocksegment-a0030dad) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalFix](/functions/win31-core-kernel/iglobalfix-10d8508d) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IUnlockSegment](/functions/win31-core-kernel/iunlocksegment-9ff1d17e) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalUnfix](/functions/win31-core-kernel/iglobalunfix-68372b0e) — WIN31/CORE/KERNEL/2GINTERF.ASM
- [IGlobalSize](/functions/win31-core-kernel/iglobalsize-3e799e71) — WIN31/CORE/KERNEL/2GINTERF.ASM

There are 20 more functions in [WIN31/CORE/KERNEL/2GINTERF.ASM](/files/win31-core-kernel/2ginterf-asm-d4458ee0).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
