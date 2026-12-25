---
title: "DebugWrite (KERNEL)"
description: "DebugWrite is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 959) that produces diagnostic output. Signature, definition, callers and call…"
keywords:
  - "DebugWrite"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/debugwrite-4a92353a"
sidebar_label: "DebugWrite"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"DebugWrite is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 959) that produces diagnostic output. Signature, definition, callers and call\\u2026\",\"headline\":\"DebugWrite (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"DebugWrite, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/debugwrite-4a92353a\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/debugwrite-4a92353a\",\"name\":\"DebugWrite\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"DebugWrite\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# DebugWrite

DebugWrite is an assembly entry point in WIN31/CORE/KERNEL/LDDEBUG.ASM (line 959) that produces diagnostic output.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/LDDEBUG.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/LDDEBUG.ASM#L959) |
| Lines | 959-1121 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc	DebugWrite,<PUBLIC,NEAR>,<ds,si>
```
## Full definition

```nasm
cProc	DebugWrite,<PUBLIC,NEAR>,<ds,si>
	parmD   lpBuf
	parmW   nBytes
	localW  wHandled
	localW	SavePDB
cBegin
	;** Validate the pointer and number of bytes

	mov	ax,WORD PTR lpBuf[0]
	add	ax,nBytes
	jnc     SHORT @F
	jmp	DW_End		;Overflow: error
@@:
if pmode32
	.386
	push	eax		; 32 bit ValidatePointer destroys top half
	push	ecx		;   of eax, ecx which isn't nice in debug outs
	.286
endif
	push	WORD PTR lpBuf[2]
	push	ax
	call	ValidatePointer ;Make sure pointer is OK
	or	ax,ax
if pmode32
	.386
	pop	ecx
	pop	eax
	.286
endif
	jnz     SHORT @F
	jmp     DW_End          ;Bogus pointer: just return.
@@:     mov	cx,nBytes
	lds	dx,lpBuf        ;DS:DX points to string
	or      cx,cx           ;Zero length requires computing
	jnz     SHORT DW_GoodLen

	;** Compute string length if a valid length not passed in
	mov	si,dx
	cld
DW_LenLoop:
	lodsb
	or	al,al
	jnz	short DW_LenLoop
	mov	cx,si
	sub	cx,dx
	dec	cx
DW_GoodLen:

	;** Set up for the Int 41h, PTrace, and TOOLHELP interfaces
	mov     wHandled,0      ;Flag that we haven't handled yet
	mov     si,dx           ;Point to string with DS:SI
	push    ds              ;  and ES:SI
	pop     es

	;** Decide which debugger (if any) to send string to

	push	ds
	SetKernelDS
	test	Kernel_Flags[2],KF2_SYMDEB ;WDEB386 loaded?
	pop	ds
	UnSetKernelDS
	jz	SHORT DW_TryToolHelp  ;No, now try TOOLHELP

	;** Send to WDEB386
        push    si
	DebInt	SDM_CONWRITE
        pop     si
	mov     wHandled,1      ;Assume that WDEB386 handled it

        ;** Send it to TOOLHELP if it is there
DW_TryToolHelp:
        push    ds
        SetKernelDS
        test    Kernel_Flags[2],KF2_TOOLHELP ;ToolHelp around?
	pop     ds
	UnSetKernelDS
        jz      SHORT DW_TryPTrace      ;Nope, now try PTrace

        push    ds
        SetKernelDS

        push    Win_PDB                 ;Save current PDB
        cmp     curTDB,0
        jz      @F
        push    es                      ; and set to current task's PDB
        mov     es,curTDB               ; for toolhelp call.
        push    es:[TDB_PDB]
        pop     ds:Win_PDB
        pop     es
@@:
	mov	ax,SDM_CONWRITE 	;Notification ID
	call    lpfnToolHelpProc        ;String in ES:SI for TOOLHELP

        pop     Win_PDB                 ;Restore current PDB

	or      ax,ax                   ;TOOLHELP client say to pass it on?

	pop     ds
	UnSetKernelDS
	jnz     SHORT DW_End            ;No, we're done

	;** Handle PTrace
DW_TryPTrace:
	SetKernelDS es
	cmp	WORD PTR es:ptrace_dll_entry[2],0 ;WINDEBUG.DLL lurking around?
	jz      SHORT DW_WriteToCOM     ;No, try COM port

        ;** If we're exiting a task, don't send the debug write to PTrace.
        ;**     This is a gross hack for QCWin who chokes on these.  These
        ;**     were being sent because of parameter validation errors.
        push    ax                      ;Temp reg
        mov     ax,es:curTDB
        cmp     ax,es:wExitingTDB
        pop     ax
        je      DW_WriteToCOM           ;Write out directly

IF KDEBUG
        ;** If we're sending a KERNEL trace out, we don't want to send this
        ;**     to PTrace, either
        cmp     fKTraceOut, 0           ;Are we doing a KERNEL trace out?
        jne     DW_WriteToCOM           ;Yes, don't call PTrace
ENDIF

        ;** Now send to PTrace
	mov     wHandled,1              ;Assume WINDEBUG handles if present
	push    ax                      ;Save regs PTrace might trash
	push    si
	push    dx
	push    ds
	push    es
	mov	ax,SDM_CONWRITE ;Notification ID
	call    es:ptrace_DLL_entry        ;Do the PTrace thing
	pop     es
	pop     ds
	pop     dx
	pop     si
	pop     ax

	;** Write string to debug terminal
DW_WriteToCOM:
	cmp     wHandled,0              ;Handled?
	jnz	SHORT DW_End		;Yes

        inc     es:fDW_Int21h              ; Skip it if user has canceled
	jnz	SHORT DW_Skip_Write	;   a crit error on this before

        mov     ax, es:topPDB
        xchg    es:Win_PDB, ax          ; Switch to Kernel's PDB,
	mov	SavePDB, ax		; saving current PDB

	mov	bx,3                    ;Send to DOS AUX port
	mov	ah,40h
	int	21h

	mov	ax, SavePDB
        mov     es:Win_PDB, ax          ; restore app pdb

DW_Skip_Write:
        dec     es:fDW_Int21h
DW_End:
        UnSetKernelDS
        UnSetKernelDS   es
cEnd
```
## Description

- **Inferred:** 163 lines of masm assembly. The body contains 1 call/jump instructions and references 11 registers.
- Calls: ValidatePointer.

### Parameters

| Name | Type | What the code shows |
| --- | --- | --- |
| `lpBuf` | `DWORD` | **Inferred:** declared with `parmD   lpBuf`, a stack argument. |
| `nBytes` | `WORD` | **Inferred:** declared with `parmW   nBytes`, a stack argument. |

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 15 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instruction found).

### Complexity

**Inferred:** 15 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BX, CX, DS, DX, EAX, ECX, ES, SI |
| Push / pop | 18 / 16 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

| Caller | File | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [Out_Debug_Chr](/functions/win31-core-kernel/out-debug-chr-e03794f9) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 596 | call | confirmed |
| [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) | [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1) | 1157 | call | confirmed |
| [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 152 | call | confirmed |
| [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 169 | call | confirmed |
| [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 170 | call | confirmed |
| [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 198 | call | confirmed |
| [KernelError](/functions/win31-core-kernel/kernelerror-870a45a0) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 210 | call | confirmed |
| [NextFrame](/functions/win31-core-kernel/nextframe-1f68ce11) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 451 | call | confirmed |
| [StackWalk](/functions/win31-core-kernel/stackwalk-98c52dd2) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 508 | call | confirmed |
| [StackWalk](/functions/win31-core-kernel/stackwalk-98c52dd2) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 510 | call | confirmed |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 552 | call | confirmed |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 561 | call | confirmed |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 565 | call | confirmed |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 574 | call | confirmed |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 579 | call | confirmed |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 586 | call | confirmed |
| [FatalExitC](/functions/win31-core-kernel/fatalexitc-fb65b93e) | [WIN31/CORE/KERNEL/RIP.C](/files/win31-core-kernel/rip-c-3c8ae75e) | 591 | call | confirmed |

## Usage examples

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 596
	mov	odsbuf[di], 0		; null terminate string
	lea	di, odsbuf
	cCall	DebugWrite,<ssdi,odslen>
	mov	odslen, 0
odc_ret:
```

```nasm
; File: WIN31/CORE/KERNEL/LDDEBUG.ASM, line 1157
cBegin
	pusha
	cCall	DebugWrite,<lpStr, 0>
	popa
cEnd
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 152
	/* Write out 'lpmsg1'. */
	if (lpmsg1)
		DebugWrite(lpmsg1, 0);

	/* Is the second pointer non-NULL? */
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 169
				if (n = (int)((BYTE)*pbuf++))
				{
					DebugWrite(pbuf, n);
					DebugWrite(GetDebugString(DS_COLON), 0);
				}
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 170
				{
					DebugWrite(pbuf, n);
					DebugWrite(GetDebugString(DS_COLON), 0);
				}
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 198

			if (n && n < 64)
				DebugWrite(lpmsg2, n);
		}
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 210
		*pbuf++ = '\n';
		*pbuf++ = 0;
		DebugWrite((LPSTR)buf, 0);
	}
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 451

BadBP:
	DebugWrite(GetDebugString(DS_INVALIDBPCHAIN), 0);
	return((WORD far *)0L);
}
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 508
		FindSymbol((LPRIPINFO)&RipInfo, (LPSEGDEF)&SegDef, wCurRetOffset);

		DebugWrite((LPSTR)RipInfo.symName, 0);

		DebugWrite(GetDebugString(DS_CRLF), 0);
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 510
		DebugWrite((LPSTR)RipInfo.symName, 0);

		DebugWrite(GetDebugString(DS_CRLF), 0);
	}
	if (RipInfo.symFH != -1)
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 552
	if (fInsideFatalExit)
	{
		DebugWrite(GetDebugString(DS_REENTERFATALEXIT), 0);
		return 0;
	}
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 561
ReRip:
	/* Display "FatalExit Code =" */
	DebugWrite(GetDebugString(DS_FATALEXITCODE), 0);

	/* Did the stack overflow? */
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 565
	/* Did the stack overflow? */
	if (errCode == -1)
		DebugWrite(GetDebugString(DS_STACKOVERFLOW), 0);
	else
	{
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 574
		pbuf = htoa(pbuf, (WORD)errCode);
		*pbuf++ = 0;
		DebugWrite((LPSTR)buf, 0);
	}
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 579
	/* Display the Stack Trace. */
        if (rep /* || (DebugOptions & DBO_RIP_STACK) */) {
	    DebugWrite(GetDebugString(DS_STACKTRACE), 0);
	    StackWalk(0);
	}
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 586
	{
		/* Display "Abort, Break, Ignore" */
		DebugWrite(GetDebugString(DS_ABORTBREAKIGNORE), 0);

		/* Get and process the user's response. */
```

```c
// File: WIN31/CORE/KERNEL/RIP.C, line 591
		c = DebugRead();

		DebugWrite(GetDebugString(DS_CRLF), 0);

		if (c >= 'a' && c <= 'z')
```

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ValidatePointer](/functions/win31-core-kernel/validatepointer-5b43132e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 980 | call | confirmed |

## Related functions

- [DebugInit](/functions/win31-core-kernel/debuginit-213679f5) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugDebug](/functions/win31-core-kernel/debugdebug-421e1bd7) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugSysReq](/functions/win31-core-kernel/debugsysreq-fb18754b) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [GetOwnerName](/functions/win31-core-kernel/getownername-18db6fe6) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [KOutDebugStr](/functions/win31-core-kernel/koutdebugstr-e41b26cc) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Get_Register](/functions/win31-core-kernel/get-register-90848544) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Out_Debug_Chr](/functions/win31-core-kernel/out-debug-chr-e03794f9) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Show_Near_Label](/functions/win31-core-kernel/show-near-label-8c64d5f2) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [Show_String](/functions/win31-core-kernel/show-string-858f10c9) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [CVWBreak](/functions/win31-core-kernel/cvwbreak-57c827ff) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugDefineSegment](/functions/win31-core-kernel/debugdefinesegment-86d65612) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugMovedSegment](/functions/win31-core-kernel/debugmovedsegment-b1a379e5) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugFreeSegment](/functions/win31-core-kernel/debugfreesegment-e610f3ec) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [OutputDebugString](/functions/win31-core-kernel/outputdebugstring-2787dd5e) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugRead](/functions/win31-core-kernel/debugread-f9b4c84e) — WIN31/CORE/KERNEL/LDDEBUG.ASM
- [DebugSwitchOut](/functions/win31-core-kernel/debugswitchout-c49c7659) — WIN31/CORE/KERNEL/LDDEBUG.ASM

There are 12 more functions in [WIN31/CORE/KERNEL/LDDEBUG.ASM](/files/win31-core-kernel/lddebug-asm-f451c1e1).

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
