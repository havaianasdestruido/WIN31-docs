;----------------------------Module-Header-------------------------------
; Module Name: enumobje.c
;
; GDI application level text routine to enumerate Objects.
;
; Created: 1985
; Author: Ed Mills
;
; Copyright (c) 1985, 1986, 1987  Microsoft Corporation
;
; GDI application level text routine to enumerate Objects.
;------------------------------------------------------------------------


	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gditype.inc
	include gdiobj.inc
	include gdipen.inc
	include gdibrush.inc
	include gdidc.inc
	.list

DeviceDataType	struc
	ddtClientData	dd	?
	ddtCallbackFunc dd	?
	ddtStyle	dw	?
	ddthDC		dw	?
DeviceDataType	ends


	externFP	DPtoLP				; XLATE.ASM
	externFP	xTrans				; GETTEXTE.C

createSeg	_DCSTUFF,DCSTUFF,byte,public,CODE
sBegin	DCSTUFF
assumes cs,DCSTUFF
assumes ds,nothing

;--------------------------Public-Routine--------------------------------
; INTEGER FAR YTrans(hDC, YCoord)
; HANDLE      hDC;
; INTEGER       YCoord;
;
; (Short description of the procedure)
;
; Effects: ?
;
; Warnings: ?
;
; History:
;  Wed 21-Dec-1988 13:27:25  -by-  David N. Weise  [davidw]
; Translated from C to assembler.
;
;     08-Jan-1986 12:00:00  -by-    McGregor
; Edited
;        1984 12:00:00  -by-    Ed Mills
; Creation
;------------------------------------------------------------------------

cProc	YTrans,<NEAR,PUBLIC>
	parmW	hDC
	parmW	YCoordinate
cBegin
	xor	ax,ax
	push	YCoordinate
	push	ax
	push	ax
	push	ax			; put points to convert on the stack
	inc	ax
	inc	ax			; two points to convert
	farptr	lpTransPts,ss,sp
	cCall	DPtoLP,<hDC,lpTransPts,ax>
	pop	dx			; TransPts[0]
	pop	dx			; TransPts[1]
	pop	ax			; TransPts[2]
	pop	ax			; TransPts[3]
	sub	ax,dx
	cwd				; get ABS(ax)
	xor	ax,dx
	sub	ax,dx
cEnd

;--------------------------Public-Routine--------------------------------
; BOOL  FAR PASCAL    EnumObjects(hDC, Style, CallbackFunc, ClientData)
; LOCALHANDLE     hDC;
; INTEGER         Style;
; FARPROC         CallbackFunc;
; BYTE            FAR *ClientData;
;
; (Short description of the procedure)
;
; Effects: ?
;
; Warnings: ?
;
; History:
;  Wed 21-Dec-1988 13:27:25  -by-  David N. Weise  [davidw]
; Translated from C to assembler.
;
;        1985 12:00:00  -by-    Ed Mills
; Creation
;------------------------------------------------------------------------

cProc	IEnumObjects,<FAR,PUBLIC,LOADDS>,<di>

	parmW	hDC
	parmW   Style
	parmD	CallbackFunc
	parmD	ClientData
cBegin
	mov	di,hDC
	Valid?	di,eo_error_return,OBJ_DC,OBJ_METADC
	VNotifyPtr? bx,di
	mov	di,bx

; Enumerate the device objects.

	mov	ax,codeOffset EnumObjCallBack
	mov	bx,[di].pLDevice
	lea	cx,ClientData
	farptr	MylpPDevice,[di].lpPDevice.hi,[di].lpPDevice.lo
	farptr	MyDeviceData,ss,cx
	cCall	[bx].OEMEnumObj,<MylpPDevice,Style,CallBackFunc,MyDeviceData>

eo_error_return:
cEnd


;--------------------------Public-Routine--------------------------------
; INTEGER FAR PASCAL  EnumObjCallBack(lpLObject, DeviceData)
; LPSTR           FAR *lpLObject;
; DeviceDataType  FAR *DeviceData;
;
; This routine must not access DS without EnumObjects using MakeProcInstance.
;
; Effects: ?
;
; Warnings: ?
;
; History:
;  Wed 21-Dec-1988 13:27:25  -by-  David N. Weise  [davidw]
; Translated from C to assembler.
;
;  Tue Dec 30, 1986 10:00:00a by Charles Whitmer [chuckwh]
; Added this nifty comment block.
;------------------------------------------------------------------------

cProc	EnumObjCallBack,<FAR,PUBLIC>,<di,si>,<DS>
	parmD	lpLObject
	parmD	lpDeviceData
	localD	lpfn
cBegin
assumes ds,NOTHING

; Here we perform any needed alterations on the object.

	les	di,lpDeviceData
	mov	ax,es:[di].Style
	cmp	ax,OBJ_PEN-OBJ_MIN+1
	jnz	not_a_pen

	mov	si,es:[di].hDC
	les	di,lpLObject
	push	es
	cCall	XTrans,<si,es:[di].lopnWidth.xcoord>
	pop	es
        mov	es:[di].lopnWidth.xcoord,ax
	push	es
	cCall	YTrans,<si,es:[di].lopnWidth.ycoord>
	pop	es
        mov	es:[di].lopnWidth.ycoord,ax

not_a_pen:
	push	es
	push	di
	les	di,lpDeviceData
	push	es:[di].ddtClientData.hi
	push	es:[di].ddtClientData.lo

	mov	ax,word ptr es:[di].ddtCallbackFunc
	mov	word ptr lpfn,ax
	mov	ax,word ptr es:[di].ddtCallbackFunc+2
	mov	word ptr lpfn+2,ax

	mov	ax,ss	    ; Zap the segment registers so
	mov	ds,ax	    ; he can't diddle GDI's DS
	mov	es,ax
	call	dword ptr lpfn
cEnd
assumes ds,DATA

sEnd	DCSTUFF

end
