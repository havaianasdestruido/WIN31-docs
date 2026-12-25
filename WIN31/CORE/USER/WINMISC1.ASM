;****************************************************************************
;*									    *
;*  WINMISC1.ASM -							    *
;*									    *
;*	Random Shit							    *
;*									    *
;****************************************************************************

winmisc1 = 1
swappro  = 0
include user.inc

ExternFP    <HqCurrent>
ExternFP    <EnumWindows>
ExternFP    <SendMessage>
ExternFP    <DefWindowProc>
ExternFP    <GlobalHandle>
ExternFP    <LocalAlloc>
ExternFP    <LocalFree>
ExternFP    <lstrlen>
ExternFP    <lstrcpy>
ExternFP    <lstrcat>

ifdef DBCS                      ; masas : 4-26-1990
ExternFP    <IsDBCSLeadByte>
endif

ifdef DEBUG
ExternFP    <DebugFillBuffer>
ExternFP    <DebugOutput>,<C>
endif

ExternNP    <CalcBitPos>        ; in winevent.asm

ExternW     <hwndDesktop>
ExternW     <hwndSysModal>
ExternW     <pclsList>
ExternW     <fEndSession>
ExternB     <keybdInfo>

ExternW     hWinAtom

sBegin DATA
ExternNP    <rgbKeyState>
ExternD     <lpWin386ShellCritSection>

sEnd DATA

assumes cs,TEXT
assumes ds,DATA

sBegin TEXT

ExternFP <CallHookBX>

ExternA <__WinFlags>

ifdef LATER
;; REMOVE THIS EXPORT!
endif

LabelFP     <PUBLIC, _FFFE_FARFRAME>
        int 3

;*--------------------------------------------------------------------------*
; Function used to prevent/enable VKD hot keys
;
;
;*--------------------------------------------------------------------------*
cProc  DisableVKD,<FAR,PUBLIC>
ParmW  fDisable
cBegin
     ;
     ; AX = 0 is USER is becoming "free" (random postmessages OK)
     ; AX = 1 is USER is becoming "BUSY" (random postmessages NOT OK)
     ;
        mov     ax,fDisable
	mov	dx,20
	call	[lpWin386ShellCritSection]
cEnd

;*--------------------------------------------------------------------------*
;Function to copy the state of rgbKeyState to rgbAsyncKeyState.
;Used when switching back from an old app.  Called by EnableInput()
;On entry we can assume that the state table is completely cleared
;(this is done in EnableInput).  All we do is set the bits for the
;keys that are down.
;
;*--------------------------------------------------------------------------*

cProc   CopyKeyState,<FAR,PUBLIC>, <si,di>
cBegin
        xor     dx,dx           ; DX will contain the VK_* value
        mov     ax,_INTDS
        mov     es,ax
        mov     si,dataOffset rgbKeyState
cksLoop:
        test    dx,100h         ; all done?
        jnz     cksExit         ; yep

        mov     bx,dx
        test    byte ptr [si+bx],80h
        jz      cksInc          ; key not down, skip

        mov     ax,dx
        call    CalcBitPos
        or      byte ptr es:[rgbAsyncKeyState+bx],al ; Set the bit
cksInc:
        inc     dx
        jmps    cksLoop
cksExit:
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  GetbackFocusFromWinOldAp() - 					    *
;*     This function is required to get the screen focus from WIn386 OldAp  *
;*     whenever we want to display a Hard-Sysmodal messagebox;	            *
;*  									    *
;*   Input : None							    *
;*   Returns : void							    *
;*									    *
;*   To fix Bug #5272  --SANKAR-- 10-12-89				    *
;*									    *
;*--------------------------------------------------------------------------*
;  Gets the focus from Win386 WinOldAp back to us.
;
cProc	GetbackFocusFromWinOldAp,<FAR,PUBLIC,EXPORTED>, <si,di>
LocalD	ShellCallAddr
cBegin
	xor	di, di
	mov	es, di
	mov	bx, 0017h	; Device ID of SHELL Win386 device
	mov	ax, 1684h	; Get Device API entry point call
	int	2Fh
	mov	OFF_ShellCallAddr, di
	mov	SEG_ShellCallAddr, es
	mov	ax, es
	or	ax, di
	jz	short	NoShellCall
	mov	dx, 19		; Special set focus call to shell
	call	ShellCallAddr
NoShellCall:
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  IsWindow() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, IsWindow>
	pop	cx			; Pop FAR return address
	pop	dx

	pop	bx			; BX = hwnd

	push	dx			; Replace FAR return address
	push	cx

beg_fault_trap  iw_trap
	xor	ax,ax
        or      bx,bx                   ; reject NULL quickly.
        jz      iswexit

        mov     cx,_DATA
        mov     es,cx                   ; ES = window's DS
        FastIsWindow    es,bx
	jnz	iswexit 		; if hwnd->pcls->clsMagic == NK
	inc	ax			; return TRUE
end_fault_trap
iswexit:
	retf

iw_trap:
	fault_fix_stack
	jmp	short iswexit

;*--------------------------------------------------------------------------*
;*									    *
;*  GetWindowRect() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; void FAR GetWindowRect(hwnd, lprc)
; HWND hwnd;
; LPRECT lprc;

LabelVDO GetWindowRect
	mov	cl,wndRcWindow
	EatTwoBytes
	errn$	IGetClientRect

;*--------------------------------------------------------------------------*
;*									    *
;*  GetClientRect() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; void FAR GetClientRect(hwnd, lprc)
; HWND hwnd;
; LPRECT lprc;

LabelVDO GetClientRect
	mov	cl,wndRcClient
	errn$	GetRect

;*--------------------------------------------------------------------------*
;*									    *
;*  GetRect() - 							    *
;*									    *
;*--------------------------------------------------------------------------*

cProc	GetRect, <FAR, PUBLIC, LOADDS>, <si, di>
ParmW   hwnd
ParmD	lprc
cBegin
	xor	ch,ch			; cx = wnd struct offset of rect

beg_fault_trap  gr_trap
	mov	si,hwnd 		; ds:si == ptr to source rect in window

        mov     bx,si
        FastIsWindow    ds,bx
        jnz     gcwrexit

	add	si,cx
	les	di,lprc 		; es:di == dest pointer

	xor	dx,dx			; delta y = 0

	xor	cl,wndRcWindow		; CX = delta x = 0 if GetWindowRect
	jcxz	gcwr050

	mov	cx,[si].rcLeft		; cx = delta x
	mov	dx,[si].rcTop		; dx = delta y

gcwr050:
        cld
	lodsw				; left
	sub	ax,cx
	stosw

	lodsw				; top
	sub	ax,dx
	stosw

	lodsw				; right
	sub	ax,cx
	stosw

	lodsw				; bottom
	sub	ax,dx
	stosw
end_fault_trap
gcwrexit:
cEnd

gr_trap:
        fault_fix_stack
        jmp     gcwrexit

;*--------------------------------------------------------------------------*
;*									    *
;*  ClientToScreen() -							    *
;*									    *
;*--------------------------------------------------------------------------*

cProcVDO ClientToScreen, <FAR, PUBLIC, LOADDS>
ParmW	hwnd
ParmD	lppt
cBegin
beg_fault_trap  cts_trap
        mov     bx,hwnd
        or      bx,bx           ; NULL -> coords already in screen coords.
        jz      ctsExit

	mov	ax,[bx].wndRcClient.rcLeft
	mov	dx,[bx].wndRcClient.rcTop

	les	bx,lppt
	add	es:[bx],ax
	add	es:[bx+2],dx
end_fault_trap
ctsExit:
cEnd

cts_trap:
        fault_fix_stack
        jmp     ctsExit

;*--------------------------------------------------------------------------*
;*									    *
;*  ScreenToClient() -							    *
;*									    *
;*--------------------------------------------------------------------------*

cProcVDO ScreenToClient, <FAR, PUBLIC, LOADDS>
ParmW	hwnd
ParmD	lppt
cBegin
beg_fault_trap  stc_trap
	mov	bx,hwnd
        or      bx,bx           ; NULL -> coords already in screen coords.
        jz      stcExit

	mov	ax,[bx].wndrcClient.rcLeft
	mov	dx,[bx].wndrcClient.rcTop

	les	bx,lppt
	sub	es:[bx],ax
	sub	es:[bx+2],dx
end_fault_trap
stcExit:
cEnd

stc_trap:
        fault_fix_stack
        jmp     stcExit

;*--------------------------------------------------------------------------*
;*									    *
;*  MapWindowPoints(HWND hwndFrom, HWND hwndTo, LPPOINT lppt, WORD cpt)     *
;*									    *
;*--------------------------------------------------------------------------*

cProcVDO MapWindowPoints, <FAR, PUBLIC, LOADDS>
ParmW	hwndFrom
ParmW	hwndTo
ParmD	lppt
ParmW	cpt
cBegin
beg_fault_trap  mwp_trap
        mov     bx,hwndFrom
        or      bx,bx
        jnz     @F
        mov     bx,hwndDesktop
@@:
	mov	ax,[bx].wndrcClient.rcLeft
	mov	dx,[bx].wndrcClient.rcTop
        mov     bx,hwndTo
        or      bx,bx
        jnz     @F
        mov     bx,hwndDesktop
@@:
	sub	ax,[bx].wndrcClient.rcLeft
	sub	dx,[bx].wndrcClient.rcTop
	les	bx,lppt
	mov	cx,cpt
	inc	cx
	jmps	mwp100
mwploop:
	add	es:[bx].ptX,ax
	add	es:[bx].ptY,dx
	add	bx,size POINT
mwp100:
	loop	mwploop
end_fault_trap
mwp_exit:
cEnd

mwp_trap:
        fault_fix_stack
        jmp     mwp_exit

;*--------------------------------------------------------------------------*
;*									    *
;*  IsWindowEnabled() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

LabelVDO IsWindowEnabled
	pop	cx
	pop	dx
	pop	bx		; bx = hwnd
	push	dx		; restore far return
	push	cx

beg_fault_trap  iwe_trap
        mov     ax,_DATA
       	mov	es,ax
assumes es,DATA
	xor	ax,ax		; Assume FALSE
	test	byte ptr es:[bx+wndState+HIGH WFDISABLED],LOW WFDISABLED
        jnz     iwe_exit
	inc	al		; Return TRUE
end_fault_trap
iwe_exit:

assumes es,NOTHING
	retf

iwe_trap:
        fault_fix_stack
        jmp     iwe_exit

;*--------------------------------------------------------------------------*
;*									    *
;*  BOOL IsIconic(HWND hwnd)						    *
;*									    *
;*--------------------------------------------------------------------------*

LabelVDO IsIconic
	mov	cl,LOW WFICONIC 	; IsIconic
	EatTwoBytes
	errn$	IIsZoomed

;*--------------------------------------------------------------------------*
;*									    *
;*  BOOL IsZoomed(HWND hwnd)						    *
;*									    *
;*--------------------------------------------------------------------------*

LabelVDO IsZoomed
	mov	cl,LOW WFMAXIMIZED	; IsZoomed
	errn$	TestWndFlag

TestWndFlag:
	pop	ax
	pop	dx
	pop	bx			; bx = hwnd
	push	dx
	push	ax

beg_fault_trap  twf_trap
	UserDStoES

	xor	ax,ax			; Assume FALSE
	test	byte ptr es:[bx+wndState+HIGH WFICONIC],cl
	jz	TWFExit
	inc	al			; Return TRUE
end_fault_trap
TWFExit:
	retf
cEnd

twf_trap:
        fault_fix_stack
        jmp TWFexit

;*--------------------------------------------------------------------------*
;*									    *
;*  GetWindowTextLength() -						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc	IGetWindowTextLength, <FAR, PUBLIC, LOADDS>
ParmW	hwnd
cBegin
	push	TEXToffset @F	    ; Push near return addr

	mov	bx,hwnd
	push	bx
	push	WM_GETTEXTLENGTH
	xor	ax,ax
	push	ax		    ; Push wParam = 0
	push	ax		    ; Push lParam = 0L
	push	ax
	jmps	DoSend
@@:
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  GetWindowText() -							    *
;*									    *
;*--------------------------------------------------------------------------*

cProc	IGetWindowText, <FAR, PUBLIC, LOADDS>
ParmW	hwnd
ParmD	lpch
ParmW	cchMax
cBegin
	push	TEXToffset @F

	les	bx,lpch 	    ; NULL terminate the string to be safe
	mov	byte ptr es:[bx],0
	xchg	ax,bx		    ; es:ax = lpch

	mov	bx,hwnd
	push	bx

	push	WM_GETTEXT
	push	cchMax		    ; wParam = cchMax

	push	es		    ; Push lparam = lpch
	push	ax
	jmps	DoSend
@@:
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  SetWindowText() -							    *
;*									    *
;*--------------------------------------------------------------------------*

cProc	ISetWindowText, <FAR, PUBLIC, LOADDS>
ParmW	hwnd
ParmD	lpsz
cBegin
	push	TEXToffset @F

	mov	bx,hwnd
	push	bx
	push	WM_SETTEXT
	xor	ax,ax
	push	ax
	push	seg_lpsz
	push	off_lpsz
	jmps	DoSend
@@:
cEnd

ifdef LATER
;
; The following code is REALLY BOGUS!!!! Basically it prevents an
; app from hooking the WM_GET/SETTEXT messages if they're going to
; be called from another app.  Instead should copy the text via a
; shared text buffer in USERs DS or somewhere.
;
endif

DoSend:
	push	bx
	call	HqCurrent
	pop	bx
	cmp	ax,[bx].wndhq		; AX = hqCurrent
	jnz	@F
	call	SendMessage
	ret
@@:
	call	DefWindowProc
	ret

;*--------------------------------------------------------------------------*
;*									    *
;*  GetDesktopHwnd() -						    *
;*									    *
;*--------------------------------------------------------------------------*
LabelFP <PUBLIC, GetDesktopWindow>
LabelFP <PUBLIC, GetDesktopHwnd>
	mov	ax,ds			; Pseudo-prolog gets patched by loader
        nop
        mov     es,ax
        mov     ax,es:[hwndDesktop]
        retf

;*--------------------------------------------------------------------------*
;*									    *
;*  GetSysModalWindow() -						    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, GetSysModalWindow>
	mov	ax,ds			; Pseudo-prolog gets patched by loader
        nop
        mov     es,ax
        mov     ax,es:[hwndSysModal]
gsmw10:
        retf

;*--------------------------------------------------------------------------*
;*									    *
;*  SetSysModalWindow() -						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc	ISetSysModalWindow, <FAR, PUBLIC, LOADDS>
ParmW	hwnd
LocalW  hc_code
cBegin
;
; If there is already a system modal around, and it's of a different
; task, then fail this call.  This ensures that the first system modal
; window that comes up will stay system modal.
;
; if (!fEndSession && hwnd && hwndSysModal && hwndSysModal->hq != HqCurrent())
;   return FALSE;
;
        cmp     fEndSession,0           ; if during WM_QUERYENDSESSION processing,
        jnz     @F                      ; go ahead and let this call proceed.

        mov     cx,hwnd                 ; Allow any app to reset sys modal (sigh).
        jcxz    @F
        mov     bx,hwndSysModal
        or      bx,bx
        jz      @F
        push    bx                      ; hwndSysModal->hq == HqCurrent?
	call	HqCurrent
        pop     bx
        cmp     ax,[bx].wndHq           ; hwnd->hq == hwndSysModal->hq: continue
        jz      @F
        DebugErr DBF_WARNING, "SetSysModalWindow failed: another app's window already sys modal"
        xor     ax,ax                   ; Another app is trying to bring up
        jmps    ssmexit2                ; a system modal window: return NULL
@@:                                     ; and don't change anything.

	; Should we call the hooks with HC_SYSMODALON or HC_SYSMODALOFF ?

	mov	ax, HC_SYSMODALON   ; Assume hwnd != NULL

	mov	bx,hwnd 	    ; is hwnd == NULL?
	or	bx, bx
	jnz	ssm010
	mov	ax, HC_SYSMODALOFF
ssm010:
	; Save the HC_* code
	mov	hc_code, ax

	; Check if a journal playback function is effective
	cmp	word ptr [rgphkSysHooks+(WH_JOURNALPLAYBACK-WH_MINHOOK)*2],0
	je	ssm020			; No Hook Function

	; Yup, there is a journal playback effective
	; CallHookBX(WH_JOURNALPLAYBACK) causes the journal hook to be called
	; with params (HC_SYSMODALON/OFF, NULL, (LPMSG)NULL)
	push	hc_code 		    ; HC_SYSMODALON/OFF
	xor	ax, ax
	push	ax		    ; NULL
	push	ax		    ; (LPMSG)NULL
	push	ax
	mov	bx, WH_JOURNALPLAYBACK
	call	CallHookBX
ssm020:
	; Check if any journal record hook is effective
	cmp	word ptr [rgphkSysHooks+(WH_JOURNALRECORD-WH_MINHOOK)*2],0
	je	ssm030			; No Hook Function

	; Yup, there is a journal record hook effective
	; CallHookBX(WH_JOURNALRECORD) causes the journal hook to be called
	; with params (HC_SYSMODALON/OFF, NULL, (LPMSG)NULL)
	push	hc_code 		    ; HC_SYSMODALON/OFF
	xor	ax, ax
	push	ax		    ; NULL
	push	ax		    ; (LPMSG)NULL
	push	ax
	mov	bx, WH_JOURNALRECORD
	call	CallHookBX

ssm030:
	mov	bx, hwnd
	xor	ax,ax			; assume hqSysModal == NULL
	or	bx,bx			; hwnd == NULL?
	jz	ssm100
	mov	ax,[bx].wndHq		; get hqSysModal
ssm100:
	push	ax
	mov	ax,_INTDS
	mov	es,ax			; hqSysModal is a interupt variable
	pop	ax
assumes es,INTDS
	mov	es:[hqSysModal],ax	; store hqSysModal
	xchg	[hwndSysModal],bx
ssmexit:
	mov	ax, bx			; The return value is hwnd

ssmexit2:

assumes es,NOTHING

cEnd


; ACK! Really old dbcs stuff which really isn't needed but since we 
; exported it...
;*--------------------------------------------------------------------------*
;*									    *
;*  IsTwoByteCharPrefix() -						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc   IsTwoByteCharPrefix, <FAR, PUBLIC, LOADDS>
ParmW	chParm
cBegin
	mov	ax,chParm

	mov	cx,word ptr [keybdInfo.kbBegin1]
	mov	dx,word ptr [keybdInfo.kbBegin2]

	mov	ah,TRUE 	    ; Assume TRUE
	cmp	al,cl		    ; Is ch < begin1?
	jb	itb100		    ; Yes, return FALSE
	cmp	al,dh		    ; Is ch > end2?
	ja	itb100		    ; Yes, return FALSE
	cmp	al,ch		    ; Is ch <= end1?
	jbe	itb200		    ; Yes, return TRUE
	cmp	al,dl		    ; Is ch >= begin2?
	jae	itb200		    ; Yes, return TRUE
itb100:
	xor	ax,ax		    ; Return FALSE
itb200:

cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  GetWindowTask() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Gets the task handle associated with a window.
; If hwnd is a valid window, hwnd->hq->hTask is returned.

;LabelFP <PUBLIC, GetTaskFromHwnd>
cProc	IGetWindowTask,<FAR, PUBLIC, LOADDS>
ParmW	hWnd
cBegin
	xor	ax,ax
	mov	bx,hwnd
	mov	es,[bx].wndHq	    ; get hq
	mov	ax,es:[qHTask]	    ; get hq->hTask
gwpExit:

cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  EnumTaskWindows() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

; Enumerate all windows of a given hTask.
; EnumWindows is called to enumerate all non-child windows,
; with fnEnumTask as the function to call back.  fnEnumTask
; then filters out the windows with different task handles.
; fnEnumTask is passed a pointer to this function's stack
; arguments, so that it can call the app's callback fucntion.

cProc	IEnumTaskWindows,<FAR, PUBLIC, LOADDS>
ParmW	hTask
ParmD	lpfn
ParmD	lParam
cBegin

ifndef userhimem
	mov	ax,OFFSET _TEXT:fnEnumTask
else
	push	ds
	mov	ax, _INTDS
	mov	ds,ax
assumes ds,INTDS
	mov	ax,fffedelta
	pop	ds
assumes ds,DATA
	add	ax,OFFSET _TEXT:fnEnumTask
endif
	push	cs		    ; The CallBack function must be in
	push	ax		    ;	our FIXED code segment

	lea	bx,hTask	    ; Push FAR pointer to hTask
	push	ss
	push	bx
	call	EnumWindows
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  fnEnumTask() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; This function compares the task handle of the current window
; with the task handle that the application passed in.	If they
; are not equal, we return with AX=1.  If they are equal, the
; application is called back, and AX contains whatever the
; application returns.

cProc fnEnumTask,<FAR, PUBLIC>
ParmW hwnd
ParmD lParam
cBegin
;
; NOTE: This function MAY NOT use DS because it is not saved nor set up
;	to USER's DS.
;
assumes ds,NOTHING
assumes es,NOTHING
	push	hwnd
	call	IGetWindowTask	    ; Returns with AX=Current hTask
	mov	dx,ax

	mov	ax,TRUE 	    ; Assume TRUE

	mov	bx,off_lParam	    ; lparam offset (segment already == current SS)
	cmp	dx,ss:[bx]	    ; Are the task handles the same?
	jne	fnet100 	    ; Nope, exit

	push	hwnd
	push	ss:[bx-6]	    ; Push the app's lParam
	push	ss:[bx-8]
;
; NOTE: No need to trash DS and ES here, because it's already been
; done for us by EnumWindows().
;
	call	dword ptr ss:[bx-4] ; Call the app back
fnet100:
assumes ds,DATA
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  TextAlloc() -							    *
;*									    *
;*--------------------------------------------------------------------------*

;   Allocates space for a text string in the alternate DS

cProc	TextAlloc, <FAR, PUBLIC>,<DS>
parmD	pText
cBegin
        les     bx,pText                    ; NULL pointer->don't alloc
        mov     ax,es
        or      ax,bx
	jz	ta_exit

	cCall	lstrlen, <pText>	    ; how much mem do we need
        or      ax,ax
        jz      ta_exit                     ; if 0, don't alloc
	inc	ax

        mov     ds,hWinAtom
        mov     cx,LPTR
	cCall	LocalAlloc, <cx, ax>	    ; get space in alternate ds
	or	ax, ax
	jz	ta_exit

	push	ax			    ; save again

        RegPtr  pNew, DS,AX
	cCall	lstrcpy, <pNew, pText>	    ; copy text into alt ds space

	pop	ax			    ; return the handle
ta_exit:

cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  TextFree() -							    *
;*									    *
;*--------------------------------------------------------------------------*

;   Frees a text string from the alternate DS

cProc	TextFree, <FAR, PUBLIC>,<DS>
parmW	hText
cBegin
        mov     ds,hWinAtom
        cCall   LocalFree,<hText>
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  TextCopy() -							    *
;*									    *
;*--------------------------------------------------------------------------*

;   Copies a text string in the alternate DS to a buffer

cProc	TextCopy, <FAR, PUBLIC>, <si, di, DS>
parmW	hText
parmD	pBuffer
parmW	cch
cBegin

ifdef DEBUG
	les	di, pBuffer
	push	es
	push	di
	push	cch
        call    DebugFillBuffer
endif

	les	di, pBuffer

	sub	ax, ax

	cmp	cch, ax
	jz	tc_ret

	cmp	hText, ax
	jz	tc_exit

tc_reallycopy:

	mov	ds, hWinAtom
	mov	si, hText

	RegPtr	pText, ds, si
	cCall	lstrlen, <pText>

	cmp	cch, ax
	ja	tc_copy
	mov	ax, cch
	; dec ax to make room for the null terminator
	dec	ax

tc_copy:
	mov	cx, ax
	les	di, pBuffer
	cld
	rep	movsb
tc_exit:
        mov     byte ptr es:[di],0
tc_ret:
cEnd

sEnd TEXT

end
