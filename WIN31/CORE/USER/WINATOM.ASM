;****************************************************************************
;*									    *
;*  WINATOM.ASM -							    *
;*									    *
;*	Atom Routines							    *
;*									    *
;****************************************************************************

include user.inc

ExternFP <InitAtomTable>
ExternFP <AddAtom>
ExternFP <DeleteAtom>
ExternFP <FindAtom>
ExternFP <GetAtomName>
ExternFP <GlobalAlloc>
ExternFP <GlobalUnlock>
ExternFP <GlobalLock>
ExternFP <LocalInit>
ExternFP <LocalLock>
ExternFP <LocalUnlock>
ExternFP <GetAtomHandle>

ExternA  <__WinFlags>

sBegin DATA
ExternW <hWinAtom>
sEnd DATA

assumes cs,TEXT
assumes ds,DATA

sBegin TEXT

;*--------------------------------------------------------------------------*
;*									    *
;*  GlobalAddAtom() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Adds the string to the global atom table.

cProc GlobalAddAtom, <FAR, PUBLIC, EXPORTED>

parmD lpStr

cBegin
	    call    CheckAtomDS 	; Initialize the DS if necessary
	    jz	    AddAtomEnd		;   and set the DS properly
	    push    seg_lpStr
	    push    off_lpStr
	    call    AddAtom
AddAtomEnd:
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  GlobalInitAtom() -							    *
;*									    *
;*--------------------------------------------------------------------------*

cProc GlobalInitAtom, <FAR, PUBLIC>,<DS>
cBegin
	    push    (GMEM_MOVEABLE or GMEM_ZEROINIT or GMEM_SHAREALL)
	    push    0
	    push    250		        ; Init with 250 bytes
	    call    GlobalAlloc
	    mov     hWinAtom, ax
	    or	    ax,ax
	    jz	    short InitEnd
	    push    ax			; Save for globalunlock due to LocalInit

ifndef PMODE
            mov     ax,__WinFlags
            test    al,WF_PMODE
            errnz   high(WF_PMODE)
            jz      GIA_InitCont
endif
            push    hWinAtom	        ; In pMode, lock the atom table
            call    GlobalLock		; so we don't have to call GlobalLock
            mov     hWinAtom, dx	; all the time.

GIA_InitCont:
	    call    CheckAtomDS
	    push    0
	    push    0
	    push    250-16		; DavidW says give 16 bytes less
	    call    LocalInit
	    push    37
	    call    InitAtomTable
	    call    GlobalUnlock	; Unlock to make up for the LocalInit
InitEnd:
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  CheckAtomDS() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Set DS to the segment containing the global atom table. zero flag is set
; if the atom table has not been initialized.

CheckAtomDS:
	    ; Has hWinAtom been set?
	    mov     ax,hWinAtom
	    or	    ax,ax
	    jnz     CAD100		; Yup, continue
	    ret 			; Nope, return zero
CAD100:
ifndef PMODE
            mov     bx, __WinFlags
            test    bl, WF_PMODE
            errnz   high(WF_PMODE)
            jz      CADS_realmode	; In pmode, don't bother with
endif
            mov     ds, ax              ; with global lock/unlock
            ret
ifndef PMODE
CADS_realmode:
	    push    ax			; Push hWinAtom for GlobalUnlock()
            or      ax,ax               ; Make sure zero flag not set

	    ; GlobalLock(hWinAtom);
	    push    ax
	    call    GlobalLock

	    ; Set DS to the segment containing hWinAtom.
	    mov     ds,dx

	    ; GlobalUnlock(hWinAtom);
	    call    GlobalUnlock
	    ret
endif

;*--------------------------------------------------------------------------*
;*									    *
;*  GlobalDeleteAtom() -						    *
;*									    *
;*--------------------------------------------------------------------------*

; Delete the string from the global atom table.

cProc GlobalDeleteAtom, <FAR, PUBLIC, EXPORTED>

parmW nAtom

cBegin
	    call    CheckAtomDS 	    ; Init, unlock and setup DS
	    jz	    DeleteAtomEnd
	    push    nAtom
	    call    DeleteAtom		    ; Delete atom
DeleteAtomEnd:
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  GlobalFindAtom() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Search the atom tabel for the given character string and return the
; corresponding atom number.

cProc GlobalFindAtom, <FAR, PUBLIC, EXPORTED>

parmD lpStr

cBegin
	    call    CheckAtomDS 	    ; Init DS
	    jz	    FindAtomEnd
	    push    seg_lpStr
	    push    off_lpStr
	    call    FindAtom		    ; Find the atom through atom manager
FindAtomEnd:
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  GlobalGetAtomName() -						    *
;*									    *
;*--------------------------------------------------------------------------*

; Retrive a copy of the character string associated with the atom.

cProc GlobalGetAtomname, <FAR, PUBLIC, EXPORTED>

parmW nAtom
parmD lpStr
parmW nSize

cBegin
	    call    CheckAtomDS
	    jz	    AtomNameEnd
	    push    nAtom
	    push    seg_lpStr
	    push    off_lpStr
	    push    nSize
	    call    GetAtomName
AtomNameEnd:
cEnd

sEnd TEXT

end
