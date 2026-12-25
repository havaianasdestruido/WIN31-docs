;****************************************************************************
;*									    *
;*  WINSEND.ASM -							    *
;*									    *
;*	Window Messaging Routines					    *
;*									    *
;****************************************************************************

include user.inc
ExternFP    <OldYield>
ExternFP    <GlobalLock>
ExternFP    <GlobalUnlock>
ExternFP    <GetTaskQueueES>
ExternFP    <LCopyStruct>
ExternFP    <DirectedYield>
ExternFP    <PostEvent>
ExternFP    <WaitEvent>
ExternFP    <GetTaskQueueES>
ExternFP    <GetTaskQueueDS>
ExternFP    <IsWindow>

assumes cs,TEXT
assumes ds,DATA

ExternFP    <CallHookBX>
ExternNP    <BroadcastMessage>
ExternNP    <UnlinkQ>

sBegin	DATA

ExternW     fTaskIsLocked

ifdef DEBUG
ExternW     hqAppExit
endif

sEnd	DATA

ExternA <__WinFlags>

sBegin TEXT

;============================================================================
;
;   SendMessage
;
; Sends a message (immediately) to the specified window.
;
LabelFP     <PUBLIC, ISendMessage>
	    mov     bx,sp
	    mov     bx,ss:[bx]+4+4+2+2
	    inc     bx
	    jnz     SendMessage2

	    mov     cl,TRUE		    ; fSend = TRUE
	    jmp     BroadcastMessage

cProc	SendMessage2, <FAR, LOADDS>, <SI, DI>
ParmW	hwnd
ParmW	message
ParmW	wParam
ParmD	lParam
LocalV	result,6
cBegin

; bx = hwnd - 1

	    dec     bx			    ; Fix hwnd back up

	    call    GetTaskQueueES	    ; ES = hqCurrent
	    mov     dx,es		    ; DX = hqCurrent

	    or	    dx,dx		    ; Make sure sender has a queue!
	    jz	    smerror

	    mov     cx,[bx].wndHq	    ; CX = hqReceiver
	    xor     cx,dx		    ; CX = fInterTask
;
; If WH_CALLWNDPROC is installed, call the hook with:
;
; CallHook(HC_ACTION, fInterApp, ...)
;
	    xor     ax,ax
	    cmp     word ptr [rgphkSysHooks+(WH_CALLWNDPROC-WH_MINHOOK)*2],ax
	    jnz     @F
	    cmp     word ptr es:[qRgphkHooks+(WH_CALLWNDPROC-WH_MINHOOK)*2],ax
	    jz	    sm200
@@:
	    push    bx			    ; preserve hwnd, fInterTask
	    push    cx			    ; and hqCurrent
	    push    dx			    ; (DS already on stack)

	    lea     bx,lParam		    ; Address of arguments

	    push    HC_ACTION		    ; CallHookBX(HC_ACTION, cx, lpArgs)

	    push    cx			    ; wParam != 0 for inter-task sends.

	    push    ss
	    push    bx

	    mov     bx,WH_CALLWNDPROC
	    call    CallHookBX

	    pop     dx			    ; Restore dx = hqCurrent
	    pop     cx			    ; cx = fInterApp
	    pop     bx
sm200:
	    or	    cx,cx		    ; If intertask, then do it.
	    jnz     InterTaskSend	    ;

GA_FIXED    =	1			    ; from kernel\winkern.inc

	    push    word ptr [bx].wndLpfnWndProc+2  ; Push address of
	    push    word ptr [bx].wndLpfnWndProc    ; wndproc to call

	    push    bx			    ; push args for call
	    push    message
	    push    wParam
	    pushd   lParam

	    mov     ax,[bx].wndHInstance
	    or	    al,GA_FIXED 	    ; Map hInstance to DS value

	    mov     cx,ss		    ; Zap segment registers so
	    mov     es,cx		    ; callee won't trash USER's DS
	    mov     ds,cx

	    mov     bx,sp
	    call    dword ptr ss:[bx]+2+2+2+4
	    add     sp,4
smexit:

cEnd

smerror:
	    xor     ax,ax
	    cwd
	    jmps    smexit

;
; Perform an inter-task SendMessage.
;
; bx = hwnd
; dx = hqCurrent
;
public	InterTaskSend
InterTaskSend:

;
; If tasks are locked, RIP to let caller know
; that the system is about to hang.
;
	    cmp     fTaskIsLocked,FALSE     ; Tasks locked?
ifdef DEBUG
	    jz	    @F
            DebugErr DBF_ERROR, "Intertask SendMessage() not allowed: Tasks locked"
	    jmps    smerror
@@:
else
	    jnz     smerror
endif

ifdef DEBUG
            cmp     hqAppExit,dx            ; Is this hq exiting?
            jnz     @F
            DebugErr DBF_WARNING, "Intertask SendMessage() during app termination"
@@:
endif



	    mov     es,[bx].wndhq	    ; ES = hwnd.hqReceiver

; First we check to see if the parameter area in hqCurrent is in use. This
; means we were trying to send to someone else and he hasn't picked up the
; params yet.  So, sleep till it becomes free.

	    mov     ds,dx		    ; DS = hqCurrent

assumes ds,NOTHING

sm300:
	    ; Is the parameter area free?
	    mov     ax,QS_SMPARAMSFREE
	    test    ds:[qWakeBits],ax
	    not     ax			    ; (doesn't alter Z flag)
	    jnz     sm400		    ; Yup, skip

	    and     ds:[qChangeBits],ax     ; Clear the change bits

	    ; The parameter area is in use.  Wait until it becomes free.
            DebugErr DBF_WARNING, "Intertask SendMessage: Sleeping since unreplied SendMessage pending"
	    mov     ax,QS_SMPARAMSFREE	    ; AX = Parms Free semaphore
	    call    SleepHq

sm400:
	    ; Lock the parameter area.
	    and     ds:[qWakeBits],NOT QS_SMPARAMSFREE

assumes es,DATA
	    mov     bx,_DATA
	    mov     es,bx

	    mov     bx,hwnd
	    mov     es,es:[bx].wndhq	    ; ES = hwnd.hqReceiver
assumes es,NOTHING

	    ; Setup the pointer to the result buffer.  The message receiver
	    ; can use this buffer to store his result.

	    lea     bx,result
	    mov     ds:[qPResultSend],bx
	    mov     byte ptr ss:[bx+4],TRUE ; Set fReplied

	    push    es			    ; Preserve DS & ES
	    push    ds

	    ; Copy the parameters into the parameter area.
	    push    ds
	    pop     es
	    push    ss
	    pop     ds
assumes     ds,NOTHING
	    mov     di,qMsgLParam
	    lea     si,lParam
	    mov     cx,1+1+1+2
	    cld
	    rep     movsw

	    pop     ds			    ; Restore DS & ES
	    pop     es

	    ; Link sender in at the head of the list to ensure LIFO ordering.
	    mov     si,es		    ; SI = hwnd.hqReceiver

	    mov     ax,ds		    ; AX = head of list
	    xchg    ax,es:[qHqSendList]     ; Put us at head of his list
	    mov     ds:[qHqSendNext],ax     ; Make prev head our next pointer

	    mov     di,es:[qHTask]	    ; DI = hTask of reciever

	    ; Set the wake bits for the receiver to wake up.
	    mov     es,si		    ; ES = hwnd.hqReceiver
	    mov     ax,QS_SENDMESSAGE
	    call    SetWakeBit2
sm450:
	    ; Prepare for bed...

	    ; Has an earlier SendMessage been replied to?
	    test    ds:[qWakeBits],QS_SMRESULT
	    jnz     sm600		    ; Yup, DON'T go to sleep yet

	    ; Clear the change bits.
	    and     ds:[qChangeBits],NOT QS_SMRESULT

	    push    di			    ; hTaskReciever
	    call    DirectedYield

	    ; Now make sure a result has arrived.
	    mov     ax,QS_SMRESULT
	    call    SleepHq

sm600:
	    ; Get SS-relative pointer to place to put result.
	    mov     bx,word ptr ds:[qPResult]
	    mov     ax,word ptr ds:[qResult]
	    mov     dx,word ptr ds:[qResult+2]
	    mov     ss:[bx],ax		    ; Store it away
	    mov     ss:[bx+2],dx

	    mov     byte ptr ss:[bx+4],0    ; Clear fReplied

	    and     ds:[qWakeBits],not QS_SMRESULT ; Unlock result area

	    ; Has this reply been replied to?
	    lea     bx,result
	    cmp     byte ptr ss:[bx+4],0
	    jne     sm450		    ; Nope, go back to sleep

	    mov     ax,ss:[bx]		    ; get the result into ax:dx
	    mov     dx,ss:[bx+2]
	    jmp     smexit		    ; Now return...


;========================================================================
;
; ReceiveMessage - Receives an inter-task SendMessage.
;
; ReceiveMessage is called when the task realizes that some other
; task is sending a message to it. Inside of ReceiveMessage, the
; parameters are gathered and the receiving window proc is called.
; The result is then sent to ReplyMessage, where the message is
; replied to.
;
cProc	ReceiveMessage,<PUBLIC>,<DS>
cBegin
	call	GetTaskQueueDS		; ds = hqCurrent

	xor	ax,ax			; assume FALSE
	test	ds:[qWakeBits],QS_SENDMESSAGE	; Any pending SendMsg calls?
	jnz	@F			; Nope: return FALSE.
	jmp	rmexit
@@:
;
; Take hqSender out of the SendList (first guy in list)
;
	mov	es,ds:[qHqSendList]	; es == hqSender
	mov	ax,es:[qHqSendNext]	; ds:hqSendList = ds:hqSendList->hqSendNext
	mov	ds:[qHqSendList],ax

        call    TestEmptySendList       ; go clear SENDMSG bit if empty list

        push    ds:[qHqSender]          ; Save the current copies in case
        push    ds:[qPResultReceive]    ; we recurse
        push    ds                      ; Save hqCurrent
;
; Remember hq of sender
;
        mov     ds:[qHqSender],es       ; Set the current hqSender and
;
; Get the pointer to where the sender will store the reply on the sender's stack
;
        mov     ax,es:[qPResultSend]
        mov     ds:[qPResultReceive],ax

	mov	ax,QS_SMPARAMSFREE	; Free the parameters for another
        call    SetWakeBit2             ; SendMsg from hqSender.

	push	es			; preserve hqSender
	push	es:[qMsgHwnd]
	call	IsWindow		; is the window still valid?
	pop	es

	cwd				; if result is FALSE, make dx:ax == 0L
	or	ax,ax			; if window is not valid,
	jz	rmnocall		;    don't call anything.

	; Let us save the dwExtraInfo from receiver's queue
	push	word ptr ds:[qdwExtraInfoLast+2]
	push	word ptr ds:[qdwExtraInfoLast]

	; Move the dwExtraInfo from sender's queue to the receiver's queue
	mov	ax, word ptr es:[qdwExtraInfoLast+2]
	mov	word ptr ds:[qdwExtraInfoLast+2], ax
	mov	ax, word ptr es:[qdwExtraInfoLast]
	mov	word ptr ds:[qdwExtraInfoLast], ax

	push	ds	; Preserve hqCurrent

	mov	ax,_DATA
	mov	ds,ax
assumes ds,DATA

	mov	bx,es:[qMsgHwnd]
	mov	ax,ds:[bx].wndHInstance
	or	al,GA_FIXED		; Map hInstance to DS


	push	word ptr ds:[bx].wndLpfnWndProc+2
	push	word ptr ds:[bx].wndLpfnWndProc

	push	bx
	push	es:[qMsgMessage]
	push	es:[qMsgWParam]
	pushd	es:[qMsgLParam]

	mov	cx,ss			; Zap segment registers so
	mov	es,cx			; callee can't diddle USER's DS
	mov	ds,cx

	mov	bx,sp
	call	dword ptr ss:[bx]+4+2+2+2
	add	sp,4

	; Restore the dwExtraInfo from the receiver's queue
	pop	es			; Restore hqCurrent
	pop	word ptr es:[qdwExtraInfoLast]
	pop	word ptr es:[qdwExtraInfoLast+2]

rmnocall:
        push    dx                      ; Reply to this SendMsg.
        push    ax
        wcall   ReplyMessage

        pop     es                      ; ES = hqCurrent.
assumes es,NOTHING
        pop     es:[qPResultReceive]    ; restore this stuff
        pop     es:[qHqSender]

	mov	ax,TRUE 		; return TRUE.
rmexit:
cEnd

;==========================================================================
;
; ReplyMessage - Replies to an inter-task SendMessage.
;	Using result and hq->hqSender, the task Replies to the SendMessage.
;	ReplyMessage is called after the receiving hq has called
;	ReceiveMessage. ReplyMessage may be called by either the
;	message processing code in the application, or upon return
;	from the message processing, ReceiveMessage will call
;	ReplyMessage for the application.
;
cProc ReplyMessage, <PUBLIC, FAR>,<DS>
ParmD result
cBegin
	call	GetTaskQueueDS		; ds = hqCurrent.
rpm100:
	cmp	ds:[qhqSender],1	; If already replied (1)
	jbe	rpmExit 		; or no sender (0), return.

	test	ds:[qWakeBits],QS_SENDMESSAGE ; if there are SendMsgs,
        jz      rpm200

        call    ReceiveMessage          ; process them
        jmps    rpm100                  ; loop if any more remaining

rpm200:
        mov     es,ds:[qhqSender]       ; ds=hqCurrent, es=hqSender.
;
; Make sure that the result area is not already in use
;
	test	es:[qWakeBits],QS_SMRESULT ; Is the result area in use?
        jz      rpm300                  ; nope - continue

	call	OldYield		; Yield and try again.
        jmps    rpm100

rpm300:
        mov     ax,off_result           ; Store away the result.
        mov     dx,seg_result
        mov     word ptr es:[qResult],ax
        mov     word ptr es:[qResult+2],dx

        mov     ax,ds:[qPResultReceive] ; store pointer to place to put
        mov     es:[qPResult],ax        ; result on sender's stack

        mov     ds:[qHqSender],1        ; Prevent a second reply.

	mov	ax,QS_SMRESULT		; es has hqSender
        call    SetWakeBit2             ; Wake the guy for the result.

	push	es:[qHTask]		; Now yield to the guy...
	call	DirectedYield
rpmExit:
cEnd

;===========================================================================
;
; FlushSentMessages - Called during application exit to ensure that all
; messages sent to this application are replied to.
;
; NOTE: It's not kosher to yield during app cleanup, because it could
; cause reentrancy into the kernel exit code, if another app is also
; in the process of exiting.  However, there is a case where yielding is
; required: when the result area of the sender is in use by another message.
; This is very rare, as is the case of two apps exiting at the same time.
;
cProc	FlushSentMessages,<PUBLIC>,<DS>
cBegin
	call	GetTaskQueueDS		; ds = hqCurrent

	call	FlushReply		; reply to current message if any

fsmloop:

	xor	ax,ax			; assume FALSE
	test	ds:[qWakeBits],QS_SENDMESSAGE	; Any pending SendMsg calls?
	jz	fmexit			; Nope: return FALSE.
;
; Take hqSender out of the SendList (first guy in list)
;
	mov	es,ds:[qHqSendList]	; es == hqSender
	mov	ax,es:[qHqSendNext]	; ds:hqSendList = ds:hqSendList->hqSendNext
	mov	ds:[qHqSendList],ax

        call    TestEmptySendList       ; go clear SENDMSG bit if empty list

        push    ds:[qHqSender]          ; Save the current copies in case
        push    ds:[qPResultReceive]    ; we recurse
        push    ds                      ; Save hqCurrent
;
; Remember hq of sender
;
        mov     ds:[qHqSender],es       ; Set the current hqSender and
;
; Get the pointer to where the sender will store the reply on the sender's stack
;
        mov     ax,es:[qPResultSend]
        mov     ds:[qPResultReceive],ax

	mov	ax,QS_SMPARAMSFREE	; Free the parameters for another
        call    SetWakeBit2             ; SendMsg from hqSender.

	call	FlushReply

        pop     es                      ; ES = hqCurrent.
assumes es,NOTHING
        pop     es:[qPResultReceive]    ; restore this stuff
        pop     es:[qHqSender]

	jmp	fsmloop 		; check for more messages...
fmexit:
cEnd
;
; Special non-yielding version of ReplyMessage() used by FlushSentMessages.
; Always replies with the value of 0L.
;
LabelNP <PUBLIC, FlushReply>
	cmp	ds:[qhqSender],1	; If already replied (1)
	jbe	fmnosend		; or not in sendmessage (0)
fm100:
        mov     es,ds:[qhqSender]       ; ds=hqCurrent, es=hqSender.
;
; Make sure that the result area is not already in use
;
	test	es:[qWakeBits],QS_SMRESULT ; Is the result area in use?
	jz	fm300			; nope - continue

; NOTE: Theoretically we shouldn't yield during app cleanup, but
; we may have to if the result area isn't freed up.
;
        DebugErr DBF_WARNING, "Warning: Yield() during application termination"

	call	OldYield		; Yield and try again.
	jmps	fm100
fm300:
	xor	ax,ax
	mov	word ptr es:[qResult],ax
	mov	word ptr es:[qResult+2],ax

        mov     ax,ds:[qPResultReceive] ; store pointer to place to put
        mov     es:[qPResult],ax        ; result on sender's stack

        mov     ds:[qHqSender],1        ; Prevent a second reply.

	mov	ax,QS_SMRESULT		; es has hqSender
        call    SetWakeBit2             ; Wake the guy for the result.

fmnosend:
	ret

;=======================================================================
;
; void SetWakeBit(HQ hq, WORD wakebit)
; void SetWakeBit2(ES = hq, BX = wakebit)
;
; SetWakeBit / SetWakeBit2 - Sets task input bits.
;
; SetWakeBit is used whenever we want a task to wake up and realize
; new input. If the same bit is set in the wakemask, the task's
; input semaphore is cleared, and it wakes up to realize the input.
;
; Trashes AX, BX, CX, DX
;
; Preserves ES plus usual DS, BP, SI, DI
;
LabelFP <PUBLIC, FarSetWakeBit>
	pop	bx
	pop	dx

	pop	ax		    ; ax = wakebit
	pop	cx		    ; cx = hq

	push	dx
	push	bx
	call	SetWakeBit3
	retf

LabelNP <PUBLIC, SetWakeBit>
        pop     bx                      ; pop return addr
        pop     ax                      ; get wakebit
	pop	cx			; get hqSet
        push    bx                      ; replace return addr
	jmps	SetWakeBit3
;
; Enter here with wakebit in ax and hq in es
;
LabelNP <PUBLIC, SetWakeBit2>
	mov	cx,es			; Save ES in CS a sec

SetWakeBit3:
	mov	bx,_INTDS		; Update hqMouse or hqKeyboard
	mov	es,bx			; depending on which bits are
assumes es,INTDS
	lea	bx,hqMouse		; being set.

	test	ax,QS_MOUSE
        jnz     swb100

        lea     bx,hqKeyboard
	test	ax,QS_KEY
        jz      swb200
swb100:
        mov     es:[bx],cx
swb200:
        mov     es,cx

        or      es:[qChangeBits],ax
        or      es:[qWakeBits],ax
;
; If the corresponding bit is set in the wakemask, it means that
; we should wake the task up with a PostEvent.	Before we do this,
; we must set the wakemask to 0 so we don't PostEvent again needlessly.
;
; We could theoretically reenter this code if an interrupt occurs between
; the test and the mov, but that's okay, since all we'll do is an extra
; PostEvent, causing SleepHq to loop an extra time.  No big deal.
;
	test	ax,es:[qWakeMask]
	jz	swbexit
	mov	es:[qWakeMask],0	; clear this so no more PostEvents...

	push	es			; preserve ES across call

	push	es:[qHTask]		; Wake the guy up.
	call	PostEvent

	pop	es

swbexit:
assumes es,NOTHING
        ret

;========================================================================
;
; void SleepHq(ax = wakemask)
;
;   Go to sleep until the queue's ChangeBits match ax.
;
;
;
;
LabelNP <PUBLIC, SleepHq>
	push	si			; si = wakemask
	xmov	si,ax
shqloop:
	call	GetTaskQueueES		; es = hqCurrent
;
; If the changebits match the passed-in flags, we're ready to
; return.  Note that we test for incoming SendMessages last here,
; to ensure that the other bits have a higher priority.
;
	test	es:[qChangeBits],si	; Have any input bits been set?
	jnz	shqexit

	test	es:[qWakeBits],QS_SENDMESSAGE
	jnz	shqsend 		; handle those messages!
;
; Set up the wakemask, which is used by SetWakeBit to determine whether
; or not this task should be waken up with a PostEvent().
;
        mov     ax,si
        or      ax,QS_SENDMESSAGE
        mov     es:[qWakeMask],ax

; An interrupt could have occured between the changebit test above and
; the time we set the wakemask: in that case SetWakeBit will not have
; done a PostEvent since the wakemask wasn't set up.  Now that it is
; set up, we do one last check to make sure we don't wait for a PostEvent
; that will never come...
;
; We don't need to test the QS_SENDMESSAGE bit again, because it can't
; be set by an interrupt -- only another task will set that.
;
        test    es:[qChangeBits],si
        jnz     shqexit
shqsleep:
	push	es:[qHTask]
	call	WaitEvent		; Wait until we get posted...
	jmps	shqloop 		; Go make sure the bits match...
shqexit:
        mov     es:[qWakeMask],0        ; No PostEvent needed anymore
	pop	si			; restore regs & return.
	ret
shqsend:
        mov     es:[qWakeMask],0        ; we're awake: prevent PostEvents
	call	ReceiveMessage		; handle any incoming messages
	jmps	shqloop 		; and keep looping.

;=========================================================================
;
; InSendMessage() - Let's caller see if it's processing a message
;			  sent from another task.
;
; Returns TRUE if inside SendMessage().
;
;
; InSendMessage() - Returns non-zero if hqCurrent inside of SendMessage.
;
LabelFP <PUBLIC, InSendMessage>
	call	GetTaskQueueES
        mov     ax,es:[qHqSender]
        retf

;=========================================================================
;
; WaitMessage() - Wait until next message arrives
;
; qChangeBits were cleared the last time we called GetMessage --
; we want WaitMessage to return if something has happened since.
;
; We do all this Lock/Unlock stuff to insure that the apps DS is
; unlocked while waiting for a message.
;
cProc	WaitMessage,<PUBLIC, FAR, NODATA, ATOMIC, EXPORTED>
cBegin

WM_Sleep:
	mov	ax,QS_ALLINPUT
        call    SleepHq

WM_Exit:

cEnd

;============================================================================
;
; UnlinkSendHq() - Delete AX from DS's send message list. If there are no
;		   more sends pending, turn off the QS_SENDMESSAGE flag.
;
LabelNP <PUBLIC, UnlinkSendHq>
        push    ds
        mov     cx,qHqSendList
        push    cx
        push    ax
        mov     cx,qHqSendNext
        push    cx
        call    UnlinkQ
        jcxz    ush100

LabelNP <PUBLIC, TestEmptySendList>     ;
        cmp     ds:[qHqSendList],0
        jnz     ush100
	mov	ax,NOT QS_SENDMESSAGE
        and     ds:[qWakeBits],ax
        and     ds:[qChangeBits],ax
        jmps    ush200

ush100:
        nop
ush200:
        or      cx,cx
        ret

;================================================================
;
; UserYield()
;
; Called by the kernel when Yield() is called so we can deal with
; any pending SendMessages() to the current task.
;
cProc	UserYield, <PUBLIC, FAR, NODATA, ATOMIC, EXPORTED>
cBegin
;
; Deal with any pending messages.
;
	call	GetTaskQueueES
uy050:
	test	es:[qWakeBits],QS_SENDMESSAGE
        jz      uy100
	push	es
        call    ReceiveMessage
	pop	es
	jmps	uy050		    ; try again...
uy100:
	push	es		    ; save hqCurrent across call...
        call    OldYield
;
; Deal with any that arrived since we were gone
;
uy150:
	pop	es
	test	es:[qWakeBits],QS_SENDMESSAGE
	jz	uy200
	push	es
        call    ReceiveMessage
	jmps	uy150
uy200:
cEnd

sEnd TEXT

end
