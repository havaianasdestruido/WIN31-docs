	Title	Meta File Interface
	%out	metahack
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: metahack.asm
;
; Meta file interface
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
	include gdidc.inc
	include	gdiio.inc
	include gdimeta.inc
	include gdimetas.inc
	.list

norm	macro	segpart, offpart
	mov	bx, offpart
	mov	cl, 4
	and	offpart, 15
	shr	bx, cl
	mov	ax, segpart
	add	ax, bx
	mov	segpart, ax
	endm

	externFP	RecordParms
	externFP	RecordOther

	ExternFP	LocalLock
	ExternFP	LocalUnlock
ifdef DEBUG
        ExternFP DebugLocalFree              ;Free a local handle
        LocalFree   equ <DebugLocalFree>
else
        ExternFP LocalFree
endif
	ExternFP	LocalReAlloc

sBegin	data

WeirdStuff	label	word

		dw	METABITBLT
		dw	METASTRETCHBLT
		dw	METAPOLYLINE
		dw	METAPOLYGON
		dw	METAPOLYPOLYGON
		dw	METATEXTOUT
		dw	METASELECTOBJECT

		dw	METAPAINTREGION
		dw	METAFILLREGION
		dw	METAINVERTREGION
		dw	METAFRAMEREGION
		dw	METADRAWTEXT

		dw	METAESCAPE
		dw	METALINETO
                dw      METAEXTTEXTOUT  ; extended text out

		dw	METASETDIBTODEV
		dw	METASELECTPALETTE
		dw	METAREALIZEPALETTE
		dw	METAANIMATEPALETTE
		dw	METARESIZEPALETTE

		dw	METADIBBITBLT
		dw	METADIBSTRETCHBLT

		dw	METASTRETCHDIB

		dw	METADELETEOBJECT

		dw	METARESETDC
		dw	METASTARTDOC

		dw	0		;Terminator, must be last


CountWeirdStuff =	($-WeirdStuff)/2	; get number of WORDS

sEnd	data

createSeg _METAREC,nres,byte,public,CODE
sbegin      nres
assumes     cs,nres
assumes     ds,data

;--------------------------Public-Routine-------------------------------;
; INTEGER FAR PASCAL CheckMetaFile(INTEGER)
; INTEGER MagicNumber;
;
; Check the hDC for being a meta file handle.
; Return: AX = value returned by metafile routines.
;	  AX is sign extended into DX:AX
;
; Warnings:
;
; Effects:
;
; History:
;  Fri 18-Oct-1991   	-by-	Raymond E. Endres	    [rayen]
; Now returns a dword for functions which expect a dword. (eg. SetTextColor)
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	CheckMetaFile,<FAR,PUBLIC>,<si,di>

	parmw	MagicNumber

cBegin
	mov	ax,MagicNumber		;Meta Function Number
	mov	dx,ds			;Set up es: for following search
	mov	es,dx
	lea	di,WeirdStuff		;--> specially handle cases
	mov	cx,CountWeirdStuff	;  and see if current meta-function
	cld				;  is one of them
	repne	scasw			;cx = 0 if not a special case

	mov	bx,ax			;Save meta-function number
	xchg	bh,bl			;Compute # bytes of parameters less hDC
	xor	bh,bh			; = MSB magic number * 2
	mov	dx,bx			;  (Save number of parameter words)
	add	bx,bx			;Calculate the number of parameter bytes
	mov	di,[bp]


;!!! CAREFUL. We are trying to get to the DC in the stack when it was not
; passed to us. The prolog may or may not have the INC BP stuff. The previous
; code used to be (assuming that INC BP was there).
;	add	di,5
; without the INC BP it should be
;	add	di,6
;
; both cases would work if we made sure di was even and added 6. So, that's
; what we will do now.
; 7/11/91 - [amitc]

	and	di,0FFFEH		;make it even
	add	di,6			;DC is on stack here.

thehDC	equ	ss:[bx][di]		;Where hDC is
	regptr	stuff,ss,di		;ss:si --> rest of parms

	cmp	word ptr ss:[bx][di],0
	je	errCheckMetaFile

	jcxz	NotFound		;Current function isn't a special case

	cCall	RecordOther,<thehDC,ax,dx,stuff>
	jmp	short GetLost

NotFound:
	xor	cx,cx
	farptr	dwSizeBlock,cx,dx
	cCall	RecordParms,<thehDC,ax,dwSizeBlock,stuff>

GetLost:
	cwd				;dword return required

cEnd

errCheckMetaFile:
	xor	ax,ax
	jmp	short	GetLost

page

;--------------------------Public-Routine-------------------------------;
; FAR PASCAL GetPMetaFile(HDC)
; HDC hDC;
;
; Concise paragraph describing function and arguments
; much like spec entry.
;
; Returns: AX = 0 if error.
;	   AX = handle if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 21-Jan-1987 14:48:14	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   GetPMetaFile,<FAR,PUBLIC>

	ParmW	hDC

cBegin	GetPMetaFile

	mov	bx,hDC
	mov	ax,bx
	or	bx,bx
	jz	GetPMetaFile10
	LMHtoP	bx
        mov     cx,[bx].ilObjType
        and     cx,NOT OBJ_FLAGS
	cmp	cx,OBJ_METAFILE
	je	GetPMetaFile10
	mov	ax,hMetaFile[bx]
GetPMetaFile10:

cEnd	GetPMetaFile

;--------------------------Public-Routine-------------------------------;
; UnlistObjects
;
; for every object in the table, walk through its MetaList looking for
; this metafile.  Then remove this metafile from the list, cleaning
; up the list as appropriate.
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
; Tuesday 10-October-1989 12:41   -by-   Ron Gery [rong]
;	wrote it
;-----------------------------------------------------------------------;

cProc	UnlistObjects,<FAR,PUBLIC>,<si,di>

	ParmW	hMF

	LocalW	hObjTable

cBegin
	mov	bx,hMF
	LMHtoP	bx
	mov	cx,[bx].recordHeader.mtNoObjects

	mov	si,[bx].hObjectTable
	mov	hObjTable,si
	LLock	si
	LMHtoP	si

; for every object in the table, walk through its MetaList looking for
; this metafile.  Then remove this metafile from the list

unlisting_loop:
	mov	di,[si].ObjectCurHandle
	or	di,di			; object still around?
	jz	unlisting_loop_bottom	;   no.  no cleanup for this one

	test	[si].ObjectFlags,OBJECT_PREDELETE
	jnz	unlisting_loop_bottom	; pre-deleted object.  don't unlist

	LMHtoP	di			; DI --> object
	test	[di].ilObjType,Stock
	jnz	unlisting_loop_bottom	; stock objects do not have lists

	mov	bx,[di].ilObjMetaList
	or	bx,bx			; was there enough mem for list?
	jz	unlisting_loop_bottom	;   no.  nothing to clean

	push	cx			; save object count loop

	LMHtoP	bx			; BX --> MetaList
	mov	cx,[bx].omlCount
	mov	dx,bx			; remember pointer to list
	add	bx,omlMetaDC		; BX --> actual metafile handle array
	mov	ax,hMF			; the metafile we want to find

search_for_metafile_loop:
	cmp	[bx],ax
	je	found_metafile
	inc	bx
	inc	bx
	loop	search_for_metafile_loop

	int 	3			; metafile SHOULD be there...

; compact the list 

replace_entry:
	mov	ax,[bx+2]
	mov	[bx],ax
	inc	bx
	inc	bx			; move to next entry
found_metafile:
	loop	replace_entry

	mov	bx,dx			; BX --> DC list
	dec	[bx].omlCount		; one less metafile user
	jz	lose_list		;   was that the only one? yup.

	mov	ax,[bx].omlCount
	shl	ax,1
	shl	ax,1			; room for 'count' handles
	add	ax,omlMetaDC		; and room for the count
	cwd				; DX = 0 for flags
	cCall	LocalRealloc,<[di].ilObjMetaList, ax, dx>
	jmps	object_list_undone

lose_list:
	xor	ax,ax
	xchg	[di].ilObjMetaList,ax
	cCall	LocalFree,<ax>		; later on that list

object_list_undone:
	pop	cx			; restore object table counter

unlisting_loop_bottom:
	add	si,(SIZE OBJECTTABLE)	; move on to next object
	loop	unlisting_loop


	mov	bx,hObjTable
	LUnlock	bx			; don't need it unlocked any more
cEnd

;--------------------------Public-Routine-------------------------------;
; MetaDeleteObject
;
; Run through an object's metaDC list and METADELETEOBJECT it from
; all of those metafiles.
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
; Tuesday 10-October-1989 12:41   -by-   Ron Gery [rong]
;	wrote it
;-----------------------------------------------------------------------;

cProc	DeleteObjectFromMetafile,<FAR,PUBLIC>,<si,di>

	ParmW	hObj

cBegin
	mov	di,hObj
	LMHtoP	di,di

	cCall	LocalLock,<[di].ilObjMetaList>
	mov	si,ax
	mov	cx,[si].omlCount
	add	si,omlMetaDC

metafile_delete_loop:
	push	cx			; save loop counter

	mov	bx,[si]
	LMHtoP	bx			; BX --> metafile
	test	[bx].recFlags,METAFILEFAILURE
	jnz	end_delete_loop

	mov	ax,[di].ilObjType
	and	ah,high(not OBJ_FLAGS)	; strip off object flags
	errnz	low(Stock)
	sub	ax,MIN_OBJ		; index into CurObjects array
	shl	ax,1			; word index, that is.

	lea	bx,[bx].recCurObjects
	add	bx,ax
	mov	ax,[bx]			; get current handle of that type
	cmp	ax,hObj			; deleting selected object?
	jne	delete_the_sucker	;   no.  we can delete from metafile

; we are trying to delete a selected object.  this is not good.
; find the object in the object table and mark it as offensive, to 
; insure that we do not try to unlist it when closing the metafile.
;
; NOTE: find the object using the ObjectCount... handles could repeat.

	mov	bx,hObj
	LMHtoP	bx
	mov	ax,[bx].ilObjCount.lo	; get the object's count
	mov	dx,[bx].ilObjCount.hi

	mov	bx,[si]
	LMHtoP	bx			; BX --> metafile
	mov	cx,[bx].recordHeader.mtNoObjects
	mov	bx,[bx].hObjectTable
	LMHtoP	bx			; BX --> object table
find_pre_del_obj_loop:
	cmp	[bx].objectIndex.lo,ax	; is this our object, part I?
	jne	not_this_one
	cmp	[bx].objectIndex.hi,dx	; is this our object, part II?
	je	mark_pre_delete_object
not_this_one:
	add	bx,(SIZE OBJECTTABLE)	; try next entry in table
	loop	find_pre_del_obj_loop
mark_pre_delete_object:
	or	[bx].objectFlags,OBJECT_PREDELETE	; mark it as evil
	jmps	end_delete_loop

delete_the_sucker:
	mov	bx,METADELETEOBJECT
	mov	dx,1			; 1 word of importance (hObject)
	lea	ax,hObj
	farptr	lphObject,ss,ax

	cCall	RecordOther,<[si],bx,dx,lphObject>

end_delete_loop:
	inc	si	
	inc	si			; move on to next metaDC
	pop	cx			; restore loop counter
	loop	metafile_delete_loop

	cCall	LocalUnlock,<[di].ilObjMetaList>

	cCall	LocalFree,<[di].ilObjMetaList>
	mov	[di].ilObjMetaList,0
cEnd

sEnd nres
end
