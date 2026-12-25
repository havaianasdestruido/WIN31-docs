_TEXT segment para public 'CODE'

	assume  cs:_TEXT,ds:nothing

;****************************************************************************
;
;  This routine calls the logo code that was appended to this
;  file by the install program.   The logo file is ORG'ed at
;  zero.  Its first 4 bytes are 'LOGO' followed by the far
;  procedure to put up the logo.
;
;****************************************************************************

public  Restore, Logo, LogoSignature
Restore:
	mov     di,4+3                  ; address of restore procedure
Logo:
	mov     di,4+0                  ; address of logo procedure
	push    ds
	push    es
	;
	; Compute the segment addr of LogoSignatue
	;
	mov     si,cs
	mov     ax, offset LogoSignature
	mov     cl,4
	shr     ax,cl
	add     si,ax
	mov     ds,si

	xor     ax,ax                   ; return zero memory used
	xor     si,si                   ; point at signature
	cmp     word ptr [si],'OL'
	jnz     lgo1
	cmp     word ptr [si+2],'OG'
	jnz     lgo1

	mov     ax, offset lgo1
	push    cs
	push    ax                      ; create return address

	push    ds
	push    di
	retf                            ; call the logo code

lgo1:   pop     es
	pop     ds
	ret

ALIGN   16      ; Force LogoSignature to be segment aligned!
LogoSignature:
;
;   Logo file starts here, NOTE this must be the end of the file!
;

_TEXT ends

end
