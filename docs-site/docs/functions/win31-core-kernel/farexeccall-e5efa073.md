---
title: "FarExecCall (KERNEL)"
description: "FarExecCall is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 966) that performs a specific step of the subsystem it belongs to."
keywords:
  - "FarExecCall"
  - "asm proc"
  - "WIN31"
  - "CORE"
  - "KERNEL"
  - "Windows 3.1 Source"
  - "asm"
slug: "/functions/win31-core-kernel/farexeccall-e5efa073"
sidebar_label: "FarExecCall"
kind: "function"
---

<Head>
  <script type="application/ld+json" dangerouslySetInnerHTML={{__html: "[{\"@context\":\"https://schema.org\",\"@type\":\"TechArticle\",\"description\":\"FarExecCall is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 966) that performs a specific step of the subsystem it belongs to.\",\"headline\":\"FarExecCall (KERNEL)\",\"inLanguage\":\"en\",\"isPartOf\":{\"@type\":\"WebSite\",\"name\":\"Windows 3.1 Source\",\"url\":\"https://havaianasdestruido.github.io\"},\"keywords\":\"FarExecCall, asm proc, WIN31, CORE, KERNEL, Windows 3.1 Source, asm\",\"publisher\":{\"@type\":\"Organization\",\"name\":\"Windows 3.1 Source\"},\"url\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/farexeccall-e5efa073\"},{\"@context\":\"https://schema.org\",\"@type\":\"BreadcrumbList\",\"itemListElement\":[{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/\",\"name\":\"Home\",\"position\":1},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/index/functions\",\"name\":\"Functions\",\"position\":2},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/modules/win31-core-kernel\",\"name\":\"WIN31/CORE/KERNEL\",\"position\":3},{\"@type\":\"ListItem\",\"item\":\"https://havaianasdestruido.github.io/WIN31-docs/functions/win31-core-kernel/farexeccall-e5efa073\",\"name\":\"FarExecCall\",\"position\":4}]},{\"@context\":\"https://schema.org\",\"@type\":\"SoftwareSourceCode\",\"codeRepository\":\"https://github.com/havaianasdestruido/WIN31-docs\",\"codeSampleType\":\"function definition\",\"name\":\"FarExecCall\",\"programmingLanguage\":\"x86 assembly\",\"targetProduct\":{\"@type\":\"SoftwareApplication\",\"name\":\"Windows 3.1 Source\"}}]"}} />
</Head>

# FarExecCall

FarExecCall is an assembly entry point in WIN31/CORE/KERNEL/I21TASK.ASM (line 966) that performs a specific step of the subsystem it belongs to.

## Metadata

| Property | Value |
| --- | --- |
| Language | x86 assembly |
| File | [WIN31/CORE/KERNEL/I21TASK.ASM](https://github.com/havaianasdestruido/WIN31-docs/blob/fe5818471828de648e76f3552a3d722a8cfdb16d/WIN31/CORE/KERNEL/I21TASK.ASM#L966) |
| Lines | 966-1119 |
| Module | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) |
| Kind | asm proc |
| Linkage | external (PUBLIC) |
| Assembler dialect | masm-win |
| Build conditions | none recorded (always compiled) |
| Parser | asm |

## Signature

```nasm
cProc   FarExecCall,<PUBLIC,FAR>
```
## Full definition

```nasm
cProc   FarExecCall,<PUBLIC,FAR>
cBegin nogen

; Check if file extension is .COM, .BAT, .PIF, if so it needs emulation...

        cld
        les     di,User_DSDX
        mov     cx,-1
        xor     al,al
        repnz   scasb                   ; scan to end of string
        neg     cx
        dec     cx                      ; cx has length (including null)
        mov     ax,es:[di-5]
        or      ah,20h
        mov     bx,es:[di-3]            ; complete check for .COM
        or      bx,2020h                ; convert to lower case

        cmp     ax,'c.'                 ; check for .COM file extension
        jnz     ex1b                    ; no match...attempt load module
        cmp     bx,'mo'
        jz      ex4                     ; yes! go immediatly to GO

ex1b:   cmp     ax,'b.'                 ; check for .BAT extension...
        jnz     ex1c
        cmp     bx,'ta'
        jz      ex4

ex1c:   cmp     ax,'p.'                 ; check for .PIF extension...
        jnz     ex2
        cmp     bx,'fi'
        jz      ex4

ex2:    lds     si,User_ESBX
        regptr  esdx,es,dx
        regptr  dssi,ds,si
        push    cx                      ; save length of string
        cCall   LoadModule,<esdx,dssi>
        pop     cx
	cmp     ax, LME_MAXERR		; check for error...
	jb      ex3
	jmp     ex8
ex3:    cmp     ax, LME_INVEXE		; wrong format?
	jz      ex4
	cmp     ax, LME_EXETYPE		; quick basic app
        jz      ex4

        cmp     ax, LME_PE              ; Win32 PE format
        jz      @F
        jmp     ex7                     ; no, return error
@@:

ifdef WIN32S
	push    cx
; Win32S support -  (AviN)   11-19-91

        lds     si,User_DSDX
        push    ds
        push    si
        lds     si,User_ESBX
        push    ds:[si+4]           ; CmdLine sel
        push    ds:[si+2]           ;         offset

        les     bx, ds:[si+6]       ; FCB1
        push    es:[bx+2]           ; nCmdShow

        call    FAR PTR ExecPE
        pop     cx

        cmp     ax, 32
        jbe     @F
        jmp     ex8
@@:
        cmp     ax, 11                  ; NOT PE
        je      @F
        jmp     ex7

@@:

; end of Win32S support
endif

ex4:
; Run an old application
;
; If we are running in the OS/2 3x box, we do not support running old
; apps.  If someone trys this, put up a nasty message and return with
; an error.  (Thu 12-Nov-1987 : bobgu)


        mov     dx,cx                   ; save length of file name
        sub     sp,256                  ; make room for command line
        smov    es,ss
        mov     di,sp
        lds     si,User_ESBX
        lds     si,ds:[si].lpcmdline
        xor     ax,ax
        xor     cx,cx
        mov     cl,ds:[si]
        inc     cx
        movsb
        stosb
        rep     movsb
        mov     cx,dx
        lds     si,User_DSDX
        rep     movsb
        mov     byte ptr es:[di][-1],10 ; terminate with line feed
        mov     di,sp
        add     es:[di],dx

        mov     bx,es
        push    ds
        call    MapDStoDATA
        smov    es, ds
        pop     ds
        ReSetKernelDS es
        test    Kernel_flags[2],KF2_DOSX ; DOSX winoldap doesn't need special
        jnz     @F                       ;  special handling
        mov     ax,dataOffset grab_name
        push    bx
        push    dx
        push    es
        cCall   LoadLibrary,<es,ax>
        pop     es
        pop     dx
        pop     bx
        cmp     ax,32
        jae     @F
        add     sp, 256                 ; undo damage to stack
        jmps    ex7
@@:
        or      Kernel_flags[1],KF1_WINOLDAP
        lds     si,User_ESBX
        mov     ds:[si].lpcmdline.off,di
        mov     ds:[si].lpcmdline.sel,bx
        mov     dx,dataOffset WOAName
        regptr  esdx,es,dx
        regptr  dssi,ds,si
        cCall   LoadModule,<esdx,dssi>
        assumes es, nothing
        add     sp,256
        cmp     ax,32                   ; check for error...
        jae     ex8
        cmp     ax,2                    ; file not found?
        jnz     ex7                     ; no, return error
        mov     al,23                   ; flag WINOLDAP error

ex7:    or      User_FL,1               ; set carry flag
        or      ax,ax                   ; out of memory?
        jnz     ex8
        mov     ax,8h                   ; yes, return proper error code
ex8:    mov     User_AX,ax              ; return AX value

        ret
cEnd nogen
```
## Description

- **Inferred:** 154 lines of masm-win assembly. The body contains 2 call/jump instructions and references 13 registers.
- Calls: ExecPE, MapDStoDATA.

### Parameters

This definition takes no parameters.

### Returns

**Inferred:** the value is returned in AX (DX:AX for a 32-bit result), per the cProc convention used by this file.

### Side effects

- **Inferred:** registers and flags listed below are clobbered; memory is touched through the pointers passed on the stack.

### Errors

**Inferred:** failures are signalled through the returned flags or the zero flag; the body contains 22 conditional jumps.

### Memory ownership

Assembly entry points neither allocate nor free through a language runtime.

### Thread and interrupt safety

**Inferred:** the routine runs with interrupts enabled unless the body disables them (0 `cli` instructions found).

### Complexity

**Inferred:** 22 conditional jumps and 0 loop-style backward jumps.

### Calling convention and registers

| Property | Value |
| --- | --- |
| Convention | cProc macro (Pascal argument order, arguments on the stack) |
| Attributes | PUBLIC, FAR |
| Registers referenced | AH, AL, AX, BX, CL, CX, DI, DS, DX, ES, SI, SP, SS |
| Push / pop | 11 / 6 |
| Stack adjustment | 256, 256, 256 |

### Notes

No comment documents this definition, so the text is **generated** from the code by the pipeline and marked **Inferred** wherever it interprets rather than quotes.

## Used by

No references found. This does not mean the function is dead code: the call may be made through a function pointer, an interrupt vector, a far call resolved at link time, or from code outside the scanned tree.

## Usage examples

No call site exists in the scanned tree.

## Calls

| Callee | Module | Line | Use type | Confidence |
| --- | --- | --- | --- | --- |
| [ExecPE](/functions/win31-core-kernel/execpe-f8e38b41) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1031 | call | confirmed |
| [MapDStoDATA](/functions/win31-core-kernel/mapdstodata-6556c52a) | [WIN31/CORE/KERNEL](/modules/win31-core-kernel) | 1077 | call | confirmed |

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
- [ExitCall](/functions/win31-core-kernel/exitcall-d857fc69) — WIN31/CORE/KERNEL/I21TASK.ASM
- [FreeTDB](/functions/win31-core-kernel/freetdb-f274f9a2) — WIN31/CORE/KERNEL/I21TASK.ASM
- [set_PDB](/functions/win31-core-kernel/set-pdb-60bf79ac) — WIN31/CORE/KERNEL/I21TASK.ASM
- [get_PDB](/functions/win31-core-kernel/get-pdb-6344e2f8) — WIN31/CORE/KERNEL/I21TASK.ASM
- [BuildPDB](/functions/win31-core-kernel/buildpdb-b22bf650) — WIN31/CORE/KERNEL/I21TASK.ASM
- [ExecPE](/functions/win31-core-kernel/execpe-f8e38b41) — WIN31/CORE/KERNEL/I21TASK.ASM
- [GetCurrentPDB](/functions/win31-core-kernel/getcurrentpdb-26c9b363) — WIN31/CORE/KERNEL/I21TASK.ASM

Back to the [WIN31/CORE/KERNEL](/modules/win31-core-kernel) module or the [A to Z function index](/index/functions).
