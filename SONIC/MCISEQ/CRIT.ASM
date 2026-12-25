;-------------------------------------------------------------------------;
;   CRIT.ASM - critical section (ha) code
;
;   contains EnterCrit, LeaveCrit  all these do is disable/enable
;   interupts.
;
;   NOTE these function must be properly nested, because they save the
;   current interupt state on the callers stack.
;   
;-------------------------------------------------------------------------;
        PMODE = 1
        ?PLM=1
        ?WIN=0
        .xlist
        include cmacros.inc
        .list

createSeg %SEGNAME, CodeSeg, word, public, CODE

sBegin CodeSeg
        assumes cs,CodeSeg
        assumes ds,nothing
        assumes es,nothing

;------------------------------------------------------------------------;
;
; EnterCrit
;
;   saves the current state of the interupt flag on the stack then
;   disables interupts.
;
; Registers Destroyed:
;       BX, FLAGS
;
;------------------------------------------------------------------------;

cProc EnterCrit <FAR, PASCAL,PUBLIC>, <>
cBegin nogen
    pop     dx              ; get return addr
    pop     ax
    pushf
    pushf
    pop     bx
    test    bh,2            ; if interupts are already off, dont blow
    jz      no_cli          ; ... ~300 clocks doing the cli
    cli
no_cli:
    push    ax
    push    dx
    ret
cEnd nogen

;------------------------------------------------------------------------;
;
; LeaveCrit
;
;   restore the interupt state saved by EnterCrit
;
; Registers Destroyed:
;       BX, FLAGS
;
;------------------------------------------------------------------------;
cProc LeaveCrit <FAR, PASCAL, PUBLIC>, <>
cBegin nogen
    pop     dx              ; get return addr
    pop     ax

    pop     bx
    test    bh, 2
    jz      no_sti
    sti
no_sti:
    push    ax
    push    dx
    ret
cEnd nogen

sEnd

end


