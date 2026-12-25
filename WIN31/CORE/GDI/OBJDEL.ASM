	Title	GDI Delete Object
	%out	ObjDel
	page	,132
;----------------------------Module-Header------------------------------;
; Module Name: objdel.asm
;
; GDI Object Delete.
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
	include gdiobj.inc
	include gditype.inc
	include gdidc.inc
	include gdiinfo.inc
	include gdipen.inc
	include gdibrush.inc
	include gdibitm.inc
	include gdipal.inc
	include gdistock.inc
	.list

	externFP FreeObject
	externFP GlobalFree
	externFP LockBitmap
	externFP UnlockBitmap

	externFP GlobalLock
	externFP GlobalUnlock
	ExternFP FatalExit

	externFP DeleteFont
	externFP DeleteDC
	externFP SelectObject
	externFP DeleteObjectFromMetafile

        ifdef DEBUG
        externFP RemoveObjFromAllDCs
        endif;DEBUG

	extrn	LocalDispose:near

sBegin	data

	externW hStaticBitmap
	externW hLDevHead
	ExternW	hCurPalette

        ifdef   DEBUG
        externW fFullDCWalk
        endif;  DEBUG

sEnd	data


sBegin	code
assumes cs,code
assumes ds,data
page

IFDEF DEBUG
public DeleteTable
ENDIF
DeleteTable	label	word		;Processors for local objects

	dd	SanctionObject		;Pens
	errnz	OBJ_PEN-MIN_OBJ

	dd	SanctionBrush		;Brushes
	errnz	OBJ_BRUSH-OBJ_PEN-1

	dd	SanctionFont		;Fonts
	errnz	OBJ_FONT-OBJ_BRUSH-1

	dd	SanctionPalette		;Palettes
	errnz	OBJ_PALETTE-OBJ_FONT-1

	dd	SanctionBitmap		;Bitmaps
	errnz	OBJ_BITMAP-OBJ_PALETTE-1

	dd	SanctionRgn		;Regions
	errnz	OBJ_RGN-OBJ_BITMAP-1

	dd	SanctionDC		;DCs
	errnz	OBJ_DC-OBJ_RGN-1

	dd	SanctionDC		;ICs
	errnz	OBJ_IC-OBJ_DC-1

	dd	SanctionDC		;ICs
	errnz	OBJ_DISABLED_DC-OBJ_IC-1

	dd	SanctionDC		;metafile DC
	errnz	OBJ_METADC-OBJ_DISABLED_DC-1

	dd	SanctionDC		;Metafile
	errnz	OBJ_METAFILE-OBJ_METADC-1

;--------------------------Public-Routine-------------------------------;
; BOOL FAR PASCAL DeleteObject(HANDLE)
; HANDLE    hObj;
;
; Deletes the given object.
;
; Return: AX = 0 if error.
;	  AX != 0 if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Mon 22-Dec-1986 17:08:55	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IDeleteObject,<FAR,PUBLIC,LOADDS>,<si,di>

	ParmW	hObj

	localw	objectType
        LocalW  iSelCount

cBegin
	GDIRequestSem			; check to see if valid handle.
	Valid?	hObj,exitDeleteObject,OBJ_PEN,OBJ_METAFILE

	mov	di,bx			; DI => handle of object.
	mov	si,ilObjType[di]	; SI = type of object.
	test	si,Stock or ObjPrivate	; don't delete stock or private objects
        jz      @F
        jmp     exitDontDelete
@@:

	cmp	[di].ilObjMetaList,0
	jz	do_real_deletion

	cCall	DeleteObjectFromMetafile,<hObj>

do_real_deletion:

        ifdef   DEBUG

; Currently we can't do much about palettes because the selection count isn't
; reliable for the same reasons that its usage count field isn't maintained
; right.  If we fix the usage count then we can reenable this and see if 
; the selection count will work. [kensy]

        cmp     si,OBJ_PALETTE
        je      done_selection_check

        cmp     si,OBJ_RGN              ; shield out DCs & metafiles since 
        jb      @F                      ; they don't maintain a selection 
        cmp     si,OBJ_METAFILE         ; count & regions because DC has COPY
        ja      @F                      ;
        jmps    done_selection_check
@@:
        mov     bx,hObj                 ; get the selection count
        LMHtoP  bx
        mov     ax,word ptr [bx].ilObjSelCount
        mov     iSelCount,ax
        or      ax,ax                   ; RIP if object is still selected
        jz      done_select_rip

        mov     dx,CODEoffset szRIPDSObj
        call    rip_delete_selected_obj ; RIP those bastards!
done_select_rip:
        mov     ax,fFullDCWalk          ; skip RemoveObjFromAllDCs if
        or      ax,iSelCount            ; fFullDCWalk==0 && iSelCount==0
        jz      done_dc_walk

        cCall   RemoveObjFromAllDCs,<hObj>
        cmp     ax,iSelCount            ; if # DCs found not same as iSelCount
        je      done_dc_walk            ; there's a problem...

        mov     dx,CODEoffset szRIPObjSelCnt
        call    rip_delete_selected_obj ; RIP those bastards!
done_dc_walk:
 
done_selection_check:
        endif;  DEBUG

        mov     bx,hObj                 ; restore bx to old value

	sub	si,MIN_OBJ
	add	si,si
	add	si,si			; Turn into DWORD offset
	call	cs:DeleteTable[si]	;Invoke processor

exitDeleteObject:
	GDIClearSem

cEnd

ifdef DEBUG
szRIPDSObj      db      'GDI:DeleteObject:%s(%04X) still selected in DC(s).',0
szRIPObjSelCnt  db      'GDI:DeleteObject:%s(%04X) selection count incorrect.',0
ObjStr          db      'Pen', 0, 0, 0, 0, 0
                db      'Brush', 0, 0, 0
                db      'Font', 0, 0, 0, 0
                db      'Palette', 0
                db      'Bitmap', 0, 0
                db      'Region', 0, 0
                db      'DC', 0, 0, 0, 0, 0, 0
                db      'DC', 0, 0, 0, 0, 0, 0
                db      'DC', 0, 0, 0, 0, 0, 0
                db      'Metafile', 0

public rip_delete_selected_obj
rip_delete_selected_obj:
ifdef DEBUG
        ; push parms to DebugOutput in right->left order (C convention)
        ; on entry dx points to CS-relative format string
        ; on entry si is object type
        push    hObj
        
        push    cs
        mov     bx,si
	sub	bx,MIN_OBJ		; the object type string
        add     bx,bx
        add     bx,bx
        add     bx,bx                   
        add     bx,codeOFFSET ObjStr
        push    bx

        push    cs
        push    dx
        push    DBF_GDI+DBF_WARNING
        call    DebugOutput
        add     sp,12                   ; pop off args
endif
        ret

endif;  DEBUG

exitDontDelete:

ifdef DEBUG
        test    si,Stock
        jnz     @F
        DebugErr DBF_ERROR,"GDI:Attempt to delete object owned by system"
@@:
endif
	mov     ax,1
	jmp	exitDeleteObject

page

;nprocs  proc	 near

;--------------------------Public-Routine-------------------------------;
; SanctionBitmap
;
; The given bitmap is freed if possible.
;
; Entry: BX = handle to the object.
;	 DI = pointer to opbject.
;	 SI = twice object number.
;
; Returns: AX = 1.
;
; Error Returns: AX = 0.
;
; Registers Destroyed: BX, CX, DX, DI, SI, ES, flags.
;
; Calls: GlobalFree
;	 FreeObject
;
; History:
;  Wed 24-Dec-1986 12:33:11	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

Public	SanctionBitmap


SanctionBitmap	proc	near

	cmp	bx,hStaticBitmap	;Is this the static bitmap?
ifdef DEBUG
        jnz     @F
        jmp     exitSanctionGlobal      ;  Yes, don't trash it
@@:
else
        jz      exitSanctionGlobal      ;  Yes, don't trash it
endif

;	mov	cx,bmCount[di]		;Let them get ripped.
;	jcxz	SanctionBitmap10
;	jmp	exitDeleteObject

	mov	cx,bmCount[di]		;Let us log the error, if selected.
	jcxz	SanctionBitmap10
	push	bx			
        GdiLogError DBF_WARNING, ERR_DELOBJSELECTED, "Selected object deleted"
	pop	bx

SanctionBitmap10:
	mov	si,bx			;Save the handle

	test	[di].bmFlags,BITMAP_DEVICE
	jz	not_device_bitmap

;----------------------------------------------------------------
; deleting DEVICE BITMAP
;
; for the lpPDevice, we want to pass in lp to the actual device,
; not a possible bitmap patched up as the DC's PDevice.  get the
; pointer to the real PDevice (we know it's locked) to pass down.
;----------------------------------------------------------------
	cCall	GlobalLock,<[di].bmhPDevice>
	push	dx
	push	ax			; lpPhysDevice

	mov	cx,-(OBJ_BITMAP-MIN_OBJ+1)
	push	cx			; bitmap object
	xor	ax,ax
	push	ax
	push	ax			; no logical device

	cCall	GlobalLock,<[di].bmhBits>
	push	dx			; physical device is bitmap itself
	push	ax

	xor	ax,ax
	push	ax
	push	ax			; no font xform

	mov	bx,bmpLDevice[di]
	cCall	OEMRealizeO[bx]		; unrealize and ignore return value

	cCall	GlobalUnlock,<[di].bmhBits>
	cCall	GlobalUnlock,<[di].bmhPDevice>

not_device_bitmap:
	mov	cx,bmhPlane[di] 	;Get the separately alloced Plane
	jcxz	SanctionBitmap30	;if its one big segment blow just unlock that

SanctionBitmap20:
	cCall	GlobalFree,<cx> 	;Free the a separately allocated segment

SanctionBitmap30:
	cCall	GlobalFree,<bmhBits[di]>;Free the bitmap
	cCall	FreeObject,<si> 	;Free the local descriptor

exitSanctionGlobal:
	mov	ax,1			;Show success

errSanctionGlobal:
	ret

SanctionBitmap	endp

;--------------------------Public-Routine-------------------------------;
; SanctionPalette
;
; The given Palette is freed if possible.
;
; Entry: BX = handle to the object.
;	 DI = pointer to opbject.
;	 SI = twice object number.
;
; Returns: AX = 1.
;
; Error Returns: AX = 0.
;
; Registers Destroyed: BX, CX, DX, DI, SI, ES, flags.
;
; Calls: GlobalFree
;	 FreeObject
;
; History:
;  Wed 24-Dec-1986 12:33:11	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;  Friday 9-February-1990 16:26   -by-   Ron Gery [rong]
; put in RIP for deleting selected palette under DEBUG
;  Sunday 11-February-1990 15:58   -by-   Ron Gery [rong]
; took out the RIP: just let the memory be free
;-----------------------------------------------------------------------;

Public	SanctionPalette
SanctionPalette	proc	near
	mov	si,bx

; this RIP should only be put back in after the following is done:
; 1) when a NEWFRAME comes along, the palette must be "passed on" to the
;    new metaDC that is created.
; 2) in LockDC and UnlockDC, the palette usage count must be adjusted 
;    accordingly (like other objects and their lock count)

if 0
ifdef DEBUG
	cmp	[di].ilpUseCount,0	; selected into any DCs?
	jz	SanctionPalette20	;   no.  delete it
	mov	ax,0117h		; arbitrary error code
	cCall	FatalExit,<ax>		; RIP city
endif
endif

SanctionPalette20:
	cCall	GlobalFree,<ilphPal[di]>
	cCall	FreeObject,<si> 	 ;Free the local descriptor

	cmp	si,hCurPalette		; deleting current palette?
	jnz	finish_pal_delete	
	mov	hCurPalette,0		;   yes. invalidate current

finish_pal_delete:
	mov	ax,1			;Show success
	ret

SanctionPalette	endp
page

;--------------------------Public-Routine-------------------------------;
; SanctionBrush
;
; The given brush is deleted.  If the brush is a pattern brush,
; then the bitmap associated with it is also deleted.
;
; Entry: BX = handle to the object.
;	 DI ==> object start.
;
; Returns: AX = 1.
;
; Error Returns: AX = 0.
;
; Registers Destroyed: BX, CX, DX, DI, SI, ES, flags.
;
; Calls: GlobalFree
;	 LocalDispose
;
; History:
;  Wed 24-Dec-1986 12:33:11	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

SanctionBrush	proc	near

	cmp	ilBrushOverhead.lbStyle[di],BS_PATTERN
	jz	sanction_the_pattern

	cmp	ilBrushOverhead.lbStyle[di],BS_DIBPATTERN
	jnz	SanctionObject		;Not a patterned brush

; for DIBPATTERN brushes, the handle in lpHatch must be freed as 
; it is for normal brushes.

sanction_the_pattern:
hbm	equ    ilBrushOverhead.lbHatch[di]
	defw   hbm

	Save	<bx>			 ;Save object chain over call
	cCall	GlobalFree,<hbm>	;The bitmap is only kept in global
;	jmp	SanctionObject
	errn$	SanctionObject

SanctionBrush	endp
page

;--------------------------Public-Routine-------------------------------;
; SanctionObject
;
; The given object is deleted.	All physical objects associated
; with the logical object are also deleted.
;
; Entry: BX = handle to the object.
;
; Returns: AX = 1.
;
; Error Returns:
;
; Registers Destroyed: BX, CX, DX, DI, SI, ES, flags.
;
; Calls: LocalDispose
;
; History:
;  Wed 24-Dec-1986 12:33:11	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

Public	SanctionObject

SanctionObject	proc	near

	LMhtoP	bx		    ; point to the logical object

	mov	ax,ilObjType[bx]    ; map object type to OEM object ID
	sub	ax,MIN_OBJ
	inc	ax
	neg	ax		    ; negate to indicate disposal
	mov	objectType,ax	    ; save the type

send_more_objects:
	mov	di,hLDevHead	    ; get the first logical object

	mov	bx,[bx] 	    ; get a physical brush handle
	or	bx,bx		    ; see if we're at the end of the chain
	jz	we_never_found_it

	LMHtoP	bx		    ; get a physical brush pointer

	mov	cx,word ptr ipPenDevice[bx]

	errnz	ipBrushDevice-ipPenDevice

try_again_log:
	LMHtoP	di

	mov	si,hPDevBlock[di]
try_again_phys:
	LMHtoP	si

	cmp	cx,word ptr PDevCount[si]
	jz	we_found_it

next_pdeviceblock:
	mov	si,hNextPhysDev[si]
	or	si,si
	jz	next_ldevice
	jmp	try_again_phys

next_ldevice:
	mov	di,hNextLogDev[di]
	or	di,di
	jz	we_never_found_it
	jmp	try_again_log


we_found_it:
; call the device to delete
;
;   si = pointer to PDeviceBlock
;   di = pointer to LDeviceBlock

;	test	dpRaster[si],RC_GDI15_OUTPUT
;	jz	we_never_found_it

	Save	<bx>
	cCall	GlobalLock,<hPDevData[si]>

	push	bx	    ;save bx over the calls

	push	dx			; lpPDevice
	push	ax

	push	objectType

	push	ds			; object block is in our DS
	mov	ax,bx
	mov	dx,ipBrushOverhead

	cmp	objectType,(-(OBJ_PEN-MIN_OBJ+1))
	jnz	its_a_brush
	mov	dx,ipPenOverhead

its_a_brush:
	add	ax,dx
	push	ax			; --> object (pen or brush)

	xor	ax,ax
	push	ax
	push	ax

	push	ax
	push	ax

	cCall	OEMRealizeO[di]
	pop	bx

	Save	<bx>
	cCall	GlobalUnlock,<hPDevData[si]>
	jmp	send_more_objects

we_never_found_it:
	mov	bx,hObj
	cCall	LocalDispose
	jmp	exitSanctionGlobal

SanctionObject	endp
page

;--------------------------Public-Routine-------------------------------;
; SanctionFont
;
; The given font is deleted.
;
; Entry: BX = handle to object.
;
; Returns: AX = 1.
;
; Error Returns: AX = 0.
;
; Registers Destroyed: BX, CX, DX, DI, SI, ES, flags.
;
; Calls: DeleteFont
;
; History:
;  Wed 24-Dec-1986 12:49:03	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

SanctionFont	proc	near

	cCall	DeleteFont,<bx>
	ret

SanctionFont	endp
page

;--------------------------Public-Routine-------------------------------;
; SanctionRgn
;
; The given region is deleted.
;
; Entry: BX = handle to object.
;
; Returns: AX = 1.
;
; Error Returns: AX = 0.
;
; Registers Destroyed: BX, CX, DX, DI, SI, ES, flags.
;
; Calls: FreeObject
;
; History:
;  Wed 24-Dec-1986 12:49:03	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;
SanctionRgn	proc	near

	cCall	FreeObject,<bx>
	or	ax,ax
	jnz	aaaaa			;Success
	jmp	exitSanctionGlobal	;Success
aaaaa:

	xor	ax,ax
	ret				;Failure

SanctionRgn	endp
page

;--------------------------Public-Routine-------------------------------;
; SanctionDC
;
; The given Display Context is deleted.
;
; Entry: BX = handle to object.
;
; Returns: AX = 1.
;
; Error Returns: AX = 0.
;
; Registers Destroyed: BX, CX, DX, DI, SI, ES, flags.
;
; Calls: DeleteDC
;
; History:
;  Wed 24-Dec-1986 12:49:03	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

SanctionDC	proc	near

	cCall	DeleteDC,<bx>
	ret

SanctionDC	endp

;nproc	endp

sEnd	code
end
