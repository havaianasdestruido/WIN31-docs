
	DOSSEG
	.MODEL SMALL
	.STACK 100h

	.CODE
.386

	INCLUDE INT2FAPI.INC

	ASSUME DS:_TEXT

ActualInt2f	dd	?  
lpXms		dd	?
InstData Win386_Startup_Info_Struc <>
RefDataArray label DWORD

	dd	200 dup (0)

InstDataList	label byte

	dw	0
	dw	0c800h
	dw	10h

	dw	0
	dw	0d000h
	dw	10h

	dw	0
	dw	0d600h
	dw	10h

	dd	0

AddlInstList  label byte

	dw	0
	dw	0d400h
	dw	10H

	dd	0
 
start	PROC NEAR

	push	cs
	pop	ds

; hook INT 2Fh.

	mov	ax,352fh		
	int	21h			;es:bx -> current vector
	mov	word ptr [ActualInt2f],bx
	mov	word ptr [ActualInt2f+2],es

	lea	dx,Int2fISR		;ds:dx -> new vector
	mov	ax,252fh
	int	21h

; get a pointer to the name of the load file in the environment seg.

	mov	ah,62h
	int	21h			;bx -> psp
	mov	es,bx
	mov	bx,2ch			;environment segment
	mov	es,es:[bx]		
	xor	di,di
	mov	cx,-1			;big number
	xor	al,al			;search for a null
	cld				
@@:
	repne	scasb			;get past one null and stop
	cmp	byte ptr es:[di],0	;another null
	jnz	@b			;no.
	add	di,3			;skip the word before the name.

; prepare part of the instance data list. Stuff in pointer to the file name
; and refernce data 

	lea	si,InstData
	mov	word ptr [si].SIS_Version,3
	mov	word ptr [si].SIS_Virt_Dev_File_Ptr,di
	mov	word ptr [si][2].SIS_Virt_Dev_File_Ptr,es
	lea	di,RefDataArray

; convert DS:DI into a linear address.

	mov	dx,ds		   
	movzx	ebx,dx
	shl	ebx,4
	movzx	eax,di
	add	ebx,eax

	mov	[si].SIS_Reference_Data,ebx

; stuff in pointer to instance data


	lea	di,InstDataList
	mov	word ptr [si].SIS_Instance_Data_Ptr,di
	mov	word ptr [si][2].SIS_Instance_Data_Ptr,ds


; get the address of XMS handler.

	mov	ax,4310h
	int	2fh
	mov	word ptr [lpXms],bx
	mov	word ptr [lpXms+2],es

; allocate 68K of memory.

	mov	ah,09h
	mov	dx,68
	call	[lpXms]

; lock the memory and get it's address.

	mov	ah,0ch
	call	[lpXms]

; allign to 4K boundary (round up if needed)

	movzx	eax,dx
	shl	eax,16
	mov	ax,bx
	add	eax,4095
	and	eax, not 4095

; convert into a page number.

	movzx	eax,dx
	shl	eax,16
	mov	ax,bx
	shr	eax,12

; stuff it in the RefDataArray

	push	ds
	pop	es
	push	eax
	lea	di,RefDataArray

; get the address of the DeviceHeader chain start and stuff it in.

	push	es
	push	ebx
	mov	ah,52h
	int	21h			;es:bx has the SYSVAR address
	add	bx,22h			;es:bx has start of device header
	xor	eax,eax
	mov	ax,es
	shl	eax,4
	and	ebx,0ffffh
	add	eax,ebx
	pop	ebx
	pop	es
	stosd

; stuff in a linear pointer to the additional instance data list

	xor	eax,eax
	lea	eax,AddlInstList

; convert DS:DI into a linear address.

	mov	dx,ds		   
	movzx	ebx,dx
	shl	ebx,4
	add	eax,ebx
	stosd

; stuff in start page no.

	mov	eax,0C8H			;start UMB page
	stosd
	pop	eax				;get phys page number
	mov	ecx,16				;number of pages to do

MakeMapLoop:

	stosd					;page number
	inc	eax				;next page number
	loop	MakeMapLoop

; T&SR.

	lea	dx,RoutineEnd
	shr	dx,4
	add	dx,50h
	mov	ax,3100h
	int	21h

	nop
	nop
	nop

; now have the INT 2FH hook.


Int2fISR proc far

	cmp	ax,1605h
	jnz	@f
	int	1
	push	di
	lea	di,InstData
	mov	word ptr cs:[di].SIS_Next_Ptr,bx
	mov	word ptr cs:[di][2].SIS_Next_Ptr,es
	pop	di
	push	cs
	pop	es
	lea	bx,InstData
@@:
	jmp	cs:[ActualInt2f]

Int2fISR endp

RoutineEnd label byte

start ENDP


	end start
