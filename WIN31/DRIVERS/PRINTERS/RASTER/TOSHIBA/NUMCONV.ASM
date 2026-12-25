        title   Transpose x number of bits
 %out   Convert bin to ascii
        page    ,132


        .xlist
        include cmacros.inc     ; allows usage with "C" compiler
        .list
;
;
page
sbegin  code
 assumes cs,code
 assumes ds,data

cProc   numconv,<FAR,PUBLIC>,<ds,si,di,dx,bx>
        ?PLM = 1
        parmD   lpSrc
        parmW   number

        localB  byte1           ; conversion head storage
        localB  byte2
        localB  byte3
        localB  byte4

cbegin
                cld
                lds     si,lpSrc
                mov     bx,number       ; save value
;  calculate ascii numbers
                mov     cx,1000         ; get thousands
                call    dec_div
                mov     byte1,dl
                mov     cx,100         ; get hundteths
                call    dec_div
                mov     byte2,dl
                mov     cx,10
                call    dec_div
                mov     byte3,dl
                mov     cx,1
                call    dec_div
                mov     byte4,dl
;
print_bytes:    mov     al,byte1
                mov     [si],al
                inc     si
                mov     al,byte2
                mov     [si],al
                inc     si
                mov     al,byte3
                mov     [si],al
                inc     si
                mov     al,byte4
                mov     [si],al
                jmp     exit
;
dec_div         proc    near
                mov     ax,bx
                mov     dx,0
                div     cx
                mov     bx,dx
                mov     dl,al
                add     dl,30h          ; make ascii
                ret
dec_div         endp
exit:
cend

send
end
