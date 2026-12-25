---
title: "ExitCall (KERNEL)"
description: "ExitCall is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 541) that performs a specific step of the subsystem it belongs to."
keywords:
  - "ExitCall"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/exitcall-d857fc69"
sidebar_label: "ExitCall"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"ExitCall is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 541) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"ExitCall (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"ExitCall, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/exitcall-d857fc69\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/exitcall-d857fc69\",\"name\":\"ExitCall\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"ExitCall\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# ExitCall

ExitCall is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 541) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21TASK.ASM#L541) |
| Lines | 541-750 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   ExitCall,<PUBLIC,NEAR>
```
## Full definition

```nasm
cProc   ExitCall,<PUBLIC,NEAR>
cBegin  nogen

        SetKernelDS
if SDEBUG
        ;** Save the TDB of the currently exiting task.  We check for this
        ;**     in DebugWrite so that we don't get recursive
        ;**     debug strings at task exit time.  This is a gross hack
        ;**     for QCWin and their numerous param validation errors.
        mov     bx,curTDB               ;Get current task handle
        mov     wExitingTDB,bx          ;Save as exiting TDB
        cCall   DebugExitCall           ;Passes exit code in AL
endif ; SDEBUG

if PMODE32
        .386
        smov    fs, 0
        smov    gs, 0
        .286p

        xchg    di,ax                   ; DI = exit code

        cmp     graphics,1              ; is there a display driver around?
        jnz     @F
        mov     ax,1
        cCall   pDisplayCritSec,<ax>    ; tell display driver to shut up
        or      Kernel_Flags[2],KF2_WIN386CRAZINESS
@@:     mov     ds,curTDB               ; DS = current TDB
        assumes ds,nothing
else
        xchg    di,ax                   ; DI = exit code
        mov     ds,curTDB               ; DS = current TDB
        UnSetKernelDS
endif

; We may have gotten here due to stack checking.  Let's make sure
;  that we are on a stack we can deal with.

        test    ds:[TDB_flags],TDBF_OS2APP
        jz      @F
        mov     ax,sp
        mov     ss:[pStackBot],ax
@@:     xor     ax,ax
        mov     ss:[pStackTop],ax

; remove the PDB from the chain

        mov     es,ds:[TDB_PDB]
        mov     dx,PDB_Chain
        mov     bx,dataOffset HeadPDB
        call    UnlinkObject

        xor     si,si                   ; source of zero

; Dec total # of tasks, if last task in system, then quit Windows completely.

        smov    es,ds
        assumes es,nothing
        SetKernelDS
        dec     num_tasks
        jnz     not_the_last_task

IF PMODE32
        ;** Unhook local reboot VxD stuff
        cmp     WORD PTR lpReboot[2], 0 ;Reboot handler installed?
        je      @F                      ;No
        push    es
        mov     ax, 0201h               ;Reboot VxD #201:  Set callback addr
        xor     di, di                  ;Zero CS means no SYS VM local
        mov     es, di
        call    [lpReboot]              ;  reboot handler
        pop     es
@@:
ENDIF

        call    BUNNY_351

        cCall   pExitProc,<si,si>       ; this does not return
        cCall   ExitKernel,<si>

        assumes es, nothing
not_the_last_task:

; Signal( hTask, SG_EXIT, ExitCode, 0, Queue ) if we have a user signal proc

        push    es
        cmp     es:[si].TDB_USignalProc.sel,si
        jz      no_signal_proc
        mov     bx,SG_EXIT
        cCall   es:[si].TDB_USignalProc,<es,bx,di,es:[si].TDB_Module,es:[si].TDB_Queue>
no_signal_proc:

        pop     es

        mov     bl,6
        mov     ax,0202h                ; DPMI get exception handler vector
        int     31h
        push    cx
        push    dx

        mov     cx,cs
        lea     dx,exit_call_guts
        mov     bl,6
        mov     ax,0203h                ; DPMI set exception handler vector
        int     31h

        pop     dx
        pop     cx
;
; Generate an invalid opcode exception fault.  This causes DPMI to call
; our "exception handler."
;
        db      0fh,0ffh
exit_call_guts:
        sti                     ; we're called with ints disabled
        mov     bp,sp           ; BP -> RETIP RETCS EC IP CS FL SP SS
;
; Restore the previous invalid exception handler vector.
;
        mov     bl,6
        mov     ax,0203h
        int     31h
;
; Point the return stack at Kernel's temporary stack.
;
        mov     ax,dataOffset gmove_stack
        mov     [bp+12],ax
        mov     ax,seg gmove_stack
        mov     [bp+14],ax
;
; Replace the return address on the DPMI fault handler routine with
; our exit code.
;
        lea     ax,ExitSchedule
        mov     [bp+6],ax
        mov     [bp+8],cs

        push    es

        cCall   GlobalFreeAll,<si>      ; free up all task data
        pop     es

; Remove from queue.

        push    es
        cCall   DeleteTask,<es>
        pop     es

        mov     ds,es:[TDB_PDB]         ; DS = current PDB

        UnsetKernelDS                   ; DS is PDB to terminate

        call    TerminatePDB            ; Call DOS to close down files etc.

        ReSetKernelDS ES                ; TerminatePDB returned with ES set

        xor     bp,bp                   ; set up valid frame
        mov     ds,curTDB

; If this task has a PHT, decrement the PHT count and clear the pointer
;  and zap the PHT pointer so we don't look at it anymore.
;  NOTE - BP contains a convenient zero.

        mov     ax,ds:[TDB_PHT].sel
        or      ax,ds:[TDB_PHT].off
        jz      no_PHT
        mov     ds:[TDB_PHT].sel,bp
        mov     ds:[TDB_PHT].off,bp
        dec     PHTcount                ; dec # tasks with PHT's
no_PHT:
        UnSetKernelDS   es
        cCall   FreeModule,<ds:[TDB_Module]>    ; Free the module for this task
        xor     ax,ax
        mov     ds:[TDB_sig],ax         ; Mark TDB as invalid

        ;** Nuke any JFN that is outside the PDB.  We can tell that the
        ;**     JFN points outside the PDB if the offset is zero.  PDB
        ;**     JFN's never have a zero offset and outside ones always do.
        push    ds
        mov     ds, ds:[TDB_PDB]
        cmp     WORD PTR ds:[PDB_JFN_Pointer][0], 0 ;JFN pointer into PDB?
        jne     EC_NoFreeJFN            ;Yes, don't free anything
        push    WORD PTR ds:[PDB_JFN_Table] ;Get our selector
        call    GlobalDOSFree
EC_NoFreeJFN:

        SetKernelDS
        mov     bx, topPDB
        mov     Win_PDB, bx
        mov     cur_dos_PDB, bx
        mov     ah, 50h
        pushf
        call    prevInt21Proc           ; Set PDB to KERNEL's
        pop     ds
        UnSetKernelDS
        xchg    bx, ds:[TDB_PDB]
        cCall   free_sel,<bx>           ; Free the PDB selector

        call    far ptr FreeTDB         ; Tosses PDB's memory
        SetKernelDS
        mov     curTDB,0        ; We can use this, setting curTDB = 0
    if PMODE32                  ;  in rmode as well in the next rev
        or      PagingFlags, 8  ;  to save a few bytes.
    endif

        ;** Task has been nuked.  Clear the DebugWrite task exiting flag
        mov     wExitingTDB,0

        retf                    ; To ExitSchedule
cEnd nogen
```
## Description

- **Inferred:** 210 lines of masm-win assembly. The body contains 10 call/jump instructions and references 15 registers.
- Calls: DebugExitCall, UnlinkObject, BUNNY_351, ExitKernel, GlobalFreeAll, DeleteTask, TerminatePDB, GlobalDOSFree, free_sel, FreeTDB.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 7 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 7 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, NEAR |
| Registers referenced | AH, AL, AX, BL, BP, BX, CS, CX, DI, DS, DX, ES, SI, SP, SS |
| Push / pop | 9 / 7 |
| Stack adjustment | none |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [DebugExitCall](/functions/win31-core-kernel/debugexitcall-c5aa220c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 552 | call | confirmed |
| [UnlinkObject](/functions/win31-core-kernel/unlinkobject-fd86f3a0) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 591 | call | confirmed |
| [BUNNY_351](/functions/win31-core-kernel/bunny-351-3fc3cf69) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 616 | call | confirmed |
| [ExitKernel](/functions/win31-core-kernel/exitkernel-66de7dbe) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 619 | call | confirmed |
| [GlobalFreeAll](/functions/win31-core-kernel/globalfreeall-8899d121) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 680 | call | confirmed |
| [DeleteTask](/functions/win31-core-kernel/deletetask-fcd8549c) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 686 | call | confirmed |
| [TerminatePDB](/functions/win31-core-kernel/terminatepdb-d8d6340e) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 693 | call | confirmed |
| [GlobalDOSFree](/functions/win31-core-kernel/globaldosfree-4eeb249f) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 724 | call | confirmed |
| [free_sel](/functions/win31-core-kernel/free-sel-d7e82866) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 737 | call | confirmed |
| [FreeTDB](/functions/win31-core-kernel/freetdb-f274f9a2) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 739 | call | confirmed |

## Related functions

- [Set_DTA](/functions/win31-core-kernel/set-dta-8c12273e) — WIN31/CORE/KERNEL/I21TASK.ASM
- [SaveRegs](/functions/win31-core-kernel/saveregs-78ed29b2) — WIN31/CORE/KERNEL/I21TASK.ASM
- [RestoreRegs](/functions/win31-core-kernel/restoreregs-273ee5e2) — WIN31/CORE/KERNEL/I21TASK.ASM
- [Set_Vector](/functions/win31-core-kernel/set-vector-a3b4b0d6) — WIN31/CORE/KERNEL/I21TASK.ASM
- [Get_Vector](/functions/win31-core-kernel/get-vector-4decb181) — WIN31/CORE/KERNEL/I21TASK.ASM
- [IsItIntercepted](/functions/win31-core-kernel/isitintercepted-68a5acf6) — WIN31/CORE/KERNEL/I21TASK.ASM
- [ExecCall](/functions/win31-core-kernel/execcall-56329df6) — WIN31/CORE/KERNEL/I21TASK.ASM
- [TerminatePDB](/functions/win31-core-kernel/terminatepdb-d8d6340e) — WIN31/CORE/KERNEL/I21TASK.ASM
- [DosExitReturn](/functions/win31-core-kernel/dosexitreturn-607eaaae) — WIN31/CORE/KERNEL/I21TASK.ASM
- [FreeTDB](/functions/win31-core-kernel/freetdb-f274f9a2) — WIN31/CORE/KERNEL/I21TASK.ASM
- [set_PDB](/functions/win31-core-kernel/set-pdb-60bf79ac) — WIN31/CORE/KERNEL/I21TASK.ASM
- [get_PDB](/functions/win31-core-kernel/get-pdb-6344e2f8) — WIN31/CORE/KERNEL/I21TASK.ASM
- [BuildPDB](/functions/win31-core-kernel/buildpdb-b22bf650) — WIN31/CORE/KERNEL/I21TASK.ASM
- [FarExecCall](/functions/win31-core-kernel/farexeccall-e5efa073) — WIN31/CORE/KERNEL/I21TASK.ASM
- [ExecPE](/functions/win31-core-kernel/execpe-f8e38b41) — WIN31/CORE/KERNEL/I21TASK.ASM
- [GetCurrentPDB](/functions/win31-core-kernel/getcurrentpdb-26c9b363) — WIN31/CORE/KERNEL/I21TASK.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
