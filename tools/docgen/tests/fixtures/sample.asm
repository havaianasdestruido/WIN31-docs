; sample.asm - MASM fixture using cmacros.inc conventions.

include cmacros.inc

createSeg _TEXT, TEXT, byte, public, CODE
sBegin TEXT
assumes CS, TEXT

; **** AddWords - add two words. Returns the sum in AX.
;
cProc AddWords, <PUBLIC, FAR>, <si, di>
        parmW   <wA, wB>

cBegin
        mov     ax, wA
        add     ax, wB
        jmp     AddDone
AddDone:
cEnd

; HelperProc - internal near procedure.
HelperProc PROC NEAR
        xor     ax, ax
        ret
HelperProc ENDP

sEnd TEXT
        END
