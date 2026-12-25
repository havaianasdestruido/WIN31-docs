memM = 1        ;Medium Model
?WIN = 0        ;No windows prolog / epilog code (std epilog / prolog).
?PLM = 0        ;CPROC calling convention. NOT pascal

include	cmacros.inc	;* must be version 2.09 or higher
     name     QEMMPat

.286

; First function number (AH) to try to use
QOS_MEMMGR_PREFERRED_ID   equ       0d2h

; Subfunctions (AL) for external driver interface

QOS_MEMMGR_FIND_API       equ       00h
QOS_MEMMGR_CHECK_TYPE     equ       01h

; Signature to check for presence (subfunc 0)
QOS_MEMMGR_BX_SIG         equ       'QD'
QOS_MEMMGR_CX_SIG         equ       'ME'
QOS_MEMMGR_DX_SIG         equ       'M0'

; Signature to respond to check for presence (subfunc 0)
QOS_MEMMGR_BX_RESPONSE    equ       'ME'
QOS_MEMMGR_CX_RESPONSE    equ       'MD'
QOS_MEMMGR_DX_RESPONSE    equ       'VR'

; Signature to check for QEMM (subfunc 1)
QEMM_BX_SIG               equ       'QE'
QEMM_CX_SIG               equ       'MM'
QEMM_DX_SIG               equ       '42'

; Response from QEMM (subfunc 1)
QEMM_BX_RESPONSE          equ       'OK'
; Returns in ES:DI the function entry point

QEMM_GET_VERSION     equ     3
     ; Returns AX = version (in hex)
     ;         BX = version (as of version 1.2?)

sBegin DATA

QOSMemMgrID      db 0     ; Patch to D2 if you want to avoid the
                          ;   weird available function searching
QEMMInternalCall dd 0     ; Address of far routine which handles
                          ;   internal calls to QEMM
sEnd DATA

sBegin  CODE
        assumes CS,CODE
        assumes DS,DATA
        assumes SS,DATA

cProc GetQEMMVersion, <FAR, PUBLIC>

cBegin GetQEMMVersion
     ; -------------------------------
     ; |  Returns:   AH = QEMM major version # (or 0)
     ; |             AL = QEMM minor version # (in BCD)
     ; -------------------------------
     mov     ax,352fh
     int     21h
     mov     cx,es
     jcxz    gqv_noqemm
     mov     ah,QOSMemMgrID
     test    ah,ah
     jnz     short gqv_check_id
     mov     ah,QOS_MEMMGR_PREFERRED_ID  ; Else, check for a usable id

gqv_check_id:
     mov     al,QOS_MEMMGR_FIND_API

gqv_try_next:
     mov     bx,QOS_MEMMGR_BX_SIG
     mov     cx,QOS_MEMMGR_CX_SIG
     mov     dx,QOS_MEMMGR_DX_SIG
     push    ax
     push    ds
     int     2Fh
     mov     di,ax
     and     di,0FFh                     ; And off high byte
     pop     ds
     pop     ax
     jz      short gqv_noqemm            ; If no one responded, there is no one
     cmp     di,0FFh                     ; Someone responded incorrectly?
     jne     short gqv_bump_func         ; If so, cannot use this func
     cmp     bx,QOS_MEMMGR_BX_RESPONSE   ; Signature matches?
     jne     short gqv_bump_func
     cmp     cx,QOS_MEMMGR_CX_RESPONSE
     jne     short gqv_bump_func
     cmp     dx,QOS_MEMMGR_DX_RESPONSE
     je      short gqv_check_qemm        ; Use it if so

gqv_bump_func:
     cmp     QOSMemMgrID,0               ; This func was forced by user?
     jne     short gqv_noqemm            ; If so, there is no one
     inc     ah                          ; Bump func byte
     jnz     short gqv_check_done        ; Jump if not yet wrapped
     mov     ah,0C0h                     ; Wrap down to 0C0h

gqv_check_done:
     cmp     ah,QOS_MEMMGR_PREFERRED_ID  ; Wrapped back to start?
     jne     short gqv_try_next          ; If not, try this func

gqv_noqemm:                              ; No one to cascade to, so set to IRET
     xor     ax,ax                       ; Else, no func available for XDMEM
     jmp     gqv_exit

gqv_check_qemm:
     mov     al,QOS_MEMMGR_CHECK_TYPE
     mov     bx,QEMM_BX_SIG
     mov     cx,QEMM_CX_SIG
     mov     dx,QEMM_DX_SIG
     int     2Fh
     cmp     bx,QEMM_BX_RESPONSE
     jne     short gqv_noqemm
     mov     word ptr QEMMInternalCall+2,es
     mov     word ptr QEMMInternalCall,di
     mov     bx,100h                     ; Prime BX for QEMM 1.00
     mov     ah,QEMM_GET_VERSION
     call    QEMMInternalCall            ; Rets:  BX = version
     xchg    ax,bx                       ; Version -> AX

gqv_exit:

cEnd GetQEMMVersion

sEnd CODE

end
