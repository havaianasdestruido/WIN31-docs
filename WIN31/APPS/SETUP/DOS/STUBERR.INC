;
; Error messages for Setup exec stub.  Separated for translation.
;
; Displayed using int 21h, function 09h.  Must be terminated by '$'.
;

cr  equ 0dh
lf  equ 0ah
eos equ '$'

CmdLineTooLongErrMsg db 'Setup Error: Command line too long.',cr,lf,eos

