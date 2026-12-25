	Title	TextAtts
	%out	TextAtts
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: textatts.asm
;
;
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
	include gdixform.inc
	include gditype.inc
	include gdiobj.inc
	include gdidc.inc
	include gdimeta.inc
	.list


	ExternFP XTrans
	ExternFP farLC2DC


createSeg _FONTSIMS,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetTextCharacterExtra(HDC)
; HDC hDC;
;
; Get the Text CharacterExtra value.
;
; Entry: per parameters.
;
; Returns: AX = -1 if error, else
;	   AX = CharacterExtra value.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 10:59:00	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IGetTextCharacterExtra,<FAR,PUBLIC,LOADDS>

	parmw	hDC

cBegin
	GDIRequestSem
	Valid?	hDC,GTCE_error_exit,OBJ_DC,OBJ_METADC
	VNotifyPtr? bx,hDC

	cCall	XTrans,<hDC,phDrwMode.CharExtra[bx]>

exitGetTextCharacterExtra:
	GDIClearSem

cEnd

GTCE_error_exit:
        dec     ax
        cwd
        jmp     exitGetTextCharacterExtra


sEnd	nres
end
