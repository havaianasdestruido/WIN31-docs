title	WINHOOK.ASM - SetWindowsHook() and friends
	include user.inc
	swappro  = 0

; include NEW_SEG1 struc used in GetProcModule

	include newexe.inc

ExternFP <GetCodeInfo>
ExternFP <GetExePtr>
ExternFP <LocalAlloc, LocalLock, LocalUnlock, LocalFree>
ExternFP <GlobalHandle>
ExternA  <__WinFlags>
ExternFP <LocalAlloc, LocalFree>
ExternFP <GetCurrentTask>
ExternFP <GetTaskQueueES>
ExternFP <IsSharedSelector>

;===========================================================================

sBegin	TEXT
ExternFP        <SetFMouseMoved>
sEnd	TEXT

sBegin  DATA
ExternW 	<hwndSysModal>
ExternW 	<phkDeleted>
sEnd    DATA

;===========================================================================

sBegin	TEXT

assumes CS,TEXT
assumes DS,DATA
assumes ES,NOTHING

; This table is used to determine whether a particular hook
; can be set for the current task.  It's also used
; to figure out how the SetWindowsHook() return value should
; be used, and other hook-ID-specific processing throughout the
; hook code.
;
; Since the table is constant, it's kept in CS.
;
HKF_TASK    equ 01	    ; Allow task hooking
HKF_JIGGLE  equ 02	    ; Jiggle the mouse
HKF_NZRET   equ 04	    ; Always return non-zero from SetWindowsHook().

public	rgbHookFlags
rgbHookFlags:
    db HKF_TASK or HKF_NZRET  ; WH_MSGFILTER	    (-1)
    db HKF_JIGGLE	      ; WH_JOURNALRECORD    0
    db HKF_JIGGLE	      ; WH_JOURNALPLAYBACK  1
    db HKF_TASK or HKF_NZRET  ; WH_KEYBOARD	    2
    db HKF_TASK 	      ; WH_GETMESSAGE	    3
    db HKF_TASK 	      ; WH_CALLWNDPROC	    4
    db HKF_TASK 	      ; WH_CBT		    5
    db 0		      ; WH_SYSMSGFILTER     6
    db HKF_TASK 	      ; WH_MOUSE	    7
    db HKF_TASK 	      ; WH_HARDWARE	    8
    db HKF_TASK 	      ; WH_DEBUG	    9
    db HKF_TASK               ; WH_SHELL            10

;
; NOTE: A new entry must be added to this table if a new hook is added
;
errnz	<($-rgbHookFlags)-WH_CHOOKS>

;==============================================================================
;
;   HOOKNODE* PhkFirst(int idHook)
;
;   idHook is passed in BX.  First hook node (if any) is returned in BX.
;   Trashes ES, BX, AX, CX
;
LabelNP <PUBLIC, PhkFirst>
	add	bx,bx
	call	GetTaskQueueES
        mov     cx,es
        jcxz    phf100	; If message queue destroyed, don't call task hooks
	mov	cx,es:[qRgphkHooks+bx-WH_MINHOOK*2]
	jcxz	phf100
	mov	bx,cx
	ret
phf100:
	mov	bx,rgphkSysHooks[bx-WH_MINHOOK*2]
phf200:
	ret

;==============================================================================
;
;   HOOKNODE* PhkNext(HOOKNODE* phk)
;
;   phk is passed in BX.  Next hook is returned in AX.
;   Preserves all registers but AX
;
LabelNP <PUBLIC, PhkNext>
assumes ES,DATA
	mov	ax,[bx].hkPhkNext
	or	ax,ax
	jz	phn100
	ret
phn100:
	cmp	ax,[bx].hkHq	    ; end of system list?
	jz	phn200		    ; yes: exit with NULL

	mov	ax,bx		    ; save bx in ax

	mov	bx,[bx].hkIdHook    ; get head of system chain.
	add	bx,bx
	mov	bx,rgphkSysHooks[bx-WH_MINHOOK*2]
	xchg	bx,ax		    ; ax = phkNext, restore bx.
phn200:
	ret

;============================================================================
;
;  HANDLE GetProcModule(FARPROC lpfn);
;
;  This function returns the module handle corresponding to a given
;  hook proc address.
;
;  CAUTION: This uses the undocumented feature of "GetCodeInfo()" that it
;	returns the module handle in ES register.
;
cProc   GetProcModule, <PUBLIC, NEAR>
ParmD	lpfn
LocalV  seginfofromkernel, %size NEW_SEG1+2
cBegin
; Turns out GetCodeInfo
;
	pushd	lpfn		; GetCodeInfo(lpfn, &seginfo)
        lea     ax,seginfofromkernel
        push    ss
        push    ax
        call    GetCodeInfo
        or      ax,ax           ; AX is BOOL fSuccess (even though windows.h says void)
	mov	ax,es		; ES contains the module handle according
				; to David Weise...
	jnz	gpmexit		; We're ok

        ; Sleazy hack from hell. Excel global allocs some memory, puts
        ; code into it and passes it to us. The GetCodeInfo fails in this
        ; case so we need to get the module handle for a globalalloced
        ; chunk of memory.

        push    word ptr lpfn+2
        call    GetExePtr
gpmexit:

ifdef DEBUG
	or	ax,ax
	jnz	gpm900
        DebugErr DBF_ERROR, "Invalid Hook Proc Addr"
	xor	ax,ax
gpm900:
endif
cEnd

;==============================================================================
;
;   HQ HqFromTask(HANDLE htask)
;   {
;	HQ hq;
;
;	// Quick check against hqCurrent...
;	//
;	hq = HqCurrent();
;
;	if (LpqFromHq(hq)->hTask == htask)
;	    return hq;
;
;	// No match.  Now scan the queue list...
;	//
;	for (hq = hqList; hq != NULL; hq = LpqFromHq(hq)->hqNext)
;	{
;	    if (LpqFromHq(hq)->hTask == htask)
;		return hq;
;	}
;	return NULL;
;   }
;
LabelNP <PUBLIC, HqFromTask>
	pop	ax
	pop	bx	    ; bx = hTask
	push	ax
;
; Quickly check to see if htask == hqCurrent
;
	call	GetTaskQueueES
	cmp	bx,es:[qHTask]
	jz	hft900
;
; Not found: search the queue list.
;
assumes ES,INTDS
	mov	ax,_INTDS
	mov	es,ax
	mov	cx,hqList   ; Start at DATA:hqList

	xor	ax,ax	    ; Assume NULL return
hft100:
	jcxz	hft910	    ; if at end of list, return NULL
	mov	es,cx
	cmp	bx,es:[qHTask]
	mov	cx,es:[qHqNext]
	jnz	hft100
hft900:
	mov	ax,es
hft910:
	ret

assumes ES,NOTHING

;==============================================================================
;
;   FARPROC FAR PASCAL SetWindowsHook(int idHook, FARPROC lpfn)
;   {
;	SetWindowsHookEx2(idHook,
;		(HOOKPROC)lpfn,
;		GetProcModule(lpfn),
;		(idHook == WH_MSGFILTER ? GetCurrentTask() : NULL));
;   }
;
cProc	ISetWindowsHook,<FAR, PUBLIC, LOADDS>
ParmW	idHook
ParmD	lpfn
LocalW	hmodule
LocalW	htask
cBegin
        ; Check if some apps are trying to unhook a hook using SetWindowsHook()
	mov	bx, seg_lpfn
	cmp	bx, HHOOK_MAGIC
	jz	swhHookMagic

	push	idHook
	pushd	lpfn

	pushd	lpfn
	call	GetProcModule
	push	ax

	xor	ax,ax
	cmp	idHook,WH_MSGFILTER
	jnz	swh10
	call	GetCurrentTask
swh10:
	push	ax
	mov	cl,TRUE 	    ; fSetWindowsHook = TRUE
	wcall	SetWindowsHookEx2
	jmps    swhExit

swhHookMagic:
	; Now, it is clear that this app wants to unhook by calling SetWindowsHook()
	; All Micrographix apps do this trick to unhook their keyboard hooks.
	; Fix for Bug #7972 -- SANKAR -- 05/30/91 --
	; Let us unhook the node passed in thro lpfn;
ifdef DEBUG
        DebugErr <DBF_WARNING>, "SetWindowsHook called to unhook: use UnhookWindowsHook"
endif
	mov	bx, off_lpfn
	call	FreePhk

	; Let us return a non-zero value
	mov	dx, seg_lpfn
	mov	ax, off_lpfn

swhExit:
cEnd

;==============================================================================
;
; HHOOK FAR PASCAL SetWindowsHookEx(int idHook, HOOKPROC lpfn, HANDLE hmodule, HANDLE htask)
;
LabelFP <PUBLIC, ISetWindowsHookEx>
	xor	cx,cx		    ; fSetWindowsHook = FALSE
	errn$	SetWindowsHookEx2

cProc	SetWindowsHookEx2,<PUBLIC, FAR, LOADDS>,<SI>
ParmW	idHook
ParmD	lpfn
ParmW	hmodule
ParmW	htask
LocalW	hq
LocalB	fSetWindowsHook     ; Passed in CL
cBegin
	mov	fSetWindowsHook,cl

	UserDStoDS			; Set up DS since this isn't exported

	xor	ax,ax
	mov	hq,ax

	mov	bx,idHook

	cmp	bx,WH_MINHOOK		; Ensure idHook is valid
	jl	ssh050
	cmp	bx,WH_MAXHOOK
	jle	ssh060
ssh050:
        DebugErr  DBF_ERROR,"Invalid Hook ID"
ifdef DEBUG
	jmp	ssherror
else
	jmps	ssherror
endif
ssh060:

	mov	ax,hmodule		; Ensure hmodule is not NULL
	or	ax,ax
	jnz	ssh070
sshbadinstance:
        DebugErr DBF_ERROR,"Invalid Hook Instance"
	jmp	ssherror
ssh070:
;
; If an instance handle was passed in, map it to a module handle.
;
        push    hmodule                 ; to a module handle.
        call    GetExePtr               ; hmodule = GetExePtr(hmodule);
        or      ax,ax
ifdef DEBUG
        jnz     @F
        jmp     sshbadinstance
@@:
else
        jz      sshbadinstance          ; Not an instance or module: error.
endif
        mov     hmodule,ax


ifdef DEBUG
	mov	ax,htask		; Task or system hook?
	or	ax,ax
        jnz     ssh075			; Task hook

	push	hModule
	call	IsSharedSelector
	or	ax,ax
	jnz	ssh075

        DebugErr DBF_WARNING,"SetWindowsHook: HookProc must be in a DLL"
ssh075:
endif
	mov	ax,htask		; Task or system hook?
	or	ax,ax
	jz	ssh200
ssh100:
	test	byte ptr cs:rgbHookFlags[bx-WH_MINHOOK],HKF_TASK
	jnz	ssh110

sshnotallowed:
ifdef DEBUG
        DebugErr DBF_ERROR,"Hook Not Allowed"
endif

ssherror:
	xor	ax,ax		; Assume NULL error return
	cmp	fSetWindowsHook,al
	jz	ssherr10
	dec	ax		; SetWindowsHook() 0xffffffff error return
ssherr10:
	cwd
	jmp	sshexit
ssh110:
	push	ax
	call	HqFromTask
	mov	hq,ax
	or	ax,ax
ifdef DEBUG
	jnz	ssh111
        DebugErr DBF_ERROR,"Invalid task handle"
	jmps	ssherror
ssh111:
else
	jz	ssherror
endif

ssh200:
	xor	ax,ax		; set phkDeleted == NULL, get old phkDeleted.
	xchg	ax,phkDeleted
	or	ax,ax		; if non-zero, use it.
	jnz	ssh210
	AllocP	ST_HOOKNODE,<size HOOKNODE>
	or	ax,ax		; unable to alloc? Return NULL.

ifdef DEBUG
	jnz	ssh210
        DebugErr DBF_ERROR,"Out of memory"
	jmp	ssherror
else
	jz	ssherror
endif

ssh210:
	mov	bx,ax

	mov	ax,hq
	mov	[bx].hkHq,ax

	mov	ax,idHook
	mov	[bx].hkIdHook,ax

	mov	[bx].hkFCalled,FALSE

	mov	ax,word ptr lpfn
	mov	dx,word ptr lpfn+2
	mov	word ptr [bx].hkLpfn,ax
	mov	word ptr [bx].hkLpfn+2,dx

	mov	ax,hmodule
	mov	[bx].hkHmodOwner,ax

	mov	si,idHook
	add	si,si

	mov	ax,hq			; task or system hook?
	or	ax,ax
	jnz	ssh300

	mov	ax,bx
	xchg	ax,rgphkSysHooks[si-WH_MINHOOK*2]
	jmps	ssh400
ssh300:
	mov	es,ax
	mov	ax,bx
	xchg	ax,es:[qRgphkHooks+si-WH_MINHOOK*2]
ssh400:
	mov	[bx].hkPhkNext,ax	; phk->phkNext = phkFirst
	push	bx			; save phk on stack for return
;
; If WH_JOURNALPLAYBACK, increment interrupt variable fJournalPlayback
;
	mov	bx,idHook
	cmp	bx,WH_JOURNALPLAYBACK
	jnz	ssh500

	mov	ax,_INTDS
	mov	es,ax
assumes es,INTDS
	inc	es:fJournalPlayback
assumes es,NOTHING
ssh500:
;
; If necessary (WH_JOURNALPLAYBACK or JOURNALRECORD), jiggle the mouse.
;
	test	byte ptr cs:rgbHookFlags[bx-WH_MINHOOK],HKF_JIGGLE
	jz	ssh520

	call	SetFMouseMoved		; jiggle the mouse...
ssh520:
	pop	ax			; ax = phkHook again for return
	mov	dx,HHOOK_MAGIC
;
; Time to return a value.  For SetWindowsHookEx, we return an HHOOK, or NULL
; if there was an error.
;
; For SetWindowsHook, the return value is supposed to reflect whether or
; not a hook was previously installed.
;
; So for compatibility, except for HKF_NZRET guys, SetWindowsHook() returns
; a non-zero value if the hook is the first one in the chain, and zero
; otherwise.  This should not be documented, because we don't want people
; depending on it in the future.
;
; The HKF_NZRET is to handle the SetWindowsHook() backward compatibility
; case where certain apps (e.g., PackRat) depend on a non-zero return
; value from SetWindowsHook() even in the case where the hook is being
; installed for the first time.  This was true in Win 3.0 and earlier
; because there used to be pre-installed function addresses that would
; call the old style Win 1.x hook functions for the WH_MSGFILTER and
; WH_KEYBOARD hooks.  These two hooks set HKF_NZRET in rgbHookFlags.
;
; Other applications (e.g., Excel CBT) also assume that a zero return
; value indicates that they are the first hook in the chain.  A nonzero
; routine means someone else has installed themselves in the hook: in this
; case Excel CBT doesn't come up at all.
;
	cmp	fSetWindowsHook,FALSE
	jz	sshexit 		; Skip special case stuff.

	mov	bx,ax			; bx = phk
	cmp	word ptr [bx].hkPhkNext,0	; Were we the first node in the chain?
	jnz	sshexit 		; No: return something non-zero.

	mov	bx,idHook		; Need to always return something NZ?
	test	byte ptr cs:rgbHookFlags[bx-WH_MINHOOK],HKF_NZRET
	jnz	sshexit 		; Yes: return NULL.

	xor	ax,ax			; Assume NULL return
	cwd
sshexit:
cEnd

;==============================================================================
;
;   BOOL FreePhk(HOOKNODE* phk)
;
; phk is passed in BX.
;
; Trashes all registers.
;
LabelNP <PUBLIC, FreePhk>
;
; Special case for journal playback unhooking:
; Decrement the journal playback flag, and
; set the QS_INPUT bits in the current queue to ensure
; that ScanSysQueue gets called when we return to the main loop.
;
; We don't bother with this unless this is the first time it's being deleted
;
	cmp	[bx].hkIdHook,WH_JOURNALPLAYBACK
	jnz	frp200
	cmp	word ptr [bx].hkLpfn+2,NULL
	jz	frp200
	mov	ax,_INTDS
	mov	es,ax
assumes es,INTDS
	dec	es:fJournalPlayback	    ; dec playback hook count
	call	GetTaskQueueES		    ; es = hqCurrent.
assumes es,NOTHING
	or	es:[qWakeBits],QS_INPUT     ; set these bits

frp200:
	xor	ax,ax
	cmp	[bx].hkFCalled,ax	    ; Have we returned from a call yet?
	jz	frp300			    ; Yes: continue with free.
	mov	word ptr [bx].hkLpfn,ax     ; Set phk->lpfn = NULL.
	mov	word ptr [bx].hkLpfn+2,ax
	jmps	frpexit 		    ; go return TRUE.

frp300:
;
; Now unlink the node from the appropriate place...
;
	mov	dx,bx			    ; dx = phk
	mov	cx,[bx].hkPhkNext	    ; cx = phk->phkNext

	cmp	[bx].hkHq,ax		    ; task hook or system hook?
	jnz	frp500
frp400:
	mov	bx,[bx].hkIdHook	    ; sys hook: see if at head of chain
	add	bx,bx
	mov	ax,rgphkSysHooks[bx-WH_MINHOOK*2]
	cmp	dx,ax
	jnz	frp410
	mov	rgphkSysHooks[bx-WH_MINHOOK*2],cx
	jmps	frpfree
frp410:
	mov	bx,ax
	or	ax,ax			    ; at end of list?
	jz	frperror		    ; yes: return ax = FALSE.
	mov	ax,[bx].hkPhkNext
	cmp	ax,dx			    ; phkSearch->phkNext == phk?
	jnz	frp410
	mov	[bx].hkPhkNext,cx	    ; phkSearch->phkNext = phk->phkNext
	jmps	frpfree
frp500:
;
; if hq->rgphkHooks[idHook] == phk
;   hq->rgphkHooks[idHook] = phk->phkNext;
;
	mov	ax,[bx].hkHq
	mov	bx,[bx].hkIdHook
	add	bx,bx
	mov	es,ax
	mov	ax,es:[qRgphkHooks+bx-WH_MINHOOK*2]
	cmp	dx,ax
	jnz	frp410			    ; no match: scan list from ax
	mov	es:[qRgphkHooks+bx-WH_MINHOOK*2],cx
frpfree:
	mov	cx,phkDeleted		    ; Is last-freed cache busy?
	jcxz	frp600			    ; Nope: just store it here.

	push	dx			    ; free phk
	call	LocalFree
	jmps	frpexit
frp600:
	mov	phkDeleted,dx
frpexit:
	mov	ax,TRUE
frperror:
assumes es,NOTHING
	ret

;==============================================================================
;
; BOOL FAR PASCAL UnhookWindowsHookEx(HHOOK hhook)
;
LabelFP <PUBLIC, IUnhookWindowsHookEx>
;ParmD	hhook
	pop	cx	    ; pop return address
	pop	dx

	pop	bx	    ; bx = LOWORD(hhook)
	pop	ax	    ; ax = HIWORD(hhook)

	push	dx
	push	cx

	cmp	ax,HHOOK_MAGIC
	jz	ush100
ifdef DEBUG
        DebugErr DBF_ERROR,"Invalid Hook Handle"
endif
	xor	ax,ax
	retf
ush100:
	push	ds
	UserDStoDS

	call	FreePhk

	pop	ds
	retf

;==============================================================================
;
; BOOL FAR PASCAL UnhookWindowsHook(int idHook, FARPROC lpfn)
;
cProc	IUnhookWindowsHook,<PUBLIC, FAR, LOADDS>
ParmW	idHook
ParmD	lpfn
cBegin
	mov	bx,idHook
	call	PhkFirst	    ; bx = first phk
	xor	ax,ax		    ; ax = FALSE

uwh100:
	or	bx,bx

ifdef DEBUG
	jnz	uwh110
        DebugErr DBF_ERROR,"Invalid Hook ID"
	xor	ax,ax		    ; return FALSE
	jmps	uwhexit
uwh110:
else
	jz	uwhexit 	    ; return FALSE
endif
	mov	cx,word ptr lpfn
	cmp	cx,word ptr [bx].hkLpfn
	jnz	uwh200
	mov	cx,word ptr lpfn+2
	cmp	cx,word ptr [bx].hkLpfn+2
	jz	uwh300
uwh200:
	call	PhkNext
	mov	bx,ax
	jmps	uwh100
uwh300:
	call	FreePhk
uwhexit:
cEnd

;==============================================================================
;
;   void UnhookHooks(HANDLE h, BOOL fQueue)
;
LabelNP <PUBLIC, UnhookHooks>
	pop	dx		; usual return address shenanigans

	pop	cx		; cx = fQueue
	pop	ax		; ax = handle

	push	dx

	push	si
	push	di
	mov	si,ax		; si = handle

	mov	di,hkHmodOwner	; di points to field in HK to compare
	jcxz	pmh050		; handle against, depending on fQueue.
	mov	di,hkHq
pmh050:
	mov	bx,WH_MINHOOK
pmh100:
	push	bx
;
; If we're deleting by module, then we're being called by the
; SignalProc() DLL/task termination code.  The task has been
; destroyed, so GetTaskQueueES will GP fault.  So, just scan the
; system hooks.
;
	cmp	di,hkHmodOwner
	jnz	pmh120
	add	bx,bx
	mov	bx,rgphkSysHooks[bx-WH_MINHOOK*2]
	jmps	pmh200
pmh120:
	call	PhkFirst		    ;
pmh200:
	or	bx,bx			    ; At end of list?
	jz	pmh300
;
; Don't call phkNext if deleting by module (see comments above)
;
	mov	ax,[bx].hkPhkNext
	cmp	di,hkHmodOwner
	jz	pmh210
	call	PhkNext 		    ; ax = PhkNext(bx)
pmh210:
	cmp	[bx][di],si		    ; hmod == phk->hmodOwner?
	jnz	pmh220
	mov	[bx].hkFCalled,FALSE	    ; phk->fCalled = FALSE to ensure free

	push	ax			    ; save phkNext
	call	FreePhk 		    ; FreePhk(bx)
	pop	ax
pmh220:
	mov	bx,ax
	jmps	pmh200
pmh300:
	pop	bx
	inc	bx
	cmp	bx,WH_MAXHOOK		    ; while bx <= WH_MAXHOOK
	jle	pmh100

	pop	di
	pop	si
assumes ES,NOTHING
	ret

;==============================================================================
;
; DWORD FAR PASCAL CallNextHookEx(HHOOK hhook, int code, WORD wParam, DWORD lParam);
;
cProc	ICallNextHookEx,<PUBLIC, FAR, LOADDS>
ParmD	hhook
ParmW	cod
ParmW	wParam
ParmD	lParam
cBegin

	cmp	word ptr hhook+2,HHOOK_MAGIC
	jz	cnh100

ifdef DEBUG
        DebugErr DBF_ERROR,"Invalid Hook Handle"
endif
	xor	ax,ax
	cwd
	jmps	cnhexit

cnh100:
	mov	bx,word ptr hhook

	call	PhkNext 	    ; Advance to next..
	mov	bx,ax

	push	cod
	push	wParam
	pushd	lParam

	push	cs
	call	near ptr CallHook2
cnhexit:
cEnd

;==============================================================================
;
; DWORD FAR PASCAL DefHookProc(int code, WORD wParam,
;	DWORD lParam, FARPROC FAR *lphhook)
;
cProc	IDefHookProc,<PUBLIC, FAR, LOADDS>
ParmW	cod
ParmW	wParam
ParmD	lParam
ParmD	lphhook
cBegin

ifdef DEBUG
;
; Ensure that no one is depending on any of the old negative hook codes.
;
	mov	cx,cod
	cmp	cx,HC_GETLPLPFN
	jz	dhp300
	cmp	cx,HC_LPLPFNNEXT
	jz	dhp300
	cmp	cx,HC_LPFNNEXT
	jnz	dhp310
dhp300:
        DebugErr DBF_ERROR,"Invalid Hook Code"
dhperror:
	xor	ax,ax		; return NULL and exit.
	cwd
	jmps	dhpexit
dhp310:

endif	; DEBUG

	call	GetTaskQueueES	    ; Get current phk for this task

	xor	ax,ax
	cwd
	mov	bx,es:[qPhkCurrent] ; bx = hqCurrent->phkCurrent
	or	bx,bx		    ; If NULL, then get out of here.
	jz	dhpexit

	call	PhkNext 	    ; Advance to next..
	mov	bx,ax

	push	cod
	push	wParam
	pushd	lParam

	push	cs
	call	near ptr CallHook2

dhpexit:
cEnd

;========================================================================
;
; DWORD CallHook(int code, WORD wParam, DWORD lParam, int idHook);
;
; NOTE: Assumes DS = USERDS
;
LabelFP <PUBLIC, CallHook>
	pop	ax		    ; Strip off idHook into bx
	pop	dx

	pop	bx		    ; bx = idHook

	push	dx		    ; replace return addr
	push	ax
	errn$	CallHookBX

;========================================================================
;
; CallHookBX: CallHook() with idHook in BX and parameters on stack.
;
LabelFP <PUBLIC, CallHookBX>

ifdef DEBUG
	UserDStoES
	mov	ax,ds		    ; Make sure DS == USER DS
	mov	cx,es
	cmp	ax,cx
	jz	chbx100
	int	3
chbx100:
endif
	call	PhkFirst
	errn$	CallHook2	    ; Fall into CallHook2

;========================================================================
;
; CallHook2: CallHook() with phk in BX and params on stack.
;
; Skips over any unhooked entries.
; Returns 0L if phk is NULL, or if there are no more non-unhooked entries.
;
; Entry:    BX = phk
;	    code, wParam, lParam pushed on stack in usual order
;
ch2_lParam  equ 4
ch2_wParam  equ 4+4
ch2_code    equ 4+4+2

CallHook2:
;
; Skip any deleted entries in the list.
;
ch2100:
	xor	ax,ax		    ; Assume 0L return...
	cwd
	or	bx,bx		    ; NULL phk?
	jnz	@F
	jmp	ch2exit
@@:
	cmp	word ptr [bx].hkLpfn+2,ax    ; Deleted? (lpfn == NULL)
	jnz	ch2200
	call	PhkNext 	    ; advance pointer
	mov	bx,ax
	or	ax,ax
	jnz	ch2100
	; No more hooks in the chain; Let us return.
	cwd
	jmp	ch2exit
ch2200:
;
; If a WH_DEBUG hook is installed, call it first.
;
	call	GetTaskQueueES	    ; ES = hqCurrent
	xor	ax,ax
	cmp	ax,es:[qRgphkHooks+(WH_DEBUG-WH_MINHOOK)*2]
	jnz	ch2220
	cmp	ax,rgphkSysHooks[(WH_DEBUG-WH_MINHOOK)*2]
	jz	ch2300
ch2220:
;
; Set up WH_DEBUG structure on stack:
;
;   typedef tagWH_DEBUG_INFO
;   {
;	HANDLE hmodHook;
;	DWORD  unused;		  // actually the return address
;	DWORD  lParam;
;	WORD   wParam;
;	int    code;
;   } WH_DEBUG_INFO;
;
; We do this by pushing hmod, then pointing at it.
;
; HACK ALERT: THIS CODE ASSUMES THE LAYOUT OF THE STACK HERE
;	      ALL HELL BREAKS LOOSE IF ANYTHING IS PUSHED BEFORE THIS POINT
;
	push	[bx].hkHmodOwner
	mov	dx,sp		; dx = offset of WH_DEBUG struct on stack

	push	es		; Preserve ES = hqCurrent
	push	bx		; Preserve BX across call.

	xor	ax,ax		; CallHook2(HC_ACTION, phk->hq->hTask, &struct);
	push	ax
	errnz	HC_ACTION

	mov	es,[bx].hkHq	; push phk->hq->hTask
	push	es:[qHTask]

	push	ss
	push	dx

	mov	bx,WH_DEBUG
	call	CallHookBX

	pop	bx		; restore original phk
	pop	es		; restore ES = hqCurrent

	; Check the return value from the DEBUG hook
	mov	cx, dx
	or	cx, ax
	jnz	ch2exit		; DEBUG hook wants us not to call the other 
				; hooks in the chain.

ch2300:
;
; Set up the phk calling chain for DefHookProc()
;
	push	es:[qPhkCurrent]

	mov	es:[qPhkCurrent],bx
	push	es

	mov	[bx].hkFCalled,TRUE  ; phk->fCalled = TRUE
	push	bx		; save phk
	push	ds		; and DS

	xchg	ax,bp		; save BP for a sec
	mov	bp,sp
	push	[bp+ch2_code+2*4] ; plus offset of 4 words saved above
	push	[bp+ch2_wParam+2*4]
	pushd	[bp+ch2_lParam+2*4]
	xchg	ax,bp		; restore bp

	push	cs		; push a "return" address
	push	offset @F

	push	word ptr [bx].hkLpfn+2
	push	word ptr [bx].hkLpfn

	mov	ax,ss		; Zap segment registers so no one can
	mov	es,ax		; trash our DS.
	mov	ds,ax
	retf
@@:
	pop	ds
	pop	bx		; restore phk = bx

	xor	cx,cx		; Set phk->fCalled = FALSE
	mov	[bx].hkFCalled,cx

	pop	es		; restore hqCurrent
	pop	es:[qPhkCurrent] ; restore hqCurrent->phkCurrent

	cmp	word ptr [bx].hkLpfn+2,cx    ; if (phk->lpfn == NULL)
	jnz	ch2exit 			;   FreePhk(phk);
	push	dx
	push	ax
	call	FreePhk
	pop	ax
	pop	dx
ch2exit:
assumes ES,NOTHING
	retf	2+2+4

;============================================================================
;
; BOOL IsHooked(WORD idHook)
;
; This function returns TRUE if a hook has been installed in the
; specified hook.
;
LabelFP <PUBLIC, IsHooked>
	pop	ax
	pop	dx
	pop	bx		; bx = idHook
	push	dx
	push	ax

	xor	ax,ax		; assume FALSE return

	add	bx,bx
	call	GetTaskQueueES
	mov	cx,es		; if hq is NULL, get out.
	jcxz	ihk100
	or	ax,es:[qRgphkHooks+bx-WH_MINHOOK*2]
	jnz	ihk100
	mov	ax,rgphkSysHooks[bx-WH_MINHOOK*2]
ihk100:
	retf

;========================================================================
;
; BOOL FAR PASCAL CallMsgFilter(LPMSG lpmsg, int context)
;
cProc	ICallMsgFilter,<FAR, PUBLIC, LOADDS>
ParmD	lpmsg
ParmW	context
cBegin
	xor	ax,ax
	cmp	[hwndSysModal],ax
	jnz	cmfexit

	push	context
	push	ax		; wParam = 0
	pushd	lpMsg
	mov	bx,WH_SYSMSGFILTER
	call	CallHookBX
	or	ax,ax		; if TRUE, don't call the WM_MSGFILTER chain.
	jnz	cmfexit

	push	context
	xor	ax,ax
	push	ax		; wParam = NULL
	pushd	lpMsg		; lParam = lpMsg
	mov	bx,WH_MSGFILTER
	call	CallHookBX
cmfexit:
cEnd

;================================================================
;
; BOOL CallMouseHook(HC_ACTION, wParam, lParam)
; BOOL CallKbdHook(HC_ACTION, wParam, lParam)
;
LabelNP <PUBLIC, CallMouseHook>
	mov	bx,WH_MOUSE
	jmps	ckh100

LabelNP <PUBLIC, CallKbdHook>
	mov	bx,WH_KEYBOARD
ckh100:
	xor	ax,ax
	cmp	[hwndSysModal],ax
	jz	ckh1
	ret	2+2+4
ckh1:
	pop	ax		; Convert near return addr to far
	push	cs
	push	ax
	jmp	CallHookBX

sEnd	TEXT

END
