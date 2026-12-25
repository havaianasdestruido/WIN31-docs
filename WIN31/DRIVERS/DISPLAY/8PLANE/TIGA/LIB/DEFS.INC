;------------------------------------------------------------------------;
;  MS-Windows Driver      Copyright (c) 1988,1991 Texas Instruments, Inc ;
;------------------------------------------------------------------------;
;  FILE: DEFS.INC                                                        ;
;                                                                        ;
;  This module contains includes for Windows AI                          ;
;------------------------------------------------------------------------;
; 01/15/90                                                               ;
; 05/21/91      Added support for Interrupt Boards              MAD      ;
;------------------------------------------------------------------------;
Tiga20	equ	1
;
;   Interrupt level equates
;
DEFAULT_LEVEL   equ     0007Fh          ; Default interrupt level
INTLEVEL_OP     equ     2               ; TIGA environment variable option
                                        ; for interrupt level
EOI             Equ     020h            ; Non-Specific EOI 
IMR_1           Equ     021h            ; IO Addr. of Int Cont 1 mask register
IMR_2           Equ     0A1h            ; IO Addr. of Int Cont 2 mask register
INT0_MASK       Equ     0FFFEh          ; Mask for interrupt level 0
OCR_1           Equ     020h            ; IO Addr. of Int Cont 1 output control
OCR_2           Equ     0A0h            ; IO Addr. of Int Cont 2 output control
SPECIFIC_EOI_OP Equ     060h            ; Specific EOI for level 0 

ISRTable        Struc                   ;  Define the ISR table
CD_ISR          Dd      ?
CD_ISR_Level    Dw      ?
ISRTable        Ends

IO_Wait         Macro   Count
        Rept    Count
                jmp     $+2
        Endm
                Endm

PROT_FLAG       equ     1
CODE32_FLAG     equ     2

SegTable        Struc                   ;  Define the Segment table
processor_mode  Dw      0               ;  0 = Real Mode;  1 = Protected
segment_oems    Dw      ?
if	Tiga20
reserved	dw	?
endif
segment_oems2   Dw      ?
if	Tiga20
reserved2	dw	?
endif
segment_datas   Dw      ?
segment_alias   Dw      ?
selector_oems   Dw      ?
selector_oems2	Dw	?
selector_datas  Dw      ?
selector_alias  Dw      ?
current_oems    Dw      ?
current_oems2	Dw	?
current_datas   Dw      ?
current_alias   Dw      ?
env_selector    DD      ?
SegTable        Ends

