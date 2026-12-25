;
; VERSTUB.ASM - Windows Version program
;
; History:
;     03/08/89 Toddla	  Created
;

include cmacros.inc

WVERSION = 1003h
FVERSION = 0001h

stubstack segment stack
        dw      80h dup (?)
stubstack ends

sBegin  CODE
assumes CS,CODE

VERSTUB PROC	NEAR
	;   Format of the WINVER.EXE file
	;
	;   The format of the following is assumed by the DOS setup program
	;   the exe entry point must point to
	;
	;	jmp near XXXX
	;	DW	 XXXX	Windows version LOBYTE = major version
	;					HIBYTE = minor version
	;	DW	 XXXX	0 - Debug version, 1 - Retail version
        ;                       Z - enabler/demo , A - Windows 3.00a.
	;
	jmp	ws1
	DW	WVERSION
	DW	FVERSION
vertext:
	DB	'Windows Version 3.10',13,10,'$'
; extra space for internationalization
	DB	'                                        '

ws1:	mov	dx,OFFSET vertext
        push    cs
        pop     ds          ; DS:DX -> error message
        mov     ah,9        ; Print error message
        int     21h
        mov     ax,4C01h    ; Terminate program, exit code = 1
        int     21h
VERSTUB ENDP

sEnd

END VERSTUB
