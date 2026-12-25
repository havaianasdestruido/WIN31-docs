---
title: "real_dos (KERNEL)"
description: "real_dos is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 619) that performs a specific step of the subsystem it belongs to."
keywords:
  - "real_dos"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/real-dos-533e4c5a"
sidebar_label: "real_dos"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"real_dos is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 619) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"real_dos (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"real_dos, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/real-dos-533e4c5a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/real-dos-533e4c5a\",\"name\":\"real_dos\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"real_dos\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# real_dos

real_dos is an assembly entry point in WIN31/CORE/KERNEL/I21ENTRY.ASM (line 619) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21ENTRY.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21ENTRY.ASM#L619) |
| Lines | 619-786 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	real_dos,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc	real_dos,<PUBLIC,NEAR>
cBegin nogen
	pushf
	push	ds
	SetKernelDS
	mov	Kernel_InDOS,1

	push	bx
if KDEBUG
	cmp	ah, 50h			; SET PSP
	jne	OK_PDB			; No, all's fine
	cmp	bx, Win_PDB		; It is Win_PDB, isn't it?
	je	OK_PDB
	int 3
	int 3
OK_PDB:
endif
	mov	bx, Win_PDB
	cmp	bx, cur_dos_PDB
	je	PDB_ok

	push	ax
	mov	cur_dos_PDB,bx
	mov	ah,50h
	pushf
ife PMODE32
	cli
endif
if ROM
	call	prevInt21Proc
else
	call	cs:prevInt21Proc	; JUMP THROUGH CS VARIABLE
endif
	pop	ax

PDB_OK:
	pop	bx

;
; Intercept Select Disk and Get Current Disk
;
	cmp	ah, 0Eh
	je	rd_Select
	cmp	ah, 19h
	je	rd_Get
rd_no_intercept:

;;;	test	Kernel_flags,kf_restore_CtrlC
;;;	jz	no_need_to_set_CtrlC
;;;	and	Kernel_flags,not kf_restore_CtrlC
;;;
;;;	push	ax
;;;	push	bx
;;;	push	es
;;;	mov	es,curTDB
;;;	cmp	es:[TDB_sig],TDB_SIGNATURE
;;;	jne	PDB_okay
;;;
; restore PDB
;;;
;;;	mov	bx,Win_PDB
;;;	cmp	bx,cur_dos_PDB
;;;	jz	PDB_okay
;;;if KDEBUG
;;;	cmp	bx,es:[TDB_PDB]
;;;	jz	@F
;;;	int	1
;;;@@:
;;;endif
;;;	mov	cur_dos_PDB,bx
;;;	mov	ah,50h
;;;	pushf
;;;ife PMODE32
;;;	cli
;;;endif
;;;	call	cs:prevInt21Proc	; JUMP THROUGH CS VARIABLE
;;;PDB_okay:
;;;
;;;	pop	es
;;;	pop	bx
;;;	pop	ax
;;;no_need_to_set_CtrlC:

	pop	ds
	UnSetKernelDS
ife PMODE32
	cli
endif
if ROM
	cCall	 <far ptr PrevROMInt21Proc>
else
	call	cs:prevInt21Proc	; JUMP THROUGH CS VARIABLE
endif
rd_after_DOS:
	push	ds
	SetKernelDS
rd_after_DOS1:
	push	ax
	mov	al,kernel_inINT24
	mov	Kernel_InDOS,al		; dont change flags!
	pushf
	or	al, al			; If in int 24h, don't
	jnz	@F			; reset extended error yet
	cmp	LastExtendedError[2],-1	; Flag to indicate saved status
	je	@F

	push	dx
	lea	dx, LastExtendedError
	mov	ax, 5D0Ah
	pushf
if ROM
	call	prevInt21Proc
else
	call	cs:prevInt21Proc
endif
	mov	LastExtendedError[2], -1	; Forget the status
	pop	dx
@@:
	popf
	pop	ax
	pop	ds
	UnSetKernelDS
	ret

rd_Select:
	ReSetKernelDS
	cmp	dl, CurDOSDrive		; Setting to current drive?
	jne	rd_invalidate		;  no, invalidate saved value

	mov	al, DOSDrives		;  yes, emulate call

rd_intercepted:
	pop	ds			; Return from the DOS call
	UnSetKernelDS
	popf
	jmps	rd_after_DOS

rd_invalidate:
	ReSetKernelDS
	mov	CurDOSDrive, 0FFh	; Invalidate saved drive
	jmps	rd_no_intercept

rd_Get:
	ReSetKernelDS
	cmp	CurDOSDrive, 0FFh	; Saved drive invalid?
	jne	rd_have_drive		;  no, return it

	pop	ds			;  yes, call DOS to get it
	UnSetKernelDS
ife PMODE32
	cli
endif
if ROM
	cCall	 <far ptr PrevROMInt21Proc>
else
	call	cs:prevInt21Proc
endif
	push	ds
	SetKernelDS
	mov	CurDOSDrive, al		; And save it
	jmps	rd_after_DOS1

rd_have_drive:
   	ReSetKernelDS
	mov	al, CurDOSDrive		; We have the drive, emulate call
	jmps	rd_intercepted		; and return

cEnd nogen
```
## Description

- **Inferred:** 168 lines of masm-win assembly. The body contains 0 call/jump instructions and references 9 registers.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 13 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (3 `cli` instructions found).

### Complexity

**Inferred:** 13 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BX, CS, DL, DS, DX, ES |
| Push / pop | 11 / 10 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/2GMOREME.ASM](/files/win31-core-kernel/2gmoreme-asm-b0625d3e) | 42 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 86 | import | confirmed |
| [InternalEnableDOS](/functions/win31-core-kernel/internalenabledos-9a0086fb) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 157 | call | confirmed |
| [InternalEnableDOS](/functions/win31-core-kernel/internalenabledos-9a0086fb) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 161 | call | confirmed |
| [InternalEnableDOS](/functions/win31-core-kernel/internalenabledos-9a0086fb) | [WIN31/CORE/KERNEL/ENABLE.ASM](/files/win31-core-kernel/enable-asm-0ff95e80) | 165 | call | confirmed |
| [Int21Entry](/functions/win31-core-kernel/int21entry-b6eaa509) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 326 | call | confirmed |
| [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 408 | call | confirmed |
| [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 478 | call | confirmed |
| [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 555 | call | confirmed |
| [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 560 | call | confirmed |
| [far_real_dos](/functions/win31-core-kernel/far-real-dos-92d9176a) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 615 | call | confirmed |
| [NoHookDOSCall](/functions/win31-core-kernel/nohookdoscall-5a75a551) | [WIN31/CORE/KERNEL/I21ENTRY.ASM](/files/win31-core-kernel/i21entry-asm-a1c358b4) | 847 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/I21FILE.ASM](/files/win31-core-kernel/i21file-asm-6380dd56) | 29 | import | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 97 | import | confirmed |
| [Set_Vector](/functions/win31-core-kernel/set-vector-a3b4b0d6) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 318 | call | confirmed |
| [Get_Vector](/functions/win31-core-kernel/get-vector-4decb181) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 352 | call | confirmed |
| [TerminatePDB](/functions/win31-core-kernel/terminatepdb-d8d6340e) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 472 | call | confirmed |
| [set_PDB](/functions/win31-core-kernel/set-pdb-60bf79ac) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 813 | call | confirmed |
| [get_PDB](/functions/win31-core-kernel/get-pdb-6344e2f8) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 848 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDCACHE.ASM](/files/win31-core-kernel/ldcache-asm-499f8747) | 33 | import | confirmed |
| [CloseCachedFiles](/functions/win31-core-kernel/closecachedfiles-4a043da1) | [WIN31/CORE/KERNEL/LDCACHE.ASM](/files/win31-core-kernel/ldcache-asm-499f8747) | 365 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 99 | import | confirmed |
| [ReOpenFile](/functions/win31-core-kernel/reopenfile-5aa4c711) | [WIN31/CORE/KERNEL/LDOPEN.ASM](/files/win31-core-kernel/ldopen-asm-71fa6dc0) | 316 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/2GMOREME.ASM, line 42
;endif

externNP real_dos
externNP gcompact
externNP get_physical_address
```

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 86
endif

externNP real_DOS
externNP Enter_gmove_stack
externNP TerminatePDB
```

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 157
	mov	ax,3301h		; disable ^C checking
	mov	dl,0
	call	real_DOS

	mov	bx,TopPDB
```

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 161
	mov	bx,TopPDB
	mov	ah,50h
	call	real_DOS		; This way, or TDB_PDB gets set wrong

ends1:	mov	ah,6			; clean out any pending keys
```

```nasm
; File: WIN31/CORE/KERNEL/ENABLE.ASM, line 165
ends1:	mov	ah,6			; clean out any pending keys
	mov	dl,0FFh
	call	real_DOS
	jnz	ends1
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 326
	pop	ds
;;;	jmp	prevInt21Proc
	call	real_dos
	retf	2
cEnd nogen
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 408
	pop	bp
	dec	bp
	call	real_DOS
	push	bp			; pass back the correct flags
	mov	bp,sp
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 478
	mov	ds,ax
	mov	ah,1Ah
	call	real_DOS
	pop	ds
dont_restore_DTA:
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 555
restore_dos:
	mov	ah,0Eh
	call	real_DOS		; select the disk

restore_directory:
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 560
	mov	dx,TDB_Directory
	mov	ah,3Bh
	call	real_DOS		; change directory

have_new_owner:
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 615
cProc	far_real_dos,<PUBLIC,FAR>
cBegin nogen
	call	real_dos
	ret
cEnd nogen
```

```nasm
; File: WIN31/CORE/KERNEL/I21ENTRY.ASM, line 847
cProc	NoHookDOSCall,<PUBLIC,FAR>
cBegin
	call	real_DOS
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/I21FILE.ASM, line 29
externNP PassOnThrough
externNP final_call_for_DOS
externNP real_DOS
externNP MyUpper
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 97
endif

externNP Real_DOS
externNP PathDrvDSDX
externNP SetErrorDrvDSDX
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 318
        mov     lpint21.sel,ds
bodacious_cowboys:
        call    real_DOS

sv_done:
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 352
notintercepted1:
        pop     di
        call    real_DOS
gv_done:
        STIRET
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 472
        mov     ax,di                   ; AL = exit code
        mov     ah, 0                   ; Alternative exit for PMODE which returns
        call    real_DOS                ; let DOS clean up
        UnSetKernelDS   es
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 813
        assumes ds,nothing
        mov     ds:[TDB_PDB],bx
        call    real_DOS
        pop     ds
        pop     bp                      ; clean up stack
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 848
cBegin nogen
        SetKernelDS
        call    real_DOS
        mov     bx,cur_dos_PDB
        pop     ds
```

```nasm
; File: WIN31/CORE/KERNEL/LDCACHE.ASM, line 33
assumes ES,NOTHING

externNP real_DOS

;-----------------------------------------------------------------------;
```

<details>
<summary>3 further use sites</summary>

```nasm
; File: WIN31/CORE/KERNEL/LDCACHE.ASM, line 365
	je	ccf_next
	mov	ah, 3Eh			; Close the file
	call	real_DOS

	cmp	dx,topPDB		; If closing cached files on
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 99
externNP MyUpper
externNP PathDrvDSDX
externNP real_DOS

ifdef DBCS
```

```nasm
; File: WIN31/CORE/KERNEL/LDOPEN.ASM, line 316
        mov     ah,3ch                  ;Create file call
@@:	xor	cx,cx			;Default file attributes
	call	real_DOS                ;Skip overhead of Int21Handler
	jnc     ROF_10                  ;Continue on no error
        jmp     SHORT ROF_GetError      ;Get out on error
```

</details>

## Calls

No call to another indexed function was detected in the body.

## Related functions

- [DosTrap1](/functions/win31-core-kernel/dostrap1-6f447f17) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [Int21Entry](/functions/win31-core-kernel/int21entry-b6eaa509) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [not_supported](/functions/win31-core-kernel/not-supported-c4f8fcb1) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [PassOnThrough](/functions/win31-core-kernel/passonthrough-da3006a1) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [final_call_for_DOS](/functions/win31-core-kernel/final-call-for-dos-1f05948e) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [far_real_dos](/functions/win31-core-kernel/far-real-dos-92d9176a) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [PrevROMInt21Proc](/functions/win31-core-kernel/prevromint21proc-7b99ac14) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [NoHookDOSCall](/functions/win31-core-kernel/nohookdoscall-5a75a551) — WIN31/CORE/KERNEL/I21ENTRY.ASM
- [DOS3CALL](/functions/win31-core-kernel/dos3call-0677a674) — WIN31/CORE/KERNEL/I21ENTRY.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
