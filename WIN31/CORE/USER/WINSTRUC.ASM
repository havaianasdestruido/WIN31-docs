;****************************************************************************
;*									    *
;*  WINSTRUC.ASM -							    *
;*									    *
;*	GetWindowWord() and the like.					    *
;*	Written by SANKAR; 02/14/91.					    *
;*									    *
;****************************************************************************

include user.inc

LONGBIT = 04h
GETBIT  = 01h
SETBIT  = 02h
CLASSBIT= 080h

ExternFP    <GetExpWinVer>
ExternW     <hwndDesktop>

ExternFP    <InvalidateDCCache>
ExternNP    <SetClassBrush>

WndClsIndex	struc
nIndex		dw	?
wOffset		dw	?
bGetSetFlags	db	?
WndClsIndex	ends

createSeg   _%SEGNAME,cd,word,public,CODE

assumes cs,cd
assumes ds,DATA

sBegin cd

;*---------------------------------------------------------------------------
;* WARNING: Please note that the entries in the following two tables are 
;* sorted in the DESCENDING order of their "nIndex" field values 
;* The code assumes this; So, any future additions must be inserted in the
;* appropriate place;
;*   Here is the meaning of the different fields in each element of these
;*   tables:
;*
;*   nIndex = The negative index values used by the API functions to access
;*	       various fields of WND, CLS structures.
;*   wOffset = The NEGATIVE offset of the corresponding field in WND, CLS 
;*             structure from the END of the structure.
;*   bGetSetFlags = if 01h bit is set, this field can be read by apps.
;*		    If 02h bit is set, this field can be set by applications.
;*		    If both of them are set, then it can both be read and set.
;* NOTE: Because we don't modify the entries in this table during runtime, we
;* keep this table in CODE SEGMENT.
;*---------------------------------------------------------------------------

; This table is for accessing WND structure:


WndTable   WndClsIndex  <GWL_WNDPROC,    -((SIZE WND) - wndLpfnWndProc), 03h>  
	   WndClsIndex  <GWW_HINSTANCE,  -((SIZE WND) - wndHInstance),   03h>  
	   WndClsIndex	<GWW_HWNDPARENT, -((SIZE WND) - wndPwndParent),  03h>
	   WndClsIndex  <GWW_ID,         -((SIZE WND) - wndHMenu),	 03h>
	   WndClsIndex  <GWL_STYLE,      -((SIZE WND) - wndStyle),	 03h> 
	   WndClsIndex	<GWL_EXSTYLE,	 -((SIZE WND) - wndDwExStyle),	 03h>
	   db		0  ; Terminator indicating end of table

; This table is for accessing CLS structure:
ClsTable   WndClsIndex  <GCL_MENUNAME,	   -((SIZE CLS) - uclslpszMenuName), 01h>
	   WndClsIndex  <GCW_HBRBACKGROUND,-((SIZE CLS) - uclshbrBackground),03h>
	   WndClsIndex  <GCW_HCURSOR,	   -((SIZE CLS) - uclshCursor),	     03h>
	   WndClsIndex  <GCW_HICON,	   -((SIZE CLS) - uclshIcon),	     03h>
	   WndClsIndex	<GCW_HMODULE,	   -((SIZE CLS) - uclshModule),      01h>
	   WndClsIndex  <GCW_CBWNDEXTRA,   -((SIZE CLS) - uclscbWndExtra),   03h>
	   WndClsIndex  <GCW_CBCLSEXTRA,   -((SIZE CLS) - uclscbClsExtra),   03h>
	   WndClsIndex  <GCL_WNDPROC,	   -((SIZE CLS) - uclslpfnWndProc),  03h>
	   WndClsIndex  <GCW_STYLE,	   -((SIZE CLS) - uclsStyle),	     03h>
           WndClsIndex  <GCW_ATOM,         -((SIZE CLS) - uclsatomClassName),01h>
	   db		0  ; Terminator indicating end of table

;*--------------------------------------------------------------------------*
;*									    *
;*  GetWindowWord() -							    *
;*  GetWindowLong() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, IGetWindowLong>
	    mov	    cl, (GETBIT OR LONGBIT) ; Get(01) a Long value (04) = 05h
	    EatTwoBytes
	    errn$   IGetWindowWord

LabelFP <PUBLIC, IGetWindowWord>
	    mov     cl, (GETBIT)	; Get(01) a Word value (0) = 01h
	    EatTwoBytes
	    errn$   IGetClassLong


;*--------------------------------------------------------------------------*
;*									    *
;*  GetClassWord() -							    *
;*  GetClassLong() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, IGetClassLong>
	    mov	    cl,(GETBIT OR CLASSBIT OR LONGBIT)	; Get(01h) a Long(04h) from Class(80h) = 85h
	    EatTwoBytes
	    errn$   IGetClassWord

LabelFP <PUBLIC, IGetClassWord>
	    mov     cl,(GETBIT OR CLASSBIT)	; Get(01h) a Word(0) from Class(80h) = 081h
	    errn$   GetWC2

;*--------------------------------------------------------------------------*
;*									    *
;*  GetWC2() -								    *
;*									    *
;*--------------------------------------------------------------------------*

cProc GetWC2, <FAR, PUBLIC, LOADDS>
ParmW hwnd
ParmW index
cBegin
	    mov     bx,hwnd
	    mov     dx,index
	    call    GetWCIndex		; Calc pointer to index ax=dx=0 if err
            jz      gwcexit             ; Error

	    xor     dx,dx		; ensure hi word is 0.
	    mov     ax,[bx]		; Get the appropriate value
	    test    cl, LONGBIT 	; Is a long value to be returned.
	    jz	    gwcexit		; No! Just return a Word.
	    mov     dx,[bx+2]		; Or else, return a long!
gwcexit:
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  SetWindowWord() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, ISetWindowWord>
	    mov	    cl, (SETBIT) ; Set(02h) a Word(0) in a Window(0) = 02h
	    EatTwoBytes
	    errn$   ISetClassWord


;*--------------------------------------------------------------------------*
;*									    *
;*  SetClassWord() -							    *
;*									    *
;*  ************ HACK ALERT *************************************************
;*  We decided to prevent APPS from modifying the ModuleHandle field of     *
;*  class structure under 3.0. So, when this routine receives GCW_HMODULE   *
;*  as the "index" parameter, it will simply call GetClassWord() with the   *
;*  same "index" and return the module handle currently available. It will  *
;*  NOT modify the module handle! The reason for this HACK is Bug #5138.    *
;*  "Designer 2.0" was replacing the Module handle of DLLs by Instance      *
;*  handles! As a result these classes were not purged and it results in    *
;*  this bug #5138. So, we decided not to allow this anymore! This will not *
;*  break the 2.X apps because we handle the DLL-classes-purging properly   *
;*  under 3.0.								    *
;*  Fix for Bug #5138 --SANKAR-- 10-10-89				    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, ISetClassWord>
	    mov     cl, (SETBIT OR CLASSBIT)     ; Set (02h) a Word (0) in a Class (80h) = 82h

	    ; We special case SetClassWord(..., GCW_HMODULE);
	    ; See the HACK ALERT above for the reason!

	    ; Check if it is CLASS and not Window
	    test    cl, CLASSBIT    ; Is this for a Class
	    jz	    SCW100	    ; Nope, this is for a Window
	    mov	    bx, sp
	    cmp	    word ptr ss:[bx+6], GCW_HMODULE ; Check if GCW_MODULE is asked for;
	    jne	    SCW050          ; No; Proceed.
	    pop	    ax		    ; Pop the return address
	    pop	    dx
	    pop	    bx		    ; Pop the word argument; Not required;
	    push    dx		    ; Put back the return address
	    push    ax
	    jmps    IGetClassWord   ; Get the Module handle from class and
	    			    ; return directly from there.
SCW050:
	    ; Check if GCW_HBRBACKGROUND is being changed.
	    cmp	    word ptr ss:[bx+6], GCW_HBRBACKGROUND
	    jne	    SCW100	    ; If not, proceed.

            push    ds              ; set up USER's DS for SetClassBrush...
            UserDStoDS
            push    ss:[bx+8]       ; hwnd
            push    ss:[bx+4]       ; hbrNew
            call    SetClassBrush   ; SetClassBrush(hwnd, hbrNew);
            pop     ds
            retf    2+2+2           ; just return.

SCW100:
	    pop	    ax		    ; Pop the return address
	    pop	    dx

	    pop     bx		    ; pop word argument
	    push    bx		    ; replicate word argument twice
	    push    bx

	    push    dx		    ; replace return address
	    push    ax
	    jmps    SetWC2

;*--------------------------------------------------------------------------*
;*									    *
;*  SetWindowLong() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, ISetWindowLong>
	    mov     cl,(SETBIT or LONGBIT)   ; Set(02h) a Long (04) in a Window(0) = 06h
	    EatTwoBytes
	    errn$   ISetClassLong

;*--------------------------------------------------------------------------*
;*									    *
;*  SetClassWord() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, ISetClassLong>
	    mov     cl,(SETBIT or CLASSBIT or LONGBIT) ; Set(02h) a Long (04h) in a Class(080h) = 86h

ifdef DEBUG
	; If this is a SetWindowLong with GWL_WNDPROC or SetClassLong with
	; GCL_WNDPROC and the WndProc provided is NULL, then we must RIP in
	; Debug version.
	; Fix for Bug #7958 -- SANKAR -- 05/22/91 --
	    mov	    bx, sp	; Preserve the pointer to the parameters

	    ; Now check if it is Class or Wnd
	    test    cl, CLASSBIT
	    jnz     SCL_Class
	    ; This is a Window
	    cmp	    word ptr ss:[bx+8], GWL_WNDPROC	; Check if WndProc is being set.
	    jne	    SetWC2    			; No! Do normal processing
	    jmps    SCL_ChkForNullValue  
SCL_Class:
   	    ; This is a class
	    cmp	    word ptr ss:[bx+8], GCL_WNDPROC	; Check if WndProc is being set.
	    jne	    SetWC2    			; No! Do normal processing
SCL_ChkForNullValue:
	    ; Check if the given WndProc is NULL
	    mov	    ax, ss:[bx+4]
	    or	    ax, ss:[bx+6]
	    jnz	    SetWC2		; If WndProc != NULL, do normal processing
	    				; Else, RIP in debug version.
            DebugErr <DBF_WARNING>, "SetWindowLong/SetClassLong of NULL window procedure"
endif
	    errn$   SetWC2		; Go ahead and do it anyway!

;*--------------------------------------------------------------------------*
;*									    *
;*  SetWC2() -								    *
;*									    *
;*--------------------------------------------------------------------------*

cProc SetWC2, <FAR, PUBLIC, LOADDS>
ParmW hwnd
ParmW index
ParmD value
cBegin
	    mov     bx,hwnd
	    mov     dx,index

            test    cl,CLASSBIT
ifdef DEBUG
            jz      @F
            jmp     swc_continue
@@:
else
            jnz     swc_continue
endif
;
; We must make sure all top level windows have WS_CLIPSIBLINGS set.
; So if a guy is setting the style of a top level window, be sure it's set.
;
            cmp     dx,GWL_STYLE
            jne     swc_notstyle
            mov     ax,[bx].wndPwndParent
            cmp     ax,hwndDesktop
            jne     @F
            or      byte ptr [value+3],LOW WFCLIPSIBLINGS
@@:
;
; If the style bits are changing, then we must invalidate the DC cache,
; since any visrgns in cached DCs are no longer valid.
;
            mov     al,byte ptr [bx].wndStyle+3 ; get hi byte of style
            xor     al,byte ptr [value+3]
            and     al,(LOW WFCLIPSIBLINGS) or (LOW WFCLIPCHILDREN)
            jz      swc_continue
            push    bx          ; preserve these registers
            push    cx
            push    dx

            push    bx
            push    IDC_DEFAULT
            call    InvalidateDCCache       ; InvalidateDCCache(hwnd, IDC_DEFAULT)

            pop     dx
            pop     cx
            pop     bx
swc_notstyle:
;
; If the guy is diddling the extended style, don't let him modify WS_EX_TOPMOST.
;
            cmp     dx,GWL_EXSTYLE
            jne     swc_notexstyle
            errnz   <WEFTOPMOST-0808h>
            mov     al,byte ptr [bx].wndDwExStyle
            xor     al,byte ptr [value]
            and     al,low(WEFTOPMOST)
ifdef DEBUG
            or      al,al
            jz      @f
            push    ax                      ; preserve these registers
            push    bx
            push    cx
            push    dx
            DebugErr <DBF_ERROR>, "Can't change WS_EX_TOPMOST with SetWindowLong"
            pop     dx
            pop     cx
            pop     bx
            pop     ax
@@:
endif
; BACKWARD COMPATIBILITY HACK:
; If the guy is storing crap in the high word, then it must be 123W, storing
; a far pointer in the EXSTYLE dword.  In this case, we'd better not modify
; the value of the far pointer!
;
            cmp     seg_value,0             ; if hi word non-zero, don't
            jnz     swc_continue            ; diddle bit.
            xor     byte ptr [value],al     ; Flip the bit if needed...
swc_notexstyle:
swc_continue:
	    call    GetWCIndex
	    jz	    swc200		    ; if error ax==dx==0.

	    mov     ax,off_value
	    xchg    [bx],ax		    ; Get the appropriate value
	    test    cl,LONGBIT		    ; Long bit set == long
	    jz      swc200
	    mov     dx,seg_value
	    xchg    [bx+2],dx		    ; and return as word or long
swc200:
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  GetWCIndex() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Calc pointer to window/class word or long.
; Performs any version dependent translation needed.
; Enter with dx == index, bx == hwnd, cx ==  flags (LONGBIT, CLASSBIT etc.,)
; If error, exit with ax=dx=bx=0.
LabelNP <PUBLIC, GetWCIndex>
	    push    si			    ; Preserve si
	    push    di			    ; preserve di

	    mov	    si, bx		    ; Save hWnd for later use.


	    ; The tables are in the code segment; So, load CS into ES;
	    push    cs
	    pop	    es

	    ; Check if we need to look at the CLS or WND
	    test    cl, CLASSBIT
	    jz      gwc10

	    mov     bx, [bx].wndPCls
gwc10:
	    ; Check if this is a negative index
	    or	    dx, dx
ifdef DEBUG
            js      gwcNegativeIndex
            jmp     gwcPositiveIndex
gwcNegativeIndex:
else
	    jns	    gwcPositiveIndex
endif

	    ; This is a negative index. So, we have to look into the table
	    ; Check if we have to look into WND.
	    test    cl, CLASSBIT
	    jnz	    gwc050	

ifdef WORDEXSTYLE
; Special case for modifying GWL_EXSTYLE: just diddle the low order word.
;
	    cmp     dx,GWL_EXSTYLE
	    jnz     @F
	    and     cl,not LONGBIT	    ; just diddle a word's worth.
@@:
endif

; Special case for pre-1.1 versions of Windows
; Set/GetWindowWord(GWW_HWNDPARENT) needs to be mapped
; to the hwndOwner for top level windows.

	    ; This is a Window. Check if we are looking for hWndParent
	    cmp	    dx, GWW_HWNDPARENT
	    jnz	    gwc030
;
;  We must allow them to set HWNDPARENT also
;  Fix for Bug #9802 --SANKAR-- 07/02/91 -- 
;-----------------------------------
;	    ; We are looking for hWndParent; Check if app wants to set this.
;	    test    cl, SETBIT
;	    jnz	    gwcReportError  ; App tries to set this field! So, report err.
;-----------------------------------
	    ; We are looking for hwndParent; Check if this is a toplevel
	    ; Window.
	    mov     ax, [bx].wndPwndParent
	    cmp	    ax, hwndDesktop
	    jnz	    gwc030
	    ; This is a toplevel Window; So, map it onto hwndOwner
	    mov	    dx, wndHwndOwner; 
	    jmp     gwcGotOffset ; App trying to read this field; allow it.
gwc030:
	    ; Load the Wndtable into di
	    lea	    di, WndTable
	    jmps    gwc060
gwc050:
	    lea     di, ClsTable
gwc060:
	    cmp	    es:[di].nIndex, dx
	    jl	    gwcReportError      ; It is a sorted table; So, the nIndex 
	    				; will not be matched by other elements.
	    jnz	    gwc080		; Goto next item in the table
	    ; The nIndex matches; Check the Get/Set Flags
	    mov	    dx, es:[di].wOffset
	    test    cl, es:[di].bGetSetFlags
            jz      gwcReportError
ifdef DEBUG
            jmp     gwcAddSize
else
            jmps    gwcAddSize
endif

gwc080:
	    add	    di, SIZE WndClsIndex  ; Move di to point the next item
	    mov	    al, byte ptr es:[di]
	    or	    al, al		; Check if it is the end of table?
	    jnz	    gwc060		; If not goto the begining of loop.
	    
	    ; None of the entries in the table matched the given index.
	    ; Report Error 
gwcReportError:

            ; This RIP implies that a bad index was used in this call.
	    push    dx		; Save dx, bx and CX because LogError does not!
	    push    bx
	    push    cx
            UserLogError  DBF_WARNING,ERR_BADINDEX,"Bad GWW_/GWL_/GCW_ index value"
	    pop	    cx
	    pop	    bx
	    pop	    dx

	    ; Check if caller wants to Get or Set
	    test    cl, SETBIT
	    jnz	    gwc100	; We don't allow setting undocumented fields.
	    			; Fix for Bug #5652 --SANKAR-- 03/22/91

     	    ; Check the application version
	    push    dx		; Save the registers dx, bx, cx
	    push    bx
	    push    cx
	    push    [si].wndHInstance
	    cCall   GetExpWinVer  ; Get App's version number in AX.
	    pop	    cx
	    pop	    bx
	    pop	    dx

	    cmp	    ax, VER300  ; If it is > 3.00, fail the call
	    jna    gwcAddSize	; Otherwise, add the structure size;
gwc100:
	    ; Return an error value.
	    jmp    gwcierr

gwcPositiveIndex:
	    ; The nIndex is positive; Let us calculate the ClsExtra or WndExtra
	    ; value
	    test    cl, CLASSBIT
	    jz	    gwcWndExtra
	    ; This is a class; So, get the ClsExtra field
	    mov	    ax, [bx].uclscbclsExtra
	    jmps    gwcExtraFound
gwcWndExtra:
	    mov	    di, [bx].wndPCls
	    mov	    ax, [di].uclscbwndExtra
gwcExtraFound:
	    ; Find out the number of bytes to be accessed from the struct
	    test    cl, LONGBIT
	    jz	    gwcWord
	    sub	    ax, 2	; We must totally subtract 4; So, we fall thro';
gwcWord:
	    sub	    ax, 2	; Subtract another 2.
	    
	    ; Test if the structure has enough extra space to access the
	    ; required number of bytes.
	    cmp	    ax, dx
	    jge	    gwcAddSize

	    ; We have a bad Positive index in this call.
	    ; (i.e)The app is trying to access beyond the end Extra space.
	    ; So, we will RIP in debug version. (Rip level of 1)

	    push    dx		; Save dx, bx and CX because LogError does not!
	    push    bx
	    push    cx
            UserLogError    DBF_WARNING,ERR_STRUCEXTRA,"Unallocated extra window/class word index used"
	    pop	    cx
	    pop	    bx
	    pop	    dx

	    ;Check if caller wants to Get or Set this field
	    test    cl, SETBIT
	    jnz	    gwcierr	; We don't allow setting undocumented fields.
	    			; Fix for Bug #5652 --SANKAR-- 03/22/91

gwcAddSize:
	    ; The nIndex is positive; This is the offset from the end
	    ; of the WND or CLS structure. So, add the structure size.
	    ; Find out if this is a CLS structure.
	    test    cl, CLASSBIT
	    jz      gwcNotCls

	    ; It is a class. Get the Class pointer.
	    add	    bx, (SIZE CLS) - (SIZE WND)  ; WND size is added later
gwcNotCls:
	    add	    bx, SIZE WND
gwcGotOffset:
	    ; Now bx points to the end of the WND/CLS structure
	    ; and DX contains the positive or negative index from the end
	    ; of the structure.

	    add     bx,dx
	    pop	    di		; Restore di
	    pop	    si		; Restore si
	    ret 			    ; returns NZ
gwcierr:
	    ; Error has occured. So, we are returning NULLS and Zero flag set.
            xor     ax,ax
            xor     dx,dx
	    xor     bx,bx	; return Z flag set
	    pop	    di		; Restore di
	    pop	    si		; Restore si
	    ret

sEnd cd
end
