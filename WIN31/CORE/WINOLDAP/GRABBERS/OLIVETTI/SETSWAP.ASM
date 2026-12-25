
                page    ,132
                %out    SetSwapDrive
                name    SETSWAP
                title   Copyright (c) Hewlett-Packard Co. 1985-1987


_TEXT           segment byte    public  'CODE'
                assume  cs:_TEXT
ifdef   OLIVETTI
                .xlist
                include dc.inc                  ; 080389, msu
                include fileio.inc              ; 080389, msu
                .list

                extrn   DC:byte
                extrn   AX2Hex:near

                public  MakeTempFile
                public  fGotSwapPath
endif
                public  SetSwapDrive
ifdef   OLIVETTI
FALSE           =       0
TRUE            =       1
MAX_PATHLEN     =       64
NOSWAPDRIVE     =       0FFh
RETRY_COUNT     =       3

HexDigits       db      '0123456789ABCDEF'

fGotSwapPath    db      FALSE
endif


                subttl  SetSwapDrive


;
; SetSwapDrive - allows Winoldap to give grabber the current swap drive letter
;
;       The next SaveScreen call following this call will use the given swap
;       drive letter to open the swapfile, if needed.  Failure to call this
;       function at least once before SaveScreen may result in a failure to
;       context switch.  This is stored as a static value, and need not be set
;       before every call to SaveScreen.  If it is known that the swap drive
;       will remain constant for the 'life' of the grabber instance, then it
;       is recommended that this call be done once, after Winoldap's decision
;       to allow context switching has been made.
;
; ENTRY
;       bl      =   ASCII drive letter for swap ('A', or 'B', or 'C', ...)
;                   0FFh if no swap drive available
;
;       es:di   ->  d:\path\fname template for Windows temp file format
;       ds      =   cs
; EXIT
;       none
; USES
;       ax, bx, flags
;
SetSwapDrive    proc    near
;;--------------------------------------------------------------------
                assume  ds:_TEXT

                pushf
                push    ax
                push    bx
                push    cx
                push    dx
                push    si
                push    di
                push    ds
                push    es

                cmp     bl,NOSWAPDRIVE
                je      ssdX

                call    StrLen
                cmp     cx,MAX_PATHLEN - 1
                ja      ssdX

                push    cx
                mov     ax,es
                mov     ds,ax                   ;ds = seg pathname
                assume  ds:nothing
                mov     si,di
                mov     ax,cs
                mov     es,ax                   ;es = cs
                mov     di,offset DC.dcSwapPath
                cld
                rep     movsb
                pop     cx

                std
                mov     al,'~'
                repnz   scasb
                add     di,2
                cld
                mov     ax,"ED"
                stosw
                mov     al,"B"
                stosb
                mov     cs:[DC.dcFileNum],di
                mov     cs:[fGotSwapPath],TRUE
ssdX:
                pop     es
                pop     ds
                pop     di
                pop     si
                pop     dx
                pop     cx
                pop     bx
                pop     ax
                popf
;;--------------------------------------------------------------------
                ret                             ;nop for these grabbers
SetSwapDrive    endp


;;--------------------------------------------------------------------
;
; MakeTempFile - build and open a Windows compatible temporary filename
;
; ENTRY
;       ds:si   -> numeric part of filename to patch for randomness
;       ds:dx   -> beginning of pathname
; EXIT
;       nc      =  success
;               bx      =  handle to new file
;       cy      =  failure
;               ax      =  error code
;
; USES
;       ax, bx, flags
;
MakeTempFile    proc    near
                assume  ds:_TEXT
                cmp     [fGotSwapPath],TRUE             ;if SetSwapDrive got called,
                je      mtfGo                           ;  proceed
                stc
                ret
mtfGo:
                push    cx
                mov     cx,RETRY_COUNT
mtfChkOpen:
                push    cx
                push    dx
                mov     ah,02Ch
                int     021h                            ;get time
                mov     ax,dx                           ;ax=minutes:seconds
                mov     bx,offset HexDigits
                call    AX2Hex                          ;patch fname for randomness
                pop     dx
                pop     cx
                mov     al,FAC_READWRITE                ;file access code
                OpenFile                                ;if file doesn't exist,
                jc      mtfCreate                       ;  we may create it

                mov     bx,ax
                CloseFile                               ;else close it and
                loop    mtfChkOpen                      ;  try another
                stc
                jmp short mtfX
mtfCreate:
                mov     cx,FA_NORMAL                    ;file attribute
                CreateFile
                xchg    ax,bx
mtfX:
                pop     cx
                ret
MakeTempFile    endp

                subttl  StrLen
                page


;
; StrLen - get length of string
;
; ENTRY
;       es:di   -> ASCIIZ string
; EXIT
;       cx      =  length of string in bytes, not including NULL at end
; USES
;       cx
;
StrLen          proc    near
                pushf
                push    ax
                push    di

                cld
                xor     al,al
                mov     cx,0FFFFh
                repne   scasb
                inc     cx
                inc     cx
                neg     cx

                pop     di
                pop     ax
                popf
                ret
StrLen          endp
;;--------------------------------------------------------------------

_TEXT           ends
                end

