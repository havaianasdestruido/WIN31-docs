;****************************************************************************
;*									    *
;*  WINPROPS.ASM -							    *
;*									    *
;*	Windows Property List Management Routines			    *
;*									    *
;****************************************************************************

;
; NOTE! THIS FILE IS NOW OBSOLETE, AND HAS BEEN REPLACED BY WINPROPS.C
;

errnz	    1	    ; OBSOLETE!

ifdef DISABLE

include user.inc

ExternFP <AddAtom>
ExternFP <DeleteAtom>
ExternFP <FindAtom>
ExternFP <GetAtomName>
ExternFP <LocalAlloc>
ExternFP <LocalReAlloc>
ExternFP <LocalFree>

createSeg _%SEGNAME, %SEGNAME, BYTE, PUBLIC, CODE

assumes cs,%SEGNAME
assumes ds,DATA

sBegin	DATA
; The following two variables can be useful iff the call back function for
; EnumProps() does not yield. This assumption is to be documented;
;
; wCurPropKey contains the PropKey of the Current property being enumerated
; by EnumProps() function. If wCurPropKey is zero, then we are NOT within
; EnumProps.

wCurPropKey	   dw	0

; When a property gets removed, we must know whether it is the Current
; property for the EnumProps(); If so, we have to take care in EnumProps().
; This flag is used for this purpose;
; If fCurPropDeleted is TRUE, then the current propert had been deleted;

fCurPropDeleted    db	0

sEnd	DATA


sBegin %SEGNAME

;*--------------------------------------------------------------------------*
;*									    *
;*  SetProp() - 							    *
;*									    *
;*--------------------------------------------------------------------------*

cProc SetProp, <FAR, PUBLIC>

ParmW hwnd
ParmD lpszKey
ParmW hData

cBegin
	push	hWnd
	pushd	lpszKey
	push	hData
	xor	ax, ax	; This function is called from an application;
	push	ax	; So, ax = FALSE  => Property is external;
	cCall	<far ptr InternalSetProp>
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  InternalSetProp() -							    *
;*									    *
;*	This will be called only from within USER; with the last parameter  *
;*	as INTERNAL; This helps while Enumerating the properties in deciding*
;*	whether a property is an internal one or External one;		    *
;*--------------------------------------------------------------------------*
;Not really NODATA but rather, assumes ds is set to user's ds so we avoid
;window's prolog
cProc InternalSetProp, <FAR, PUBLIC, NODATA>, <si, di>

ParmW hwnd
ParmD lpszKey
ParmW hData
ParmW wFlags

; SI = prop list handle
; DI = prop list pointer

cBegin
	    mov     si,hwnd		    ; SI = hwnd
	    CheckHwnd si
	    jz	    SPExit1

	    ; Is lpszKey NULL?
	    mov     ax,off_lpszKey
	    or	    ax,seg_lpszKey
SPExit1:    jnz	    SPContinue
	    jmp	    SPExit		    ; Yes, exit
SPContinue:

	    ; Does the hwnd already have a property list?
	    mov     di,[si].wndhProp	    ; DI = property list handle
	    or	    di,di
	    jnz     SPAppend		    ; Yes, skip

	    ; Allocate the new list in multiples of 16(-1) for speed.  This
	    ; way it won't be necessary to move the object when we add props.
	    mov     bx,(size PROPLIST - size PROP + size PROP) or 0Fh
	    AllocH  ST_PROP,bx			    ; Do NOT use ax as the parameter for this macro
	    or	    ax,ax		    ; Did we get an error?
	    jz	    SPExit		    ; Yup, return zero

	    ; Store the new handle.
	    mov     [si].wndhProp,ax
	    xmov    di,ax		    ; DI = new handle

	    ; Lock down the property list.
	    LockH   di,si

	    ; Init the count to zero.
	    mov     [si].plCount,0
	    jmps    SPAdd		    ; Fall into add code

SPAppend:
	    ; We are appending to an existing list.  Does the list already
	    ; contains lpszKey?
	    LockH   di,si		    ; SI = pPropList
	    les     ax,lpszKey		    ; ES:AX = lpszKey
	    mov	    dx, wFlags
	    call    FindProp
	    jz	    SPStoreHandle	    ; Yup, just replace the handle

	    ; Add the new prop to the end of the list.
	    mov     si,[di]		    ; SI = pPropList

	    ; Calculate the new list's size.
	    mov     ax,[si].plCount	    ; NewSize = Number of props
	    inc     ax			    ;	+ (one for the new item)
	    mov	    bx, ax	    	    ;	* sizeof(PROP)
	    errnz   <size PROP - 5>
	    shl	    ax, 1
	    shl	    ax, 1
	    add	    ax, bx
	    errnz <size PROPLIST - size PROP - 2>
	    inc     ax			    ;	+ size PROPLIST - size PROP
	    inc     ax

	    ; Bump up to the next multiple of 16 for speed.
	    or	    al,0Fh

	    ; Realloc the handle to the new size.
	    UnlockH di
	    ReAllocH di,ax
	    LockH   di,si
	    or	    ax,ax		    ; Error?
	    jz	    SPErrExit		    ; Yup, die

SPAdd:
	    ; Fix for Bug #1207 -- if an atom is passed as lpszKey, AddAtom()
	    ; should not be called again; Check for this.
	    ; --SANKAR-- 07-30-89 
	    les	    ax, lpszKey
	    mov	    bx, es
	    or	    bx, bx
	    jz	    SP_Atom	; Yeah! It is already an atom.

	    ; No! This is just a string; Convert it into an atom by AddAtom()

	    or	    wFlags, STRING_PROP	; Remember that it is a string;
	    push    bx		; Segment part of lpszKey
	    push    ax		; Offset part of lpszKey
	    call    AddAtom	; Get the corresponding atom
	    or	    ax, ax	; Check for failure
	    jz	    SPErrExit	; Yup! Die.

SP_Atom:    ; ax contains the atom value of lpszKey
	    push    ax			    ; Preserve the new key

	    ; Increment the list's item count.
	    mov     ax,[si].plCount	    ; AX = old item count
	    inc     word ptr [si].plCount
	    call    plindex		    ; Calc &si->plProps[plCount]
	    pop     [si].propKey	    ; Jam in the key

SPStoreHandle:
	    mov     bx,hData		    ; Store the handle
	    mov     [si].propHandle,bx
	    mov	    bx, wFlags
	    and	    [si].propFlags, NOT(INTERNAL_PROP_MASK OR STRING_PROP_MASK)
	    or	    [si].propFlags, bl
	    mov     ax,TRUE		    ; Return TRUE
SPErrExit:
	    UnlockH di			    ; Unlock the prop list

SPExit:
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  GetProp() - 							    *
;*									    *
;*--------------------------------------------------------------------------*

; Get the handle to the specified property.

cProc GetProp, <FAR, PUBLIC>

ParmW hwnd
ParmD lpszKey

cBegin
	push	hwnd
	pushd	lpszKey
	xor	ax, ax
	push	ax	; wFlags = 0 => Consider only external props
	cCall	<far ptr InternalGetProp>
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  InternalGetProp() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

; Get the handle to the specified property.
;Not really NODATA but rather, assumes ds is set to user's ds so we avoid
;window's prolog
cProc InternalGetProp, <FAR, PUBLIC, NODATA>, <si,di>

ParmW hwnd
ParmD lpszKey
ParmW wFlags

cBegin

	    ; Get pPropList in SI using GetPpl().
	    mov     bx,hwnd
	    call    GetPpl		    ; SI = pPropList
	    jz	    gp20		    ; Error? Return NULL

	    les     ax,lpszKey		    ; ES:AX = lpszKey
	    mov	    dx, wFlags		    ; DX = wFlags
	    call    FindProp
	    mov     ax,[si].propHandle	    ; AX = property handle

	    ; Did FindProp() find the key?
	    jz	    gp10		    ; Yup, return AX
	    xor     ax,ax		    ; Nope, return NULL
gp10:
	    UnlockH di			    ; Unlock the property list
gp20:

cEnd



;*--------------------------------------------------------------------------*
;*									    *
;*  FindProp() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Searches for the given key in a property list.
;
; Entry:
;   ES:AX = lpszKey
;   SI	  = pPropList
;   DX    = INTERNAL_PROP   => if only internal props are to be considered
;	  = EXTERNAL_PROP   => if only external props are to be considered.
;
; Return:
;   NZ/Z indicates Success/Failure
;   If Success,
;     SI  = pProp
;   else
;     SI  = pLastProp

LabelNP <PUBLIC, FindProp>
	    ; Is this an Integer Atom (i.e. seg_lpszKey == 0)?
	    mov     bx,es
	    or	    bx,bx
	    jz	    fp10		    ; Yup, skip

	    push    dx			    ; Save the Flags
	    ; AX = FindAtom(lpszKey);
	    push    es
	    push    ax
	    call    FindAtom
	    pop	    dx			    ; Restore the flags
	    or	    ax,ax		    ; Error?
	    jnz     fp10		    ; Nope, continue
	    cmp     ax,1		    ; Yup, set NZ and return
	    ret

fp10:
	    mov     cx,[si].plCount	    ; CX = Item count

	    ; SI = pFirstProp
	    errnz   <plProps - 2>
	    inc     si
	    inc     si
	    jmps    fp20

fploop:
	    ; Move on to next property.
	    add     si,size PROP
fp20:
	    cmp     ax,[si].propKey
	    jnz     fpendloop
	    ; Compare if the Internal/External flag matches the request
	    mov	    bl, [si].propFlags
	    and	    bx, INTERNAL_PROP_MASK
	    cmp	    bx, dx
fpendloop:  loopnz  fploop
	    ret

;*--------------------------------------------------------------------------*
;*									    *
;*  RemoveProp() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Remove property and return its handle.

cProc RemoveProp, <FAR, PUBLIC>

ParmW hwnd
ParmD lpszKey

cBegin
	push	hwnd
	pushd	lpszKey
	xor	ax, ax
	push	ax
	cCall	<far ptr InternalRemoveProp>
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  InternalRemoveProp() -						    *
;*									    *
;*--------------------------------------------------------------------------*

; Remove property and return its handle.

;Not really NODATA but rather, assumes ds is set to user's ds so we avoid
;window's prolog
cProc InternalRemoveProp, <FAR, PUBLIC, NODATA>, <si,di>

ParmW hwnd
ParmD lpszKey
ParmW wFlags

cBegin

	    ; Get pPropList in SI, hPropList in DI.
	    mov     bx,hwnd		    ; BX = hwnd
	    call    GetPpl		    ; SI = pPropList
	    jz	    rpexit

	    ; Is the key in the list?
	    les     ax,lpszKey		    ; ES:AX = lpszKey
	    mov	    dx, wFlags
	    call    FindProp
	    jz	    rp03		    ; Yup, continue
	    UnlockH di			    ; Nope, unlock and return FALSE
	    xor     ax,ax

	    jmp     short rpexit

rp03:
	    ; Delete this guy.
	    mov	    ax, [si].propKey
	    cmp	    ax, wCurPropKey	; Check if the Prop to be deleted is the current prop.
	    jnz	    rp20		
	    mov	    fCurPropDeleted, TRUE  ; Yes! Current prop is to be deleted.
rp20:
	    push    ax			; [si].propKey
	    call    DeleteAtom

	    push    [si].propHandle	    ; Preserve the old handle for return

	    mov     bx,[di]		    ; BX = pPropList
	    mov     ax,[bx].plCount	    ; AX = Item count
	    dec     [bx].plCount	    ; Decrement the count
	    jnz     rp30

	    ; No more items in the list. So, free up hPropList.
	    ; Check if we are within EnumProps() function; If so, we should
	    ; not free up the hPropList here. It will be done in EnumProps().
	    UnlockH di
	    cmp	    wCurPropKey, 0
	    jnz	    rpexit1		; Don't free up here.

	    ; Free up hPropList here itself;
	    FreeH   di
	    mov     si,hwnd		    ; SI = hwnd

	    ; Zero out the handle entry.
	    xor     ax,ax
	    mov     [si].wndhProp,ax
	    jmps    rpexit1		    ; Return the old handle

rp30:
	    lea     dx,[si+size PROP]	    ; DX = pNextProp
	    mov     si,[di]		    ; SI = pFirstProp
	    call    plindex		    ; Calc pointer to end
	    xchg    dx,si		    ; SI = pProp, DX = pEndProp
	    cld
	    jmps    rp10

rploop:
	    ; Get word from property above and store it below.
	    lodsb
	    mov     byte ptr [si-size PROP-1],al
rp10:
	    ; Are we done?
	    cmp     si,dx
	    jnz     rploop		    ; Nope, loop

	    ; Resize the remaining list.
	    sub     dx,[di]		    ; Calc size of handle (end - start)
	    sub     dx,size PROP	    ; Subtract off size of deleted prop
	    UnlockH di			    ; Unlock handle
	    or	    dx,0Fh		    ; Add some extra for speed next time
	    ReAllocH di,dx		    ; Realloc()

rpexit1:
	    pop     ax			    ; Retrieve old property handle
rpexit:

cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  EnumProps() -							    *
;*	This should be called only by applications; USER/GDI/KERNEL should  *
;*	call only InternalEnumProps() and not EnumProps(). 		    *
;*--------------------------------------------------------------------------*

; Enumerate the given property list.

cProc EnumProps, <PUBLIC, FAR>

ParmW hwnd
ParmD lpfn

cBegin
	push	hwnd
	pushd	lpfn
	xor	ax, ax
	push	ax	   ; ax = 0 => enumerate external props only
	cCall	<far ptr InternalEnumProps>
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  InternalEnumProps() -						    *
;*	This function will be useful to enumerate either all external props *
;*	or Internal props, depending upon the wFlags parameter.		    *
;*									    *
;*  wFlags = INTERNAL_PROP	=> Enumerate internal props only.	    *
;*	   = EXTERNAL_PROP	=> Enumerate external props only.	    *
;*									    *
;*--------------------------------------------------------------------------*

; Enumerate the given property list.

;Not really NODATA but rather, assumes ds is set to user's ds so we avoid
;window's prolog
cProc InternalEnumProps, <PUBLIC, FAR, NODATA>, <si,di>

ParmW hwnd
ParmD lpfn
ParmW wFlags

LocalV rgch, 256
LocalV nRetVal, 2

cBegin

	    mov	    word ptr nRetVal, 0FFFFh; Initialise the ret value
	    mov     bx,hwnd		    ; BX = hwnd
	    call    GetPpl		    ; SI = pPropList
	    jz	    epexit		    ; Error?  Return
	    mov     cx,[si].plCount	    ; CX = Item count
	    push    si		; Preserve ptr to the begining of list

eploop:
	    ; Let us check whether this property is to be enumerated
	    errnz   <size PROPLIST - size PROP - 2>
	    mov	    bl, [si+2].propFlags	; Get the property flags
	    xor	    bh, bh
	    and	    bx, INTERNAL_PROP_MASK	; Mask all other bits except the internal bit
	    cmp	    bx, wFlags
	    jz	    epEnumerate		  	; Yup! This is to be enumerated.

	    ; No! this property is to be skipped; So, skip it.
	    dec	    cx
	    jcxz    ep10			; No more props; Exit.
	    add	    si, size PROP		; Move to the next in the list
	    jmps    eploop			
epEnumerate:
	    ; Before calling the callback function, reset fCurPropDeleted,
	    ; sothat when it comesback we will know whether CurProp got deleted.
	    mov	    fCurPropDeleted, 0

	    ; Before calling the callback function, Set wCurPropKey 
	    ; sothat everybody knows we are within EnumProps() and enumerating.
	    errnz   <size PROPLIST - size PROP - 2>
	    mov	    ax, [si+2].propKey
	    mov	    wCurPropKey, ax

	    push    cx			    ; Preserve CX

	    errnz   <size PROPLIST - size PROP - 2>
	    mov     dx,[si+2].propHandle    ; DX = curPropHandle
	    ; Setup the callback function with (hwnd, &rgch, curPropHandle)
	    push    hwnd
	    ; Check if we have to pass an atom or a string
	    test    [si+2].propFlags, STRING_PROP_MASK
	    jz	    epAtom   ; Only an atom is to be passed to the callback 

	    ; We have to get the name associated with the atom;
	    ; Push the remaining parameter onto stack before obtaining name
	    lea     bx,rgch		    ; BX = &rgch
	    push    ss
	    push    bx
	    push    dx			    ; CurPropHandle
	    ; Get the name associated with the atom
	    ; GetAtomName(curPropKey, &rgch, 256);
	    push    ax		; CurPropKey
	    push    ss
	    push    bx
	    mov     ax,256
	    push    ax
	    call    GetAtomName
	    jmps    epCallback
epAtom:
	    xor	    bx, bx
	    push    bx		; High word must be zero
	    push    ax		; Loword must contain the atom (CurPropKey)
	    push    dx		; CurPropHandle

epCallback:
	    ; Call the callback function.
	    call    dword ptr lpfn

	    pop     cx			    ; Restore CX

	    ; Check the return value of the callback function for nonzero
	    ; Added by SANKAR -- 07-25-89
	    mov	   word ptr nRetVal, ax	; Preserve the return value from Callback fn
	    or	   ax, ax
	    jz	   ep10		; The callback function says that the 
	    			; enumeration must stop.
	    ; Move on to the next property.

	    ; If the Current prop has been deleted by RemoveProp(), then the
	    ; remaining properties have been already shifted to lower memory
	    ; properly by RemoveProp(); So, no need for us to advance si.
	    cmp	    fCurPropDeleted, FALSE
	    jnz	    ep20
	    add     si,size PROP
ep20:
	    loop    eploop

ep10:
	    ; Check if any properties are leftout
	    pop	    si		; Restore ptr to the begining of the list
	    cmp	    [si].plCount, 0
	    jnz	    ep15

	    ; Free up the property list
	    UnlockH di	  ; Locked in GetPpl()
	    FreeH   di
	    mov     si, hwnd
	    mov	    [si].wndhProp, 0
	    jmps    epexit
ep15:
	    UnlockH di			    ; Unlock the PropList
epexit:
	    ; We are going to quit EnumProps(), So, reset wCurPropKey.
	    mov	    wCurPropKey, 0
	    mov	    ax, word ptr nRetVal

cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  DeleteProperties() -						    *
;*									    *
;*--------------------------------------------------------------------------*

; Internal routine to delete USER's properties.

cProc DeleteProperties, <FAR, PUBLIC>, <si,di>

ParmW hwnd

cBegin
	    mov     bx,hwnd		    ; BX = hwnd
	    call    GetPpl		    ; SI = pPropList
	    jz	    dpexit		    ; Error?  Return

	    ; Set up the deletion loop.
	    mov     cx,[si].plCount	    ; CX = Item count
	    lea     bx,[si].plProps	    ; BX = &FirstProp

dploop:
	    push    cx		; Preserve the count

	    ; Delete the atom if it is created by us.
	    ; NOTE: It is assumed that all internal properties created
	    ; are made of integer atoms; So, no need to delete them;
	    ; So, we need to worry about atoms of external properties only;
	    ; Some of them are created by the APP and we should not touch
	    ; them; Only those atoms created by USER must be deleted here.
	    test    [bx].propFlags, STRING_PROP
	    jz	    dpDelAtomDone  ; Atom created by the APP

	    ; Atom created by USER. So, delete it.
	    push    bx		; Preserve bx
	    push    [bx].propKey
	    call    DeleteAtom
	    pop	    bx		; Restore bx

dpDelAtomDone:

ifdef NEVER
  ; The assumption that the atoms of properties created internal to windows
  ; must be between 0x8000 - 0x8100 has not been adhered to! This restriction
  ; can be removed with the introduction of INTERNAL_PROP flag in progFlags
  ; field of the PROP structure; So, these lines are commented out;
  ; -- SANKAR -- 08-04-89 --
	    ; Is this one of the int properties (between 0x8000-0x8100)
	    cmp     [bx].propKey,08000h
	    jb	    dp50		    ; Nope, skip
	    cmp     [bx].propKey,08100h
	    ja	    dp50		    ; Nope, skip
else
	    test    [bx].propFlags, INTERNAL_PROP
	    jz	    dp50		; This is not internal to windows;
endif

	    push    bx			    ; Preserve CX and BX

	    ; Free the allocated handle.
	    mov     ax,[bx].propHandle
	    FreeH   ax
	    pop     bx			    ; Restore CX and BX
dp50:
	    pop     cx			    ; Restore the count

	    ; Move on to the next item.
	    add     bx,size PROP
	    loop    dploop

	    ; Unlock the property list.
	    UnlockH di
	    FreeH   di			; Free the Property list structure;
dpexit:
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  GetPpl() -								    *
;*									    *
;*--------------------------------------------------------------------------*

; Enter with BX=hwnd.
; Return with SI=pPropList, DI=hPropList.

LabelNP <PUBLIC, GetPpl>
	    ; Does BX contain a valid hwnd?
	    CheckHwnd bx
	    jz	    getppl10		    ; Nope, return zeros

	    mov     di,[bx].wndhProp	    ; DI = hPropList
	    or	    di,di		    ; Zero?
	    jz	    getppl10		    ; Yup, return zeros

	    ; Lock down the property list.
	    LockH   di,si		    ; SI = pPropList
	    or	    di,di		    ; Set NZ
	    ret
getppl10:
	    xor     si,si		    ; SI = 0
	    xor     ax,ax		    ; AX = 0
	    ret 			    ; Return with Z set



;*--------------------------------------------------------------------------*
;*									    *
;*  pplindex() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Set SI to point to he AX-th item in the property list pointed to by SI.

plindex:
	    errnz   <size PROP - 5>
	    add     si,ax
	    shl     ax,1		    ; Multiply by size of PROP
	    shl     ax,1
	    add     si,ax
	    errnz   <plProps - 2>
	    inc     si			    ; Subtract 2
	    inc     si
	    ret

sEnd %SEGNAME

endif	; DISABLE

end
