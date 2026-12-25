	title	Escape Control Routines
	%out	Esc
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: esc.asm
;
; Escape control routines.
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

;	Escape(hDC,Escnum,count,lpInData,lpOutData)


	.xlist
	include cmacros.inc
	include gdimacro.inc
	include gdiesc.inc
	include gdiobj.inc
	include gdixform.inc
	include gdiobj.inc
	include gditype.inc
	include gdiinfo.inc
	include gdidc.inc
	include gdimeta.inc
	.list
page

;	Imported Kernel routines

	ExternFP GetTempFileName
	ExternFP GlobalUnlock

;	Imported GDI routines

	ExternFP DeleteBandingMetaFile
	ExternFP SaveDC
	ExternFP RestoreDC
	ExternFP IntersectVisRect
	ExternFP CreateMetaFile
	ExternFP CloseMetaFile
	ExternFP DeleteMetaFile
	ExternFP PlayMetaFile
	ExternFP SaveVisRgn
	ExternFP RestoreVisRgn
	ExternFP CheckMetaFile
	ExternFP SelectObject
	ExternFP DeleteObject
	ExternFP GetSpoolTempDrive	    ;Get a temp drive from spooler
	ExternFP GlobalHandle
	ExternFP CheckMetaFile
        ExternFP SelectClipRgn
	ExternFP ServiceAldusEsc
ifdef	DBCS_WIFE
	ExternFP GetDeviceCaps
	ExternFP GetExeVersion
endif	;DBCS_WIFE

sBegin	data

externb metaPrefix

ifdef PRINTER_WARNING
externW bCheckPrinter
externD lpfnCheckPrinter
endif

nBand	dw	NEXTBAND
	defw	nBand

sEnd

AldusFontInfo	struc
    infoSize	    dw	?
    lpAldusInData   dd	?
    lpAldusPFont    dd	?
    lpAldusTXForm   dd	?
    lpAldusDMode    dd	?
AldusFontInfo	ends

createSeg _MISC,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data
page

;--------------------------Public-Routine-------------------------------;
; SetDCStuff
;
; Set a field at all levels of a Display Context.
;
; Entry: AX = value to be set.
;	 BX = handle to Display Context.
;	 CL = offset of location being set.
;	 CH = 0 --> set a word
;	    = nonzero --> set a byte
;
; Returns: BX = handle to Display Context.
;
; Error Returns: None.
;
; Registers Destroyed: flags.
;
; Registers Preserved: BX
;
; Calls: None.
;
; History:
;  Tue 20-Jan-1987 10:36:41	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

public	SetDCStuff
SetDCStuff  proc    near

	push	bx			;save the DC handle over the call
SetDCStuff5:
	or	bx,bx
	jz	SetDCStuff20
	LMHtoP	bx			;get a pointer to this level
	add	bl,cl			;add the field offset
	adc	bh,0
	or	ch,ch
	jz	SetDCStuff10
	mov	byte ptr [bx],al	;set the field
	jmp	short SetDCStuff15

SetDCStuff10:
	mov	word ptr [bx],ax	;set the field
SetDCStuff15:
	sub	bl,cl			;reset the pointer
	sbb	bh,0
	mov	bx,word ptr [bx]	;Get handle to next lower level
	jmp	short	SetDCStuff5

SetDCStuff20:
	pop	bx			;restore the hDC
	ret

SetDCStuff endp


;--------------------------Public-Routine-------------------------------;
; SetDCFlagByte
;
; set a flag to a byte field at all levels of a Display Context.
;
; Entry: AL = value to be set.
;	 AH = 0 --> OR in, 1 --> AND in
;	 BX = handle to Display Context.
;	 CL = offset of location being set.
;
; Returns: BX = handle to Display Context.
;
; Error Returns: None.
;
; Registers Destroyed: flags.
;
; Registers Preserved: BX
;
; Calls: None.
;
; History:
;  Monday 5-February-1990 15:30   -by-   Ron Gery [rong]
; stole code from SetDCStuff to accomodate flags
;-----------------------------------------------------------------------;
		public	SetDCFlagByte
SetDCFlagByte  proc    near

	push	bx			;save the DC handle over the call
SetDCFlagByte5:
	or	bx,bx
	jz	SetDCFlagByte20
	LMHtoP	bx			;get a pointer to this level
	add	bl,cl			;add the field offset
	adc	bh,0

	or	ah,ah			; OR or AND?
	jnz	and_the_byte
	or	byte ptr [bx],al
	jmps	SetDCFlagByte15
and_the_byte:
	and	byte ptr [bx],al

SetDCFlagByte15:
	sub	bl,cl			;reset the pointer
	sbb	bh,0
	mov	bx,word ptr [bx]	;Get handle to next lower level
	jmp	short	SetDCFlagByte5

SetDCFlagByte20:
	pop	bx			;restore the hDC
	ret

SetDCFlagByte endp

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL Escape(HDC,short,short,LPSTR,LPSTR)
; HDC	hDC;
; short function;
; short count;
; LPSTR lpInData;
; LPSTR lpOutData;
;
; Device specific escape function.  Return value from specific functions
; is returned in AX.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IEscape,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC
	parmw	function
	parmw	count
	parmd	lpInData
	parmd	lpOutData

	LocalW	sts
	LocalW	hFile
	LocalV	clipRect,%(SIZE RECT)
	LocalV	ptScale,%(SIZE PTTYPE)
	LocalV	tempFile,129		;Room for temp file name
	localV	AldusBlock,%(SIZE AldusFontInfo)
	LocalW	LockedFont
	LocalW	ESC_GDIAborts		;GDI aborts the job
        LocalW  ObjType

cBegin

	mov	ESC_GDIAborts,0		;initialize.
	GDIRequestSem
	mov	di,hDC
	Valid?	di,Escape200,OBJ_DC,OBJ_METAFILE
	VNotifyPtr? bx,di

	cmp	function, ESC_SETABORTPROC	;don't want to metafile SETABORTPROC
	je	Escape1

	TRealMetaFile? di,METAESCAPE,Escape200

Escape1:
	LMHtoP	si,di

ifdef	JAPAN		;masas 90-10-02
	; Let win 1.03 apps get away with thw old TTYMODE escape
	cmp	function,MFCOMMENT
	jnz	Escape3			; not interested
	push	es			; get app version
	call	GetExeVersion
	pop	es
	cmp	ax,200h			; check app version
	ja	Escape3			; MF_COMMENT for 2.03 apps
	mov	function,0A00h		; TTYMODE for 1.03 apps
Escape3:
endif	;JAPAN

        mov     ax,[si].ilObjType
        and     ax,NOT OBJ_FLAGS
        mov     ObjType,ax              ; keep stripped ObjType for efficiency

	cmp	function,MFCOMMENT
	je	Escape5

	test	DCFlags[si],DCisMem
	jz	Escape10
Escape5:
	jmp	ErrEscape

Escape10:
	mov	di,pLDevice[si]

ifdef	JAPAN		; masas 90-10-02
	; do the same for TTYMODE as that of DRAFTMODE

	; see if the apps playing w/ TTY
	cmp	function,0A00h
	jne	Escape10b
	les	bx,lpInData
	mov	cx,DCFlags2
	inc	ch			; set ch non zero
	mov	al,byte ptr DCFlags2[si]; Disable the DC at all levels

	errnz	DCFlags2-DCFlags-1

	or	al,DRAFTFLAG		; assume they're going in to draft mode
	cmp	word ptr es:[bx],0	; zero means they're not
	jne	Escape20b
	and	al, NOT DRAFTFLAG	; so turn the flag off

Escape20b:
	mov	bx,hDC
	call	SetDCStuff
	jmp	SendThrough10

Escape10b:
endif	;JAPAN

	cmp	function,DRAFTMODE	;see if the apps playing with draft mode
	jne	Escape30
	les	bx,lpInData
	mov	cx,DCFlags2

; to turn on flag, AH=0 for OR operation and AL=flag.
; to turn off flag, AH=nonzero for AND operation and AL=!flag.
	mov	ax,DRAFTFLAG		; assume going into draft mode
	cmp	word ptr es:[bx],0	; going into mode
	jne	Escape20		;   yes.
	not	ax			;   no. turn the flag off

Escape20:
	mov	bx,hDC
	call	SetDCFlagByte		; set the flag byte
	jmp	gotoSendThrough

Escape30:
	cmp	function,ESC_STARTDOC
	jne	Escape33

	lea	bx,hDC
	push	OFF_lpInData
	push	SEG_lpInData
	mov	OFF_lpInData,bx
	mov	SEG_lpInData,ss
	mov	function,SETPRINTERDC	 ; always set printer dc before STARTDOC
	jmp	short	gotoSendThrough

ifdef PRINTER_WARNING
; what happens here is sort of on the sleazy side.  we call into a USER
; routine that determines whether the user has fully installed the printer
; if he has NOT, he is presented with a dialog warning him of this.
; this keeps happening until he does a set up out of the control panel.
;
; we keep around a variable telling us if user still needs to be called

	cmp	bCheckPrinter,0
	je	Escape35		; no need to do warning

	cCall	lpfnCheckPrinter  	; do the warning thing

	mov	bCheckPrinter,ax	; 0--> no more need, 1--> yes
endif

SendStartDoc:
	pop	SEG_lpInData
	pop	OFF_lpInData
	mov	function,ESC_STARTDOC

; Some 3.0 Apps (like Grammatick) passed in a non-null lpbOut parameter
; which is interpreted by 3.1 as a DOCINFO structure.  In the case of this
; app (and possibly others), they passed a NEAR pointer to NULL which C sux
; converted to DS:0 instead of 0:0.  This code will detect this case and
; set the segment to 0.  This should be Ok because nobody would build a 
; DOCINFO at the beginning of their data segment. [kensy]

        mov     ax,ss
        cmp     ax,SEG_lpOutData
        jne     Escape35
        mov     ax,OFF_lpOutData
        or      ax,ax
        jnz     Escape35
        mov     SEG_lpOutData,ax
	jmp	short Escape35		; go on with the processing

Escape33:
	cmp	function,ESC_SETABORTPROC
	jne	Escape34

Escape331:
	mov	bx,hDC
	mov	cx,lpPrintProc
	mov	ax,OFF_lpInData
	call	SetDCStuff

	inc	cx
	inc	cx
	mov	ax,SEG_lpInData
	call	SetDCStuff
	jmp	Escape200		    ; do not call driver to
					    ; SetPrinterDC, it is always done
					    ; just before STARTDOC
Escape34:
	cmp	function,INCLUDEDOC
	jne	Escape35
	les	bx, lpInData
	mov	ax, es
	or	ax, bx
	jz	short	gotoSendThrough     ; pass NULL through untranslated
	mov	bx, es:[bx]
	LMHtoP	bx
	les	bx, [bx].lpPDevice
	mov	OFF_lpInData, bx
	mov	SEG_lpInData, es
	jmp	short	gotoSendThrough

Escape35:
	cmp	function,NEXTBAND		;if its not a NextBand proceed
	jne	Escape36
	or	DCFlags2[si],BANDINGFLAG	;App is doing banding...

Escape36:
	cmp	ObjType,OBJ_DC
	jne	Escape40

gotoSendThrough:
	jmp	SendThrough

Escape40:
	cmp	function,NEWFRAME
	je	Escape80

	cmp	function,ESC_ENDDOC
	jne	Escape43

	cCall	RestoreVisRgn,<hDC>	; do final region cleanup for job
	jmp	SendThrough

Escape43:
	cmp	function,NEXTBAND	;if its not a NextBand proceed
	jne	Escape50
	jmp	NextBandCode

Escape50:
	cmp	function,ABORTPIC
	je	Escape60

	cmp	function,DRAWPATTERNRECT
	jne	gotoSendThrough

	cmp	ObjType,OBJ_METADC
	jne	gotoSendThrough

; DRAWPATTERNRECT to a banding metafile is special in that we 
; actually want to put it in the metafile.

	mov	ax,METAESCAPE
	cCall	CheckMetaFile,<ax>
	jmp	Escape200

Escape60:
	xor	ax,ax			;we're aborting the metafile
	cCall	RestoreDC,<hDC,ax>
	cCall	RestoreVisRgn,<hDC>	; clean up vis regions before exit
	mov	ax,hMetaFile[si]
	or	ax,ax
	jz	Escape70
	cCall	CloseMetaFile,<hMetaFile[si]>
	mov	hFile,ax
	jmp	NoClip			;this code will delete the metafile

Escape70:
	jmp	Escape190

Escape80:
	cmp	ObjType,OBJ_DISABLED_DC
	jne	Escape90
	jmp	gotoSendThrough

Escape90:
	mov	bx,hDC
	mov	cx,ilObjType
	mov	ax,OBJ_DISABLED_DC	;Disable the DC at all levels
	call	SetDCStuff

	xor	dx,dx			;Restore to the created level
	cCall	RestoreDC,<hDC,dx>

	cCall	CloseMetaFile,<hMetaFile[si]>
	mov	hFile,ax

PlayAgain:
	cCall	SaveDC,<hDC>
	cCall	SaveVisRgn,<hDC>

	regptr	lpRect,ss,bx
	regptr	lpScale,ss,cx

lpPhysDevice	equ	lpPDevice[si]
		defd	lpPhysDevice

	lea	cx,ptScale
	lea	bx,clipRect
	cCall	OEMcontrol[di],<lpPhysDevice,nBand,lpScale,lpRect>
	or	ax,ax			;any zero or less value from this function tells
	jle	AbortJob		;us to abort the job

	mov	bx,pPDeviceBlock[si]

	test	PhysGDIInfo.dpRaster[bx],RC_SCALING
	jz	CheckRect		;we don't need to set the scale factors;

	mov	ax,ptScale.xcoord	;and set the post transform fields
	mov	PostScaleX[si],ax
	mov	ax,ptScale.ycoord
	mov	PostScaleY[si],ax

CheckRect:
	mov	ax,clipRect.left	;check if the returned rect is empty
	or	ax,clipRect.top
	or	ax,clipRect.right
	or	ax,clipRect.bottom
	jz	DoneBanding		;if it is we've reached the last band

	mov	cx,PostScaleX[si]
	shr	clipRect.left,cl
	shr	clipRect.right,cl

	mov	cx,PostScaleY[si]
	shr	clipRect.top,cl
	shr	clipRect.bottom,cl

clipRectleft equ    clipRect.left
	defw	clipRectleft
clipRecttop  equ    clipRect.top
	defw	clipRecttop
clipRectright  equ  clipRect.right
	defw	clipRectright
clipRectbottom	equ clipRect.bottom
	defw	clipRectbottom

	cCall	IntersectVisRect,<hDC, clipRectleft, clipRecttop, clipRectright, clipRectbottom>
	xor	ax,ax			
	cCall	SelectClipRgn,<hDC, ax> ; start playing with clean clip slate

	cCall	PlayMetaFile,<hDC,hFile>
	or	ax,ax			;any zero value from this function tells
	jz	AbortJobAx0		;us to abort the job.

	xor	dx,dx			;else move to the next band
	cCall	RestoreDC,<hDC,dx>
	cCall	RestoreVisRgn,<hDC>
	jmp	PlayAgain

AbortJobAx0:

	dec	ax			;return error code of -1

AbortJob:
	mov	function,ABORTPIC	;change the function to an abort

; Lets save the abort code that is in AX and a flag which will later tell 
; us that GDI is calling ABORTPIC. In this case we should return with the
; flag that is in AX now.
;-amitc- 7/24/91.

	mov	ESC_GDIAborts,-1	;we have a local abort done.
	mov	sts,ax			;save the abort code.
 ;	jmp	short	DoneBanding

DoneBanding:
	cCall	RestoreVisRgn,<hDC>
	xor	ax,ax
	mov	PostScaleX[si],ax
	mov	PostScaleY[si],ax

	cCall	RestoreDC,<hDC,ax>

NoClip:
	cCall	DeleteBandingMetaFile,<hFile>

	push	di

	regptr	lpPrefix,ds,si
	regptr	lpMetaFile,ss,di

	cCall	GetSpoolTempDrive
	xor	cx,cx
	lea	si,metaPrefix
	lea	di,tempFile
	cCall	GetTempFileName,<ax,lpPrefix,cx,lpMetaFile>
	cCall	CreateMetaFile,<lpMetaFile>	;ax = handle to metafile

	pop	di

	mov	bx,hDC				;bx = hDC
	LMHtoP	si,bx
	mov	cx,hMetaFile			;offset to metafile handle
	call	SetDCStuff

	cCall	SaveDC,<hDC>

	mov	bx,hDC
	mov	cx,ilObjType
	mov	ax,OBJ_METADC			;enable the DC at all levels
	call	SetDCStuff

	jmp	SendThrough

Public NextBandCode

NextBandCode:
	mov	ax,hMetaFile[si]		;if the hMetaFile has been set
	or	ax,ax				;set to zero the next band process
	jz	AlreadyBanding			;has already started

	cCall	CloseMetaFile,<ax>		;get rid of the metafile
	cCall	DeleteBandingMetaFile,<ax>

	mov	bx,hDC				;Set the metafile handles to zero
	mov	cx,hMetaFile			;at all levels in the DC (in case
	xor	ax,ax				;of a restore or something)
	call	SetDCStuff

	mov	cx,ilObjType			;Set the type to disabled
	mov	ax,OBJ_DISABLED_DC		; (again at all levels)
	call	SetDCStuff

 	xor	ax,ax
 	cCall	RestoreDC,<bx,ax>		;bx still equals hDC
 	cCall	SaveDC,<hDC>

AlreadyBanding:
	cCall	RestoreVisRgn,<hDC>		;Retore Vis Region to its original state
	cCall	SaveVisRgn,<hDC>		;and save it so we can mangle it

lpPhysDevice	equ	lpPDevice[si]
		defd	lpPhysDevice

	cCall	GlobalHandle,<SEG_lpOutData>
	push	ax

	lea	cx,ptScale
	cCall	OEMcontrol[di],<lpPhysDevice,nBand,lpScale,lpOutData>,NoUnderscore
	mov	sts,ax

	cCall	GlobalHandle		;ax is already pushed
	mov	SEG_lpOutData,dx

	mov	bx,pPDeviceBlock[si]

	test	PhysGDIInfo.dpRaster[bx],RC_SCALING
	jz	NoScale 		;we don't need to set the scale factors;

	mov	ax,ptScale.xcoord	;and set the post transform fields
	mov	PostScaleX[si],ax
	mov	ax,ptScale.ycoord
	mov	PostScaleY[si],ax

NoScale:
	les	bx,lpOutData			;the out rect went here

	mov	ax,es:left[bx]			;if the rectangle is non null
	or	ax,es:top[bx]			;set the band using the vis rgn
	or	ax,es:right[bx]
	or	ax,es:bottom[bx]
	jnz	DoneThisBand

Escape190:

	regptr	lpPrefix,ds,si
	regptr	lpMetaFile,ss,di

	mov	PostScaleX[si],ax
	mov	PostScaleY[si],ax

	cCall	GetSpoolTempDrive
	xor	cx,cx
	lea	si,metaPrefix
	lea	di,tempFile
	cCall	GetTempFileName,<ax,lpPrefix,cx,lpMetaFile>
	cCall	CreateMetaFile,<lpMetaFile>	;Create a new metafile

	mov	bx,hDC				;Set the metafile into the DC
	mov	cx,hMetaFile
	call	SetDCStuff

	xor	ax,ax
	cCall	RestoreDC,<bx,ax>		;bx is still intact so use it once
	cCall	SaveDC,<hDC>

	mov	bx,hDC				;Set the metafile into the DC
	mov	cx,ilObjType			;enable the DC at all levels
	mov	ax,OBJ_METADC
	call	SetDCStuff

	LMHtoP	si,bx				; --> DC

	mov	ax,sts
	cmp	function,ABORTPIC
	jne	gotoEscape200
	mov	di,pLDevice[si]
	jmp	short	SendThrough

DoneThisBand:					;Set the band clipping
	mov	ax,es:left[bx]
	mov	clipRect.left,ax		;clipRect = lpOutData
	mov	ax,es:top[bx]
	mov	clipRect.top,ax
	mov	ax,es:right[bx]
	mov	clipRect.right,ax
	mov	ax,es:bottom[bx]
	mov	clipRect.bottom,ax

	mov	cx,PostScaleX[si]
	shr	clipRect.left,cl
	shr	clipRect.right,cl

	mov	cx,PostScaleY[si]
	shr	clipRect.top,cl
	shr	clipRect.bottom,cl

clipRectleft equ    clipRect.left
	defw	clipRectleft
clipRecttop  equ    clipRect.top
	defw	clipRecttop
clipRectright  equ  clipRect.right
	defw	clipRectright
clipRectbottom	equ clipRect.bottom
	defw	clipRectbottom

	cCall	IntersectVisRect,<hDC, clipRectleft, clipRecttop, clipRectright, clipRectbottom>
	mov	ax,sts

gotoEscape200:
	jmp	Escape200

jmpSendThrough10:
	jmp	SendThrough10

SendThrough:
ifdef	JAPAN		; GAIJI suport. Sep.27.1990 masas
	cmp	function,GAIJIFIRST
	jl	SendThrough1
	cmp	function,GAIJILAST
	jg	SendThrough1
	;fix(cheat) gaiji escape parameters
	push	ax

	; Win2.x compatible funcs (from GAIJIFONTSIZE to GAIJILOCALRESTORE),
	; we need to replace high word of "lpInData" by "count" parameter
	; But...., new function is not required. Skip it
	;                                             Mar.6, 1991 AkiraK
	cmp	function,GAIJILOCALRESTORE
	ja	@F
	mov	ax,count
	mov	SEG_lpInData,ax
@@:

	sub	ax,ax
	cCall	GetDeviceCaps,<hDC,ax>
	cmp	ax,300h
	pop	ax
	jl	jmpSendThrough10
device_version_is_upper300:
	push	di			    ;save the pLDevice
	cld
	lea	di,AldusBlock
	push	ss
	pop	es
	mov	ax, SIZE AldusFontInfo	    ;put in the size of the structure
	stosw
	mov	ax,word ptr OFF_lpInData    ;put in the lpInData
	stosw
	mov	ax,word ptr SEG_lpInData
	stosw
	jmp	device_font_is_ok
SendThrough1:
endif	;JAPAN

ifdef	DBCS_WIFE	; WIFE support, Nov.3,1990 Akirak
	cmp	function,FD_CONTROL_RESERVED
	jl	SendThrough_wife1
	cmp	function,FD_CONTROL_RESERVED_LIMIT
	jg	SendThrough_wife1
	push	di			    ;save the pLDevice
	cld
	lea	di,AldusBlock
	push	ss
	pop	es
	mov	ax, SIZE AldusFontInfo	    ;put in the size of the structure
	stosw
	mov	ax,word ptr OFF_lpInData    ;put in the lpInData
	stosw
	mov	ax,word ptr SEG_lpInData
	stosw
	jmp	device_font_is_ok
SendThrough_wife1:
endif	;DBCS_WIFE

	mov	LockedFont,0		; assume no need for font lock
	cmp	function,AldusMin	;if its not one of these crazy escapes
	jl	jmpSendThrough10	;   just send it through

	cmp	function,PureOutputMax
ifdef	DBCS_WIFE
	jng	@F
	jmp	SendThrough10
@@:
else
	jg	jmpSendThrough10
endif	;DBCS_WIFE

	cmp	function,AldusMax	;if its one of the aldus inquiry functions
	jle	SendThrough5		;   send through code that does the font stuff

	;now we know its one of those output functions aldus or otherwise
	;   (ie. its going to the metafile)

	cmp	ObjType,OBJ_METADC      ;if its a metadc put the stuff in the metafile
	jnz	SendThrough5

	mov	ax,METAESCAPE
	cCall	CheckMetaFile,<ax>

SendThrough4:
	cmp	function,AldusPureOutputMax
ifdef	DBCS_WIFE
	jg	@F
jmpEscape200:
	jmp	Escape200		;its pure just exit
@@:
else
	jle	gotoEscape200		;its pure just exit
endif	;DBCS_WIFE

	cmp	function,PureOutputMin
ifdef	DBCS_WIFE
	jge	jmpEscape200		;its pure just exit
else
	jge	gotoEscape200		;its pure just exit
endif	;DBCS_WIFE

	cmp	function,OutputMin
	jge	SendThrough10

SendThrough5:

; Need to intercept Aldus escape in case it is a TT font
; -by- Lin Shaw [LinS] 11/27/91


	cCall	ServiceAldusEsc,<hDC, function, lpInData, lpOutData>
	or	ax,ax
	jne	Escape200		    ;exit if got some data already

	push	di			    ;save the pLDevice
	cld
	lea	di,AldusBlock
	push	ss
	pop	es

	mov	ax, SIZE AldusFontInfo	    ;put in the size of the structure
	stosw

	mov	ax,word ptr OFF_lpInData    ;put in the lpInData
	stosw
	mov	ax,word ptr SEG_lpInData
	stosw

; need to lock down the font.  we know that it is OK to lock the font from
; discardable code because it is a device font and is not in EMS memory
;
;!!!!! if this is not true, we are in trouble.

; addendum: due to at least one app the does try stupid escapes on displays
; with a non-device font, a check was deemed necessary.
; if not a device font, we fail the escape!
;  Friday 28-October-1988 9:37   -by-   Ron Gery [rong]

	test	[si].DCFlags2,dfFont	; device font?
	jnz	device_font_is_ok	; yes.

	pop	di			; clean up stack
	xor	ax,ax
	jmps	Escape200

device_font_is_ok:

	mov	LockedFont,1		; we did lock the font!
	mov	ax,[si].lpPFont.off
	stosw				; put in the physical font
	mov	ax,[si].lpPFont.sel
	stosw

	mov	ax,pPFontTrans[si]	    ;put in the font transform
	stosw
	mov	ax,ds
	stosw

	lea	ax,phDrwMode[si]	    ;put in the draw mode
	stosw
	mov	ax,ds
	stosw

	errnz infoSize
	errnz lpAldusInData-infoSize-2
	errnz lpAldusPFont-lpAldusInData-4
	errnz lpAldusTXForm-lpAldusPFont-4
	errnz lpAldusDMode-lpAldusTXForm-4

	sub	di,SIZE AldusFontInfo	    ;point back to the begining of the structure
	mov	OFF_lpInData,di
	push	ss
	pop	SEG_lpInData

	pop	di			    ;recover the pLDevice
SendThrough10:

lpPhysDevice	equ	lpPDevice[si]
		defd	lpPhysDevice

	farLockDataSegment

	cCall	OEMcontrol[di],<lpPhysDevice,function,lpInData,lpOutData>,NoUnderscore

	farUnlockDataSegment

	cmp	function, SETPRINTERDC
	jne	EscapeCheckAbort
	jmp	SendStartDoc		 ; go back to send startdoc

; if GDI had aborted the job because of some other function failing, we 
; should return the code that was saved in AbortJob
; -amitc- 7/24/91.

EscapeCheckAbort:

	cmp	ESC_GDIAborts,0		;did GDI abort ?
	jz	EscapePre200		;no.
	mov	ax,sts			;pick up last call code.

EscapePre200:

	cmp	LockedFont,0		; did we lock the font?
	jz	Escape200		; no.

Escape200:
	GDIClearSem

cEnd

ErrEscape:
	xor	ax,ax
	jmp	short	Escape200

;--------------------------Public-Routine-------------------------------;
; BOOL FAR PASCAL QueryAbort(HDC,short)
; HDC	hDC;
; short message;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	QueryAbort,<FAR,PUBLIC,EXPORTED>

	parmw	hDC
	parmw	message

cBegin
	ValidDebug?	hDC,OBJ_DC,OBJ_METADC
	VNotify? hDC,bx

	xor	ax,ax
	mov	bx,hDC
	or	bx,bx
	jz	QueryAbort10
	LMHtoP	bx				    ; --> DC

	inc	ax				    ;assume no abort

	mov	cx,word ptr lpPrintProc[bx]	    ;if there is no function
	or	cx,word ptr lpPrintProc+2[bx]	    ;return the no info
	jz	QueryAbort10

	cCall	lpPrintProc[bx],<hDC,message>	    ;else call the function
QueryAbort10:

; CAUTION...CAUTION....CAUTION.
; CALENDAR MAKER's lpPrintProc DOES NOT pop the arguments off the stack. The
; cEnd expansion in CMACROS.INC may get change to simply have a LEAVE, and 
; this might be done AFTER the POP DS. To take care of this, we will simulate
; the cEnd in the "old fashioned way" so that we can take care of the bug
; in this particular case (we got lucky that the above call was the last 
; thing done in this procedure).
;
; Also, NOTE: we do not have the DEC BP anymore as we do not do the INC BP
; in the prolog.
; -amitc- 9/17/91.



	lea	sp,-2[bp] 
	pop	ds 
	pop	bp 
	ret	4 

cEnd	<nogen>

sEnd
end
