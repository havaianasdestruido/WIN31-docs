;****************************************************************************
;*									    *
;*  WINLOOP1.ASM -							    *
;*									    *
;*	Messaging Routines						    *
;*									    *
;****************************************************************************
include user.inc

;
; PeekMessage flags.
;
PM_NOYIELD  =   02h
PM_REMOVE   =	01h

HWNDOFF = 4+4+2+2   ; sizeof(retadr, lParam, wParam, message)

ExternFP	<UserYield>
ExternFP	<GetTaskQueue>
ExternFP        <ToAscii>
ExternFP        <IsChild>
ExternFP        <EnumWindows>
ExternFP	<ReadMessage>
ExternFP        <IsWindow>

ifdef DEBUG
ExternFP	<SendMessage>
ExternFP        <GetLPErrMode>
endif

ExternFP        <ShrinkGDIheap>
ExternFP        <BcastCopyString>
ExternFP        <GlobalFree>
ExternFP	<DoPaint>
ExternFP        <GetTickCount>

ExternA <__WinFlags>

;=============================================================================

sBegin DATA

ExternW     <pState>
ExternW     <fMenu>
ExternW     <fLockNorem>
ExternW     <fShrinkGDI>
ExternW     <fTaskIsLocked>
ExternNP    <rgbKeyState>
ExternW     <hwndDesktop>

sEnd DATA

;=============================================================================

sBegin TEXT

ExternNP    <ScanSysQueue>
ExternNP    <WriteMessage>
ExternNP    <SetWakeBit2>
ExternNP    <ReceiveMessage>
ExternNP    <DoTimer>
ExternNP    <SleepHq>
ExternNP    <HqCur2ES>
ExternNP    <ClearWakeBit>
ExternNP    <ISendMessage>

ExternFP    <StoreMessage>
ExternFP    <CallHookBX>
ExternFP    <HqCurrent>
ExternFP    <DoSyncPaint>

assumes CS,TEXT
assumes DS,DATA

;*--------------------------------------------------------------------------*
;*									    *
;*  BroadcastProc() -							    *
;*									    *
;*--------------------------------------------------------------------------*

cProc BroadcastProc, <FAR, PUBLIC, LOADDS>
ParmW hwnd
ParmD lParam
cBegin
            ; Some windows need to be insulated from Broadcast messages.
            ; These include icon title windows, the switch window, all
            ; menu windows, etc.  Before stuffing the message in the task's
            ; queue, check to see if it is one we want to trash.
            mov     bx,hwnd
            mov     bx,[bx].wndPcls         ; Get the class
            mov     bx,[bx].uclsatomClassName ; get the class atom name
            cmp     bx,MENUCLASS
            je      bp100
            cmp     bx,SWITCHWNDCLASS
            je      bp100
            cmp     bx,ICONTITLECLASS
            je      bp100

	    mov     bx,off_lParam
	    push    hwnd		    ; push hwnd
	    push    ss:[bx+6]		    ; push message
	    push    ss:[bx+4]		    ; push wParam
	    pushd   ss:[bx+0]		    ; push lParam
	    cmp     seg_lParam,0	    ; Send or Post?
	    jne     bp050		    ; z = post, nz = post
	    wcall   IPostMessage	    ; PostMessage
	    jmps    bp100
bp050:
	    wcall   ISendMessage	    ; SendMessage
bp100:
	    mov     al,TRUE		    ; return TRUE
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  BroadcastMessage() -						    *
;*									    *
;*--------------------------------------------------------------------------*

cProc BroadcastMessage, <FAR, PUBLIC, LOADDS>

ParmW hwnd
ParmW message
ParmW wParam
ParmD lParam

LocalW copyseg

cBegin
	    mov     copyseg,0		; assume no copy

	    ; Check for WM_WININICHANGE and WM_DEVMODECHANGE
	    mov     ax,message
	    cmp     ax,WM_WININICHANGE
	    je	    docopy
	    cmp     ax,WM_DEVMODECHANGE
	    jne     nocopy
docopy:
	    ; Check if lParam is 0L, if so, do not copy 
	    ; Fix for Bug #1264
	    mov	    ax, seg_lParam
	    or	    ax, off_lParam
	    jz	    nocopy		; Nothing to copy;

	    push    cx			; save cx
	    push    seg_lParam
	    push    off_lParam
	    call    BcastCopyString
	    pop     cx			; restore cx
	    or	    ax,ax
	    jz	    BcastExit		; couldn't alloc - bomb out
	    mov     copyseg,ax		; remember the segment address
	    lea     bx,lParam
	    mov     word ptr ss:[bx],0	; set out new lParam
	    mov     ss:[bx+2],ax
nocopy:
            or      cx,cx               ; Post or send?
            jnz     dosend              ; Send - do the EnumWindows

; We can't do the EnumWindows on a PostMessage since it might happen
; at interrupt time or some other inopertune time where segment motion
; would hose us.
	    lea     bx,lParam
            push    si
            mov     si,hwndDesktop
            mov     si,[si].wndHwndChild
PostLoop:
            mov     ax,si
            or      ax,ax
            jz      PLoopEnd
;            TSTWF   si,WFVISIBLE
;            jz      PLoopInc
;            TSTWF   si,WFDISABLED
;            jnz     PLoopInc
            cmp     [si].wndHwndOwner,0
            jnz     PLoopInc
            push    bx                  ; Need to preserve these across
            push    cx                  ; the call to BroadcastProc...

            push    ax
            push    cx
            push    bx
            call    BroadcastProc

            pop     cx                  ; Restore them
            pop     bx
PLoopInc:
            mov     si,[si].wndHwndNext
            jmps    PostLoop
PLoopEnd:
            pop     si
            mov     ax,0ABCDh    	; AX True if PostMessage -1 was ok
            jmps    BcastExit

dosend:
	    lea     bx,lParam

	    mov     ax,OFFSET _TEXT:BroadcastProc

	    push    cs
	    push    ax
	    push    cx			    ; save post/send flag
	    push    bx			    ; save ptr to parameters
	    call    EnumWindows

	    mov     ax,copyseg		    ; did we copy the lParam ?
	    or	    ax,ax
	    jz	    BcastExit
	    push    ax
	    call    GlobalFree		    ; yes - free it
BcastExit:
	   ; Excel-Solver 3.0 expects a non-zero return value from a
	   ; SendMessage(-1,WM_DDE_INITIATE,....); Because, we had
	   ; TEXT_FARFRAME in 3.0, the DX register at this point always had
	   ; a value of 0x102; But, because we removed it under Win3.1, we get
	   ; a zero value in ax and dx; This makes solver think that the DDE has failed.
	   ; So, to support the existing SOLVER, we make dx nonzero.
	   ; Fix for Bug #6005 -- SANKAR -- 05-16-91 --
	   
	   mov  dx, 1	; A non-zero value in dx to make Excel-Solver happy.

cEnd



;*--------------------------------------------------------------------------*
;*									    *
;*  CheckForCoalescing() -						    *
;*									    *
;*									    *
;*  Entry:   DX = message (the current message)				    *					    	    *
;*	     CX = hWnd (the window to which this msg is posted to)          *
;*	     DS = points to the given queue header;			    *
;*  Exit : Zero flag is set, iff the queue is not empty AND the last msg    *		    *
;*              is same as the one in DX  and the hWnd of last msg is the   *
;*		same as the one in CX; In this case, BX register  contains  *
;*		the pointer to the last entry.				    *
;*         Zero flag is not set in all other cases;			    *
;*									    *
;*  Regs destroyed:  BX						    	    *
;*									    *
;*  WARNING: Caller assumes that DS,AX and CX are not disturbed by this fn. *
;*									    *
;*--------------------------------------------------------------------------*

LabelNP	    <CheckForCoalescing>

	    ; Does the queue have any messages?
	    cmp     ds:[qCMsgs],0
	    jne     cfc100		    ; Yup, continue
	    or	    dx,dx		    ; Nope, return NZ
	    ret

cfc100:
	    mov     bx,ds:[qPmsgWrite]	    ; BX = previously written entry

	    ; Is this the first guy in the queue?
	    cmp     bx,qRgMsg
	    ja	    cfc110		    ; Nope, skip
	    mov     bx,ds:[qPmsgMax]	    ; Yup, point at the end
cfc110:
	    sub     bx,ds:[qCbEntry]	    ; Back up the pointer

	    cmp     dx,ds:[bx].imMsg.msgMessage   ;Is the previous msg same as 
	    jnz     cfc300		    ; the given message in dx?

	    cmp	    cx, ds:[bx].imMsg.msgHwnd     ; Is it posted to the same hWnd?
cfc300:					    ; ZF set if the message is to be
					    ; coalesced.
	    ret

;*--------------------------------------------------------------------------*
;*									    *
;*  PostAppMessage() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Post message into Application's queue.

LabelFP <PUBLIC, IPostAppMessage>

	    mov     cl,TRUE
	    jmps    PostMessage2


;*--------------------------------------------------------------------------*
;*									    *
;*  PostMessage() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Write a msg to the application queue of the specified window.  If hwnd
; is -1, broadcast msg to all windows.
;
; If hwnd == -1, do BroadcastMessage. Otherwise, get the associated queue,
; current time and cursor position (set at interrupt level), and pass
; msg to WriteMessage. If we're posting to ourself, change value of idSysLock
; so that system queue will not be unlocked until this message is read.

LabelFP <PUBLIC, IPostMessage>

	    xor     cx,cx		    ; CX = 0
	    mov     bx,sp
	    cmp     word ptr ss:[bx+4+4+2+2],-1 ; window handle == -1?
	    jnz     PostMessage2	    ; no: treat as usual
	    jmp     BroadcastMessage	    ; BroadcastMessage(post) w/CX==0


;*--------------------------------------------------------------------------*
;*									    *
;*  PostMessage2() -							    *
;*									    *
;*--------------------------------------------------------------------------*

cProc	PostMessage2,<FAR, PUBLIC, LOADDS>
ParmW	hwnd
ParmW	message
ParmW	wParam
ParmD	lParam
cBegin
	    mov     ax,hwnd		    ; get hwnd (hTask if PostAppMsg)
	    jcxz    pm100

	    push    ax			    ; hwnd is hTask if PostAppMessage.
	    call    GetTaskQueue	    ; PostAppMessage: get current

	    xor     cx,cx		    ; hwnd = NULL
	    jmps    pm200
pm100:
            push    ax                      ; save hwnd on stack
	    call    GetWndHq
	    pop     cx			    ; get hwnd into cx
pm200:
            xor     dx,dx                   
            or      ax,ax
            jnz     pm210
            jmp     pmexit                  ; Fail the PostMessage if no hQueue
                                            ; available for this app (return 0L)
                                            ; an hwnd shouldn't really have a
                                            ; null hq (postappmessage could)
                                            ; but let's be safe

pm210:
	    NewEnterCrit  dx	; We are going to manipulate the queue

	    ; Check if the given message is a multimedia message that
	    ; needs to be coalesced;
	    mov	    dx, message
	    cmp	    dx, WM_INTERNAL_COALESCE_FIRST
	    jb	    pm300
	    cmp	    dx, WM_INTERNAL_COALESCE_LAST
	    ja	    pm300
	    ; This is a Multimedia message that needs to be coalesed


	    push    ds			; save DS
	    mov	    ds, ax		; DS = hqPost, DX=message
	    call   CheckForCoalescing	; Is Coalescing to be done ?
	    jnz	   pm250                ; No Coalescing.

	    ; Yes! This message is to be coalesced with previous one
	    mov	    ds:[qPmsgWrite], bx	; Move ptr to prev entry    
	    dec	    ds:[qCMsgs]		; Dec the count of messages
	    ; Now during WriteMessage, the prev entry will be over written
	    ; by the current message.
pm250:
	    pop	    ds			; restore ds

pm300:
	    push    ax			; push hqPost twice.
	    push    ax
	    pushd   lParam
	    push    wParam
	    push    message
	    push    cx			    ; push hwnd
	    xor	    ax, ax
	    push    ax			; dwExtraInfo is 0
	    push    ax
	    call    WriteMessage
	    pop     cx			    ; reget hqPost.

	    NewLeaveCrit  bx, dx	    ; Finished manipulating the queue.

ifdef DEBUG
            or      ax,ax
            jnz     @F
LabelFP     <PUBLIC, PostMessageFailed>
            nop                             ; Set a break point or patch to int 3
@@:
endif

ifdef DISABLE
;; NOTE: the following code is UNSAFE when postmessage is called
;; at interrupt time!!!
;;
ifdef DEBUG
                                            ; This code needs to go after the
                                            ; NewLeaveCrit macro.  This allows
                                            ; us to rip when PostMessage fails
                                            ; most of the time.
            cmp     ax,0
            jnz     pmnoerror               ; Just exit if no error.
            pushf
            pop     bx
            test    bx,200h                 ; If interrupts are disabled then
            jz      pmleave                 ; don't RIP.
            push    si                      ; Preserve SI
            call    GetLPErrMode            ; If we're in DOS then don't RIP.
            mov     es,dx
            mov     si,ax
            cmp     byte ptr es:[si],0
            pop     si
            jnz pmleave
            DebugErr DBF_WARNING,"PostMessage failed: queue full"
pmleave:
            xor ax,ax                       ; Make sure ax, dx are still zero.
            xor dx,dx
pmnoerror:
endif       ;DEBUG
endif       ;DISABLE

assumes es,INTDS
            mov     bx,_INTDS
            mov     es,bx
            cmp     cx,es:[hqSysLock]          ; are we posting to ourself?
	    jnz     pmexit

            mov     es:[idSysLock],ax
pmexit:
assumes es,NOTHING

cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  PeekMessage() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Look in app and sys queues for any messages that are waiting to be processed.
;
; Checks to see if a message that matches hwndFilter & msgMin/msgMax
; exists in the app queue.  If so, the message is returned in *lpMsg
; and PeekMessage returns TRUE.  If no messages exists, then returns
; FALSE.  If (flags & PM_REMOVE), the message is taken out of the queue,
; else the message is left in the queue.

LabelFP <PUBLIC, IPeekMessage>
	    pop     ax
	    pop     dx

	    xor     cx,cx		    ; cx = fGetMessage = FALSE
	    jmps    gmX 		    ; push fGetMessage & fall thru

;*--------------------------------------------------------------------------*
;*									    *
;*  GetMessage() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Get a message from the app or sys queue.
;
; Get msg from the app queue or sys queue if there is one that matches hwndFilter
; and matches msgMin/msgMax. If no messages in either queue, check the QS_PAINT
; and QS_TIMER bits, call DoPaint or DoTimer to Post the appropriate message
; to the application queue, and then Read that message. Otherwise, if in
; GetMessage, Sleep until a wake bit is set indicating there is something we
; need to do.  If in PeekMessage, return to caller. Before reading messages
; from the queues, check to see if the QS_SENDMESSAGE bit is set, and if so,
; call ReceiveMessage().
;
LabelFP <PUBLIC, IGetMessage>
	    pop     ax			; Pop the FAR return address
	    pop     dx

	    mov     cx,PM_REMOVE
	    push    cx			; push flags = PM_REMOVE
	    errnz   <PM_REMOVE-1>	; cx = fGetMessage = TRUE
gmX:
	    push    cx			; push fGetMessage

	    push    dx			; replace return address
	    push    ax
	    errn$   GetMessage2 	; Fall through

;*--------------------------------------------------------------------------*
;*									    *
;*  GetMessage2() -							    *
;*									    *
;*--------------------------------------------------------------------------*

cProc	GetMessage2, <FAR, PUBLIC, LOADDS>, <si,di>
ParmD	lpMsg
ParmW	hwndFilter
ParmW	msgMin
ParmW	msgMax
ParmW	flags
ParmB	fGetMessage
LocalW	hqCurrentT			 ; temp hqCurrent
LocalW	fRemove
cBegin
;
; If the current task is locked, ensure that PM_NOYIELD is set.
; (if it isn't, the system might hang!)
;
	    cmp     fTaskIsLocked,FALSE
	    jz	    gm110
	    or	    flags,PM_NOYIELD
gm110:
;
; Set up BOOL fRemove local variable from for ReadMessage()
;
	    mov     ax,flags
	    and     ax,PM_REMOVE
	    mov     fRemove,ax
;
; Unlock the system queue if it's owned by us
;
	    call    UnlockSysQueue

	    mov     [hqCurrentT],es	     ; save local hqCurrent

	    and     es:[qFlags],NOT QF_INIT ; clear initialization flag
	    cmp     msgMax,0		    ; if msgMax == 0
	    jne     gm200
	    dec     msgMax		    ; msgMax = 0xffff
            mov     si,QS_ALLINPUT          ; jmp over get wake mask.
	    jmps    gm300
gm200:
;
; Compute a QS_* mask in SI that corresponds to the message range.
;
            call    gmgetwakemask           ; SI = wakemask from msg range
;
; Clear the change bits that we're looking at, in order to detect incoming
; events that occured since the call to gmgetwakebits.
;
; NOTE: This must be done BEFORE we call gmgetwakebits, in case an interrupt
; occured after we've loaded DI with the wakemask.
;
gm300:
	    mov     ax,si
	    not     ax
            and     es:[qChangeBits],ax     ; clear the bits we are looking at
;
; Check to see if we have any input that we want. If not, jump
; ahead to the Yield.
;
            call    gmgetwakebits           ; DI = wake bits
            jnz     @F                      ; any input?
            jmp     gm1000                  ; If no bits fit, just yield.
@@:

; If the hqSysLock != NULL and it is us that locked it, then go get
; the message from the system queue.  This is to prevent messages posted
; after a PeekMessage/no-remove from being seen before the origional
; message from the system queue.  (bobgu 8/5/87)

            mov     ax,_INTDS
            mov     es,ax
assumes es,INTDS
	    cmp     es:[hqSysLock],NULL
	    je	    gm400		    ; not locked... look at task queue

	    mov     ax,[hqCurrentT]
            cmp     ax,es:[hqSysLock]       ; was it ours????
assumes es,NOTHING
	    jne     gm400		    ; no - do normal stuff

	    cmp     fLockNorem,0	    ; locked by Peek/No-remove ?
	    je	    gm400		    ; no - do normal stuff

	    mov     ax,QS_INPUT 	    ; Does he want mouse / keyboard
	    and     ax,di
	    and     ax,si
	    jz	    gm400

	    pushd   lpMsg		    ; call ScanSysQueue.
	    push    hwndFilter
	    push    msgMin
	    push    msgMax
	    push    fRemove
	    call    ScanSysQueue

	    or	    ax,ax		    ; Did we find a message?
	    jz	    gm400
	    jmp     gm1100		    ; Yes, exit with TRUE.

gm400:
ifdef DISABLE
;
; See if there are any WM_HOTKEYEVENTs waiting...
;
	    mov     ax,QS_HOTKEYEVENT
	    and     ax,di
	    and     ax,si
	    jz	    gm410		    ; No, continue.

	    xor     ax,ax		    ; if fRemove
	    cmp     fRemove,ax		    ;	ClearWakeBit(QS_HOTKEYEVENT, FALSE);
	    jz	    @F
	    mov     bx,QS_HOTKEYEVENT
	    push    bx
	    push    ax
	    call    ClearWakeBit
@@:
	    xor     ax,ax		    ; Call StoreMessage with:
	    pushd   lpmsg
	    push    ax			    ; hwnd = NULL
	    mov     bx,WM_HOTKEYEVENT	    ; msg = WM_HOTKEYEVENT
	    push    bx			    ;
	    push    ax			    ; wParam = 0
	    push    ax			    ; lParam = 0L
	    push    ax
	    push    ax			    ; time = 0L
	    push    ax
	    call    StoreMessage
	    jmp     gm1100		    ; And return it...

gm410:
endif	;DISABLE

	    ; See if there's a message in the application queue.
	    mov     ax,QS_POSTMESSAGE
	    and     ax,di
	    and     ax,si
	    jz	    gm500

	    push    hqCurrentT		    ; ReadMessage(hq, lpMsg, hwndFilter,
	    pushd   lpMsg		    ;	 msgMin, msgMax, fRemoveMsg)
	    push    hwndFilter
	    push    msgMin
	    push    msgMax
	    push    fRemove
	    wcall   ReadMessage
	    or	    ax,ax
	    jz	    gm500
	    jmp     gm1100		    ; got one: exit

gm500:
	    ; Time to scan the system queue for input
	    mov     ax,QS_INPUT 	    ; Does he want mouse / keyboard
	    and     ax,di
	    and     ax,si
	    jz	    gm800

	    pushd   lpMsg		    ; call ScanSysQueue.
	    push    hwndFilter
	    push    msgMin
	    push    msgMax
	    push    fRemove
	    call    ScanSysQueue
	    or	    ax,ax		    ; Did we find a message?
	    jnz     gm860		    ; Yes, exit with TRUE.

gm800:
	    call    gmgetwakebits	    ; Get new input bits, check for
	    jz	    gm1000		    ; SendMsgs.
gm850:
	    mov     ax,QS_PAINT 	    ; Does he want paint messages, and
	    and     ax,di
	    and     ax,si
            jz      gm875
	    push    hwndFilter
	    pushd   lpMsg
	    call    DoPaint		    ; Try to find paint.
	    or	    ax,ax
gm860:
	    jnz     gm1100		    ; exit with TRUE.

; We must Yield before checking timers or an app that has a fast
; timer could chew up all the time and never let anyone else run.
;
; NOTE: This could cause PeekMessage() to yield TWICE, if the user
; is filtering with a window handle.  If the DoTimer() call fails
; then we end up going to gmPeekExit, which yeilds again.
;
; This is bogus, but it's too late to change this behavior now.
;
gm875:
	    test    [flags],PM_NOYIELD
            jnz     gm900                   ; No Yield bit set?
	    call    UserYield		    ; yield & receive pending messages

	    call    gmgetwakebits	    ; Get new input bits, check for
	    jz	    gm1000		    ; SendMsgs.
gm900:
	    mov     ax,QS_TIMER 	    ; Does he want timer messages, and
            and     ax,di                   ; is there one pending?
	    and     ax,si
	    jz	    gm1000
	    push    hwndFilter
	    push    msgMin
	    push    msgMax
	    call    DoTimer		    ; Try to find timer.
	    jz	    gm1000		    ; Did we find one?
	    jmp     gm300		    ; Yes, grab it from app queue
gm1000:
;
; If the fShrinkGDI flag is on, shrink GDI's heap.  It is done here to
; prevent locked GDI objects from preventing the shrink.
;
	    cmp     fShrinkGDI,0	    ; time to shrink?
	    jz	    gm1001		    ; nope..
	    call    ShrinkGDIheap
	    mov     fShrinkGDI,0	    ; and clear the flag
gm1001:
;
; Nothing for this queue.  If PeekMessage, return.  If GetMessage, go to
; sleep.
;
gm1002:
	    xor     ax,ax
	    cmp     fGetMessage,al	    ; if PeekMessage, return FALSE.
	    jz	    gmPeekExit
gm1050:
	    mov     ax,si
	    call    SleepHq		    ; Sleep until something new happens.
	    jmp     gm300		    ; see if something got posted
gm1100:
;
; If a WH_GETMESSAGE hook is installed, call it.
;
            xor     ax,ax
            mov     es,hqCurrentT
            cmp     es:[qRgphkHooks+(WH_GETMESSAGE-WH_MINHOOK)*2],ax
            jnz     @F
            cmp     word ptr [rgphkSysHooks+(WH_GETMESSAGE-WH_MINHOOK)*2],ax
            jz      gm1200
@@:
            push    HC_ACTION               ; CallHook(HC_ACTION, flags, lpMsg)
            push    flags                   ; Hook can test flags to figure out
            pushd   lpMsg                   ; whether message was removed or not
            mov     bx,WH_GETMESSAGE        ; (to prevent processing a peeked msg
            call    CallHookBX              ; twice)
gm1200:
	    mov     ax,TRUE
	    cmp     fGetMessage,0	    ; if PeekMessage, return TRUE.
	    je	    gmExit
	    les     bx,lpMsg
	    cmp     es:[bx].msgMessage,WM_QUIT	; if lpMsg->message == WM_QUIT
	    jnz     gmExit
	    xor     ax,ax		    ; return FALSE
gmExit:
cEnd

gmPeekExit:
	    test    [flags],PM_NOYIELD
	    jnz     gmExit
	    call    UserYield
	    xor     ax,ax
	    jmps    gmExit

;*--------------------------------------------------------------------------*
;*									    *
;*  gmgetwakemask() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Builds the wakemask by looking at the message range, puts it in SI.

gmgetwakemask:
	    mov     cx,msgMin
	    mov     dx,msgMax
	    mov     si,QS_ALLINPUT
	    errn$   GetWakeMask

;*--------------------------------------------------------------------------*
;*									    *
;*  GetWakeMask() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Given the message range in CX and DX, return an input bit mask representing
; that range, returning it in SI.  SI must be passed with an initial bit mask
; from which it'll be subtracted from.

LabelNP <PUBLIC, GetWakeMask>
	    mov     ax,WM_MOUSEMOVE
	    call    CheckMsgFilter2
	    jnz     gb050

	    mov     ax,WM_NCMOUSEMOVE
	    call    CheckMsgFilter2
	    jnz     gb050
	    and     si,NOT QS_MOUSEMOVE

gb050:
	    ; Two mouse message ranges: check for NC mouse messages.
	    mov     ax,WM_NCLBUTTONDOWN
	    mov     bx,WM_NCMBUTTONDBLCLK
	    call    gmchkmsgrange	    ; if in range, go to next section
	    jnz     gb100		    ; check.

	    ; Check for normal mouse messages.
	    mov     ax,WM_MOUSEFIRST+1	    ; exclude WM_MOUSEMOVE
	    mov     bx,WM_MOUSELAST
	    call    gmchkmsgrange
	    jnz     gb100
	    and     si,NOT QS_MOUSEBUTTON

	    ; Check for key messages.
gb100:
	    mov     ax,WM_KEYFIRST
	    mov     bx,WM_KEYLAST
	    call    gmchkmsgrange
	    jnz     gb200
	    and     si,NOT QS_KEY

	    ; Check for paints messages.
gb200:
	    mov     ax,WM_PAINT
	    call    CheckMsgFilter2
	    jnz     gb300
	    and     si,NOT QS_PAINT

	    ; Two types of timers. Check for WM_TIMER.
gb300:
	    mov     ax,WM_TIMER
	    call    CheckMsgFilter2
	    jnz     gb400
	    mov     ax,WM_SYSTIMER
	    call    CheckMsgFilter2
	    jnz     gb400
	    and     si,NOT QS_TIMER
gb400:
	    ; Check also for WM_QUEUESYNC which maps to a mouse wake bit
	    ; This was added for CBT/EXCEL processing. Without it, a
	    ; PeekMessage(.... WM_QUEUESYNC, WM_QUEUESYNC, FALSE) would
	    ; not see the message.     (bobgu 4/7/87)
	    cmp     cx,WM_QUEUESYNC
	    jnz     gb500
	    or	    si,QS_INPUT
gb500:
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  gmchkmsgrange() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Sees if AX or BX is in the message range defined by CX and DX.

gmchkmsgrange:
	    cmp     cx,dx		    ; Inverted range?
	    ja	    gmr100

	    cmp     bx,cx
	    jb	    gmrFalse
	    cmp     ax,dx
	    ja	    gmrFalse
	    jmps    gmrTrue
gmr100:
	    cmp     ax,cx
	    jbe     gmrTrue
	    cmp     bx,dx
	    jae     gmrTrue
gmrFalse:
	    xor     ax,ax
	    ret
gmrTrue:
	    or	    al,1
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  gmgetwakebits() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; 1) Loads the wakebits into DI.
; 2) Checks for any SendMessages.
; 3) Returns NZ if there is any input we want.

gmgetwakebits:
	    call    HqCur2ES		    ; Get the wake bits & test for
	    mov     ax,es:[qWakeBits]	    ; SendMsgs.
	    mov     di,ax		    ; DI = qWakeBits.

	    test    di,QS_SENDMESSAGE	    ; Do we need to answer a SendMsg?
	    jz	    gw600
	    push    ax
	    call    ReceiveMessage
	    pop     ax
	    jmps    gmgetwakebits	    ; get new bits.

gw600:
	    test    di,si		    ; Is there any input around that we
	    ret 			    ; want?

;*--------------------------------------------------------------------------*
;*									    *
;*  TranslateMessage() -						    *
;*									    *
;*--------------------------------------------------------------------------*

; This routine translates virtual keystroke messages as follows:
;    WM_KEYDOWN and WM_KEYUP are translated into WM_CHAR and WM_DEADCHAR
;    WM_SYSKEYDOWN and WM_SYSKEYUP are translated into WM_SYSCHAR and
;    WM_SYSDEADCHAR.  The *CHAR messages are posted to the application queue.
;
; If message within WM_(SYS)KEYUP,WM_(SYS)KEYDOWN, call ToAscii (in OEMLAYER)
; which returns count of WM_(SYS)CHAR or WM_(SYS)DEADCHAR messages to be
; posted.

cProc ITranslateMessage, <FAR, PUBLIC, LOADDS>, <si,di>

ParmD lpMsg

cBegin

	    les     di,lpMsg
	    xor     ax,ax		    ; assume FALSE
	    mov     cx,es:[di].msgMessage
	    cmp     cx,WM_KEYDOWN
	    je	    tm030
	    cmp     cx,WM_KEYUP
	    je	    tm030

	    cmp     cx,WM_SYSKEYDOWN	    ; if sys key, then
	    je	    tm030
	    cmp     cx,WM_SYSKEYUP
	    je      tm030
            jmp     tmexit
tm030:
	    ; Send keyboard message on to OEM code.
	    push    cx			    ; save window message.
	    push    es:[di].msgWParam	    ; push virtual keycode
	    push    word ptr es:[di].msgLParam+2 ; and scan code & make/break code
	    push    ds
	    mov     ax,dataOffset rgbKeyState
	    push    ax			    ; push addr of key state table
	    push    ds
	    push    pState		    ; push addr of translate buffer
	    ; 29 dec 88 peterbe -- CS_OEMCHARS no longer used in KeyFlags param.
            mov     ax,word ptr es:[di].msgLParam+2 ;save off the enhanced bit
            and     ax,100h                 ; in hiorder word of lparam
            mov     cl,7
            shr     ax,cl                   ; shift to bit 2

            or      ax,fMenu                ; Menu down bit. first bit
            push    ax				

	    call    ToAscii		    ; call oem stuff
	    or	    ax,ax
	    pop     cx			    ; get message back into cx.
	    jz	    tm900

	    ; If ToAscii returns pos number, send WM_CHAR msgs,
	    ;	else send WM_DEADCHARs
	    mov     es,seg_lpMsg	    ; reget seg part of ptr
	    mov     dx,WM_CHAR		    ; assume char message
	    jns     tm100		    ; positive: not dead char
	    neg     ax			    ; make count positive
	    add     dl,WM_DEADCHAR-WM_CHAR  ; dx = WM_DEADCHAR
	    errnz   HIGH(WM_DEADCHAR-WM_CHAR)
tm100:
	    and     cx,WM_SYSKEYUP-WM_KEYUP ; isolate sys bit
;
; Here is a special case hack. If anything was returned from ToAscii
; and the message was originally a WM_*KEYUP message, don't make it a
; sys message.
;
	    or	    ax,ax		    ; anything from ToAscii?
	    je	    tm102
	    mov     bx,es:[di].msgMessage
	    and     bx,NOT (WM_SYSKEYDOWN - WM_KEYDOWN) ; drop out bit.
	    cmp     bx,WM_KEYDOWN	    ; if key down, get out of here.
	    je	    tm102		    ; jmp=nope.
	    and     cx,NOT (WM_SYSKEYUP-WM_KEYUP) ; take out sys bit.
tm102:
	    or	    dx,cx		    ; OR sys bit into message number
	    mov     cx,ax		    ; loop count

	    ; NOTE: usually, loop count CX is different from 1 only for
	    ; a deadkey (accent) followed by a character which wasn't
	    ; translated in the keyboard driver's dead key table.

	    mov     bx,pState		    ; pointer to buffers
tmloop:
	    push    bx			    ; char ptr
	    push    cx			    ; save loop count
	    push    dx			    ; message
	    push    es			    ; save ES:DI, too 
	    push    di

	    mov     si,es:[di].msgHwnd	    ; get window handle (30dec88)
	    push    si			    ; push hwnd
	    push    dx			    ; push message
	    push    [bx]		    ; push wParam = character
	    mov     word ptr [bx],0	    ; zero out old char
	    mov     es,seg_lpMsg	    ; reget seg part of ptr
	    push    word ptr es:[di].msgLParam+2 ; push lParamH (scan code & make/break)
	    push    word ptr es:[di].msgLParam	; push repeat count
	    wcall   IPostMessage	    ; queue up the message

	    pop	    di			    ; restore DI
	    pop	    es			    ; restore ES
	    pop     dx			    ; restore message
	    pop     cx			    ; loop count
	    pop     bx			    ; char bufptr

	    inc     bx			    ; advance char ptr
	    inc     bx
	    loop    tmloop
tm900:
	    mov     al,TRUE		    ; return TRUE
tmexit:

cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  DispatchMessage() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

; Send msg to appropriate Window Proc.
;
; Special case - if lpMsg->message is WM_(SYS)TIMER and lpMsg->lParam
;	    is non null, then lpMsg->lParam contains FARPROC of routine to
;	    be called with timer messages.  This routine is called instead
;	    of window class proc.
;
; We preserve SI & DI in case our callee trashes them (e.g., WordPerfect beta)
;
cProc IDispatchMessage, <PUBLIC, FAR>,<DS, SI, DI>
ParmD lpMsg
cBegin
            lds     si,lpMsg                ; ds:[bx] is lpMsg.
            mov     cx,[si].msgHwnd         ; get hwnd into cx.

            mov     dx,[si].msgMessage      ; get message
	    cmp     dx,WM_TIMER
	    jz	    @F
	    cmp     dx,WM_SYSTIMER
	    jnz     dm100
@@:
            mov     ax,word ptr [si].msgLParam+2
            or      ax,word ptr [si].msgLParam
	    jz	    dm100		    ; no proc address: send to window
;
; We have a WM_TIMER or WM_SYSTIMER message with a non-NULL lpTimerProc:
; call it instead of the window proc.  Note that we do this even if
; hwnd is NULL.
;
	    push    cx			    ; push hwnd & message ID for later
	    push    dx

	    push    cx			    ; hwnd
	    push    dx			    ; message
            push    [si].msgWParam          ; wParam

	    call    GetTickCount	    ; lParam = current time

	    push    dx
	    push    ax

            mov     ax,word ptr [si].msgLParam
	    mov     word ptr lpMsg,ax
            mov     ax,word ptr [si].msgLParam+2   ; push address to call
	    mov     word ptr lpMsg+2,ax

	    mov     ax,ss		    ; set AX to ss in case
	    jmp     short dmcall	    ; proc isn't MakeProcInstance'd
dm100:
	    or	    cx,cx
            jz      dmexit                  ; if hwnd == NULL, exit.

	    push    cx			    ; push hwnd message ID for later
	    push    dx

	    push    cx			    ; push hwnd
	    push    dx
            push    [si].msgWParam          ; push wParam
            pushd   [si].msgLParam          ; push lParam
;
; Call the window proc
;
	    mov     ax,_DATA
	    mov     ds,ax

            mov     bx,cx                   ; bx = hwnd
;
; If we're dispatching a WM_PAINT message, set a flag to be used to
; determine whether it was processed properly.
;
	    cmp     dx,WM_PAINT
	    jnz     @F
	    SETWF   bx,WFPAINTNOTPROCESSED
@@:
	    mov     ax,word ptr [bx].wndLpfnWndProc
	    mov     word ptr lpMsg,ax
	    mov     ax,word ptr [bx].wndLpfnWndProc+2
	    mov     word ptr lpMsg+2,ax

; unwound version of CallProcInstance
GA_FIXED    =	1			    ; from kernel\winkern.inc
	    mov     ax,[bx].wndHInstance
	    or	    al,GA_FIXED 	    ; Map hInstance to DS value
dmcall:
	    mov     cx,ss		    ; zap the segment registers
	    mov     es,cx		    ; so USER's DS is safe
	    mov     ds,cx

	    call    dword ptr lpMsg
;
; If we dispatched a WM_PAINT message, and it wasn't properly
; processed, then it wasn't processed properly: do the drawing here.
;
            pop     cx                      ; pop off message ID
	    pop     bx			    ; and hwnd

            cmp     cx,WM_PAINT
	    jnz     dmexit

            push    ax                      ; preserve return value
            push    dx

            push    bx

            push    bx                      ; check to see if window was
            call    IsWindow                ; destroyed during callback...

            pop     bx

            or      ax,ax                   ; If so, all done.
            jz      dmexit2

            mov     cx,_DATA
            mov     ds,cx
	    TSTWF   bx,WFPAINTNOTPROCESSED
            jnz     dmnobp                  ; BeginPaint missing...
dmexit2:
            pop     dx                      ; pop off return value
            pop     ax
dmexit:
cEnd

dmnobp:
            DebugErr DBF_WARNING,"Missing BeginPaint or GetUpdateRect/Rgn(fErase == TRUE) in WM_PAINT"

	    push    bx
	    push    NULL
	    push    0
	    call    DoSyncPaint
            jmps    dmexit2

;*--------------------------------------------------------------------------*
;*									    *
;*  CallWindowProc() -							    *
;*									    *
;*--------------------------------------------------------------------------*

cProc ICallWindowProc, <FAR, PUBLIC, LOADDS>
ParmD lpfn
ParmW hwnd
ParmW message
ParmW wParam
ParmD lParam
cBegin
	    mov     bx,hwnd

; unwound version of CallProcInstance

GA_FIXED    =	1			    ; from kernel\winkern.inc

	    mov     ax,[bx].wndHInstance
	    or	    al,GA_FIXED 	    ; Map hInstance to DS value

	    push    bx			    ; push arguments for call
	    push    message
	    push    wParam
	    pushd   lParam

	    mov     cx,ss		    ; zap the segment registers
	    mov     es,cx		    ; so DS is safe from callee
	    mov     ds,cx
	    call    [lpfn]
cEnd

;*--------------------------------------------------------------------------*
;*									    *
;*  UnlockSysQueue() -							    *
;*									    *
;*--------------------------------------------------------------------------*

UnlockSysQueue:
	    call    HqCurrent
	    mov     cx,ax		    ; cx = hqCurrent.
	    xor     ax,ax		    ; assume null.
	    mov     es,cx

            push    ds
            push    ax
            mov     ax,_INTDS
            mov     ds,ax
            pop     ax
assumes ds,INTDS
	    cmp     es:[qHqSender],ax	    ; If we're inside SendMessage, be
	    jne     usq100		    ; sure to unlock.

	    cmp     cx,hqSysLock
	    jne     usq200
	    mov     cx,idSysLock
	    cmp     cx,es:[qIdLast]
	    jne     usq200
usq100:
	    mov     hqSysLock,ax	    ; unlock sys queue.
usq200:
            pop     ds
	    ret
assumes ds,DATA

;*--------------------------------------------------------------------------*
;*									    *
;*  GetWndHq() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Given a window handle in AX, return the associated task queue in AX.

LabelNP <PUBLIC, GetWndHq>
            cmp     ax,1                ; Map NULL or 1 to current task queue
            jbe     gwhCurHq
            mov     bx,ax               ; BX = hwnd
	    mov     ax,[bx].wndHq	; else get it from window handle
            jmps    gwhexit
gwhCurHq:
	    call    HqCurrent		; AX = hqCurrent
gwhexit:
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  CheckMsgFilter() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelNP <PUBLIC, CheckMsgFilter>
	    pop     bx			    ; Pop NEAR return into BX
	    pop     dx			    ; DX = msgLast
	    pop     cx			    ; CX = msgFirst
	    pop     ax			    ; AX = msg
	    push    bx			    ; Restore the return
	    errn$   CheckMsgFilter2


;*--------------------------------------------------------------------------*
;*									    *
;*  CheckMsgFilter2() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

LabelNP <PUBLIC, CheckMsgFilter2>
	    cmp     cx,dx		    ; if cx <= dx, then inclusive filter
	    ja	    cmf500
	    cmp     ax,cx
	    jb	    cmffalse
	    cmp     ax,dx
	    ja	    cmffalse
cmftrue:
	    or	    al,TRUE
	    ret
cmf500:
	    cmp     ax,dx		    ; exclusive filter
	    jb	    cmftrue
	    cmp     ax,cx
	    ja	    cmftrue
cmffalse:
	    xor     ax,ax
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  CheckHwndFilter() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

LabelNP <PUBLIC, CheckHwndFilter>
	    pop     dx			; Pop NEAR return into DX
	    pop     cx			; CX = hwndFilter
	    pop     bx			; BX = hwnd
	    push    dx			; Restore NEAR return
	    errn$ CheckHwndFilter2


;*--------------------------------------------------------------------------*
;*									    *
;*  CheckHwndFilter2() -						    *
;*									    *
;*--------------------------------------------------------------------------*

LabelNP <PUBLIC, CheckHwndFilter2>
	    mov     al,TRUE		; assume TRUE
	    jcxz    cwfexit		; if hwndFilter == NULL return TRUE
	    cmp     cx,bx		; hwnd == hwndFilter?
	    jz	    cwfexit
	    cmp     cx,1		; if hwndFilter == 1 && hwnd == NULL
	    jnz     cwf100
	    or	    bx,bx
	    jz	    cwfexit
	    xor     ax,ax		; return FALSE
	    ret
cwf100:
	    push    cx			; otherwise
	    push    bx			; return(IsChild(hwndFilter, hwnd))
	    wcall   IsChild
cwfexit:
	    or	    ax,ax
	    ret

sEnd TEXT

end
