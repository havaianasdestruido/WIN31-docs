;***************************************************************************
;                                                                          *
;   Copyright (C) 1983,1984 by Microsoft Inc.                              *
;                                                                          *
;***************************************************************************
;
;	History -- last first
;
;	19 jun 89	------		Received from Olivetti
;
;***************************************************************************

        TITLE   Inquire - return information about mouse hardware

include kbdmouse.inc

sBegin  DATA        ; Beginning of data segment

        EXTRN       inquireData:BYTE

sEnd    DATA        ; End of data segment

sBegin  CODE        ; Beginning of code segment
assumes CS,CODE
assumes DS,DATA

;
; Inquire( pMOUSEINFO ) - copies information about the mouse hardware into
; the area pointer to by the long pointer argument.  Returns a count of the
; number of bytes copied.
;
cProc   Inquire,<PUBLIC,FAR>,<si,di>
        Parmd   pMOUSEINFO

cBegin  Inquire
        les     di,pMOUSEINFO           ; Get far pointer of destination area
        mov     si,dataOFFSET inquireData
        mov     ax,SIZE MOUSEINFO       ; Get number of bytes to move
        mov     cx,ax
        rep     movsb                   ; Move the bytes
        sub     ax,cx                   ; Return actual byte count moved
cEnd    Inquire

sEnd    CODE            ; End of code segment

END
