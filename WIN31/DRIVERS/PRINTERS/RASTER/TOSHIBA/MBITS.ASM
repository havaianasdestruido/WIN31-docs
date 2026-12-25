        title   Transpose x number of bits
 %out   Transpose bytes
        page    ,132


        .xlist
testa   macro   tvz1
        mov     al,AH
        and     al,tvz1
        endm
        include cmacros.inc     ; allows usage with "C" compiler
        .list
;
;
;
page
sbegin  code
 assumes cs,code
 assumes ds,data

cProc   make3,<NEAR,PUBLIC>,<ds,si,di>
        parmD   lpSrc
        parmB   inbyte

        localB  byte1           ; conversion head storage
        localB  byte2
        localB  byte3
        localB  byte4

cbegin
                cld
                lds     si,lpSrc
                mov     al,inbyte
                mov     byte1,0
                mov     byte2,0
                mov     byte3,0
                mov     byte4,0
;
                mov     AH,al
                testa   80h
                jz      t_6z
                or      byte1,00101000B
     t_6z:      testa   40h
                jz      t_5z
                or      byte1,00000101B
     t_5z:      testa   20h
                jz      t_4z
                or      byte2,00101000B
     t_4z:      testa   10h
                jz      t_3z
                or      byte2,00000101B
     t_3z:      testa   8h
                jz      t_2z
                or      byte3,00101000B
     t_2z:      testa   4h
                jz      t_1z
                or      byte3,00000101B
     t_1z:      testa   2h
                jz      t_0z
                or      byte4,00101000B
     t_0z:      testa   1h
                jz      print_bytes
                or      byte4,00000101B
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

;
exit:
cend

send
end
