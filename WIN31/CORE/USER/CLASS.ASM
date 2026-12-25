;***************************************************************************
;*									    *
;*  CLASS.ASM -							            *
;*									    *
;*	Utility Routines for Window Classes      			    *
;*									    *
;****************************************************************************

	title CLASS.ASM - Utility routines for window's class
ifdef PMODE
?WIN=0
endif
include user.inc

createSeg _%SEGNAME, %SEGNAME, BYTE, PUBLIC, CODE

assumes CS,%SEGNAME
assumes ds,DATA

ExternFP <GetStockObject>
ExternFP <GetTextExtent>
ExternFP <TextOut>
ExternFP <UnlockSegment>
ExternNP <ICreateWindowEx>
ExternW  <pclsList>

sBegin DATA
sEnd DATA

sBegin %SEGNAME

;*--------------------------------------------------------------------------*
;*									    *
;*  GetClassPtrASM() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; PPCLS GetClassPtrASM(atom, hModule, fGlobal)
; ATOM atom;
; HANDLE hModule;
; BOOL   fGlobalClass;
; {
;     register PCLS pcls;
;
;     if (atom != NULL) {
;         ppcls = &pclsList;
;         while (*ppcls) {
;	      pcls = *ppcls;
;             if (pcls->atomClassName == atom &&
;		      (hModule == NULL || hModule == pcls->hModule ||
;			(fGlobalClass && (pcls->style&CS_GLOBALCLASS))))
;                break;
;             ppcls = &(pcls->pclsNext);
;         }
;         return(ppcls);
;    }
;     return(NULL);
; }

cProc GetClassPtrASM, <NEAR, PUBLIC>, <si>

ParmW atom
ParmW hModule
ParmW fGlobalClass

cBegin
	    mov     ax,atom
	    or	    ax,ax
	    jz	    GCL003
	    lea     si, pclsList
GCL000:     mov     bx, [si]
	    or	    bx,bx
	    jz	    GCL001			; requires bx == pcls
	    cmp     ax,[bx].uclsatomClassName	; common case is no match
	    je	    GCL002
GCL004:     lea     si,[bx].uclspclsNext
	    jmps    GCL000
GCL002:     mov     cx,hModule			; atom matches, now check handle
	    or	    cx,cx			; return if NULL
	    jz	    GCL001
	    cmp     cx,[bx].uclshModule
	    je      GCL001			; if handle matches return.

	    ; AX register contains the atom value and we use it when we 
	    ; finally jump to GCL004 and then to GCL000; So, don't touch it!
	    ; Use CX register instead!
	    ; Fix for Bug #4603 --SANKAR-- 10-06-89 --
	    mov     cx, fGlobalClass
	    or	    cx, cx
	    jz      GCL004			

	    mov     cx, [bx].uclsstyle
	    and     cx, CS_GLOBALCLASS
	    jz      GCL004
GCL001:
	    ; bx = pcls
	    ; si = ppcls
	    mov     ax,si
GCL003:
cEnd

;*----------------------------------------------------------------------*
;*									*
;*    CreateWindow()							*
;*									*
;*	 This jumps to CreateWindowEx() function after adjusting the 	*
;*	 stack such that a (DWORD)0 is passed as the first parameter    *
;*									*
;*	This function is kept for compatability with pre 3.0 apps	*
;*									*
;*  NOTE: Why the new parameter (dwExStyle) added to CreateWindowEx() 	*
;*	  can not be the last parameter? 				*
;*	  Because, the pointer to the last parameter			*
;*	  (lpCreateStruct) is passed as the pointer to CREATESTRUCT     *
;*	  within CreateWindowEx() code and the newly added dwExStyle	*
;*	  parameter is the last field of this structure and so it   	*
;*	  has to be the first parameter here. 				*
;*									*
;*	  Why can't we write it in C by adding one more parameter?	*
;*	  NO! It will generare 59 bytes code. The following routine     *
;*	  generates only 32 bytes and faster!				*
;*									*
;*	Added by SANKAR  on 03/21/89					*
;*									*
;*----------------------------------------------------------------------*

LabelFP <PUBLIC, ICreateWindow>
	
	mov	bx,si	; Preserve these registers
	mov	dx,di

	mov	si,sp	; source = top of stack

	push	ax
	push	ax

	mov	di,sp	; dest = top of stack - room for exStyle

	push	ds	; preserve DS

	push	ss	; es = ds = ss
	pop	ds
	push	ss
	pop	es

	; ensure an even number of bytes to copy
	errnz   <((size CREATESTRUCT)-((size CREATESTRUCT)/2*2))>

	cld
	mov	cx, (size CREATESTRUCT)/2
	rep	movsw

	xor	ax,ax	; Push the Extended Style (NULL)
	stosw
	stosw

	pop	ds	; restore DS

	mov	si,bx
	mov	di,dx
	jmp  	ICreateWindowEx

sEnd %SEGNAME

end
