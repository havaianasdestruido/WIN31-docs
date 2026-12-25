;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: PRINT_HE.INC                                                    ;
;                                                                        ;
;------------------------------------------------------------------------;
; 09/26/89                                                               ;
;------------------------------------------------------------------------;
hex     proc    near

        push    bx
        push    cx

        mov     bx,ax
        mov     ah,0eh
        mov     cl,4
        mov     ch,0fh

        mov     al,61   ;=
        int     10h

        mov     al,bh
        shr     al,cl
        call    outp

        mov     al,bh
        and     al,ch
        call    outp

        mov     al,bl
        shr     al,cl
        call    outp
        
        mov     al,bl
        and     al,ch
        call    outp

        mov     al,104
        int     10h

        pop     cx
        pop     bx

        ret
hex     endp

outp:
        add     al,48
        cmp     al,57
        jle     @F
        add     al,7
@@:
        int     10h
        ret
