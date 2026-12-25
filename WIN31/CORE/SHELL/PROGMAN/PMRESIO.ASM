;****************************************************************************
;*									    *
;*  PMRESIO.ASM -							    *
;*									    *
;*	Resource I/O Routines for Icon Extraction			    *
;*									    *
;****************************************************************************

; NOTE: The following routines are directly lifted from RESAUX.ASM of
;	KERNEL. SimpleFindResource() is a slightly modified version of
;	FindResource().

?PLM = 1
?WIN = 1
memS = 1

SWAPPRO = 0

include cmacros.inc
include newexe.inc


;=============================================================================

createSeg _%SEGNAME, %SEGNAME, WORD, PUBLIC, CODE

sBegin %SEGNAME

assumes CS,%SEGNAME
assumes DS,DATA


;-----------------------------------------------------------------------;
; SimpleFindResource							;
; 									;
; Returns a near pointer (into the module database) to the resource	;
; description structure.						;
;									;
; Note that the string pointed to can be the resource ID.  In this	;
; case the string should have the form #ID.				;
;									;
; If the seg of pointer = 0, then the offset is	taken as the ID.	;
;									;
; Arguments:								;
;	char far *lpResTable						;
;	char far *lpszName						;
;	char far *lpszType						;
; 									;
; Returns:								;
;	AX = near pointer to resource description structure.		;
;									;
; Error Returns:							;
;	AX = 0								;
;									;
; Registers Preserved:							;
;	DI,SI,DS							;
;									;
; Registers Destroyed:							;
;	BX,CX,DX,ES							;
;									;
; Calls:								;
;	GetResOrd							;
;	CmpResStr							;
;									;
; History:								;
; 									;
;  Tue Jan 01, 1980 10:00:15p  -by-  David N. Weise   [davidw]          ;
; ReWrote it from C into assembly and added this nifty comment block.	;
;  									;
;  April 21, 1989  Modified this to take a pointer to the resTable 	;
;  instead of an Instance Handle. -by- Sankar.	      [SANKAR]		;
;-----------------------------------------------------------------------;

cProc SimpleFindResource,<PUBLIC,NEAR>, <DI, SI, DS>

	parmW	fh
	parmD	lpResTable
	parmD	lpszName
	parmD	lpszType
	localW	typeord
	localW	nameord

cBegin
	lds	si, lpResTable

	mov	ax,off_lpszType
	mov	typeord,ax
	mov	ax,off_lpszName
	mov	nameord,ax

; First find the resource type.

	lea	di,[si].SIZE new_rsrc	; DS:DI = pType
fr_type_loop:
	mov	cx,[di].rt_id
	jcxz	fr_error_ret
	mov	ax,typeord
	cmp	ax,cx
	jz	fr_found_type

fr_next_type:
	mov	ax,[di].rt_nres
	mov	cx,SIZE rsrc_nameinfo
	mul	cx
	add	ax,SIZE rsrc_typeinfo
	add	di,ax
	jmp	fr_type_loop
fr_found_type:

; Now find the resource name.

	mov	cx,[di].rt_nres
	lea	di,[di].SIZE rsrc_typeinfo	; DS:DI = pName
fr_name_loop:
	mov	bx,nameord
	mov	ax,[di].rn_id
	cmp	ax,bx
	jz	fr_found_name

fr_next_name:
	add	di,SIZE rsrc_nameinfo
	loop	fr_name_loop

fr_error_ret:
	xor	ax,ax
	xor	dx,dx
	jz	fr_ret

fr_found_name:
	mov	ax,di
	mov	dx,ds
fr_ret:
cEnd

sEnd %SEGNAME

end
