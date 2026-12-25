;
;   Some stuff to simplify fast entry and exit to some functions
;

SHIFTER macro myname

    cProc &myname,<PUBLIC>
    cBegin <nogen>

    pop     bx
    pop     es

    pop     cx
    pop     ax
    pop     dx

    push    es
    push    bx

endm
