title <dos system call interface>

.xlist
include cmacros.inc
.list

externFP <OemToAnsi, AnsiToOem>

sBegin DATA
labelW  <PUBLIC,dosAX>
        globalB dosAL,?     ; Ax register.
        globalB dosAH,?
labelW  <PUBLIC,dosBX>
        globalB dosBL,?     ; Bx register.
        globalB dosBH,?
labelW  <PUBLIC,dosCX>
        globalB dosCL,?     ; Cx register.
        globalB dosCH,?
labelW  <PUBLIC,dosDX>
        globalB dosDL,?     ; Dx register.
        globalB dosDH,?
sEnd    DATA

sBegin  CODE
Assumes cs,CODE
Assumes ds,DATA

cProc   DosCall <PUBLIC,FAR>,<di,si>
cBegin
        mov     ax,dosax
        mov     bx,dosbx
        mov     cx,doscx
        mov     dx,dosdx
        clc
        int     21h
Assumes ds,DATA
        mov     dosax,ax
        mov     dosbx,bx
        mov     doscx,cx
        mov     dosdx,dx
        mov     ax,0
        jnc     bye
        not     ax
bye:
cEnd

;
; Remove(pch) - remove a file
;   returns 0 or -1
;

cProc   Remove,<PUBLIC,FAR>
    parmD src
cBegin
        push    ds
        lds     dx,src
        mov     ah,41h
        int     21h
        jc      rmexit
        xor     ax,ax
rmexit:
        pop     ds
cEnd



sEnd    CODE

END
