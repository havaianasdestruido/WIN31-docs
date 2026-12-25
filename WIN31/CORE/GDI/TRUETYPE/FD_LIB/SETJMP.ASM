        TITLE   setjmp - set and do long jump
;***
;setjmp.asm - set and do a long jump
;
;	Copyright (c) 1985-1987, Microsoft Corporation.  All rights reserved.
;
;Purpose:
;       defines fs_setjmp() and fs_longjmp() - set a do a long jump.
;	Stores machine state in a user-supplied buffer to set a jump
;	and then retores that state to perform a long jump.
;
;	format of the buffer 'env':
;		-----------
;		|    bp   |	env+0
;		-----------
;		|    di   |	env+2
;		-----------
;		|    si   |	env+4
;		-----------
;		|    sp   |	env+6
;		-----------
;		| retaddr |	env+8
;		-----------
;		| retaddr |	env+10
;		-----------
;		|    ds   |	env+12
;		-----------
;
;       Calling fs_longjmp(env,val); will generate a return of val to
;       the last call of fs_setjmp(env) by restoring sp, bp, pc, and
;	other regs from buffer 'env' and doing a return. If val
;	is 0, 1 is returned; else val is returned.
;
;*******************************************************************************

ifdef   M_I386

        .386

_TEXT32 SEGMENT USE32 PUBLIC 'CODE'

	OFFBP	=	0
        OFFBX   =       OFFBP + 4               ; 386 / save ebx
        OFFDI   =       OFFBX + 4
        OFFSI   =       OFFDI + 4
        OFFSP   =       OFFSI + 4
        OFFRET  =       OFFSP + 4

        CPSIZE  equ 4
        DPSIZE  equ 4

page
;***
;int fs_setjmp(env) - save the current stack environment
;
;Purpose:
;       Saves the current stack environment in env so that fs_longjmp
;	can jump back here at some later time.
;
;Entry:
;	jmp_buf env - buffer to save stack environment in
;
;Exit:
;	returns 0 after setting a jump point (saving environment)
;       if returns as a result of fs_longjmp call, returns value that
;       that fs_longjmp passed (1 if fs_longjmp passed 0).
;
;Uses:
;
;Exceptions:
;
;*******************************************************************************

        assume cs: FLAT
        assume ds: nothing

        public _fs_setjmp
_fs_setjmp proc
				; remember where we are now, so we can
				; come back later if we have to

	mov	eax,ebp 	; save bp
	mov	ebp,esp

	mov	edx,[ebp+CPSIZE]; dx=pointer to env

	mov	[edx+OFFBP],eax ; save bp
	mov	[edx+OFFBX],ebx ; save bx
	mov	[edx+OFFDI],edi ; save di
	mov	[edx+OFFSI],esi ; save si
	mov	[edx+OFFSP],esp ; save sp
	mov	ecx,[ebp]
	mov	[edx+OFFRET],ecx; save ret addr

	mov	ebp,eax 	; restore bp
	xor	eax,eax 	; return 0

	ret

_fs_setjmp endp


page
;***
;fs_longjmp(env, val) - Do a long jump
;
;Purpose:
;       Restores the stack environment set by fs_setjmp(), thereby transfering
;       control to the point at which fs_setjmp() was called.  The specified
;       value will be returned by the fs_setjmp() call.
;
;Entry:
;	jmp_buf env - buffer environment was previously stored in
;       int val - value fs_setjmp() returns (0 will be returned as 1)
;
;Exit:
;	Routine does not exit - transfers control to place where
;       fs_setjmp() was called.
;
;Uses:
;
;Exceptions:
;
;*******************************************************************************

        public  _fs_longjmp
_fs_longjmp proc

	mov	ebp,esp
	mov	eax,[ebp+CPSIZE+DPSIZE]
				; return value; get it before we lose bp
	or	eax,eax 	; see if arg is 0; if so, return 1
	jnz	short not0	; return value != 0, so return it
	inc	eax		; set ax to 1
not0:

	mov	edx,[ebp+CPSIZE]; ds:<bx|dx>=pointer to env
	mov	ebx,[edx+OFFBX] ; restore bx
	mov	edi,[edx+OFFDI] ; restore di
	mov	esi,[edx+OFFSI] ; restore si
	mov	esp,[edx+OFFSP] ; restore sp
	mov	ebp,esp 	; ...to get into the old stack frame
	mov	ecx,[edx+OFFRET]; ret addr
	mov	[ebp],ecx	;   restored
	mov	ebp,[edx+OFFBP]; restore bp

; now everything is completely set up for a return to the old context

	ret

_fs_longjmp endp

_TEXT32 ENDS
;
;   16 bit code
;

else

ifdef   WINDOWS
  SEG_TEXT_NAME equ _TEXT_T2
  SEG_DATA_NAME equ _DATA_T2
  CLASS_DATA    equ 'FAR_DATA'
else
  SEG_TEXT_NAME equ _TEXT
  SEG_DATA_NAME equ _DATA
  CLASS_DATA    equ 'DATA'
endif

OFFBP	=	0
OFFDI	=	2
OFFSI	=	4
OFFSP	=	6
OFFRET	=	8
OFFRET2	=	10
OFFDS	=	12

SEG_TEXT_NAME segment word public 'CODE'

            assume cs:SEG_TEXT_NAME
            assume ds:nothing
            assume es:nothing
page
;***
;int fs_setjmp(env) - save the current stack environment
;
;Purpose:
;       Saves the current stack environment in env so that fs_longjmp
;	can jump back here at some later time.
;
;Entry:
;	jmp_buf env - buffer to save stack environment in
;
;Exit:
;	returns 0 after setting a jump point (saving environment)
;       if returns as a result of fs_longjmp call, returns value that
;       that fs_longjmp passed (1 if fs_longjmp passed 0).
;
;Uses:
;
;Exceptions:
;
;*******************************************************************************

ifdef       memL

@fs_setjmp  proc far public

        pop     dx              ;ret addr offset
        pop     cx              ;ret addr segment
        pop     bx
        pop     es              ; &env
                                ; es:bx=pointer to env
        mov     es:[bx+OFFBP],bp   ; save bp
        mov     es:[bx+OFFDI],di   ; save di
        mov     es:[bx+OFFSI],si   ; save si
        mov     es:[bx+OFFSP],sp   ; save sp
        mov     es:[bx+OFFRET],dx  ; save ret addr offset
        mov     es:[bx+OFFRET2],cx ; save ret addr segment
        mov     es:[bx+OFFDS],ds   ; save ds
        xor     ax, ax

        push    cx
        push    dx
        ret

@fs_setjmp endp

else

@fs_setjmp  proc near public
				; ds:bx=pointer to env
        mov     [bx+OFFBP],bp   ; save bp
	mov	[bx+OFFDI],di	; save di
	mov	[bx+OFFSI],si	; save si
        pop     dx              ; ret addr
	mov	[bx+OFFSP],sp	; save sp
        mov     [bx+OFFRET],dx  ; save ret addr
        xor     ax, ax
        jmp     dx

@fs_setjmp endp

endif

page
;***
;fs_longjmp(env, val) - Do a long jump
;
;Purpose:
;       Restores the stack environment set by fs_setjmp(), thereby transfering
;       control to the point at which fs_setjmp() was called.  The specified
;       value will be returned by the fs_setjmp() call.
;
;Entry:
;	jmp_buf env - buffer environment was previously stored in
;       int val - value fs_setjmp() returns (0 will be returned as 1)
;
;Exit:
;	Routine does not exit - transfers control to place where
;       fs_setjmp() was called.
;
;Uses:
;
;Exceptions:
;
;*******************************************************************************

ifdef       memL

@fs_longjmp proc far public

        pop     dx              ; ret adr offset
        pop     dx              ; ret adr segment
        pop     bx              ;
        pop     es              ; &env

	or	ax,ax		; see if arg is 0; if so, return 1
	jnz	not0		; return value != 0, so return it
	inc	ax		; set ax to 1
not0:
        mov     di,es:[bx+OFFDI]   ; restore di
        mov     si,es:[bx+OFFSI]   ; restore si
        mov     bp,es:[bx+OFFBP]   ; restore bp
        mov     sp,es:[bx+OFFSP]   ; restore sp
        mov     ds,es:[bx+OFFDS]   ; restore sp
        push    es:[bx+OFFRET2] ; ret addr
        push    es:[bx+OFFRET]  ; ret addr

; now everything is completely set up for a return to the old context

        ret
@fs_longjmp endp

else

@fs_longjmp proc near public

	or	ax,ax		; see if arg is 0; if so, return 1
	jnz	not0		; return value != 0, so return it
	inc	ax		; set ax to 1
not0:
	mov	di,[bx+OFFDI]	; restore di
	mov	si,[bx+OFFSI]	; restore si
	mov	bp,[bx+OFFBP]	; restore bp
	mov	sp,[bx+OFFSP]	; restore sp
        mov     dx,[bx+OFFRET]  ; ret addr

; now everything is completely set up for a return to the old context

        jmp     dx
@fs_longjmp endp

endif

SEG_TEXT_NAME    ENDS

endif

	end
