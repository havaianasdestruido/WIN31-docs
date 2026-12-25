	Title	GDI Inquire Object - Part 2
	%out	GDIInq2
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: gdiinq2.asm
;
; GDI inquire object - part 2.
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
	include gdibrush.inc
	include gdipen.inc
	include gdibitm.inc
	include gdilfont.inc
	include gdipal.inc
	.list

	extrn	farHowLongIsIt:far

	ExternFP	LockBitmap
	ExternFP	UnlockBitmap

ifdef   DEBUG
	ExternFP        DebugFillBuffer
endif;  DEBUG

createSeg _DCSTUFF,nres,byte,public,CODE
sBegin	nres
assumes cs,nres
assumes ds,data
page

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL GetObject(HANDLE,short,LPSTR)
; HANDLE hObj;
; short  MaxBytes;
; LPSTR  lpObj;
;
; The logical object whose handle was passed in is returned
; to the caller.
;
; Regions and Metafile cannot be gotten by the caller.	Only
; Pens, Brushes, Fonts, and Bitmap Descriptors can be inquired.
; Number of bytes is returned in AX if OK , else AX = zero.
;
; Warnings:
;
; Effects:
;
; History:
;  Tue 20-Jan-1987 10:36:17	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IGetObject,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hObj			;Object to return
	parmw	MaxBytes		;  for a maximum of this many bytes
	parmd	lpObj			;  at this address


cBegin	GetObject
ifdef   DEBUG
        cCall   DebugFillBuffer,<lpObj,MaxBytes>
endif;  DEBUG

	GDIRequestSem
	Valid?	hObj,ExitGetObject,OBJ_PEN,OBJ_BITMAP

	cld				;Why do we have to do this?
	xor	ax,ax			;Assume error
        mov     si,bx
	mov	bx,ilObjType[si]	;Get object type
	and	bx,not OBJ_FLAGS        ;Allow all objects
	jz	ExitGetObject		;0 type, should not occur
	mov	dx,MaxBytes
	cmp	bx,OBJ_BITMAP		;Bitmap?
	jne	NotABitmap
	jmp	GetBitmap		;  Yes, some special handling required

NotABitmap:
	cmp	bx,OBJ_PALETTE		;Palette?
	je	GetPalette		;  Yes, some special handling required
	cmp	bx,OBJ_FONT		;Font?
	jg	ExitGetObject		;  No, error (regions, pals are errors)
	jl	GetObject10		;  No, but it is valid?

	errnz	OBJ_PEN-MIN_OBJ-0
	errnz	OBJ_BRUSH-MIN_OBJ-1
	errnz	OBJ_FONT-MIN_OBJ-2
	errnz	OBJ_PALETTE-MIN_OBJ-3
	errnz	OBJ_BITMAP-MIN_OBJ-4


;	The object is a font.  Since the font name is a variable length
;	field, it's length must be determined and added to the length of
;	the font structure for the actual length to return to the caller.

	mov	di,si			;Determine the length of name string
	mov	ax,ds
	mov	es,ax
	add	di,ilFontOverhead.lfFaceName
	call	farHowLongIsIt
	add	cx,(SIZE LogFont)-1	;Add length of the font info
	jmp	short GetObject30	;Move the font info



;	The object is either a brush or a pen.	If it is a patterned
;	brush, then the handle to the original bitmap needs to be
;	returned to the caller, not the handle to our copy of the
;	bitmap.

GetObject10:
	mov	cx,SIZE LogPen		;Assume object is a pen
	cmp	bx,OBJ_PEN		;Is it a pen?
	je	GetObject20		;  Yes, its a pen
	mov	cx,SIZE LogBrush	;It has to be a brush

	cmp	ilBrushOverhead.lbStyle[si],BS_DIBPATTERN
	je	GetPatBrush
	cmp	ilBrushOverhead.lbStyle[si],BS_PATTERN
	jne	GetObject20		 ;Not a pattern brush

GetPatBrush:
	cmp	dx,cx			;Will the bits handle be returned?
	jl	GetObject20		;  No

	les	di,lpObj		;--> destination field
	mov	ax,ilBrushOverhead.lbStyle[si]	; either pattern or DIBpattern
	stosw				;Set style of brush
	mov	ax,ilBrushOverhead.lbColor[si].lo	; possibly wUsage
	stosw
	xor	ax,ax			;zero out high color word
	stosw
	mov	ax,ilBrushhBitmap[si]	;Return handle to bitmap
	stosw
	mov	ax,cx			;Set length of object returned
GetObject15:
	jmp	ExitGetObject

	errnz	lbStyle
	errnz	lbColor-lbStyle-2
	errnz	lbHatch-lbColor-4


;	Return whatever object it is to the caller.  The special
;	cases have been handled, and all that need be done is
;	is to move some bytes.
;
;	Currently:	cx = objects length
;			dx = max length to return


GetObject20:
GetObject30:
	les	di,lpObj		;--> destination field
	cmp	dx,cx			;Set actual move count into cx
	jge	GetObject40
	xchg	dx,cx

GetObject40:
	add	si,SIZE ilObjHead	;--> actual object
	errnz	<ilFontOverhead-(SIZE ilObjHead)>
	errnz	<ilPenOverhead-(SIZE ilObjHead)>
	errnz	<ilBrushOverhead-(SIZE ilObjHead)>

	mov	ax,cx			;Return the count to caller
	rep	movsb			;Move the item

ExitGetObject:
	GDIClearSem

cEnd	GetObject
page

;	GetPalette - Get info on palette

GetPalette:
	mov	si,ilphPal[si]
	GDIGLOBALLOCK	si		;Get address of the bitmap
	jcxz	ExitGetObject		;Lock failed, error

	mov	bx,ax
	mov	es,dx

	mov	ax,es:[bx].phNumEntries

	les	di,lpObj		;--> destination field
	stosw				; give 'em the number of entries
	GDIGLOBALUNLOCK  si		;Unlock the palette

	mov	ax,2			; #bytes in 'NumEntries'
	jmps	ExitGetObject


;	GetBitmap - Get Bitmap Descriptor
;
;	Since bitmap descriptors are kept in global storage,
;	some special work is needed to return the descriptor to
;	the user, plus things can go wrong.

GetBitmap:
	mov	si,bmhBits[si]
	GDIGLOBALLOCK	si		;Get address of the bitmap
	jcxz	ExitGetObject		;Lock failed, error
	mov	bx,si			;Save handle to object
	mov	ds,dx			;ds:si --> bitmap
	mov	si,ax


;	It would be real nice to zero the bits pointer at this point
;	since it would make the following code real easy, except that
;	the bitmap might currently be selected into a DC and that
;	would cause lots of problems.  Returning the bmBits pointer
;	as null will have to be handled differently:  Fill in anything
;	starting with bmBits with nulls.

	les	di,lpObj		;--> destination field
	mov	dx,MaxBytes		;Get how many they want
	mov	cx,bmBits		;Move up to the bits pointer
	cmp	dx,cx			;They want more than we've got?
	jge	GetBitmap1		;  Yes, give them descriptor and nulls
	mov	cx,dx			;Give them exactly what they want

GetBitmap1:
	sub	dx,cx			;dx = null count
	cld
	rep	movsb			;Move the suckers
	mov	cx,dx			;Set null count
	xor	ax,ax
	rep	stosb			;Fill with nulls

GetBitmap2:
	GDIGLOBALUNLOCK  bx		;Unlock the bitmap and return error
	mov	ax,MaxBytes		;We always return what they asked for
	jmp	short ExitGetObject

ifdef UNUSED

;--------------------------Public-Routine-------------------------------;
; LockMonoBitmap
;
; Entry: 	
;
; Returns: 	
;		DX:AX --> monochrome bits
;
; Error Returns: 
;		DX:AX = 0:0
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls: 
;
; History:
;  Wednesday 28-June-1989 21:13   -by-   Ron Gery [rong]
; added the thing to the API
;-----------------------------------------------------------------------;

cProc	LockMonoBitmap,<FAR,PUBLIC>

	ParmW	hBitmap

cBegin
	cCall	LockBitmap,<hBitmap>
	mov	cx,ax
	or	cx,dx
	jz	LMB_exit

	mov	es,dx
	mov	bx,ax

	cmp	word ptr es:[bx].bmPlanes,0101h	; is it monochrome
	jne	not_monochrome		; no.  fail the call

	mov	ax,es:[bx].bmBits.off
	mov	dx,es:[bx].bmBits.sel
	jmps	LMB_exit

not_monochrome:
	cCall	UnlockBitmap,<hBitmap>
	xor	ax,ax
	cwd				; return error (DX:AX = NULL)

LMB_exit:
cEnd

;--------------------------Public-Routine-------------------------------;
; UnlockMonoBitmap
;
; Entry: 	
;
; Returns: 	
;
; Error Returns: 
;
; Registers Destroyed:
;
; Registers Preserved:
;
; Calls: 
;
; History:
;  Wednesday 28-June-1989 21:13   -by-   Ron Gery [rong]
; added the thing to the API
;-----------------------------------------------------------------------;

cProc	UnlockMonoBitmap,<FAR,PUBLIC>

	ParmW	hBitmap

cBegin
	cCall	UnlockBitmap,<hBitmap>
cEnd

endif	; UNUSED

sEnd	nres
end
