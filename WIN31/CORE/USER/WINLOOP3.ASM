;****************************************************************************
;*									    *
;*  WINLOOP3.ASM -							    *
;*									    *
;*	Messaging Routines						    *
;*									    *
;****************************************************************************

include user.inc

WFLOCKED        =       0110h

ExternFP	<PostMessage>
ExternFP	<AddAtom>
ExternFP	<GetTaskQueueDS>
ExternFP	<GetTaskQueueES>
ExternFP        <GetSystemMsecCount>
ExternFP        <ChangeToCurrentTask>
ExternFP        <MIposition>
ExternFP        <ActivateWindow>
ExternFP        <Capture>

sBegin DATA

ExternW         <sysColors>
ExternW		<sysClrObjects>
ExternW         <dtDblClk>
ExternW         <hwndFocus>
ExternW         <hwndActive>
ExternW         <hwndCursor>
ExternW         <hwndCapture>
ExternW 	<hwndSysModal>

sEnd DATA

assumes CS,TEXT
assumes DS,DATA

sBegin  TEXT

ExternNP	<SetWakeBit2>
ExternFP	<SetFMouseMoved>
ExternNP        <rtestwrap>
ExternFP	<CallHookBX>
ExternNP        <PostMove>
ExternNP        <WakeSomeone>
ExternNP        <GetWakeMask>
ExternNP        <ScanTimers2>

ATCOND	       = 1


;*--------------------------------------------------------------------------*
;*									    *
;*  GetArg() -								    *
;*									    *
;*--------------------------------------------------------------------------*

LabelNP <PUBLIC, GetArg>
	    pop     bx			    ; Pop NEAR return into BX

	    pop     ax
	    pop     dx

	    pop     cx

	    push    dx
	    push    ax

            mov     ax,_DATA                ; es = USER's DS
	    mov     es,ax
	    jmp     bx			    ; Jump back

;*--------------------------------------------------------------------------*
;*									    *
;*  GetSysColor() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelVDO GetSysColor
	    call    GetArg		    ; Get i in CX

            xor     ax,ax                   ; Assume out of range
            cwd
            cmp     cx,COLOR_MAX            ; Perform quick range check
            ja      gsc_exit
	    lea     bx,sysColors
	    shl     cx,1		    ; Mult CX by 4 for DWORD index
	    shl     cx,1
	    add     bx,cx		    ; Get final data offset of color
	    mov     ax,es:[bx]
	    mov     dx,es:[bx+2]
gsc_exit:
	    retf

;*--------------------------------------------------------------------------*
;*									    *
;*  GetSysClrObject() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, GetSysClrObject>

	    call    GetArg		    ; Get i in CX
	    lea     bx,sysClrObjects
	    shl     cx,1		    ; Mult CX by 2 for WORD index
	    add     bx,cx		    ; Get final data offset of color
	    mov     ax,es:[bx]

	    retf

;*--------------------------------------------------------------------------*
;*									    *
;*  SetDoubleClickTime() -						    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, SetDoubleClickTime>
	    call    GetArg		    ; Get cms in cx.
	    or	    cx,cx		    ; wish there were a jcxnz
	    jnz     sdc100		    ; If cms == 0, cms = 500.
	    mov     cx,500
sdc100:
assumes es,DATA
	    mov     es:[dtDblClk],cx	    ; Store result in dtDblClk.
assumes es,NOTHING

	    retf

;*--------------------------------------------------------------------------*
;*									    *
;*  GetDoubleClickTime() -						    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, GetDoubleClickTime>
	mov	ax,_DATA
	mov	es,ax
assumes es,DATA
        mov     ax,es:[dtDblClk]
assumes es,NOTHING
        retf

;*--------------------------------------------------------------------------*
;*									    *
;*  HqCurrent() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Get handle of current queue and return in AX.

LabelFP <PUBLIC, HqCurrent>
	    call    HqCur2ES		; Code depends on both ES and AX
	    mov     ax,es
	    or	    ax,ax		; Set flags
	    retf

;*--------------------------------------------------------------------------*
;*									    *
;*  GetFocus() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, GetFocus>
	mov	ax,ds			; Pseudo-prolog gets patched by loader
        nop
        mov     es,ax
assumes es DATA
        mov     ax,es:[hwndFocus]
assumes es NOTHING
        retf

;*--------------------------------------------------------------------------*
;*									    *
;*  GetActiveWindow() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, GetActiveWindow>
        mov     ax,_DATA
        mov     es,ax
assumes es DATA
        mov     ax,es:[hwndActive]
assumes es NOTHING
        retf

;*--------------------------------------------------------------------------*
;*									    *
;*  GetCapture() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, GetCapture>
        mov     ax,_DATA
        mov     es,ax
assumes es DATA
        mov     ax,es:[hwndCapture]
assumes es NOTHING
        retf

;*--------------------------------------------------------------------------*
;*									    *
;*  GetMessageTime() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, GetMessageTime>
	    
	call	HqCur2ES		; ES = hqCurrent.
	mov	ax,word ptr es:[qTimeLast]
	mov	dx,word ptr es:[qTimeLast+2]

	retf

;*--------------------------------------------------------------------------*
;*									    *
;*  GetMessagePos() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, GetMessagePos>
	    
	call	HqCur2ES		; ES = hqCurrent.
	mov	ax,word ptr es:[qPtLast]
	mov	dx,word ptr es:[qPtLast+2]

	retf

;*--------------------------------------------------------------------------*
;*									    *
;*  GetMessageExtraInfo() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, GetMessageExtraInfo>
	    
	call	HqCur2ES		; ES = hqCurrent.
	mov	ax,word ptr es:[qdwExtraInfoLast]
	mov	dx,word ptr es:[qdwExtraInfoLast+2]

	retf


;*--------------------------------------------------------------------------*
;*									    *
;*  GetCurrentMessageReversed() -					    *
;*									    *
;*--------------------------------------------------------------------------*
; This procedure returns a pointer to the parameters of the inter-task
; sendmessage sent to the current task.  The pointer returned is on the
; senders queue.  Only valid if we are handling an inter-task send 
; message.  Used by the debugger in a window code.
LabelFP <PUBLIC, QuerySendMessageReversed>
	    
	call	HqCur2ES		; ES = hqCurrent.
	mov	dx,es:[qHqSender]
	mov	ax,qMsgLParam

	retf


;*--------------------------------------------------------------------------*
;*									    *
;*  PostQuitMessage() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, PostQuitMessage>

	call	GetArg
	xor	ax,ax
	call	HqCur2ES		; es = hqCurrent.
	cmp	es:[qCQuit],ax		; is hqCurrent->cQuit == 0 ?
	jnz	pqm100			; No, exit.
	inc	al
	mov	es:[qCQuit],ax		; Store a 1 in it.
	mov	es:[qExitCode],cx	; Store away the exit code.
	mov	ax,QS_POSTMESSAGE	; SetWakeBit(hqCurrent, QS_POSTMSG).
	call	SetWakeBit2
pqm100:
	   
	retf


;*--------------------------------------------------------------------------*
;*									    *
;*  GetCursorPos() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, IGetCursorPos>

	    pop     ax			    ; Pop FAR return address
	    pop     dx
	    pop     bx			    ; BX = lppt offset
	    pop     cx			    ; CX = lppt segment

	    push    ds			    ; Save DS
	    mov     ds,cx		    ; Use lppt's DS

assumes es,INTDS
            mov     cx,_INTDS
            mov     es,cx                   ; ES = interrupt variables
	    mov     cx,word ptr es:[ptTrueCursor]
	    mov     [bx],cx
	    mov     cx,word ptr es:[ptTrueCursor+2]
	    mov     [bx+2],cx		    ; *lppt = ptTrueCursor;
	    pop     ds			    ; Restore DS
	    push    dx			    ; Restore FAR return
	    push    ax

assumes es,NOTHING
	    retf


;*--------------------------------------------------------------------------*
;*									    *
;*  RegisterWindowMessage() -						    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, RegisterClipboardFormat>

cProc RegisterWindowMessage, <FAR, PUBLIC, LOADDS>

ParmD lpText

cBegin
	    les     ax,lpText
	    push    es
	    push    ax
	    call    AddAtom
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  SetCursorPos() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, SetCursorPos>

	    pop     ax			    ; pop off ret addr
	    pop     bx
	    pop     cx			    ; cx = y
	    pop     dx			    ; dx = x
	    push    bx			    ; replace ret addr
	    push    ax

	    push    dx
	    push    cx
	    call    MIposition		    ; MIPosition(x,y)

            mov     ax,_INTDS
            mov     es,ax
assumes es,INTDS
	    mov     ax,word ptr es:[ptTrueCursor]
	    mov     dx,word ptr es:[ptTrueCursor+2]
	    mov     word ptr es:[ptCursor],ax
	    mov     word ptr es:[ptCursor+2],dx     ; ptCursor = ptTrueCursor

	    USERDStoES
assumes es,DATA
	    xor     ax,ax
	    mov     es:[hwndCursor],NULL    ; hwndCursor = NULL
assumes es,NOTHING

	    call    SetFMouseMoved	    ; SetFMouseMoved()
	    retf


;*--------------------------------------------------------------------------*
;*									    *
;*  HqCur2DS() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Get hqCurrent in DS.

LabelNP <PUBLIC, HqCur2DS>
	    call    GetTaskQueueDS	; A wonderful KERNEL routine
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  HqCur2ES() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Get hqCurrent in ES.

LabelNP <PUBLIC, HqCur2ES>
	    call    GetTaskQueueES	; Another wonderful KERNEL routine
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  GetAppVer() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Get the current application's Window's version number in AX.

LabelFP <PUBLIC, GetAppVer>
	    push    es
	    call    HqCur2ES

ifdef DEBUG
	    ; Check if queues are already created, else RIP
            mov     ax,es
            or      ax,ax
            jnz     ga1
            DebugErr DBF_ERROR,"App not initialized"
            jmp     short gavexit
ga1:
endif
	    mov     ax,es:[qWVersion]
gavexit:
	    pop     es
	    retf


;*--------------------------------------------------------------------------*
;*									    *
;*  GetNextSysMsg() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; WARNING!!!!  DON'T TOUCH THIS CODE!!!
;
; Even inserting a NOP seems to break this stuff.  Stay away...
; FIX30: We have to re-write this stuff to be more stable.


; Returns the queue offset of the next system message.	Zero means no more
; messages while one means we are returning a journal message.

;   if journalling
;	calc dt till next journal event ready
;	if dt <= 0, then return it
;	else set up dt for timer
;   else
;	if no msgs in queue
;	    return 0
;	if idPrev is null
;	    set idPrev to first item in queue
;	else
;	    advance idPrev
;	copy queue entry to *lpSysMsg
;	return idPrev

cProc GetNextSysMsg, <FAR, PUBLIC>, <SI,DI,DS>

ParmW idPrev		    ; Queue offset of last message examined
ParmD lpSysMsg		    ; Pointer to buffer that gets message
		; NOTE: This points to INTERNALSYSMSG struct and not SYSMSG

LocalD tReference

cBegin
	    xor     ax,ax
	    cmp     [hwndSysModal],ax
	    je	    em20
            mov     ax,_INTDS
            mov     ds,ax
            xor     ax,ax
	    jmp     em90
em20:
            mov     ax,_INTDS
            mov     ds,ax
assumes ds,INTDS
	    xor     ax,ax
	    cmp     word ptr ds:[fJournalPlayback],ax ; Journal hook?
	    jnz     em30
	    jmp     em90

em30:
	    ; Journal playback going on.  Return the next journal msg if needed
	    cmp     idPrev,ax		    ; If journalling, we only get one
	    jz      em31
	    jmp     em50		    ; call... exit if second call
em31:
	    call    HqCur2ES

;
; Store the current time in lpSysMsg->smTime, for the journal application
; to calculate deltas from.  We do this so we can use the same time when
; we reset the system timer.
;
	    call    GetSystemMsecCount
	    mov     word ptr [tReference],ax ; save away reference time
	    mov     word ptr [tReference+2],dx

	    les     bx,lpSysMsg 	    ; store reference time in msg block
	    mov     word ptr es:[bx].ismMsg.smTime,ax
	    mov     word ptr es:[bx].ismMsg.smTime+2,dx

	    push    ds
	    UserDStoDS			    ; ds = USER DS for CallHookBX
assumes DS,DATA

	    mov     bx,HC_GETNEXT
	    push    bx			    ; Push HC_GETNEXT
	    push    ax			    ; Push 0

	    les     bx,lpSysMsg
	    lea     bx,es:[bx].ismMsg
	    push    es
	    push    bx
	    mov     bx,WH_JOURNALPLAYBACK
	    call    CallHookBX		    ; Get the journal message.

	    pop     ds			    ; restore DS
assumes DS,INTDS

em40:
	    ; Store away the journal message for use when we want to
	    ; wake up someone when dtJournal times out.

	    ; Initialise the ExtraInfo field to zero
	    les     bx,lpSysMsg
	    mov     word ptr es:[bx].ismExtraMsgInfo, 0
	    mov     word ptr es:[bx].ismExtraMsgInfo+2, 0
	    mov     cx,es:[bx].ismMsg.smParamL     ; Store away the journal message.
	    mov     [msgJournal],cx	    ; for use when dtJournal times out.

	    mov     cx,dx		    ; is message ready to go?
	    or	    cx,ax
	    jz	    em45		    ; dt == 0: return the message.

	    ; Now, we call ScanTimers with the max dt we want to use for timeout.
	    ; If dtJournal > 0xF000L, then max dt == 0xF000.
	    push    dx			    ; save dtJournal on stack
	    push    ax

	    mov     cx,0F000h
	    or	    dx,dx		    ; If > 64K, use 0xF000
	    jnz     em42
	    cmp     ax,cx		    ; If low(dtJournal) > 0xF000,
	    ja	    em42		    ;	use 0xF000
	    xchg    ax,cx		    ; otherwise use low(dtJournal)
em42:
;
; There is logically no more input in the "queue", so clear the bits so
; that we will sleep when GetMessage is called.
;
	    call    HqCur2ES
	    mov     ax,NOT QS_INPUT
	    and     es:[qWakeBits],ax
	    and     es:[qChangeBits],ax
;
; Update the timers & reset sys timer using max dt value in CX
;
	    mov     ax,word ptr [tReference]
	    mov     dx,word ptr [tReference+2]
	    mov     bl,TRUE		    ; fSetTimer = TRUE
	    call    ScanTimers2 	    ; Now update the timers

	    pop     word ptr [dtJournal]    ; store away dtJournal (AFTER ScanTimers)
	    pop     word ptr [dtJournal+2]
	    xor     ax,ax		    ; return NULL
	    jmps    emExit
em45:
	    mov     cx,[msgJournal]	    ; dt == 0, so set up
	    call    WakeSomeone 	    ; for the next message.
	    mov     ax,1		    ; return with id == 1.
em50:
	    jmps    emExit		    ; Exit.

	    ; No journalling going on... return next message in system queue.
em90:
	    cmp     [fMouseMoved],ax	    ; has the mouse moved?
	    jz	    em92		    ; nope, get out of here.
	    call    PostMove		    ; Queue up a mouse move.
em92:
	    mov     ds,[hqSysQueue]	    ; ds = hqSysQueue.
assumes ds,NOTHING

	    xor     ax,ax
	    cmp     ds:[qCMsgs],ax	    ; Any message in the queue?
	    jz	    emExit

	    mov     bx,idPrev		    ; Is this the first call?
	    or	    bx,bx
	    jnz     em100
	    mov     bx,ds:[qPmsgRead]	    ; If so, start at first msg
	    jmps    em200

em100:
	    call    rtestwrap		    ; Advance to next message
	    jnz     em200		    ; Z set if at end.
	    xor     ax,ax		    ; yes: return NULL.
	    jmps    emExit

em200:
	    les     di,lpSysMsg 	    ; Copy the message into lpSysMsg
	    mov     si,bx
	    mov     cx,ds:[qCbEntry]
	    cld
	    rep     movsb
;
; We need to swap smParamL and smMessage because they are stored in
; reverse order so that ReadMessage will work with both system messages and
; application messages.
;
	    mov     di,off_lpSysMsg	    ; Swap ParmL & Message
	    mov     ax,es:[di].ismMsg.smParamL
	    xchg    ax,es:[di].ismMsg.smMessage
	    mov     es:[di].ismMsg.smParamL,ax

	    mov     ax,bx		    ; Return idNext
emExit:
assumes DS,DATA
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  ClearWakeBit() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; If fSysCheck is TRUE, this clears the input bits only if no messages are
; in the system queue.	Otherwise, it clears input bits unconditionally.

LabelNP <PUBLIC, ClearWakeBit>
	    pop     ax			; Pop the NEAR return address
	    pop     cx			; CX = fSysCheck
	    pop     dx			; DX = wkb
	    push    ax			; Restore the NEAR return

	    push    ds			; Preserve DS
assumes ds,INTDS
            push    ax
            mov     ax,_INTDS
            mov     ds,ax               ; Only clear if sys queue is empty
            pop     ax
	    cmp     word ptr ds:[fJournalPlayback],0 ; Journal hook?
	    jne     ciExit		; Nope, exit
	    jcxz    ci50		; Clear bits unconditionally?

assumes ds,NOTHING
	    mov     ds,ds:[hqSysQueue]
	    cmp     ds:[qCMsgs],0
	    jnz     ciExit

ci50:
	    call    HqCur2DS
	    not     dx
	    and     ds:[qWakeBits],dx
ciExit:
	    pop     ds			; Restore DS
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  TransferWakeBit() - 						    *
;*									    *
;*--------------------------------------------------------------------------*

; We have a message from the system queue. If our input bit for this
; message isn't set, set ours and clear the guy whose bit was set
; because of this message.

LabelNP <PUBLIC, TransferWakeBit>
	    pop     dx			; Pop NEAR return into DX
	    pop     cx			; CX = message
	    push    dx			; Restore NEAR return

	    push    si			; Preserve SI

	    ; Call GetWakeMask() to get the wake bit in SI.
	    mov     dx,cx		; Msg range in CX and DX
	    mov     si,QS_MOUSE or QS_KEY
	    call    GetWakeMask

	    call    HqCurrent		; Get hqCurrent in ES and AX
	    test    es:[qWakeBits],si	; Do we already have that wake bit?
	    jnz     twbExit		; Yup, just return

	    or	    es:[qWakeBits],si	; Set the wake bit here and
	    or	    es:[qChangeBits],si ;   clear it in the old one

	    ; BX should point to the proper queue handle.
	    lea     bx,hqMouse		; If it is a mouse bit, we're
	    test    si,QS_MOUSE 	;   talking about hqMouse
	    jnz     twb100
	    lea     bx,hqKeyboard	; If it is a keyboard bit, we're
	    test    si,QS_KEY	   ;   talking about hqKeyboard
	    jz	    twbExit		; It's something else, exit
twb100:
            push    ax
            mov     ax,_INTDS
            mov     es,ax
            pop     ax
	    xchg    ax,es:[bx]		; Put hqCurrent in place of the old
	    or	    ax,ax		; one, and clear this wake bit on
	    jz	    twbExit		; the old one, if there is an old one.
	    neg     si
	    mov     es,ax
	    and     es:[qWakeBits],si

twbExit:
	    pop     si
	    ret

assumes ds,DATA

sEnd TEXT

end
