.386
.code
PUBLIC AddOne
EXTRN ExternalData:WORD
EXTRN Helper:NEAR

    ; ARGS: AX = value to increment
AddOne PROC NEAR
    push bp
    mov bp, sp
    call Helper
    mov ax, ExternalData
    pop bp
    ret
AddOne ENDP

DoubleIt MACRO value
    shl ax, 1
ENDM
