---
title: "ExitKernel (KERNEL)"
description: "ExitKernel is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 511) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ExitKernel"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/exitkernel-66de7dbe"
sidebar_label: "ExitKernel"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ExitKernel is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 511) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ExitKernel (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ExitKernel, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/exitkernel-66de7dbe\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/exitkernel-66de7dbe\",\"name\":\"ExitKernel\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ExitKernel\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ExitKernel

ExitKernel is an assembly entry point in WIN31/CORE/KERNEL/ENABLE.ASM (line 511) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/ENABLE.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/ENABLE.ASM#L511) |
| Lines | 511-605 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	ExitKernel,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc	ExitKernel,<PUBLIC,FAR>
;	parmW	exitcode
cBegin	nogen
	SetKernelDS
	or	Kernel_flags[2],KF2_WIN_EXIT	; prevent int 24h dialogs
	call	KillLibraries		; Tell DLLs that the system is exiting

	mov	si,sp
	mov	si,ss:[si+4]		; get exit code

; Call driver termination procs, just to make sure that they have removed
; their interrupt vectors.

	push	si
	mov	ax,word ptr [pMouseTermProc]
	or	ax,word ptr [pMouseTermProc+2]
	jz	trm0
	call	[pMouseTermProc]
	CheckKernelDS
trm0:	mov	ax,word ptr [pKeyboardTermProc]
	or	ax,word ptr [pKeyboardTermProc+2]
	jz	trm1
	call	[pKeyboardTermProc]
	CheckKernelDS
trm1:	mov	ax,word ptr [pSystemTermProc]
	or	ax,word ptr [pSystemTermProc+2]
	jz	trm2
	call	[pSystemTermProc]
	CheckKernelDS
trm2:	pop	si

	call	WriteOutProfiles
        mov     fProfileMaybeStale,1             ; Make sure we check the
                                                ;  INI file next time around
;;;	cCall	CloseCachedFiles,<topPDB>

; Close open files and unhook kernel hooks

; get on a stack that's not in EMS land

	call	Enter_gmove_stack

	cCall	DisableKernel
	CheckKernelDS

        cmp     si,EW_REBOOTSYSTEM	; Reboot windows?
        jnz     exitToDos

if PMODE32
	mov     ax,1600h
	int     2Fh
	test    al,7Fh
	jz      NotRunningEnhancedMode
	cmp     al,1
	je      exitToDos 		;RunningWindows3862x
	cmp     al,-1
	je      exitToDos		;RunningWindows3862x
	xor     di,di                   ; Zero return regs
	mov     es,di
	mov     bx,0009h                ; Reboot device ID
	mov     ax,1684h                ; Get device API entry point
	int     2Fh
	mov     ax,es
	or      ax,di
	jz      exitToDos               ; Reboot vxd not loaded. Exit to dos

        ; Call the reboot function
	mov     ax,0100h
        push    es
        push    di
        mov     bx,sp
	call    DWORD PTR ss:[bx]

	jmp     short exitToDos		; Reboot didn't work just exit to dos

NotRunningEnhancedMode:
endif

	mov	ah, 0Dh			; Disk Reset so that Smartdrv etc buffers
	int	21h			; are written to disk

	mov	ax, 0FE03h		; Flush Norton NCache
	mov	si, "CF"
	mov	di, "NU"
	stc                        	; Yes!  Really set carry too!
	int    2Fh

        int     19h			; Reboot via int 19h


exitToDos:
	mov	ax,si
	mov	ah,4Ch			; Leave Windows.
	int	21h
cEnd	nogen
```
## Description

- **Inferred:** 95 lines of masm-win assembly. The body contains 4 call/jump instructions and references 9 registers.
- Calls: KillLibraries, WriteOutProfiles, Enter_gmove_stack, DisableKernel.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 9 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 9 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AL, AX, BX, DI, ES, SI, SP, SS |
| Push / pop | 3 / 0 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| import (assembly) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 20 | import | confirmed |
| [ExitCall](/functions/win31-core-kernel/exitcall-d857fc69) | [WIN31/CORE/KERNEL/I21TASK.ASM](/files/win31-core-kernel/i21task-asm-55aeda55) | 619 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 82 | import | confirmed |
| [BootStrap](/functions/win31-core-kernel/bootstrap-6945a8e1) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 1634 | call | confirmed |
| [LoadNewExe](/functions/win31-core-kernel/loadnewexe-1caa7dc4) | [WIN31/CORE/KERNEL/LDBOOT.ASM](/files/win31-core-kernel/ldboot-asm-544dfbe9) | 2132 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 53 | import | confirmed |
| [KillApp](/functions/win31-core-kernel/killapp-f938aa19) | [WIN31/CORE/KERNEL/LDINT.ASM](/files/win31-core-kernel/ldint-asm-c6e2d44c) | 410 | call | confirmed |
| import (assembly) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 69 | import | confirmed |
| [FatalExitDeath](/functions/win31-core-kernel/fatalexitdeath-1197a9b0) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 502 | call | confirmed |
| [DoAbort](/functions/win31-core-kernel/doabort-93767521) | [WIN31/CORE/KERNEL/RIPAUX.ASM](/files/win31-core-kernel/ripaux-asm-4e654e71) | 889 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 20
externFP ISetErrorMode                   ; WIN32S

externFP ExitKernel

extrn   BUNNY_351:FAR
```

```nasm
; File: WIN31/CORE/KERNEL/I21TASK.ASM, line 619

        cCall   pExitProc,<si,si>       ; this does not return
        cCall   ExitKernel,<si>

        assumes es, nothing
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 82
externFP GetProcAddress
externFP GetTempDrive
externFP ExitKernel
externFP InternalEnableDOS
externFP FlushCachedFileHandle
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 1634
bootfail:
	mov	al,1
	cCall	ExitKernel,<ax>
cEnd nogen
```

```nasm
; File: WIN31/CORE/KERNEL/LDBOOT.ASM, line 2132
	cCall	LoadFail,dsdi
	mov	ax,1
	cCall	ExitKernel,<ax>
lnex:
	UnSetKernelDS
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 53
MIN_SP		equ	256d

externFP ExitKernel

DataBegin
```

```nasm
; File: WIN31/CORE/KERNEL/LDINT.ASM, line 410
	jne	@F
	mov	ax, 1
	cCall	ExitKernel,<ax>

@@:	mov	ax,4CFFH		; They said OK to Nuke app.
```

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 69
;-----------------------------------------------------------------------;

externFP ExitKernel
externFP FatalAppExit
```

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 502
fe4:
	mov	ax,errcode
	cCall	ExitKernel,<ax>
endif
cEnd
```

```nasm
; File: WIN31/CORE/KERNEL/RIPAUX.ASM, line 889
;doa1:
	mov	ax,1
	cCall	ExitKernel,<ax>
	UnSetKernelDS
cEnd	nogen
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [KillLibraries](/functions/win31-core-kernel/killlibraries-59542205) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 516 | call | confirmed |
| [WriteOutProfiles](/functions/win31-core-kernel/writeoutprofiles-188e3445) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 542 | call | confirmed |
| [Enter_gmove_stack](/functions/win31-core-kernel/enter-gmove-stack-b114f283) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 551 | call | confirmed |
| [DisableKernel](/functions/win31-core-kernel/disablekernel-fd705650) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 553 | call | confirmed |

## Related functions

- [InternalEnableDOS](/functions/win31-core-kernel/internalenabledos-9a0086fb) — WIN31/CORE/KERNEL/ENABLE.ASM
- [InternalDisableDOS](/functions/win31-core-kernel/internaldisabledos-4bec4f22) — WIN31/CORE/KERNEL/ENABLE.ASM
- [DisableKernel](/functions/win31-core-kernel/disablekernel-fd705650) — WIN31/CORE/KERNEL/ENABLE.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
