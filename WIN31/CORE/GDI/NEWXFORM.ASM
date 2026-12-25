	Title	More Transform Manager Stuff
	%out	newxform
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: newxform.asm
;
; Brief Description: More Transform Manager Stuff.
;
; Created:
; Author:
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; A general description of how the module is used goes here.
;
; Additional information such as restrictions, limitations, or special
; algorithms used if they are externally visible or effect proper use
; of the module.
;-----------------------------------------------------------------------;


	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdiobj.inc
	include gditype.inc
	include gdixform.inc
	include gdidc.inc
	include gdiinfo.inc
	include gdimeta.inc
	.list


	ExternFP GetWindowOrg
	ExternFP GetViewportOrg
	ExternFP GetWindowExt
	ExternFP GetViewportExt
	ExternFP CheckMetaFile


setlbl	TEXT				;pass the segment name to the label

sBegin	code
assumes cs,code
assumes ds,data
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL WordSet(HDC,short)
; HDC	hDC;
; short value;
;
; WordSet takes the given word parameter and stuffs it into
; the DC at the given offset.  No error checking is performed
; on the value.  For these values, not to much will go wrong
; if the user passes in a bogus value.
;
; No error checking will be performed on the given value.
;
; Entry: CX = metafile magic number.
;	 DL = offset of word to set.
;
; Return: AX = old value.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	WordSet,<FAR,PUBLIC,LOADDS>,<si>

	parmw	hDC			;hDC
	parmw	value			;Value to set
;;;	LocalB	MetaNumber		;Metafile magic number (CX)
	LocalB	SetIndex		;Index to word to set (dl)

cBegin
	mov	SetIndex,dl		;ParmR
        push    cx

	GDIRequestSem
	Valid?	hDC,exitWordSet,OBJ_DC,OBJ_METAFILE
        mov     si,bx
	TAltMetaFile? hDC,cx,exitWordSet

	xor	ch,ch
	mov	cl,SetIndex
	add	si,cx			;--> item to set/get
	mov	ax,value		;Set value
	xchg	ax,word ptr [si]	;  and get the old value

lbl exitWordSet
	GDIClearSem

        pop     cx
        cmp     cx,METASETTEXTALIGN
        jne     exit
        push    ss                      ; fix for turbo pascal
        pop     es
exit:
cEnd
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetROP2(HDC,short)
; HDC	hDC;
; short value;
;
; SetRop2 also cantains a entry point for other set routines
; which take a DC and a word value to set.  Since no error
; checking takes place on the values, some space can be saved
; by having the other routines jump to this routine to
; store the value in the DC and get the old value.
;
; No error checking will be performed on the given value.
;
; Return: AX = old mode.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetROP2,<FAR,PUBLIC,LOADDS>

;	parmw	hDC
;	parmw	value

cBegin	<nogen>

	mov	cx,METASETROP2		;Set metafile magic number
	mov	dl,phDrwMode.Rop2	;Set index of word to set
	jmp	WordSet 		;Go set the word

cEnd	<nogen>

ifndef	 GDI_TEXTALIGN
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetTextAlign(HDC,short)
; HDC	hDC;
; short value;
;
; Set the flags for TextOut alignment.
; No error checking will be performed on the given value.
;
; Return: AX = old mode.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetTextAlign,<FAR,PUBLIC,LOADDS>

;	parmw	hDC
;	parmw	value

cBegin	<nogen>

	mov	cx,METASETTEXTALIGN	;Set metafile magic number
	mov	dl,dcTextAlign		;Set index of word to set
	jmp	WordSet 		;Go set the word

cEnd	<nogen>
endif
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetPolyFillMode(HDC,short)
; HDC	hDC;
; short value;
;
; Set the Polygon Filling Mode.
; No error checking will be perfomed on the given value.
;
; Return: AX = old mode.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetPolyFillMode,<FAR,PUBLIC,LOADDS>

;	parmw	hDC
;	parmw	value

cBegin	<nogen>

	mov	cx,METASETPOLYFILLMODE	;Set metafile magic number
	mov	dl,PolyFillMode 	;Set index of word to set
	jmp	WordSet 		;Go set the word

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetStretchBltMode(HDC,short)
; HDC	hDC;
; short value;
;
; Set the StretchBlt Mode.
; No error checking will beperformed on the given value.
;
; Return: AX = old mode.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetStretchBltMode,<FAR,PUBLIC,LOADDS>

;	parmw	hDC
;	parmw	value

cBegin	<nogen>

	mov	cx,METASETSTRETCHBLTMODE;Set metafile magic number
	mov	dl,StretchBltMode	;Set index of word to set
	jmp	WordSet 		;Go set the word

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetBkMode(HDC,short)
; HDC	hDC;
; short value;
;
; Set the Background Mode.
; No error checking will be performed on the given value.
;
; Return: AX = old mode.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetBkMode,<FAR,PUBLIC,LOADDS>

;	parmw	hDC
;	parmw	value

cBegin	<nogen>
	mov	cx,METASETBKMODE	;Set metafile magic number
	mov	dl,phDrwMode.bkMode	;Set index of word to set
	jmp	WordSet 		;Go set the word

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetRelAbs(HDC,short)
; HDC	hDC;
; short value;
;
; Set Relative/Absolute Mode.
; No error checking will be performed on the given value.
;
; Return: AX = old mode.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	SetRelAbs,<FAR,PUBLIC>

;	parmw	hDC
;	parmw	value

cBegin	<nogen>

	mov	cx,METASETRELABS	;Set metafile magic number
	mov	dl,RelAbsMode		;Set index of word to set
	jmp	WordSet 		;Go set the word

cEnd	<nogen>
page

;--------------------------Public-Routine-------------------------------;
; SetTranslate
;
; Set Translate Acellerator.
;
; Entry:
;	DS:DI => Display Context.
;
; Returns:
;	None.
;
; Error Returns:
;
; Registers Destroyed:
;	BX, flags.
;
; Registers Preserved:
;
; Calls:
;
; History:
;  Tue 13-Jan-1987 11:54:01	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

public	SetTranslate
SetTranslate	proc	near

	mov	bx,ViewportOrgX[di]
	sub	bx,WindowOrgX[di]
	mov	Translate.xcoord[di],bx
	mov	bx,ViewportOrgY[di]
	sub	bx,WindowOrgY[di]
	mov	Translate.ycoord[di],bx
	ret

SetTranslate	endp
page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetWindowOrg(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; Sets window origin.  Returns old window origin; AX = old X, DX = old Y.
;
; Return: AX = old window origin X.
;	  DX = old window origin Y.
;
; Warnings:
;	   If this routine is ever given local parameters, then
;	   it would have to be given a number of register parameters
;	   to match OffsetOrg so that OffsetOrg can jump into it.
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetWindowOrg,<FAR,PUBLIC,LOADDS>,<di>

	parmw	hDC
	parmw	x
	parmw	y

cBegin

	GDIRequestSem
	mov	di,hDC			;Get the DC and check for null
	Valid?	di,exitSetWindowOrg,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? di,METASETWINDOWORG,exitSetWindowOrg
	VNotify? di,bx
	mov	di,bx			;-->DC

public SetWindowOrg1
SetWindowOrg1:
	mov	ax,x			;Set new X, get old X
	xchg	ax,WindowOrgX[di]	;Fetch old value
	mov	dx,y			;Set new Y, get old Y
	xchg	dx,WindowOrgY[di]	;Fetch old value

lbl SetWindowOrg2
	call	SetTranslate		;Set translate accellerator

lbl exitSetWindowOrg
	GDIClearSem
cEnd
page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetViewportOrg(HDC,short,short)
; HDC	hDC;
; short x;
; short y;
;
; Set the Viewport Origin.
;
; Return: AX = old viewport origin X.
;	  DX = old viewport origin Y.
;
; Warnings:
;	   If this routine is ever given local parameters, then
;	   it would have to be given a number of register parameters
;	   to match OffsetOrg so that OffsetOrg can jump into it.
;
; Effects:
;
; History:
;  Tue 13-Jan-1987 11:54:58	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetViewportOrg,<FAR,PUBLIC,LOADDS>,<di>

	parmw	hDC
	parmw	x
	parmw	y

cBegin

	GDIRequestSem
	mov	di,hDC			;--> DC
	Valid?	di,exitSetWindowOrg,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? di,METASETVIEWPORTORG,exitSetWindowOrg
	VNotify? di,bx
	mov	di,bx

; notice that we cheat here, too, and jump to the epilogue of 
; the routine above

public SetViewportOrg1
SetViewportOrg1:

	mov	cx,x
	mov	ax,cx
	xchg	UserVptOrgX[di],ax	;Set new/get old

	mov	bx,y			; move value from stack
	mov	dx,bx
	xchg	UserVptOrgY[di],dx	;Set new/get old

	add	cx,DCOrgX[di]		;Offset real origin by DC org
	mov	ViewportOrgX[di],cx

	add	bx,DCOrgY[di]		;Offset real origin by DC org
	mov	ViewportOrgY[di],bx

	call	SetTranslate		;Set the translation accelerator

	GDIClearSem
cEnd

sEnd	code
end
