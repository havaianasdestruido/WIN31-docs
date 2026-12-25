
	Title	GDI Stock Object Manager
	%out	Stock
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: stock.asm
;
; GDI stock object manager.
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
	include gdistock.inc
	include gdimacro.inc
	include gditype.inc
	include gdipen.inc
	include gdibrush.inc
	.list

	extrn	LocalDispose:near

sBegin	data
	extrn	StockObj:word
sEnd	data



sBegin	code
assumes cs,code
assumes ds,data
page

;--------------------------Public-Routine-------------------------------;
; HANDLE FAR PASCAL GetStockObject(short)
; short StockObjIndex;
;
; Get handle to stock object.
; If the index to the given object is within the range of
; the stock objects, the handle to the object is returned
; to the caller, otherwise an error is returned.
;
; Entry: per parameters.
;
; Returns: AX = 0 if error, else AX = handle.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IGetStockObject,<FAR,PUBLIC,LOADDS>

	parmw	StockObjIndex		;Index of desired object


cBegin	GetStockObject

	mov	bx,StockObjIndex	;0 based index
	xor	ax,ax
	cmp	bx,(SIZE StockLObjects)/2
	jnc	GetStockExit
	add	bx,bx
	mov	ax,StockObj[bx]

GetStockExit:

cEnd	GetStockObject

page

;--------------------------Public-Routine-------------------------------;
; NEAR PASCAL WalkStock(LPSTR)
; LPSTR PhysID;
;
; The stock pens and brushes are walked, and all physical objects
; matching the given ID are disposed.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

wp	equ	word ptr


cProc	WalkStock,<NEAR,PUBLIC>,<si,di>

	parmd	PhysID

cBegin
	xor	dx,dx			;Set start of dispose chain
	mov	si,hLNullPen		;Set first object to walk

WalkStock10:
	mov	bx,StockObj[si] 	;--> next stock object

WalkStock20:
	LMHtoP	bx

WalkStock30:
	mov	cx,wp [bx]		;Get next in chain
	jcxz	WalkStock50		;At end of chain

	mov	di,cx			;--> next block
	LMHtoP	di
	mov	ax,OFF_PhysID
	cmp	ax,wp ipBrushDevice[di]
	jne	WalkStock40		;Not a match
	mov	ax,SEG_PhysID
	cmp	ax,wp ipBrushDevice+2[di]
	jne	WalkStock40		;Not a match

	errnz	ipBrushDevice-ipPenDevice


;	Have a match.  Remove it from the stock object chain and
;	link it onto the dispose chain.

	mov	ax,wp [di]		;Get handle of next link and
	mov	wp [bx],ax		;  stuff it as previous' next link

	mov	wp [di],dx		;Append previous dispose chain and
	mov	dx,cx			;  set this as dispose head
	jmp	WalkStock30


;	No match.  Check out the next physical object.

WalkStock40:
	mov	bx,cx
	jmp	WalkStock20



;	Search the next object

WalkStock50:
	sub	si,2			;Set next object's index
	jns	WalkStock10		;More to walk
	mov	bx,dx			;Set handle to dispose chain
	call	LocalDispose


cEnd


sEnd	code
end
