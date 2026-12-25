sBegin  DATA
externW     <pStackTop,pStackMin,pStackBot>
sEnd

DefMakeNearFrame    macro   segname
;
; Call to segname&_NEARFRAME should be in following format:
;
;       call    segname&_NEARFRAME
;       db      cbLocals     (count of local bytes to be allocated on stack)
;       db      cbParams     (count of Parameter bytes to be popped off at ret)
;
;       Preserves es and cx
;
cProc   segname&_NEARFRAME,<NEAR, PUBLIC>
cBegin  nogen
        pop     bx                      ; get pointer to sizes of args and locals
        push    bp
        mov     bp,sp
        mov     dx,word ptr cs:[bx]
        inc     bx
        inc     bx                      ; bx now at real code start.
        xor     ax,ax
        mov     al,dl                   ; ax = cbLocals
        shl     ax,1

if ?CHKSTK1
        sub     ax,sp                   ; calc sp - ax = -(ax - sp)
        jae     __astkovr1
        neg     ax
        cmp     ss:[pStackTop],ax
        ja      __astkovr1
        cmp     ss:[pStackMin],ax
        jbe     segname&cs2
        mov     ss:[pStackMin],ax
segname&cs2:
        mov     sp,ax
else
        sub     sp,ax
endif
        push    si                      ; save si & di
        push    di
        xor     ax,ax                   ; clear ax again
        mov     al,dh
        shl     ax,1
        push    ax                      ; push cbParams
        call    bx                      ; call real code
                                        ; now don't use ax or dx!
        pop     cx                      ; Get #parameter bytes

        pop     di                      ; restore si & di
        pop     si
        mov     sp,bp
        pop     bp

        pop     bx                      ; Get return address
        add     sp,cx                   ; Remove paramters from stack
        jmp     bx                      ; Return to caller
cEnd    nogen

endm            ;; of DefMakeNearFrame

DefMakeFarFrame    macro   segname
;
; Call to segname&_FARFRAME should be in following format:
;
;       call    segname&_FARFRAME
;       db      cbLocals     (count of local bytes to be allocated on stack)
;       db      cbParams     (count of Parameter bytes to be popped off at ret)
;
;       Preserves cx and es
;
labelNP <PUBLIC,segname&_FARFRAMEX>
        DB      0BBh

cProc   segname&_FARFRAME,<FAR,PUBLIC>
cBegin  nogen

        mov     ax,ds                   ; gets patched by linker to mov ax,DSVAL
        nop

        pop     bx                      ; get pointer to sizes of args and locals
        mov     dx,cs:[bx]              ; get cbLocals in dl, cbParams in dh
        inc     bx
        inc     bx                      ; point at code

        inc     bp                      ; make bp odd to mark far frame
        push    bp
        mov     bp,sp
        push    ds                      ; save DS
        mov     ds,ax                   ; set up new value

        xor     ax,ax
        mov     al,dl                   ; ax = cbLocals
        shl     ax,1

if ?CHKSTK1
        sub     ax,sp                   ; calc sp - ax = -(ax - sp)
        jae     __astkovr1
        neg     ax
        cmp     ss:[pStackTop],ax
        ja      __astkovr1
        cmp     ss:[pStackMin],ax
        jbe     segname&cs1
        mov     ss:[pStackMin],ax
segname&cs1:
        mov     sp,ax
else
        sub     sp,ax
endif
        push    si                      ; save si & di
        push    di
        xor     ax,ax
        mov     al,dh
        shl     ax,1
        push    ax                      ; push cbParams
        call    bx                      ; call real code

        pop     cx                      ; Get #parameter bytes

        pop     di                      ; restore si & di
        pop     si

        sub     bp,2                    ; point bp at ds value
        mov     sp,bp                   ; now set up sp for popping
        pop     ds                      ; restore ds
        pop     bp                      ; restore bp
        dec     bp                      ; make it even again

        pop     bx                      ; Get return address
        pop     es

        add     sp,cx                   ; Remove parameter bytes from stack
        push    es                      ; Return to caller
        push    bx
        ret

cEnd    nogen

endm        ;; of DefMakeFarFrame
