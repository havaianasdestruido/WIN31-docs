        Title   GDI Object Manager
        %out    Objman
        page    ,132
;----------------------------Module-Header------------------------------;
; Module Name: objman.asm
;
; GDI Object Manager.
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
        include gdixform.inc
        include gditype.inc
        include gdiinfo.inc
        include gdidc.inc
        include gdipen.inc
        include gdibrush.inc
        include gdibitm.inc
        include gdilfont.inc
        include gdimeta.inc
	include gdimem.inc
	.286p
        .list


        externFP    GlobalFree
        externFP    GlobalSize
	externFP    FreeObject
        externFP    GlobalAlloc
        externNP    GDIGlobalAlloc
	externFP    GlobalReAlloc
        externFP    GlobalHandle
        externFP    GetCurrentTask
        externFP    SetBitmapBits
        externNP    GDILocalAlloc
        externFP    GlobalWire
        externFP    GlobalUnWire
	externNP    LC2DC
	ExternFP    CheckMetaFile
	ExternFP    XTrans
	ExternFP    GetPBitmap
	ExternFP    CopyBitmap
	ExternFP    GetAtom
	ExternNP    HowLongIsIt
	ExternFP    farHowLongIsIt

extrn	__ahincr:ABS		; increment to get to next segment

sBegin  data

	ExternW fInitFinished
	ExternW hStaticBitmap
	ExternW	hScreenDC
	ExternW Helv_atom
	ExternW Symbol_atom
	ExternW Tms_Rmn_atom
	ExternW ZapfDingbats_atom
	ExternW Zapf_Dingbats_atom
	ExternD ObjectCount

sEnd    data


sBegin  code
assumes cs,code
assumes ds,data

;--------------------------Public-Routine-------------------------------;
; HPEN FAR PASCAL CreatPenIndirect(LOGPEN FAR *)
; LOGPEN FAR *  pObj;
;
; Create a given logical pen indirectly. Returns handle to pen if no
; error.
;
; Entry:   pObj = pointer to object.
;
; Returns: AX = 0 if no space available.
;          ZF = 1 if no space available.
;
;          AX = handle otherwise.
;          BX = handle.
;          ZF = 0.
;          ES:DI => past object copied.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 13:16:13     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreatePenIndirect,<FAR,PUBLIC,LOADDS>,<si,di>

        parmd   pObj

cBegin

        mov     si,OBJ_PEN
        mov     di,SIZE LogPen
        mov     bx,SIZE LogPen
        cCall   <FAR PTR MoveObject>, <pObj>
;       call FAR PTR MoveObject

cEnd
page

;--------------------------Public-Routine-------------------------------;
; HPEN FAR PASCAL CreatePen(short, short, DWORD)
; short PenStyle;
; short X;
; short PenColor;
;
; The given logical pen is created.
;
; Return: AX = 0 if error.
;         AX = hLogPen if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 13:16:13     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreatePen,<FAR,PUBLIC,LOADDS>

        parmw   PenStyle                ;Style of the pen
        parmw   X                       ;X size of pen
        parmd   PenColor                ;Color of the pen

cBegin

        push    SEG_PenColor            ; push pen structure onto stack.
        push    OFF_PenColor
        xor     ax,ax
        push    ax                      ;Set Y part of width = 0
        push    X
        push    PenStyle

        errnz   lopnStyle
        errnz   lopnWidth-lopnStyle-2
        errnz   lopnColor-lopnWidth-4

        mov     ax,sp
        regptr  ptr1,ss,ax              ; ptr1 => top of stack.
	cCall	ICreatePenIndirect,<ptr1> ;call routine to create pen.
	add	sp,size LogPen		; clean up stack.
cEnd
page

;--------------------------Public-Routine-------------------------------;
; HBITMAP FAR PASCAL CreateBitmapIndirect(BITMAP FAR *)
; BITMAP FAR *  lpObj;
;
; The given bitmap is copied into GDI space.  If the pointer
; to the bits is non-null, then the bits of the bitmap will also
; be copied.
;
; Return: AX = 0 if error.
;         AX = handle to bitmap if successful.
;
; Warnings: Currently, bitmaps > 64K will not work correctly.
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 13:56:30     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   CreateRealBitmapIndirect,<FAR,PUBLIC>,<si,di>

        ParmD   lpObj                   ;Pointer to a bitmap descriptor
	ParmW	hDC			; if DC attached to bitmap


        Locald  widthPlanes             ; local variables.
        Locald  totalBytes
        LocalW  hPlane
        LocalW  bBigBitmap
        LocalB  fBelowLine
	LocalW	fBitFlags

ifdef   DEBUG
	LocalW  hTask
endif;  DEBUG

cBegin

        mov     fBelowLine,cl

	mov	fBitFlags,0		; assume no special flags


        GDIRequestSem
        les     di,lpObj                ;--> bitmap descriptor
        mov     cx,es:bmWidth[di]       ;Is the width or the height zero
        jcxz    ReturnStatic1

        mov     cx,es:bmHeight[di]
        or      cx,cx
        jnz     AroundIt

ReturnStatic1:
        jmp     ReturnStatic

AroundIt:
if 0	; take out for device bitmaps
        mov     ax,es:bmType[di]        ;Make sure this is a memory bitmap
        or      ax,ax
        jnz	CB_ErrorReturn		;Not a memory descriptor, error
endif
CBitmapIndirect0:
	mov	bx,hDC
	or	bx,bx
	jz	non_compatible_bitmap

	LMHtoP	bx
	mov	bx,[bx].pPDeviceBlock

	test	[bx].dpRaster,RC_DEVBITS
	jz	non_compatible_bitmap

	cCall	GetPBitmap,<hDC,lpObj>
	or	ax,dx
	jz	non_compatible_bitmap
	cmp	dx,08000h
	jz	CB_ErrorReturn		; error return.  can't allocate

	mov	si,ax			; handle to the bitmap
        mov     hPlane,dx		; no extra plane
        mov     bBigBitmap,dx		; don't care about big bitmap
	or	fBitFlags,BITMAP_DEVICE	; mark as a device bitmap

	jmp	AllocPlane10

CB_ErrorReturn:
	jmp	CBitmapIndirect60


non_compatible_bitmap:
        mov     ax,es:bmWidthBytes[di]  ;Get the width
        test    al,1                    ;Is the width odd or zero?
        jnz     NoHandleFailure         ;  Yes, hose them

        mul     cx                      ;Remember we have the height here
        mov     OFF_widthPlanes,ax      ;Save this result since its one of
        mov     SEG_widthPlanes,dx      ;   the bitmap fields

        xor     cx,cx                   ;Multiply one plane's worth
        mov     hPlane,cx
        mov     bBigBitmap,cx

        mov     cl,es:bmPlanes[di]      ;by number of planes
        dec     cx
        jcxz    CBitmapIndirect2

CBitmapIndirect1:
        add     ax,OFF_widthPlanes
        adc     dx,SEG_widthPlanes
        loop    CBitmapIndirect1

CBitmapIndirect2:
        mov     OFF_totalBytes,ax
        mov     SEG_totalBytes,dx

        add     ax,ipBits+4             ;Add in descriptor overhead + slop
        adc     dx,0                    ;  (bx) = 0

        errnz   ipBits-32               ;Want the bits to be segment aligned

        jz      CBitmapIndirect5        ;Bitmap is less than 64k

        add     dx,ax
        cmp     dx,1
        jz      CBitmapIndirect5        ;Bitmap is 64k exactly
					;Otherwise, bitmap must be > 64k.
CBitmapIndirect3:
        inc     hPlane                  ;show we're going to need a separate
                                        ;   plane for the bits
        mov     ax,ipBits
        cwd

CBitmapIndirect5:
        farPtr  bmSize,dx,ax

ifdef DISABLE_NO_EMM
        mov     cl,fBelowLine
        or      cl,cl
        jnz     AllocBelowLine
        cmp     word ptr fInitFinished,0 ;Has Initialization completed?
        je      AllocBelowLine          ;  No
AllocAboveLine:
	mov	bx,GMEM_FIXED+GMEM_SHARE   ;assume static bitmap
        cmp     hStaticBitmap,0         ;Will this be the static bitmap?
        je      StaticBit               ;  Yes
	mov	bx,GMEM_MOVEABLE+GMEM_SHARE  ;	No
        jne     StaticBit
AllocBelowLine:
endif
	mov	bx,GMEM_FIXED+GMEM_SHARE ;Assume static bitmap
        cmp     hStaticBitmap,0         ;Will this be the static bitmap?
        je      StaticBit               ;  Yes
	mov	bx,GMEM_MOVEABLE+GMEM_SHARE ;  No

StaticBit:
        cCall   GlobalAlloc,<bx,bmSize>
        or      ax,ax                   ;Error?
        jnz     CBitmapIndirect20       ;  No, continue

NoHandleFailure:
        jmp     CBitmapIndirect60       ;Abort because of error

CBitmapIndirect10:
        jmp     CBitmapIndirect55

ReturnStatic:
        mov     ax,[hStaticBitmap]
        jmp     CBitmapIndirect45

CBitmapIndirect20:
        mov     si,ax                   ;Remember hBitmap
        GDIGLOBALLOCK  ax

CBitmapIndirect22:
        jcxz    CBitmapIndirect10

        push    ds                      ;Save ds
        mov     es,dx                   ;--> destination bitmap
        mov     di,ax
        push    si                      ;  (Save handle to bitmap)

        cld
        lds     si,lpObj                ;Point to the source

        mov     al,bmPlanes[si]
        xor     ah,ah
        mul     bmWidthBytes[si]        ;bx = widthBytes * planes
        mov     bx,ax

;!!!!!!
	xor	ax,ax
	stosw				; don't copy bmType field
	inc	si
	inc	si

        mov     cx,(SIZE Bitmap-2) / 2
	.errnz	bmType
	.errnz	bmWidth-bmType-2
        rep     movsw                   ;Move the Bitmap structure (we just move
                                        ;   junk over the bits pointer
        mov     ax,OFF_widthPlanes
        stosw
        mov     ax,SEG_widthPlanes
        stosw

        xor     ax,ax                   ;Zero bmlpPDevice
        stosw
        stosw                           ;Set widthPlanes

        mov     cx,SEG_totalBytes
        jcxz    CBitmapIndirect30
        add     cx,OFF_totalBytes
        dec     cx
        jz      CBitmapIndirect30

	mov	ax,__ahincr		;increment to get to next segment
        inc     bBigBitmap

CBitmapIndirect30:
        stosw

        mov     dx,1                    ;set dx:ax to 64k
        xor     ax,ax
        div     bx                      ;scans per segment = 64k div (widthBytes * Planes)
        stosw

        mov     ax,dx
        stosw                           ;fill Bytes = 64k mod widthBytes

        xor     ax,ax                   ;Set unused fields to zero
        stosw
        stosw

        errnz   bmType
        errnz   bmWidth-bmType-2
        errnz   bmHeight-bmWidth-2
        errnz   bmWidthBytes-bmHeight-2
        errnz   bmPlanes-bmWidthbytes-2
        errnz   bmBitsPixel-bmPlanes-1
        errnz   bmBits-bmBitsPixel-1
        errnz   bmWidthPlanes-bmBits-4
        errnz   bmlpPDevice-bmWidthPlanes-4
        errnz   bmSegmentIndex-bmlpPDevice-4
        errnz   bmScanSegment-bmSegmentIndex-2
        errnz   bmFillBytes-bmScanSegment-2
        errnz   ipBits-bmFillBytes-6

        pop     si                      ;Restore the handle to the bitmap
        pop     ds                      ;Restore our ds

        mov     cx,hPlane
        jcxz    AllocPlane10

Public	AllocPlane
AllocPlane:
        cwd                             ;ax is still zero, dx:ax = 0

        mov     cx,bBigBitmap
        jcxz    noExtra

;----------------------------------
; calculate the size of a huge bitmap.
;
; height/scans_per_seg = number of 64K chunks
; remainder of above is scans in last segment
; remainder * num_planes = bytes in last segment
;----------------------------------
	xor	bx,bx			; ES:BX --> start of bitmap header

	mov	ax,es:[bx].bmHeight	; DX:AX = height
	div	es:[bx].bmScanSegment
	mov	SEG_totalBytes,ax	; number of 64K chunks
	mov	ax,dx
	mul	es:[bx].bmWidthBytes

	mov	dl,byte ptr es:[bx].bmPlanes
	xor	dh,dh
	mul	dx

	mov	OFF_totalBytes,ax	; number of bytes in last segment
	mov	dx,SEG_totalBytes
	jmps	allocate_bitmap

noExtra:
        add     ax,OFF_totalBytes
        adc     dx,SEG_totalBytes

allocate_bitmap:
        regptr  numBytes,dx,ax
        cCall   GDIGlobalAlloc,<numBytes>
        jcxz    AllocPlane15
        mov     hPlane,ax

AllocPlane10:

ifdef   DEBUG
        cCall   GetCurrentTask          ; Get current task handle
        or      ax,ax
        jz      AllocPlane13
        mov     hTask,ax
endif;  DEBUG

        mov     ax,SIZE ilBitmap
        cCall   GDILocalAlloc,<ax>
        or      cx,cx
        jnz     AllocPlane20

AllocPlane13:
        jmp     CBitmapIndirect50

AllocPlane15:
        jmp     CBitmapIndirect53

AllocPlane20:
        mov     bx,ds
        mov     es,bx
        mov     bx,ax
        LMHtoP  di,bx

        xor     ax,ax
        stosw
        mov     ax,OBJ_BITMAP
        stosw

        mov     ax,word ptr ObjectCount
        stosw
        mov     ax,word ptr ObjectCount+2
        stosw
	xor	ax,ax
	stosw				; no MetaList yet
	.errnz	ilObjType-2
	.errnz	ilObjCount-ilObjType-2
	.errnz	ilObjMetaList-ilObjCount-4

ifdef   DEBUG
        stosw                           ; 0 selection count
        .errnz  ilObjSelCount-ilObjMetaList-2

        mov     ax,hTask                ; current task handle
        stosw
        .errnz  ilObjTask-ilObjSelCount-2
endif;  DEBUG

        add     word ptr ObjectCount,1
        adc     word ptr ObjectCount+2,0
        mov     ax,si
        stosw
        xor     ax,ax
        stosw                           ;bmCount
        stosw                           ;bmhDC
        stosw                           ;bmMagicX
        stosw                           ;bmMagicY

        mov     ax,hPlane               ;the number of sepAlloced planes
        stosw

; if device bitmap, we need to attach the owner PDevice to it

	xor	ax,ax			; assume no attached PDevice
	xor	cx,cx			; and no LDevice
	test	fBitFlags,BITMAP_DEVICE	; a device bitmap?
	jz	no_attached_pdev	;   no.  nothing to attach

	push	bx
	mov	bx,hDC
	LMHtoP	bx
	mov	ax,[bx].hPDevice
	mov	cx,[bx].pLDevice
	pop	bx

no_attached_pdev:
	stosw				; bmhPDevice
	mov	ax,cx
	stosw				; bmpLDevice

        xor     ax,ax
        mov     cx,bBigBitmap
        jcxz    CBitmapIndirect35

        mov     al,BITMAP_64K		; mark as >64K

CBitmapIndirect35:
	or	ax,fBitFlags		; other possible flags
        stosw				; set flags (bmhFlags)

        errnz   bmCount-bmhBits-2
        errnz   bmhDC-bmCount-2
        errnz   bmMagicX-bmhDC-2
        errnz   bmMagicY-bmMagicX-2
        errnz   bmhPlane-bmMagicY-2
        errnz   bmhPDevice-bmhPlane-2
        errnz   bmpLDevice-bmhPDevice-2
        errnz   bmFlags-bmpLDevice-2

        mov     di,bx
        GDIGLOBALUNLOCK  si                 ;we can unlock the global header at
        mov     si,di

        les     di,lpObj                    ;see if there are bits to initialize the
        mov     cx,word ptr es:bmBits[di]   ;bitmap with
        or      cx,word ptr es:bmBits+2[di]
        jcxz    CBitmapIndirect40

lpBits  equ     es:bmBits[di]
        defd    lpBits

        cCall   SetBitmapBits,<si,totalBytes, lpBits>

CBitmapIndirect40:
        mov     ax,si

CBitmapIndirect45:
        GDIClearSem

cEnd

CBitmapIndirect50:
        mov     cx,hPlane
        jcxz    CBitmapIndirect53
        cCall   GlobalFree,<cx>

CBitmapIndirect53:
        GDIGLOBALUNLOCK  si                 ;we can unlock the global header at

CBitmapIndirect55:
        cCall   GlobalFree,<si>

CBitmapIndirect60:
        xor     ax,ax
        jmp     short   CBitmapIndirect45


;--------------------------Public-Routine-------------------------------;
; CreateBitmapIndirect
;
; real entry point
;--------------------------Public-Routine-------------------------------;

cProc	ICreateBitmapIndirect,<FAR,PUBLIC,LOADDS>,<si,di>
        ParmD   lpObj                   ;Pointer to a bitmap descriptor

cBegin  
        xor     cx,cx           ;Show default memory allocation
	cCall	CreateRealBitmapIndirect,<lpObj,cx>
cEnd    


page


;--------------------------Public-Routine-------------------------------;
; HBITMAP FAR PASCAL CreateBitmap(short, short, BYTE, BYTE, LPSTR)
; short WidthInBits;
; short Height;
; BYTE  Planes;
; BYTE  Pixels;
; LPSTR lpBits;
;
; A bitmap is created from the parameters passed in.  If the pointer
; to the bits is non-null, then the bits of the bitmap will also be
; copied.
;
; Return: AX = 0 if error.
;         AX = handle to bitmap if successful.
;
; Warnings: Currently, bitmaps > 64K will not work correctly.
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 14:07:37     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   CreateRealBitmap,<FAR,PUBLIC>,<di>  ;NOTE! SI NOT SAVED

        parmw   WidthInBits             ;Width in pixels
        parmw   Height                  ;Height in pixels
        parmb   Planes                  ;Planes
        parmb   Pixels                  ;Pixels
        parmd   lpBits                  ;Pointer to bits to stuff in
	ParmW	hDC			; if there is a DC attached
        LocalB  fBelowLine

        localv  LocalBitMap,%(SIZE BITMAP)

cBegin
        mov     fBelowLine,cl
        mov     ax,ss                   ;--> local bitmap structure
        mov     es,ax                   ;  and save a copy of ptr
        lea     di,LocalBitmap
        cld

        xor     ax,ax                   ;Set bitmap type to memory bitmap
        stosw
        errnz   bmType

        mov     ax,WidthInBits          ;Set width
        mov     bx,ax                   ;  (needed later)
        stosw
        errnz   bmWidth-bmType-2

        mov     ax,Height
        stosw
        errnz   bmHeight-bmWidth-2

        mov     cl,Pixels               ;Get #bits/pixel
        xor     ch,ch
        mov     ax,bx
        mul     cx                      ;Compute # bits/line
        add     ax,15                   ;Wrap up to a word boundary
        adc     dx,0
        shr     dx,1
        rcr     ax,1                    ;/8 for bytes
        shr     dx,1
        rcr     ax,1
        shr     dx,1
        jnz     CreateBitmap2           ;To big for us, abort
        rcr     ax,1
        and     al,0FEH                 ;Make sure word boundary
        stosw                           ;Save widthbytes
        errnz   bmWidthBytes-bmHeight-2

        mov     al,Planes               ;Save #planes
        mov     ah,cl                   ;Save #pixels
        stosw
        errnz   bmPlanes-bmWidthBytes-2
        errnz   bmBitsPixel-bmPlanes-1

        mov     ax,OFF_lpBits
        stosw
        mov     ax,SEG_lpBits           ;Set the pointer to the bits
        stosw
        errnz   bmBits-bmBitsPixel-1

;       The physical bitmap structure has been set up. Create the bitmap
;       by using the indirect code.  For bitmaps, its easier to create
;       with indirection since this code here must first compute a width.

        regptr  ptr1,ss,di              ;Pointer to bitmap descriptor
        lea     di,LocalBitmap          ;Should set up the pointer
        mov     cl, fBelowLine
        cCall   CreateRealBitmapIndirect,<ptr1, hDC>

ExitCreateBitmap:

cEnd

CreateBitmap2:
        xor     ax,ax
        jmp     ExitCreateBitmap


;--------------------------Private-Routine-------------------------------;
; BOOL FAR PASCAL MakeObjectPrivate(HANDLE hObj, BOOL bPrivate)
;
; Marks/Unmarks an object as private and returns the previous 
; setting.  Private objects cannot be deleted by DeleteObject.
; This was put in for USER but there may turn out to be other uses...
;
; Return: AX = previous setting of private bit
;
; Warnings: none
;
; Effects:
;
; History:
;  Tue 29-Oct-1991 21:25:00     -by-    Ken Sykes           [kensy]
; Wrote it.
;-----------------------------------------------------------------------;

cProc	MakeObjectPrivate,<FAR,PUBLIC,LOADDS>,<si,di>
        parmW   hObj            ; handle to mark
        parmW   bPrivate        ; non-zero => private, zero => public
cBegin
	Valid?	hObj,exitMakeObjectPrivate,OBJ_PEN,OBJ_METAFILE

        mov     ax,[bx].ilObjType       ; get return value ready
        and     ax,ObjPrivate           ;

        and     [bx].ilObjType,NOT ObjPrivate   ; clear old bit

        cmp     bPrivate,0
        je      exitMakeObjectPrivate   ; if user asked to clear we're done

        or      [bx].ilObjType,ObjPrivate

exitMakeObjectPrivate:        
cEnd


;--------------------------Public-Routine-------------------------------;
; CreateBitmap
;
;--------------------------Public-Routine-------------------------------;

cProc	ICreateBitmap,<FAR,PUBLIC,LOADDS>,<si,di>

        parmw   WidthInBits             ;Width in pixels
        parmw   Height                  ;Height in pixels
        parmb   Planes                  ;Planes
        parmb   Pixels                  ;Pixels
        parmd   lpBits                  ;Pointer to bits to stuff in

cBegin
        xor     cx,cx	          ;Show default memory allocation
	cCall	CreateRealBitmap,<WidthInBits,Height,Planes,Pixels,lpBits,cx>
cEnd


;--------------------------Public-Routine-------------------------------;
; CreateUserBitmap
;
;--------------------------Public-Routine-------------------------------;

cProc   CreateUserBitmap,<FAR,PUBLIC,LOADDS>,<si,di>

        parmw   WidthInBits             ;Width in pixels
        parmw   Height                  ;Height in pixels
        parmb   Planes                  ;Planes
        parmb   Pixels                  ;Pixels
        parmd   lpBits                  ;Pointer to bits to stuff in

cBegin
        mov     cl,80h
        xor     ax,ax	          ;Show default memory allocation

	cCall	CreateRealBitmap,<WidthInBits,Height,Planes,Pixels,lpBits,ax>
cEnd



page

;--------------------------Public-Routine-------------------------------;
; MoveObject
;
; The given object is moved into local space, and its header initialized.
; **NOTE** pObj must be the only parameter on the stack.
;
; Entry: DI = object size to COPY.
;        SI = object type.
;	 BX = object size to ALLOCATE.
;        pObj = pointer to object.
;
; Returns: AX = 0 if no space available.
;          ZF = 1 if no space available. (no longer valid)
;
;          AX = handle otherwise.
;          BX = handle.
;;;;       ZF = 0.    (no longer valid)
;	   ES:DI => object copied, not the GDI header of the object!
;
; Error Returns:
;
; Registers Destroyed: BX, CX, DX, SI, direction.
;
; Calls: GDILocalAlloc
;
; History:
;  Mon 22-Dec-1986 17:10:47     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   MoveObject,<FAR,PUBLIC>
        parmD   pObj

ifdef   DEBUG
        localW  hTask
endif;  DEBUG

cBegin
        GDIRequestSem

ifdef   DEBUG
        save    <bx>
        cCall   GetCurrentTask
        or      ax,ax
        jz      MoveObject1
        mov     hTask,ax                ;Save Current task handle
endif;  DEBUG

        add     bx,SIZE ilObjHead       ;Add in the overhead size

        cCall   GDILocalAlloc,<bx>
        jcxz    MoveObject1             ;  No, return error

        mov     bx,ax                   ;Save the handle
        mov     cx,di                   ;Get size of logical object
        LMHtoP  di,bx                   ;--> where object will be saved
        mov     dx,ds
        mov     es,dx

        xor     ax,ax                   ;Null out first on chain
        cld
        stosw

        mov     ax,si                   ;Get and store the type
        stosw
        errnz   ilObjType-2

	mov	ax,ObjectCount.lo
        stosw
	mov	ax,ObjectCount.hi
        stosw
	add	ObjectCount.lo,1
	adc	ObjectCount.hi,0
	xor	ax,ax
	stosw				; no MetaList to start with
	.errnz	ilObjType-2
	.errnz	ilObjCount-ilObjType-2
	.errnz	ilObjMetaList-ilObjCount-4

ifdef   DEBUG
        stosw                           ; 0 selection count
        .errnz  ilObjSelCount-ilObjMetaList-2

        mov     ax,hTask                ;Get Current task handle
        stosw
	.errnz	ilObjTask-ilObjSelCount-2
endif;  DEBUG

	mov	ax,di
        lds     si,pObj                 ;--> to source
        rep     movsb                   ; and move source in
        mov     ds,dx                   ;Restore ds:
	mov	di,ax			;Restore di
        mov     ax,bx                   ;Set handle for exit

MoveObject1:
        GDIClearSem
cEnd

page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL SetBitmapDimension(HANDLE,short,short)
; HANDLE hBit;
; short  x;
; short  y;
;
; Set the new dimension of the bitmap, return old dimension.
;
; Entry: per parameters.
;
; Returns:  AX = old bmMagicX;
;           DX = old bmMagicY;
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 14:29:53     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetBitmapDimension,<FAR,PUBLIC,LOADDS>

        parmw   hBit
        parmw   x
        parmw   y

cBegin
        GDIRequestSem
        Valid?  hBit,exitSetBitmapDimension,OBJ_BITMAP

        mov     ax,x
        mov     dx,y
        xchg    bmMagicX[bx],ax
        xchg    bmMagicY[bx],dx

exitSetBitmapDimension:
        GDIClearSem


cEnd

page

;--------------------------Public-Routine-------------------------------;
; DWORD FAR PASCAL GetBitmapDimension(HANDLE)
; HANDLE hBit;
;
; Return the current bitmap dimensions.
;
; Entry: per parameters.
;
; Returns: AX = x dimension.
;          DX = y dimension.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 14:49:15     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	IGetBitmapDimension,<FAR,PUBLIC,LOADDS>

        parmw   hBit

cBegin
        GDIRequestSem
        Valid?  hBit,exitGetBitmapDimension,OBJ_BITMAP

        mov     ax,bmMagicX[bx]
        mov     dx,bmMagicY[bx]

exitGetBitmapDimension:
        GDIClearSem

cEnd


;--------------------------Public-Routine-------------------------------;
; HANDLE FAR PASCAL UnlockBitmap(HANDLE)
; HANDLE    hBit;
;
; Unlocks the given bitmap.
;
; Entry: per parameters.
;
; Returns: AX = handle.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 14:49:15     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   UnlockBitmap,<FAR,PUBLIC>,<si>

        parmw   hBit

cBegin
        ValidDebug?  hBit,OBJ_BITMAP

        mov     si,hBit
        or      si,si                       ;make sure the handle in non zero
        jz      exitUnlockBitmap
        LMHtoP  si                          ;si --> local Bitmap header

        mov     cx,bmhPlane[si]             ;cx = number of separate segments
        jcxz    UnlockBitmap20              ;   if cx = 0 the header and bits
                                            ;   are one, so we only need one unlock
UnlockBitmap10:
        GDIGLOBALUNLOCK  bmhPlane[si]       ;There are separate bits so we need
                                            ;   to unlock them
UnlockBitmap20:
        GDIGLOBALUNLOCK  bmhBits[si]        ;unlock the bitmap since thats this
                                            ;   function's purpose.

exitUnlockBitmap:

cEnd


;--------------------------Public-Routine-------------------------------;
; HANDLE FAR PASCAL LockBitmap(HANDLE)
; HANDLE    hBit;
;
; Locks the given bitmap.
;
; Entry: per parameters.
;
; Return: AX = handle.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 14:49:15     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   LockBitmap,<FAR,PUBLIC>,<si,di,bx,es>

        parmw   hBit

cBegin
        ValidDebug?  hBit,OBJ_BITMAP

        xor     ax,ax
        cld
        mov     si,hBit                     ;make sure the handle is valid
        or      si,si
        jz      exitLockBitmap

LockBitmap5:
        LMHtoP  si                          ;si --> local Bitmap Header

        GDIGLOBALLOCK  bmhBits[si]          ;lock the global header down
        jcxz    exitLockBitmap

bitmap_locked:
        mov     es,dx
        mov     di,ax

        add     ax,ipBits

        mov     cx,bmhPlane[si]             ;if where are no separate segments
        jcxz    LockBitmap10                ;   we're done

        Save    <es>
        GDIGLOBALLOCK  cx                   ;lock down a handle
        jcxz    errLockBitmap               ;   we're done

LockBitmap10:
        mov     word ptr es:bmBits+2[di],dx
        mov     word ptr es:bmBits[di],ax

        mov     dx,es
        mov     ax,di

exitLockBitmap:
        mov     cx,dx
        or      cx,ax

cEnd

errLockBitmap:
        GDIGLOBALUNLOCK  bmhBits[si]

        xor     ax,ax                       ;dx:ax = 0
        cwd

        jmp     exitLockBitmap



;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetTextJustification(HDC,short,short)
; HDC	hDC;
; short newBreakExtra;
; short newBreakCount;
;
; Set Text Justification.
;
; Entry: per parameters.
;
; Returns: AX = 0 if error.
;	   AX = 1 if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 10:59:00	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetTextJustification,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC
	parmw	newTBreakExtra
	parmw	newBreakCount

	localv	TransPts,%(SIZE RECT)

cBegin
	GDIRequestSem
	mov	si,hDC
	Valid?	si,exitSetTextJustification,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? si,METASETTEXTJUSTIFICATION,exitSetTextJustification

	VNotify? si,bx
	mov	si,bx			;--> DC

	mov	ax,newTBreakExtra
	or	ax,newBreakCount
	jz	itsZero 		;check if they're both zero

	mov	ax,ss
	mov	es,ax
	lea	di,TransPts		;TransPts[0] = 0
	xor	ax,ax			;TransPts[1] = 0
	stosw				;TransPts[2] = newTBreakExtra
	stosw				;TransPts[3] = 0
	mov	ax,newTBreakExtra
	stosw
	xor	ax,ax
	stosw

	sub	di,SIZE RECT		;put the pointer to points back
	mov	cx,2
	mov	bx,1
	call	LC2DC		        ;LPtoDP(hDC, (LPPOINT)TransPts, 2)

	mov	ax,TransPts.right	;newTBreakExtra = TransPts[2]-TransPts[0];
	sub	ax,TransPts.left

	lea	di,phDrwMode.TBreakExtra[si]
	mov	cx,ds
	mov	es,cx
	stosw				;phDrwMode.TBreakExtra = TBreakExtra
	cwd
	mov	cx,newBreakCount	;(80186 cannot do idiv from mem)
	idiv	cx
	stosw				;phDrwMode.BreakExtra = TBreakExtra/BreakCount
	mov	ax,newBreakCount
	sar	ax,1
	inc	ax
	stosw				;phDrwMode.BreakErr = BreakCount/2+1
	mov	ax,dx
	stosw				;phDrwMode.BreakRem = TBreakExtra%BreakCount
	mov	ax,newBreakCount	;phDrwMode.BreakCount = BreakCount
	stosw
	jmp	short	SetTextJustification10
itsZero:
	mov	cx,ds
	mov	es,cx
	lea	di,phDrwMode.TBreakExtra[si]

	stosw				;phDrwMode.TBreakExtra = 0
	stosw				;phDrwMode.BreakExtra = 0
	stosw				;phDrwMode.BreakErr = 0
	stosw				;phDrwMode.BreakRem = 0
	stosw

	errnz	BreakExtra-TBreakExtra-2
	errnz	BreakErr-BreakExtra-2
	errnz	BreakRem-BreakErr-2
	errnz	BreakCount-BreakRem-2
	errnz	CharExtra-BreakCount-2

SetTextJustification10:
	mov	ax,1

exitSetTextJustification:
	GDIClearSem

cEnd

;--------------------------Public-Routine-------------------------------;
; short FAR PASCAL SetTextCharacterExtra(HDC,short)
; HDC	hDC;
; short CharacterExtra;
;
; Set the Text CharacterExtra value to the given value.
;
; Entry: per parameters.
;
; Returns: AX = -1 if error, else
;	   AX = old CharacterExtra value.
;
; Warnings:
;
; Effects:
;
; History:
;  Thu 22-Jan-1987 10:59:00	-by-	Kent Settle	    [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ISetTextCharacterExtra,<FAR,PUBLIC,LOADDS>,<si,di>

	parmw	hDC
	parmw	CharacterExtra

	localv	TransPts,%(SIZE RECT)
	localw	OldCharacterExtra

cBegin
	GDIRequestSem
	mov	si,hDC			;get the DC
	Valid?	si,error_exitSetTextCharacter,OBJ_DC,OBJ_METAFILE
	TAltMetaFile? si,METASETTEXTCHAREXTRA,exitSetTextCharacter

	VNotify? si,bx
	mov	si,bx			;--> DC

	cCall	XTrans,<hDC, phDrwMode.CharExtra[si]>
	mov	OldCharacterExtra,ax	;Save the old char Extra

	mov	ax,ss
	mov	es,ax
	lea	di,TransPts		;TransPts[0] = 0
	xor	ax,ax			;TransPts[1] = 0
	stosw				;TransPts[2] = CharacterExtra
	stosw				;TransPts[3] = 0
	mov	ax,CharacterExtra
	stosw
	xor	ax,ax
	stosw

	sub	di,SIZE RECT		;put the pointer to points back
	mov	cx,2
	mov	bx,1			;Transform the points
	call	LC2DC		        ;si saved over call

	mov	ax,TransPts.right      ;CharExtra = TransPts[2]-TransPts[0]
	sub	ax,TransPts.left
	mov	phDrwMode.CharExtra[si],ax  ;Set the new value

SetTextCharacter10:
	mov	ax,OldCharacterExtra	    ;Return the old

exitSetTextCharacter:
	GDIClearSem

cEnd

error_exitSetTextCharacter:
        dec     ax
        jmp     exitSetTextCharacter

sEnd code

page

createSeg _DCSTUFF,DCSTUFF,byte,public,CODE
sBegin	    DCSTUFF
assumes     cs,DCSTUFF
assumes     ds,DATA
;--------------------------Public-Routine-------------------------------;
; HBRUSH FAR PASCAL CreateBrushIndirect(LOGBRUSH FAR *)
; LOGBRUSH FAR *    pObj;
;
; The given brush is copied into local storage space.  If the
; brush is a pattern brush, then the bits for the brush will also
; be copied and the handle adjusted.
;
; Return: AX = 0 if error.
;         AX = handle to logical brush if OK.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 13:20:38     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreateBrushIndirect,<FAR,PUBLIC,LOADDS>,<si,di>

        ParmD   pObj

        Localw  hPhysBitmap             ;Handle to physical bitmap
        Localw  hBrushBitmap            ;Handle to new bitmap
        Localw  hLogBrush               ;Handle to the created brush
        Localw  Bitmaplength            ;Length of bitmap & descriptor
        Localw  OriginalBitmap          ;Length of bitmap & descriptor

	LocalW	nDIBSize
	LocalW	hDIBOrig
	LocalW	hDIBCopy

cBegin

        GDIRequestSem                   ; move brush into local space and
        mov     si,OBJ_BRUSH            ; initialize its header.
        mov     di,(SIZE LogBrush)	; amount of info to copy
        mov     bx,(SIZE ilBrushBLK) - (SIZE ilObjHead)
        cCall   <FAR PTR MoveObject>, <pObj>
;       call FAR PTR MoveObject
        or      ax,ax
        jz      exitCreateBrushIndirect ;Error, return 0

        LMHtoP  di,bx                   ; DI => handle for the brush.

        cmp     ilBrushOverhead.lbStyle[di],BS_DIBPATTERN
        jz	CreateDIBBrush
                                        ; is it a patterned brush?
        cmp     ilBrushOverhead.lbStyle[di],BS_pattern
        jz      CreateBitmapBrush       ;  Yes, gag for a while

exitCreateBrushIndirect:
        GDIClearSem

cEnd

; brush is a DIB pattern brush.  we need to make a copy of the DIB
; for our own use and save the handle that we are given in case they 
; want to get it back.

CreateDIBBrush:
        mov     hLogBrush,ax            ;Save handle to brush
        mov     di,ilBrushOverhead.lbHatch[di]  ;Get handle to the bitmap
        mov     hDIBOrig,di

	cCall	GlobalSize,<di>
	farptr	dwSize,dx,ax
	or	dx,dx			; is it >64K?
	jz	ok_size
jmpCreateBitmapBrush3:
	jmp	CreateBitmapBrush3	; yes.  don't allow it

ok_size:
	mov	nDIBSize,ax

	cCall	GlobalAlloc,<GMEM_MOVEABLE+GMEM_SHARE,dwSize>	   ; mem for DIB copy
	or	ax,ax
	jz	jmpCreateBitmapBrush3	; no memory.  fail create

	mov	hDIBCopy,ax
	cCall	GlobalLock,<ax>
	mov	si,dx			; remember address

	cCall	GlobalLock,<di>
	
	push	ds

	mov	ds,dx
	assumes	ds,nothing

	mov	es,si
	mov	si,ax
	mov	di,ax

	mov	cx,nDIBSize
	shr	cx,1
	rep	movsw			; DWORD aligned, so even byte count
	
	pop	ds
	assumes	ds,data

	cCall	GlobalUnlock,<hDIBCopy>
	cCall	GlobalUnlock,<hDIBOrig>

        mov     ax,hLogBrush            ;Set handle to new bitmap into brush
        mov     bx,ax
        LMHtoP  bx
	mov	cx,hDIBCopy
        mov     ilBrushOverhead.lbHatch[bx],cx
        mov     cx,hDIBOrig
        mov     ilBrushhBitmap[bx],cx
        jmp     exitCreateBrushIndirect

CreateBitmapBrush:

;       The brush is a pattern brush.  Allocate space for the
;       bitmap descriptor and bitmap bits in global storage.
;       As with all GDI created bitmaps, the bits for the
;       bitmap will follow after the descriptor.

        mov     hLogBrush,ax            ;Save handle to brush
        mov     di,ilBrushOverhead.lbHatch[di]  ;Get handle to the bitmap
        Valid?  di,CreateBitmapBrush3,OBJ_BITMAP
        mov     OriginalBitmap,di       ; and save it for later
        xor     ax,ax                   ; indicate error condition.
        mov     di,bx                   ; DI => handle of the bitmap.
        test    bmFlags[di],BITMAP_64K  ; if the bitmap is >64k just fail
        jnz     fjmpCreateBitmapBrush3
        cmp     bmhPlane[di],ax
	je	no_plane

fjmpCreateBitmapBrush3:
        jmp     CreateBitmapBrush3      ; make sure the handle to the separate
                                        ; plane is zero.
no_plane:
        mov     ax,bmhBits[di]          ;Get the real global handle
        mov     hPhysBitmap,ax          ;and save it for later

	cCall	LockBitmap,<OriginalBitmap>
	mov	es,dx
	mov	si,ax

; if the original bitmap is a device bitmap AND it belongs to an
; easily trackable DC (ie the screen's DC), use a compatible bitmap
; instead a normal copy so that the copy can be a device version

	mov	bx,OriginalBitmap
	LMHtoP	bx
	test	[bx].bmFlags,BITMAP_DEVICE
	jz	non_device_copy
	mov	ax,[bx].bmhPDevice	; PDevice owning bitmap
	mov	bx,hScreenDC
	LMHtoP	bx
	cmp	ax,[bx].hPDevice	; is it screen's PDevice?
	jnz	non_device_copy

	cCall	<far ptr ICreateCompatibleBitmap>,<hScreenDC,es:[si].bmWidth,es:[si].bmHeight>
	jmps	copy_created

non_device_copy:
	xor	ax,ax
	push	es:[si].bmBits.sel
	push	es:[si].bmBits.off
	mov	es:[si].bmBits.sel,ax	; don't initialize bits in create
	mov	es:[si].bmBits.off,ax

	farptr	lpBitmap,es,si
	push	es
	cCall	<FAR PTR ICreateBitmapIndirect>,<lpBitmap> ; create the bitmap.
	pop	es

	pop	es:[si].bmBits.off	; restore real bits pointer
	pop	es:[si].bmBits.sel

copy_created:
        or      ax,ax
        jz      CreateBitmapBrush2      ; jump if error.

	push	ax
	cCall	CopyBitmap,<ax,OriginalBitmap>
	pop	ax

        or      ax,ax
        jz      CreateBitmapBrush2      ; jump if error.
        jmp     short   CreateBitmapBrush5

CreateBitmapBrush2:
	cCall	UnlockBitmap,<OriginalBitmap>

;       Something was wrong with hPhysBitmap.  Free the space allocated
;       for the brush.

CreateBitmapBrush3:
	cCall	FreeObject,<hLogBrush>
        xor     ax,ax                   ;Return 0 to show error

CreateBitmapBrush4:
        jmp     exitCreateBrushIndirect



;       Ok, the old and new bitmaps have been locked down and
;       we can now copy the bitmap structure and bits over to
;       the new bitmap area.   Remember that all bitmaps
;       that were allocated by GDI have the bits immediately
;       following the descriptor (+2 bytes).
;
;       The handle to the original bitmap will be saved in the logical
;       brush structure just behind the log brush structure itself

CreateBitmapBrush5:
        mov     si,ax
        LMHtoP  di,si                   ; di --> bitmap's local header
        mov     di,bmhBits[di]
	cCall	FreeObject,<ax>
	cCall	UnlockBitmap,<OriginalBitmap>

        mov     ax,hLogBrush            ;Set handle to new bitmap into brush
        mov     bx,ax
        LMHtoP  bx
        mov     ilBrushOverhead.lbHatch[bx],di
        mov     di,OriginalBitmap       ;  bitmap after the logical brush structure
        mov     ilBrushhBitmap[bx],di
        jmp     CreateBitmapBrush4      ;Return handle to brush to caller
page

;--------------------------Public-Routine-------------------------------;
; HBRUSH FAR PASCAL CreateSolidBrush(DWORD)
; DWORD     BrushColor;
;
; A solid brush is created from the given parameters.
;
; Return: AX = 0 if error.
;         AX = hLogBrush if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 13:28:44     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   CreateSolidBrush,<FAR,PUBLIC,LOADDS>

        parmd   BrushColor

cBegin
        mov     ax,BS_SOLID             ;Set brush style
        xor     bx,bx                   ;Zero hatch index
        mov     cx,SEG_BrushColor       ;Set cx:dx = color
        mov     dx,OFF_BrushColor
	call	CreateBrush		;Create the brush
cEnd
page

;--------------------------Public-Routine-------------------------------;
; HBRUSH FAR PASCAL CreateHatchBrush(short, DWORD)
; short HatchIndex;
; DWORD BrushColor;
;
; A hatched brush is created from the given parameters.
;
; Return: AX = 0 if error.
;         AX = hLogBrush if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 13:28:44     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreateHatchBrush,<FAR,PUBLIC,LOADDS>

        parmw   HatchIndex
        parmd   BrushColor

cBegin
        mov     ax,BS_HATCHED           ;Set brush style
        mov     bx,HatchIndex           ;Set hatch index
        mov     cx,SEG_BrushColor       ;Set cx:dx = color
        mov     dx,OFF_BrushColor
	call	CreateBrush		;Create the brush
cEnd
page


;--------------------------Public-Routine-------------------------------;
; HBRUSH FAR PASCAL CreatePatternBrush(HBITMAP)
; HBITMAP   hBrushBits;
;
; A pattern brush is created from the given parameters.
;
; Return: AX = 0 if error.
;         AX = hLogBrush if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 13:32:15     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreatePatternBrush,<FAR,PUBLIC,LOADDS>

        parmw   hBrushBits

cBegin
        mov     ax,BS_PATTERN           ;Set brush style
        mov     bx,hBrushBits           ;Bitmap handle is stuffed here
        xor     cx,cx                   ;Clear color
        xor     dx,dx
	call	CreateBrush		;Create the brush
cEnd

;--------------------------Public-Routine-------------------------------;
; CreateDIBPatternBrush
;
; A pattern brush is created from the given parameters.
;
; Return: AX = 0 if error.
;         AX = hLogBrush if success.
;
; Warnings:
;
; Effects:
;
; History:
;-----------------------------------------------------------------------;

cProc	ICreateDIBPatternBrush,<FAR,PUBLIC,LOADDS>

	ParmW	hPackedDIB
	ParmW	wUsage

cBegin
	mov	ax,BS_DIBPATTERN
	mov	bx,hPackedDIB
        mov	dx,wUsage
        xor	cx,cx			; clear high word of color
	call	CreateBrush		;Create the brush
cEnd

;--------------------------Public-Routine-------------------------------;
; CreateBrush
;
; A brush is created from the given parameters.
;
; Entry: AX = brush style.
;        BX = hatch index or bitmap handle.
;        CX:DX = color (DWORD).
;
; Returns: AX = handle to the brush.
;
; Error Returns: AX = 0.
;
; Registers Destroyed: BX, CX, DX, ES, flags.
;
; Calls: CreateBrushIndirect
;
; History:
;  Wed 24-Dec-1986 13:38:16     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

CreateBrush     proc    near

        push    bx                      ;Push hatch index
        push    cx                      ;Push msw of color
        push    dx                      ;Push lsw of color
        push    ax                      ;Push brush style

        errnz   lbStyle
        errnz   lbColor-lbStyle-2
        errnz   lbHatch-lbCOlor-4

        mov     ax,sp                   ;Play this safe!
        regptr  ptr1,ss,ax
	cCall	ICreateBrushIndirect,<ptr1>
        add     sp,SIZE LogBrush        ;Clean structure from the stack
        ret

CreateBrush     endp

sEnd DCSTUFF

page

createSeg _FONTLOAD,FONTLOAD,byte,public,CODE
sBegin	    FONTLOAD
assumes     cs,FONTLOAD
assumes     ds,DATA

;--------------------------Public-Routine-------------------------------;
; HFONT FAR PASCAL CreateFontIndirect(LOGFONT FAR *)
; LOGFONT FAR *     pObj;
;
; The given logical font is created.
;
; Return: AX = 0 if error.
;         AX = hLogFont if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 13:38:16     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreateFontIndirect,<FAR,PUBLIC,LOADDS>,<si,di>

        ParmD   pObj

cBegin
        les     di,pObj                 ;Scan the name of the font to
        add     di,lfFaceName           ;  determine the length of the string
        call    farHowLongIsIt          ;Get length of font name
	add     cx,(SIZE LogFont)-1	; add in rest of structure size

	inc	cx
	and	cx,0FFFEh		; WORD-align the size

        mov     di,cx                   ;Set length for move
        mov     bx,cx                   ;set length for allocation (same)
        mov     si,OBJ_FONT
        cCall   <FAR PTR MoveObject>, <pObj>
	or	ax,ax			; did it succeed?
	jz	cfi_error_exit
	push	ax
	lea	bx,[di].lfFaceName	; point to copy of log font
	cCall	GetAtom,<ds,bx> 	; AX = an atom for the face name
	or	ax,ax			; does an atom already exist?
	jz	cfi_success
 						        
; make sure that the char set is correct for a Symbol/ZapfDingBats font. 
; (Some apps, like Excel, ask for a Symbol font but they have the char set 
; set to ANSI. PowerPoint has the same problem with ZapfDingBats.)

	cmp	ax,Symbol_atom		; is it the symbol font
	mov	bl,SYMBOL_CHARSET	; assume it is.
	jz	cfi_stuff_it
							   
	cmp	ax,ZapfDingbats_atom	; is it zapfdingbats?
	jz	cfi_stuff_it		; yes. BL has the right char set

	cmp	ax,Zapf_Dingbats_atom	; is it zapf dingbats?
	jz	cfi_stuff_it		; yes. BL has the right char set

; The following hack is for Legacy 2.0. When a printer does not enumerate
; a "Tms Rmn" font, the app enumerates and gets the log font for "Script"
; and then creates a font with the name "Tms Rmn" but with the char set and
; family taken from the log font for Script. Here, we will set the char set
; for a "Tms Rmn" font to be ANSI. (Refer to bug # 10342).
;
; -amitc- 01/06/92.

	cmp	ax,Tms_Rmn_atom		; is it the "Tms Rmn" font ?
	mov	bl,ANSI_CHARSET		; assume it is.
	jz	cfi_stuff_it

; Some apps, like Publisher, create a Helv font but have the pitch field 
; specified a FIXED. To work around this, we will patch the pitch value for
; a request for a "Helv" font to be variable.

	cmp	ax,Helv_atom
	jnz	cfi_success
	and	[di].lfPitchAndFamily,NOT PITCH_MASK
	or	[di].lfPitchAndFamily,VARIABLE_PITCH
	jmps	cfi_success

cfi_stuff_it:
	mov	[di].lfCharSet,bl	;  force correct charset
cfi_success:
	pop	ax


cfi_error_exit:

cEnd
page


;--------------------------Public-Routine-------------------------------;
; HFONT FAR PASCAL CreateFont(short, short, short, short, short, BYTE,
;                   BYTE, BYTE, BYTE, BYTE, BYTE, BYTE, BYTE, LPSTR)
; short     FontHeight;
; short     FontWidth;
; short     EscAngle;
; short     Orientation;
; short     Weight;
; BYTE      Italic;
; BYTE      Underline;
; BYTE      Strikeout;
; BYTE      CharSet;
; BYTE      OutPrecision;
; BYTE      ClipPrecision;
; BYTE      Quality;
; BYTE      Pitch;
; LPSTR     lpFaceName;
;
; The given logical font is created.
;
; Return: AX = 0 if error.
;         AX = hLogFont if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 13:42:58     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreateFont,<FAR,PUBLIC,LOADDS>,<si,di>

        parmw   FontHeight
        parmw   FontWidth
        parmw   EscAngle
        parmw   Orientation
        parmw   Weight
        parmb   Italic
        parmb   Underline
        parmb   Strikeout
        parmb   CharSet
        parmb   OutPrecision
        parmb   ClipPrecision
        parmb   Quality
        parmb   Pitch
        parmd   lpFaceName

cBegin
        cld
	mov	ax,SEG_lpFaceName
	or	ax,OFF_lpFaceName	; is there a face name at all?
	jz	no_face_name

        les     di,lpFaceName           ;Copy face name to stack
        call    farHowLongIsIt
        inc     cx                      ;Word alignment must be maintained
        and     cl,0FEh
        sub     sp,cx                   ;Facename will go at ss:sp
        mov     di,sp                   ;Set pointer where facename will go
        push    ds                      ;Don't want to destroy DS
        lds     si,lpFaceName
        mov     ax,ss
        mov     es,ax
        rep     movsb
        pop     ds
	jmps	face_name_done

no_face_name:
	mov	di,sp			; for stack restoration at end
	push	ax			; a NULL-terminated NULL face name

face_name_done:
        mov     ah,Pitch                ; push font structure onto stack.
        mov     al,Quality
        push    ax
        mov     ah,ClipPrecision
        mov     al,OutPrecision
        push    ax
        mov     ah,CharSet
        mov     al,Strikeout
        push    ax
        mov     ah,Underline
        mov     al,Italic
        push    ax
        push    Weight
        push    Orientation
        push    EscAngle
        push    FontWidth
        push    FontHeight

        errnz   lfHeight
        errnz   lfWidth-lfHeight-2
        errnz   lfEscapement-lfWidth-2
        errnz   lfOrientation-lfEscapement-2
        errnz   lfWeight-lfOrientation-2
        errnz   lfItalic-lfWeight-2
        errnz   lfUnderline-lfItalic-1
        errnz   lfStrikeOut-lfUnderline-1
        errnz   lfCharSet-lfStrikeOut-1
        errnz   lfOutPrecision-lfCharSet-1
        errnz   lfClipPrecision-lfOutPrecision-1
        errnz   lfQuality-lfClipPrecision-1
        errnz   lfPitchAndFamily-lfQuality-1
        errnz   lfFaceName-lfPitchAndFamily-1

        mov     ax,sp                   ; create the font.
        regptr  ptr1,ss,ax
	cCall	ICreateFontIndirect,<ptr1>
        mov     sp,di

cEnd    CreateFont

sEnd FONTLOAD

createSeg _DCSTUFF,DCSTUFF,byte,public,CODE
sBegin	    DCSTUFF
assumes     cs,DCSTUFF
assumes     ds,DATA
page

;--------------------------Public-Routine-------------------------------;
; HBITMAP FAR PASCAL CreateCompatibleBitmap(HDC, short, short)
; HDC   hDC;
; short WidthInBits;
; short Height;
;
; A bitmap whose color format is compatible with the color format of
; the given device is created.
;
; Return: AX = 0 if error.
;         AX = hBitmap if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 14:07:37     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	ICreateCompatibleBitmap,<FAR,PUBLIC,LOADDS>

;        parmw   hDC
;        parmw   WidthInBits
;        parmw   Height

cBegin  <nogen>

        xor     cx,cx           ;Show default memory allocation
	jmp	CompatibleBitmap
;       jmpnext

cEnd    <nogen>
page

;--------------------------Public-Routine-------------------------------;
; HBITMAP FAR PASCAL CreateDiscardableBitmap(HDC, short, short)
; HDC   hDC;
; short WidthInBits;
; short Height;
;
; A bitmap whose color format is compatible with the color format of the
; given device is created, which can be discarded.
;
; Return: AX = 0 if error.
;         AX = hBitmap if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 14:12:45     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc   CreateUserDiscardableBitmap,<FAR,PUBLIC>

;        parmw   hDC
;        parmw   WidthInBits
;        parmw   Height

cBegin  <nogen>
        mov     cx,0101h
;        mov     cl,1                    ;Show use specified parameters
;       jmpnext stop
       jmp     CompatibleBitmap
;       errn$   CompatibleBitmap

cEnd    <nogen>

cProc	ICreateDiscardableBitmap,<FAR,PUBLIC,LOADDS>

;        parmw   hDC
;        parmw   WidthInBits
;        parmw   Height

cBegin  <nogen>
; discard but above line
        mov     cx,0100h                  ;Show use specified parameters
        jmpnext stop
;       jmp     CompatibleBitmap
        errn$   CompatibleBitmap

cEnd    <nogen>

;--------------------------Public-Routine-------------------------------;
; HBITMAP FAR PASCAL CompatibleBitmap(HDC, short, short)
; HDC   hDC;
; short WidthInBits;
; short Height;
;
; A bitmap whose color format is compatible with the color format of the
; given device is created, with the given memory manager flags.
;
; Return: AX = 0 if error.
;         AX = hBitmap if success.
;
; Warnings:
;
; Effects:
;
; History:
;  Wed 24-Dec-1986 14:12:45     -by-    Kent Settle         [kentse]
; Added headers and comments.
;-----------------------------------------------------------------------;

cProc	CompatibleBitmap,<FAR,PUBLIC,LOADDS>,<si>

        parmw   hDC
        parmw   WidthInBits
        parmw   Height
	LocalB	mmFlags 		;(ch)
	LocalB	fBelowLine		;(cl)
cBegin
	mov	mmFlags,ch		;ParmR
	mov	fBelowLine,cl		;ParmR

        GDIRequestSem
        Valid?  hDC,CompatibleBitmap10,OBJ_DC,OBJ_METADC

        mov     al,dcBitsPixel[bx]
        mov     dl,dcPlanes[bx]

        xor     si,si
        regptr  ptr1,si,si              ;Null pointer for the bits
        push    cx
        cCall   CreateRealBitmap,<WidthInBits,Height,dx,ax,ptr1,hDC>
        pop     cx
        or      si,ax                   ;Save handle to bitmap
        jz      CompatibleBitmap10      ;Error, abort now
        or      ch,ch
        jz      CompatibleBitmap10
if  0
        mov     cx,mmflags              ;Create a discardable bitmap?
        jcxz    CompatibleBitmap10      ;Is not discardable
endif
        LMHtoP  bx,si                   ;--> logical bitmap
        xor     dx,dx
        farptr  longzero,dx,dx          ;Will be ignored for modify
	cCall	GlobalReAlloc,<bmhBits[bx],longzero,GMEM_MODIFY+GMEM_DISCARDABLE>

; if this was a >64K bitmap, we need to mark the second half as 
; discardable, too.
;  Wednesday 23-November-1988 16:39   -by-   Ron Gery [rong]

	LMHtoP	bx,si
	test    [bx].bmFlags,BITMAP_64K  ; if the bitmap is >64k 
	jz	CompatibleBitmap5

	xor	ax,ax
	farptr  longzero,ax,ax          ;Will be ignored for modify
	cCall	GlobalReAlloc,<[bx].bmhPlane,longzero,GMEM_MODIFY+GMEM_DISCARDABLE>

CompatibleBitmap5:
        mov     ax,si			; return handle

CompatibleBitmap10:
        GDIClearSem

cEnd
page

sEnd DCSTUFF

createSeg _INIT,INIT,byte,public,CODE
sBegin	    INIT
assumes     cs,INIT
assumes     ds,DATA
page

cProc	GDIMoveBitmap,<FAR,PUBLIC,EXPORTED>,<si,di>

        parmw   hBit

cBegin
        mov     si,hBit                     ;get bitmap into si
        LMHtoP  si                          ;si --> local Bitmap Header
        cCall   GlobalWire, <bmhBits[si]>   ;lock the global header down
        cCall	GlobalUnWire,<bmhBits[si]>  ; wire increases the lock count
cEnd

;  cProc   GDIGetBitsGlobal,<FAR,PUBLIC>,<si>
cProc	GDIInit2,<FAR,PUBLIC,EXPORTED>,<si>

        parmw   hFirst
        parmw   hSecond  

cBegin
        mov     si,hFirst                   ;get bitmap into si
        LMHtoP  si                          ;si --> local Bitmap Header

        cmp     hSecond,0
        jz      SkipH2
        cmp     hSecond,0FFFFh              ; Is it -1?
        jnz     RepH2 

        mov     bmhBits[si],0               ;  Yes, zero it.
        jmp     EndGetBits

RepH2:                                       
;       mov     bmhBits[si],hSecond         ;  No, Replace it.
        mov     ax,hSecond
        mov     bmhBits[si],ax
        jmp     EndGetBits

SkipH2:
        mov     ax,bmhBits[si]              ;lock the global header down


EndGetBits:

cEnd
sEnd INIT
end
