;****************************************************************************
;*									    *
;*  WINEVENT.ASM -							    *
;*									    *
;*      Interrupt Handlers and system queue processing functions            *
;*									    *
;****************************************************************************

include user.inc

ifdef KOREA
include winnls.inc
endif

CSKIP           = 10

CMUPDOWNS       = 10 + 1
IMNONE          = 0
IMKEYDOWNLAST   = 4
IMDOWNS         = 5
IMKEYUPLAST	= 9

ExternFP <GetSystemMsecCount>
ExternFP <MIPosition>
ExternFP <DoBeep>
;ExternFP <SkipSM2>
ExternFP <ToAscii>

sBegin DATA

ExternW idSysPeek	; ID in SysQueue of message being looked at
ExternW hwndSysModal	; hwnd of system modal window (NULL if none)
ExternW fMessageBox
ExternW pState

public rgbKeyState
rgbKeyState db	256 DUP (0)		    ; 256 byte key state table
rgbKeySkip  db  57h, 57h, 49h, 49h, 4Eh, 4Eh, 33h, 33h, 72h, 08h
cKeySkip    db	0

sEnd DATA

sBegin	INTDS

ExternW cHotKeyHooks
ExternD rghkhHotKeyHooks

sEnd	INTDS

assumes cs,TEXT
assumes ds,DATA

sBegin TEXT

ExternNP <WriteMessage>
ExternNP <DelQEntry>
ExternNP <FQueueNotFull>
ExternNP <SetWakeBit2>
ExternNP <HqCur2ES>
ExternNP <HqFromTask>

ExternFP <CallHookBX>

;*--------------------------------------------------------------------------*
;*									    *
;*  keybd_event() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Keyboard interrupt handler.
;
; ENTRY: AL = Virtual Key Code, AH = 80 (up), 00 (down)
;	 BL = Scan Code
;	 BH = 0th bit is set if it is an enhanced key(Additional return etc.,).
;        SI = LOWORD of ExtraInfo for the message
;	 DI = HIWORD of ExtraInfo for the message
;
; NOTES: This routine must preserve all registers.

LabelFP <PUBLIC, keybd_event>
	    push    es			    ; Preserve the registers
	    push    dx
	    push    cx
	    push    bx
	    push    ax

	    ; Save these for later.
	    push    bx
	    push    ax

	    ; Set up the async key state table.
            push    ax
            mov     ax,_INTDS
            mov     es,ax
            pop     ax
assumes es,INTDS

	    xor     ah,ah		    ; AX = Virtual Key Code
	    call    CalcBitPos		    ; BX = Key's byte index

	    pop     cx			    ; CX = Original AX

	    ; Is the key going up or down?
	    or	    ch,ch
	    jz	    ke100

	    ; Up, AND out the bits from the KeyState array.
	    not     al
	    and     byte ptr es:[rgbAsyncKeyState+bx],al
	    jmps    ke200

ke100:
	    ; Down, OR in the bits into the KeyState array.
	    or	    al,ah
	    or	    byte ptr es:[rgbAsyncKeyState+bx],al

ke200:
	    pop     bx			    ; Restore the original scan code

	    mov     ax,WM_KEYDOWN	    ; Assume WM_KEYDOWN

	    ; Is the key going up or down?
	    or	    ch,ch
	    mov     ch,bl		    ; CH = Scan Code
	    jz	    ke300		    ; Down, skip

	    ; Up, AX = WM_KEYUP
	    inc     al
	    errnz   WM_KEYUP-WM_KEYDOWN-1

ke300:
	    cmp     word ptr es:[hwEventHook+2],NULL
	    jz	    ke310
	    call    dword ptr es:[hwEventHook]
	    jc	    keexit		    ; Eat event if carry set on return
ke310:
	    xor     dx,dx		    ; index = 0
	    jmps    ke390		    ; loop if any hooks installed
ke320:
	    push    es			    ; preserve es & index
	    push    dx

	    push    ax			    ; save registers while we're gone...
	    push    bx
	    push    cx
;
; BOOL HotKeyHook(unsigned msg, WORD key, WORD flags, DWORD extrainfo);
;
	    push    ax			    ; message (WM_KEYUP or WM_KEYDOWN)
	    push    cx			    ; Scan plus vk
	    push    bx			    ; flags
	    push    di			    ; HIWORD(EXTRAINFO)
	    push    si			    ; LOWORD(EXTRAINFO)

	    mov     bx,dx		    ; bx = dx * sizeof(HOTKEYHOOK)
	    add     bx,bx
	    add     bx,dx
	    add     bx,bx
	    errnz   <(size HOTKEYHOOK)-6>

	    call    dword ptr es:[rghkhHotKeyHooks+bx]

	    pop     cx			    ; restore registers
	    pop     bx
	    pop     ax

	    pop     dx			    ; restore hook count
	    pop     es

	    or	    ax,ax		    ; Eat event if FALSE is returned
	    jz	    keexit

	    inc     dx
ke390:
	    cmp     dx,es:cHotKeyHooks
	    jnz     ke320
ke400:
            ; Save the event in the system queue
	    mov     dx,1		    ; Initial repeat count = 1
	    call    SaveEvent		    ; Add this event to the System queue

keexit:
	    ; Restore the registers.
	    pop     ax
	    pop     bx
	    pop     cx
	    pop     dx
	    pop     es
assumes es,NOTHING
	    retf


;*--------------------------------------------------------------------------*
;*									    *
;*  SaveEvent() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Adds a system event to the system queue.
;
; ENTRY: AX = WM_MOUSEMOVE:
;	 AX = WM_?MOUSEUP or WM_?MOUSEDOWN:
;	      ptTrueCursor must be initialized.
;
;	 AX = WM_KEYUP or WM_KEYDOWN:
;	      CH = Scan code
;	      CL = Virtual key code
;	      DX = Repeat count (always 1)
;	      BH = 0th bit is set if it is an enhanced key(Keys of number pad)
;        
;        SI = LOWORD of dwExtraMsgInfo
;	 DI = HIWORD of dwExtraMsgInfo
;
; NOTES: Must preserve all registers.

; 15th bit of repeat count indicates if it is an extended key 
EXTENDEDKEY  equ 08000h

; 0th bit of BH indicates if it is an extended key
EXTKEYIND   equ 1 

LabelNP <PUBLIC, SaveEvent>

	    ; Preserve all registers.
	    push    si		; Save SI
	    push    di		; Save DI
	    push    ds
	    push    es
	    push    dx
	    push    cx
	    push    bx
	    push    ax

	    ; We can't use DS variables because USER's DS may be in the
	    ; process of being moved.
assumes ds,INTDS
            push    ax
            mov     ax,_INTDS
            mov     ds,ax                   ; DS = Interrupt vars
            pop     ax

	    ; If input is disabled, simply exit.
	    cmp     [fEnableInput],0
            jne     se10
            jmp     seReturn
se10:

	    ; Did the mouse move?
	    cmp     ax,WM_MOUSEMOVE
	    jne     seKeyMsg		    ; Nope, continue

	    ; Set fMouseMoved and call WakeSomeone to process it.
	    mov     [fMouseMoved],ax
	    mov	    word ptr [dwMouseMoveExtraInfo], si
	    mov	    word ptr [dwMouseMoveExtraInfo+2], di

            jmp     seWakeEm

seKeyMsg:
	    ; Is this an extended key ?
	    test    bh, EXTKEYIND
	    jz	    seNoExtKey		; Nope, continue
	    
	    ; Yes, Extended key. Set the 15th bit of the Repeat count value.
	    or      dx, EXTENDEDKEY

seNoExtKey:
	    ; Is this a KeyUp or KeyDown message?
	    cmp     ax,WM_KEYUP
	    je	    seKeyUpDown
	    cmp     ax,WM_KEYDOWN
	    je	    seKeyUpDown

	    ; Nope, must be a MouseUp or MouseDown message.
	    ; Init mouse position.
	    mov     cx,[ptTrueCursor].ptX
	    mov     dx,[ptTrueCursor].ptY
	    jmps    seTestMove

	    ; NOTE: We assume WM_KEYDOWN = 100h and WM_KEYUP = 101h here.
	    errnz WM_KEYDOWN-100h
	    errnz WM_KEYUP-101h
seKeyUpDown:
	    ; Now we check for System keys (ALT and ALT + something)
	    ; If CTRL+ALT are down, this IS NOT a Sys key -- it may be
	    ; translated on a non-USA keyboard.

	    ; offsets and bitmasks for up/down bits in rgbAsyncKeyState
	    OFF_MENU = VK_MENU / 4
	     MSK_MENU = 1 SHL (2 * (VK_MENU MOD 4))
	    OFF_CONTROL = VK_CONTROL / 4
	     MSK_CONTROL = 1 SHL (2 * (VK_CONTROL MOD 4))

	    ; don't make CONTROL a SYS key
	    cmp    cl,VK_CONTROL
	    je	   seCoalesce
ifdef KOREA
            ; don't make JUNJA a SYS key
            cmp     cl,VK_JUNJA
            je      seCoalesce
endif
	    ; Is this the ALT (MENU) key?
	    cmp     cl,VK_MENU
            jne     se200                   ; no...

            cmp     ax,WM_KEYUP             ; Alt up ?
            jne     se100                   ; no, Alt down...

            ; Alt Up - Don't make this a SYS key if any other keys have been
            ; typed while the Alt was down. (see comment below)
            cmp     fDontMakeAltUpASysKey,0
            jne     seCoalesce
            jmps    seCheckCtrl

se100:
            ; Alt Down - clear the flag that tells us to not make the up
            ; of the Alt key a sys key.  (see comment below)
            mov     fDontMakeAltUpASysKey,0
            jmps    seCheckCtrl

se200:
	    ; This isn't ALT, but is the ALT key down?
	    test    rgbAsyncKeyState+OFF_MENU, MSK_MENU
	    jz	    seCoalesce

            ; We don't make the keyup of the the Alt key a SYS key if any
            ; other key is typed while the Alt key was down.  I don't know
            ; why we do this, but it's been here since version 1 and any
            ; app that uses SDM relys on it (ie - opus).

            inc     fDontMakeAltUpASysKey


	    ; Now, check to make sure CONTROL is NOT down..
seCheckCtrl:
	    test    rgbAsyncKeyState+OFF_CONTROL, MSK_CONTROL
	    jnz	    seCoalesce

seSysKey:   ; ALT, but not CONTROL, is down,
	    ;  or this key is ALT, and CONTROL isn't down.
	    ; Turn this into a SysKey message.
	    or     al,WM_SYSKEYDOWN-WM_KEYDOWN

seCoalesce:
	    ; Try to coalesce successive key downs.

	    ; Is this a WM_KEYDOWN message?
	    or	    al,al
	    jnz     seTestMove		    ; Nope, no chance for coalesce

	    push    ds			    ; Preserve DS

	    ; BX = Previous SysQueue entry.
	    call    getpreventry
assumes ds,NOTHING

	    ; If the previous message is different, continue.
	    jnz     seCantCoalesce

	    ; Does the previous message deal with the same key?
	    cmp     cx,ds:[bx].ismMsg.smParamL
	    jnz     seCantCoalesce	    ; Nope, continue

	    ; Also check if both are extended or non-extended keys
	    push    dx			    ; Save the repeat count
	    push    ax			    ; Save the Message
	    mov	    ax, ds:[bx].ismMsg.smParamH    ; Take the previous repeat count
	    and	    ax, EXTENDEDKEY	    ; Consider only the 15th bit
	    and     dx, EXTENDEDKEY	    ; Do same for current repeat count
	    cmp     ax, dx
	    pop     ax			    ; Restore the Message
	    pop     dx			    ; Restore the repeat count
	    jnz     seCantCoalesce	    ; Not the same key

	    ; Coalesce by incrementing the previous message's repeat count.
	    inc     ds:[bx].ismMsg.smParamH

assumes ds,INTDS
	    pop     ds			    ; Restore DS
	    jmps    seReturn		    ; Wake someone up, and exit

seCantCoalesce:
assumes ds,INTDS
	    pop     ds			    ; Restore DS

seTestMove:
	    ; If mouse has moved, add a WM_MOUSEMOVE first.
	    ; Has the mouse moved?
	    cmp     fMouseMoved,0
	    je	    sePostMsg		    ; Nope, continue
	    call    PostMove		    ; Yup, add the WM_MOUSEMOVE
sePostMsg:
	    call    WriteSysMsg 	    ; Add the message to the SysQueue

seWakeEm:
	    pop     cx			    ; CX = original message
	    push    cx
	    call    WakeSomeone
seReturn:
	    pop     ax
	    pop     bx
	    pop     cx
	    pop     dx
	    pop     es
	    pop     ds
	    pop	    di			; Restore DI
	    pop	    si			; Restore SI
assumes ds,DATA
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  WakeSomeone() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Find the best Q to receive this message, and wake him if necessary.
;
; CX = Message from System Queue.
;
LabelNP <PUBLIC, WakeSomeone>
	    push    ds			    ; Save DS and DX
	    push    dx

assumes ds,INTDS
            mov     dx,_INTDS
            mov     ds,dx                   ; Use interrupt variables

	    xor     dx,dx		    ; DX = Mouse Down bits
	    mov     bx,cx		    ; BX = message
	    mov     cx,[hqCursor]	    ; CX = queue - assume hqCursor

	    cmp     bx,WM_SYSKEYUP
	    je	    ws25
	    cmp     bx,WM_SYSKEYDOWN
	    je	    ws25
	    cmp     bx,WM_KEYUP
	    je	    ws25
	    cmp     bx,WM_KEYDOWN
	    jne     ws50		    ; None of these: assume mouse msg

ws25:
	    mov     ax,QS_KEY		    ; Keyboard input
	    lea     bx,[hqActive]	    ; if (hqActive != NULL)
	    call    wscheckhq		    ;	  hq = hqActive;
	    jmps    ws100

ws50:
            mov     ax,QS_MOUSEMOVE
            cmp     bx,WM_MOUSEMOVE         ; if not mousemove assume button
            je      ws75
	    mov     ax,QS_MOUSEBUTTON	    ; Button down 
ws75:
	    lea     bx,[hqCapture]	    ; if (hqCapture != NULL)
	    call    wscheckhq		    ;	 hq = hqCapture

ws100:
	    lea     bx,[hqSysModal]	    ; if (hqSysModal != NULL)
	    call    wscheckhq		    ;	  hq = hqSysModal

	    ; Have we found a proper queue yet?  (Is CX still NULL?)
	    or	    cx,cx
	    jnz     ws300		    ; Yup, skip

	    ; Find the first guy in the queue list who wants this input.
	    mov     cx,[hqList]
ws200:
	    jcxz    wsExit		    ; Are we at the end of the list?

	    ; Is this guy's WakeMask non-zero?
assumes es,NOTHING
	    mov     es,cx
	    test    es:[qWakeMask],ax
	    jnz     ws300		    ; Yup, he gets the message

	    ; Move onto to the next guy.
	    mov     cx,es:[qHqNext]
	    jmps    ws200

ws300:
	    ; Set this guy's Wake Bits so he gets the message.
	    ;
	    mov     es,cx
	    call    SetWakeBit2 	    ; ES = hqPost, AX = QS value

wsExit:
assumes ds,DATA
	    pop     dx
	    pop     ds
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  wscheckhq() -							    *
;*									    *
;*--------------------------------------------------------------------------*

wscheckhq:
	    cmp     word ptr [bx],0
	    je	    wsc100		    ; If (ds:[hq] != NULL)
	    mov     cx,[bx]		    ;	 hq = ds:[hq]
wsc100:
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  getpreventry() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Point BX at previous SysQueue entry, if any.

getpreventry:

assumes ds,INTDS
	    mov     ds,hqSysQueue	    ; DS = system queue

	    ; Does the queue have any messages?
	    cmp     ds:[qCMsgs],0
	    jne     gpe100		    ; Yup, continue
	    or	    ax,ax		    ; Nope, return NZ
	    ret

gpe100:
	    mov     bx,ds:[qPmsgWrite]	    ; BX = previously written entry

	    ; Is this the first guy?
	    cmp     bx,qRgMsg
	    ja	    gpe110		    ; Nope, skip
	    mov     bx,ds:[qPmsgMax]	    ; Yup, point at the end
gpe110:
	    sub     bx,ds:[qCbEntry]	    ; Back up the pointer
gpe200:
	    cmp     ax,ds:[bx].ismMsg.smMessage    ; Is the guy a keyboard message?
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  PostMove() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Post a mouse move message

LabelNP <PUBLIC, PostMove>
	    push    ds
assumes ds,INTDS
            push    ax
            mov     ax,_INTDS
            mov     ds,ax                   ; Use interrupt variables
            pop     ax

	    push    ax			    ; Preserve registers
	    push    cx
	    push    dx
	    push    si
	    push    di

	    ; Create the WM_MOUSEMOVE message.
	    mov     ax,WM_MOUSEMOVE
	    mov     cx,[ptTrueCursor].ptX
	    mov     dx,[ptTrueCursor].ptY
	    mov	    si,word ptr [dwMouseMoveExtraInfo]
	    mov	    di,word ptr [dwMouseMoveExtraInfo+2]

	    push    ds			    ; Preserve DS

	    ; Is the previous message also WM_MOUSEMOVE?
	    call    getpreventry	    ; Destroys DS
assumes ds,NOTHING
	    jne     pm100		    ; Nope, write new one

	    ; Overwrite the old one.
	    mov     ds:[qPmsgWrite],bx	    ; Back up write pointer
	    dec     ds:[qCMsgs] 	    ; Decrement count
pm100:
assumes ds,INTDS
	    pop     ds			    ; Restore DS
	    call    WriteSysMsg
	    mov     [fMouseMoved],0	    ; Clear fMouseMoved
	    pop     di			    ; Restore registers
	    pop     si
	    pop     dx			    ; Restore registers
	    pop     cx
	    pop     ax
assumes ds,DATA
	    pop     ds
	    ret

;*--------------------------------------------------------------------------*
;*									    *
;*  hardware_event() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Add a generic Hardware event to the system queue.
;
; ENTRY:
;	AX = Event (message)
;	CX = ParamL
;	DX = ParamH 
;       SI = LOWORD of Extra Msg Info (Contains the hWnd to which this event
;	                               must be directed to).
;       DI = HIWORD of Extra Msg Info.

LabelFP <PUBLIC, hardware_event>
    call    WriteSysMsg
    retf

;*--------------------------------------------------------------------------*
;*									    *
;*  WriteSysMsg() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Write the message into the system queue.
;
; ENTRY:
;	AX = message
;	CX = ParamL
;	DX = ParamH (Repeat count: 15th bit set if it is an enhanced key)
;       SI = LOWORD of Extra Msg Info
;       DI = HIWORD of Extra Msg Info

LabelNP <PUBLIC, WriteSysMsg>

assumes ds,INTDS
	    push    bp			   ; Save bp
	    mov	    bp, sp

	    ; Is there room to add the message?
	    call    FAddMsg
	    jz	    wsm100		    ; Nope, beep and exit

	    push    si			    ; Preserve SI; It is now at ss:[bp-2]


	    mov     si,cx		    ; SI = ParamL

	    push    dx			    ; Preserve ParamH
	    push    ax			    ; Preserve message
	    call    GetSystemMsecCount	    ; DX:AX = system tick count
	    pop     bx			    ; BX = message
	    pop     cx			    ; CX = ParamH

	    ; WriteMessage(hqSysQueue, lcTick, ParamH, message, ParamL, dwExtraMsgInfo);
	    push    hqSysQueue
	    push    dx			    ; lcTick
	    push    ax			    ; lcTick
	    push    cx			    ; ParamH
	    push    bx			    ; message
	    push    si			    ; ParamL
	    push    di			    ; HIWORD of Extra Msg Info
	    push    ss:[bp-2]		    ; LOWORD of Extra Msg Info
	    call    WriteMessage

	    pop     si			    ; Restore SI

	    ; Is the queue full?
	    or	    ax,ax
	    jnz     wsmexit		    ; Nope, exit

wsm100:
	    ; Queue is full.

wsmbeep:
                                            ; Make it -1 since we are at
            push    0FFFFh                  ; interrupt level.
	    call    DoBeep		    ; Honk
wsmretzero:
	    xor     ax,ax		    ; Return FALSE
wsmexit:
	    pop	    bp
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  FAddMsg() - 							    *
;*									    *
;*--------------------------------------------------------------------------*

rgMsgUpDowns:
	    dw	    WM_KEYUP, WM_SYSKEYUP
	    dw	    WM_LBUTTONUP, WM_MBUTTONUP, WM_RBUTTONUP
	    dw	    WM_KEYDOWN, WM_SYSKEYDOWN
	    dw	    WM_LBUTTONDOWN, WM_MBUTTONDOWN, WM_RBUTTONDOWN

; See if it's OK to add a message to the System queue based on how many
; unresolved KEYDOWN or MOUSEDOWNs there are.  Z means no room, NZ means room.

LabelNP <PUBLIC, FAddMsg>

assumes ds,INTDS
	    push    ax
	    push    bx
	    push    cx
	    push    di

assumes es,TEXT
	    push    cs
	    pop     es
	    lea     di,rgMsgUpDowns	    ; ES:DI = &rgMsgUpDowns

	    mov     bx,cx		    ; BX = possible vkey
	    mov     cx,CMUPDOWNS	    ; CX = count of messages

	    cld
	    repnz   scasw		    ; search for our message
assumes es,NOTHING

	    ; Free up BX by moving vkey into CH.
	    mov     ch,bl
	    mov     bx,cMsgRsrv 	    ; BX = # reserved msg slots

	    ; Did we find a KEYDOWN/MOUSEDOWN message?
	    cmp     cl,IMDOWNS
	    jbe     AMNotUPMsg		    ; Yup, skip

; Here we have either a KEYUP or MOUSEUP message.
; If it is a KEYUP, end the repeat state by clearing vKeyDown.
; Then decrement cMsgRsrv since we have more space for system messages.

	    ; Is this a KEYUP?
	    cmp     cl,IMKEYUPLAST
	    jb	    AMDecRsrv		    ; Nope, skip

	    ; Is this the currently repeating key?
	    cmp     ch,vKeyDown
	    jne     AMDecRsrv		    ; Nope, skip
	    mov     vKeyDown,0		    ; Yup, zero out vKeyDown

AMDecRsrv:
; Check to see if cMsgRsrv is already zero due to corresponding down messages
; we throw away. If not, then decrement cMsgRsrv.

	    ; Is cMsgRsrv zero?
	    or	    bx,bx
	    jz	    AMRetTrue		    ; Yup, just return TRUE

	    ; Decrement cMsgRsrv
	    dec     cMsgRsrv
	    jmps    AMRetTrue		    ; Return TRUE

AMNotUPMsg:
; Here we have a message that is not a KEYUP or a MOUSEUP message.
; Either:  1) It's a KEYDOWN or MOUSEDOWN, in which case we must
;		make sure we have room for it, it's up transition and
;		a MOUSEMOVE message.
; or,	   2) It's something else, in which case we just need to make
;		sure we have room for it.  MOUSEMOVE can always go in
;		since they will be coalesced with the last MOUSEMOVE.

	    ; Is the System Queue full?
	    mov     ax,hqSysQueue
	    call    FQueueNotFull
	    jz	    AMRet		    ; Yup, return FALSE

	    ; Is this a KEYDOWN or MOUSEDOWN message?
	    cmp     cl,IMNONE
	    jne     am105		    ; Yup, skip

	    ; Will this message fit in the System Queue?
	    cmp     ax,bx
	    ja	    AMRetTrue		    ; Yup, return TRUE

AMRetFalse:
	    xor     al,al
	    jmps    AMRet		    ; Return FALSE

am105:
	    ; Here we have a KEYDOWN or MOUSEDOWN message.
	    ; Can we add two messages to the System Queue?
	    inc     bx
	    inc     bx
	    cmp     ax,bx
	    jbe     AMRetFalse		    ; Nope, return FALSE

	    ; Is this a KEYDOWN message.
	    cmp     cl,IMKEYDOWNLAST
	    jb	    AMIncRsrv		    ; Nope, continue

	    ; Is this a repeating key?
	    cmp     ch,vKeyDown
	    je	    AMRetTrue		    ; Yup, just return TRUE

	    ; Remember the new key to see if it repeats in the future.
	    mov     vKeyDown,ch

;
; Key ups and downs can get lost when switching to and from
; win386 DOS VMs -- when we're in another VM, USER does not see
; keystrokes.  When dismissing the task manager, for example, the
; upstroke of the ENTER or ESC will get lost, thus screwing up
; cmsgrsrv.
;
; If cmsgrsrv gets to be near the size of the system queue, then
; bad things start happening, since keys aren't placed into the
; queue when they should.
;
; To prevent against this, if we detect
; that keys are getting lost (because the count is getting larger
; that the number of keys that might reasonably be being held down)
; then we don't increment the reserve count.
;
; This will eventually cause cMsgRsrv to pin at CMSGRSRVMAX.  This essentially
; permanently reserves that many slots in the queue for up events, which
; will have no effect until the queue is almost full.
;
; A better fix would be to clear cMsgRsrv whenever we switch from a DOS VM,
; but there is currently no notification of this.
;
CMSGRSRVMAX equ     10
AMIncRsrv:
            cmp     cMsgRsrv,CMSGRSRVMAX    ; Too many keys/buttons "down"?
            jae     @F
            inc     cMsgRsrv                ; reserve space for the UP
@@:
AMRetTrue:
	    ; Return TRUE
	    inc     al

AMRet:
	    or	    al,al		    ; Set flags based on AL
	    pop     di			    ; Restore registers
	    pop     cx
	    pop     bx
	    pop     ax
assumes es, NOTHING
assumes ds, DATA
	    ret


;*--------------------------------------------------------------------------*
;*									    *
;*  SkipSysMsg() -							    *
;*									    *
;*  NOTE: lpMsg points to SYSMSG struct and not INTERNALSYSMSG struct.	    *
;*--------------------------------------------------------------------------*

cProc SkipSysMsg, <FAR, PUBLIC>,<si,di>

ParmD lpMsg
ParmW fRemove

cBegin
	    ; Return if idSysPeek is NULL.
	    xor     ax,ax
	    cmp     idSysPeek,ax
	    jne     ssm005
            jmp     ssmexit

ssm005:
	    ; Is fRemove set to FALSE?
	    cmp     fRemove,ax
	    je	    ssm040		    ; Yup, just set the key state

	    ; If hwndSysModal != NULL, skip the journal hook stuff.
	    cmp     [hwndSysModal],0
	    jne     ssm030

	    ; Is a journalling hook installed?
	    cmp     word ptr [rgphkSysHooks+(WH_JOURNALPLAYBACK-WH_MINHOOK)*2],ax
	    je	    ssm020		    ; Nope, skip

	    ; CallHookBX(WH_JOURNALPLAYBACK) causes the Journal Hook to be
	    ; called with parms (HC_SKIP, NULL, (LPMSG)NULL);
	    push    HC_SKIP
	    push    ax
	    push    ax
	    push    ax
	    mov     bx,WH_JOURNALPLAYBACK
	    call    CallHookBX

	    les     bx,lpMsg
assumes es,NOTHING

	    ; Is this a MOUSEMOVE message?
	    cmp     es:[bx],WM_MOUSEMOVE
	    jnz     ssm040		    ; Nope, skip

	    push    es:[bx+2]		    ; Push msg.x
	    push    es:[bx+4]		    ; Push msg.y
	    call    MIposition		    ; Reposition the cursor
	    jmps    ssm040		    ; Change state w/o calling DelQEntry

ssm020:
	    ; Set up call to DelQEntry().  First call the Journalling stuff.

	    ; Is a Journalling Hook installed?
	    xor     ax,ax		    ; AX = 0
	    cmp     word ptr [rgphkSysHooks+(WH_JOURNALRECORD-WH_MINHOOK)*2],ax
	    je	    ssm030		    ; Nope, continue

	    ; Call JournalRecord(HC_ACTION, FALSE, lpMsg);
	    push    HC_ACTION
	    push    ax
	    pushd   lpMsg
	    mov     bx,WH_JOURNALRECORD
	    call    CallHookBX

ssm030:
	    mov     bx,idSysPeek	    ; BX = idSysPeek

	    push    ds			    ; Preserve DS

	    ; Set DS and ES to hqSysQueue.
assumes es,INTDS
	    mov     ax,_INTDS
	    mov     es,ax
	    mov     ds,es:[hqSysQueue]

assumes ds,NOTHING
assumes es,NOTHING
	    push    ds			    ; es = ds = INTDS
	    pop     es

	    ; Delete the message we are peeking at.
	    call    DelQEntry
	    pop     ds			    ; Restore DS

ssm040:
	    les     bx,lpMsg		    ; ES:BX = lpMsg
assumes     ds,DATA
assumes     es,NOTHING

	    mov     cx,es:[bx]		    ; CX = message

	    ; KEY or SYSKEY message?  Yup, skip.
	    cmp     cx,WM_KEYUP
	    je	    ssm200
	    cmp     cx,WM_KEYDOWN
	    je	    ssm200
	    cmp     cx,WM_SYSKEYUP
	    je	    ssm200
	    cmp     cx,WM_SYSKEYDOWN
	    je	    ssm200

	    ; MOUSEMOVE or QUEUESYNC?  Yup, no state change.
	    cmp     cx,WM_MOUSEMOVE
            je      ssm111
	    cmp     cx,WM_QUEUESYNC
            je      ssm111

	    ; Is this a LBUTTON message?
	    mov     ax,VK_LBUTTON
	    cmp     cl,LOW WM_RBUTTONDOWN
	    jl	    ssm110		    ; Yup, AX = VK_LBUTTON

	    ; Is this a RBUTTON message?
	    mov     ax,VK_RBUTTON
	    cmp     cl,LOW WM_RBUTTONDBLCLK
	    jle     ssm110		    ; Yup, AX = VK_RBUTTON
	    mov     ax,VK_MBUTTON	    ; Nope, AX = VK_MBUTTON

ssm110:
	    ; Is this a BUTTONUP or BUTTONDOWN message?
            cmp     cl,LOW WM_RBUTTONUP
	    je	    ssm300
	    cmp     cl,LOW WM_LBUTTONUP
	    je	    ssm300
	    cmp     cl,LOW WM_MBUTTONUP
	    je	    ssm300
	    mov     ah,80h		    ; BUTTONDOWN, set 80 bit in AX
	    jmps    ssm300

ssm111:     jmps    ssm900

ssm200:
	    ; Is this a KEYUP or KEYDOWN message?
	    xor     ah,ah
	    test    cl,1
	    jnz     ssm210		    ; KEYUP, skip
	    mov     ah,80h		    ; KEYDOWN, set 80 bit in AX
ssm210:
	    mov     al,es:[bx+2]	    ; AL = virtual key code


ssm300:

            ; If we are not removing events, don't change the rgbKeyState
            ; table.  This is to prevent incorrect previous key state
            ; bit information on WM_KEYDOWN messages when PeekMessage
            ; with the no-remove option is used.
            cmp     fRemove,0
            je      sm201

	    ; Get the key state corresponding to AX.
	    xor     bx,bx
	    mov     bl,al
	    add     bx,dataOffset rgbKeyState
	    mov     al,[bx]		    ; AL = rgbKeyState[AL]

	    ; Strip off the toggle state.
	    and     al,01h

	    ; Set the up/down state.  Skip if no state change.
	    or	    al,ah
	    jns     sm200

	    ; Is this key already down?
	    and     ah,[bx]
	    js	    sm200		    ; Yup, don't toggle

	    ; Flip toggle bit.
	    xor     al,1

sm200:
	    ; Store the new state in rgbKeyState[].
	    mov     [bx],al

	    sub     bx,dataOffset rgbKeyState
	    xmov    ax,bx		    ; AX = KeyState index

sm201:
if 0
            cmp     fRemove,0
            je      ssmexit

	    xor     bh,bh
	    mov     bl,cKeySkip 	    ; BX = cKeySkip

	    ; Does cKeySkip point to the current key?
	    cmp     al,[rgbKeySkip+bx]
	    je	    ssm800		    ; Yup, skip
	    mov     bl,0FFh		    ; Nope, set BL to FALSE
ssm800:
	    inc     bl			    ; Set BL to TRUE
	    mov     byte ptr cKeySkip,bl
	    cmp     bl,CSKIP
	    jl	    ssm900
	    mov     byte ptr cKeySkip,0     ; Clear cKeySkip

	    ; Are we in a Hard SysModal message box?
	    cmp     [fMessageBox],0
	    jne     ssm900		    ; Nope, skip
	    call    SkipSM2		    ; Yup, call SkipSM2()
endif

ssm900:
	    ; Is fRemove set to FALSE?
            cmp     fRemove,0
            je      ssmexit                 ; Yup, don't clear idSysPeek
	    mov     idSysPeek,NULL	    ; Clear idSysPeek
ssmexit:
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  EnableHardwareInput() -						    *
;*									    *
;*--------------------------------------------------------------------------*

; BOOL EnableHardwareInput(fEnable)
; BOOL fEnable;

LabelFP <PUBLIC, EnableHardwareInput>
	pop	bx
	pop	dx
	pop	ax	    ; ax = fEnable
	push	dx
	push	bx
	mov	bx,_INTDS
	mov	es,bx
assumes es,INTDS
	xchg	ax,es:[fEnableInput]
assumes es,NOTHING
	retf


;*--------------------------------------------------------------------------*
;*									    *
;*  GetKeyState() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, GetKeyState>
	    pop     ax
	    pop     dx
	    pop     bx		    ; bx = virtual key code
	    push    dx
	    push    ax

	    UserDStoES
assumes es,DATA
	    xor     bh,bh
	    mov     al,es:[bx].rgbKeyState  ; AX = rgbKeyState[BL]
	    cbw
	    retf

assumes es,NOTHING

;*--------------------------------------------------------------------------*
;*									    *
;*  GetAsyncKeyState() -						    *
;*									    *
;*--------------------------------------------------------------------------*

; GetAsyncKeyState(vkey)
; MSB set if key down.
; LSB set if key has gone down since last time GetAsyncKeyState was called.

LabelFP <PUBLIC, GetAsyncKeyState>

	pop	bx			; Pop off FAR return into BX:DX
	pop	dx
	pop	ax			; AX = vKey
	xor	ah,ah			;    vkey is a byte value
	push	dx			; Restore the FAR return
	push	bx

	call	CalcBitPos		; BX = byte index
	mov	cx,ax			; CL = down bit, CH = read bit

assumes es,INTDS
	mov	ax,_INTDS
	mov	es,ax
	mov	dl,byte ptr es:[rgbAsyncKeyState+bx] ; DL = AsyncKeyState

	xor	ax,ax

	; Is the key down?
	and	cl,dl
	jz	gak100
	mov	ah,80h
gak100:
	and	dl,ch			; Don't destroy CH
	jz	gak200
	inc	al
gak200:
	not	ch
	and	byte ptr es:[rgbAsyncKeyState+bx],ch ; Clear read bit
assumes es,NOTHING
	retf


;*--------------------------------------------------------------------------*
;*									    *
;*  CalcBitPos() - converts Virtual keycode in AX to --			    *
;*									    *
;* 	Returns:	BX: offset to rgbAsyncKeyState[]		    *
;*			AL: mask for on/off bit in selected byte.	    *
;*			AH: mask for fOnSinceLastRead in selected byte.	    *
;*									    *
;*--------------------------------------------------------------------------*

BitMasks label word
	dw	0201h			; low byte is on/off mask
	dw	0804h			; high byte is fOnSince... mask
	dw	2010h
	dw	8040h


LabelNP <PUBLIC, CalcBitPos>

					; (remember -- AX is 0!)
	            			; 'divide' by 4
	ror	ax,2			; AL is index, AH has remainder bits
	mov	cl,al			; save index
	xor	bl,bl			; change 'remainder' bits into
	mov	bh,ah			; index to bitMasks[].
					; by now, BL is 0, and BH is
	rol	bx,3			; 2 * 'remainder' of divide -- swap!

	mov	ax,cs:bitmasks[bx]	; AH and AL contain bitmasks

	mov	bl,cl			; BX contains index.
	ret


;*--------------------------------------------------------------------------*
;*									    *
;*  GetKeyboardState() -						    *
;*									    *
;*--------------------------------------------------------------------------*

; int GetKeyboardState(lpbStateTable)
; BYTE FAR *lpbStateTable;

LabelFP <PUBLIC, IGetKeyboardState>
	xor	cx,cx			; Clear CX
	EatTwoBytes
	errn$	ISetKeyboardState


;*--------------------------------------------------------------------------*
;*									    *
;*  SetKeyboardState() -						    *
;*									    *
;*--------------------------------------------------------------------------*

; int SetKeyboardState(lpbStateTable)
; BYTE FAR *lpbStateTable;

LabelFP <PUBLIC, ISetKeyboardState>
	mov	cl,TRUE 		; Set CX
	errn$	SetGetKbdState


;*--------------------------------------------------------------------------*
;*									    *
;*  SetGetKbdState() -							    *
;*									    *
;*--------------------------------------------------------------------------*

cProc SetGetKbdState, <FAR, PUBLIC, LOADDS>,<si,di>
ParmD lpStateTable
LocalW pStateLocal
cBegin

	les	di,lpStateTable
	lea	si,rgbKeyState
	push	ds
	push	si
	push	cx

	; Is this a Get or Set?
	jcxz	sgks100 		; Get, skip

	xchg	si,di			; Set, swap Source and Dest ptrs
	push	ds
	push	es
	pop	ds
	pop	es
sgks100:
	EnterCrit
	mov	cx,128			; Copy 256 bytes (128 words)
	cld
	rep movsw
	LeaveCrit

	pop	cx			; get cx back
	pop	si
	pop	ds
	jcxz	sgks200 		; only set LED's if a set

; We need to update the state of the keyboard LED's.  We do this by calling
; ToAscii (in the keyboard driver) with some special parameters.
	xor	ax,ax
	push	ax			; VirtKey = 0
	push	ax			; ScanCode = 0 (ignored)
	lea	si,rgbKeyState
	push	ds
	push	si			; rgbKeyState
	lea	bx,pStateLocal
	push	ss
	push	bx			; push addr of translate buffer
	push	ax			; KeyFlags (ignored)
	call	ToAscii
sgks200:


cEnd

;===========================================================================
;
; DWORD FAR GetQueueStatus(WORD flags)
;
; Returns: LOWORD(result) = change bits
;	   HIWORD(result) = wake bits
;
; Change bits are cleared upon return.
;
LabelVDO GetQueueStatus
	pop	ax
	pop	dx

	pop	cx		; cx = flags
	and	cx,QS_ALLINPUT or QS_SENDMESSAGE

	push	dx
	push	ax

	call	HqCur2ES
        xor     dx,dx		; zero dx in case no msg queue yet
        mov     ax,es
        or      ax,ax
        jz      GQS_exit
;
; What we want to do here is test-and-set the changebits selected by cx.
; We want to do this atomically without using CLI/STI, since those instructions
; take a very long time to execute in enhanced mode (300 clocks apiece!)
;
; The strategy is to clear all of changebits, then OR back in the bits we
; aren't interested in.
;
	mov	dx,es:[qWakeBits]
	and	dx,cx

        xor     bx,bx
        xchg    bx,es:[qChangeBits]
        mov     ax,bx
        and     ax,cx

        not     cx                  ; calc mask of bits we're not interested in
        and     bx,cx               ; isolate them
        or      es:[qChangeBits],bx ; and or them back in.

GQS_exit:
	retf

;*--------------------------------------------------------------------------*
;*									    *
;*  BOOL GetInputState()						    *
;*									    *
;*--------------------------------------------------------------------------*

; Get the current input state for mouse buttons or keys.

LabelFP <PUBLIC, GetInputState>


; DOCUMENTATION BUG: the docs say this function returns TRUE if any
; timer events exists -- however, that's not what the code checks for!

	mov	ax,QS_ALLINPUT or QS_SENDMESSAGE
	push	ax
	wcall	IGetQueueStatus
	and	ax,QS_MOUSEBUTTON or QS_KEY
	retf

;*--------------------------------------------------------------------------*
;*									    *
;*  FARPROC SetEventHook(FARPROC pfn) - Set interrupt-level event hook	    *
;*  Returns previous value of hook in DX:AX.				    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, ISetEventHook>
;ParmD lpfnHook
	pop	bx
	pop	cx

	pop	ax	    ; dx:ax == lpfnHook
	pop	dx

	push	cx
	push	bx

	mov	cx,_INTDS
	mov	es,cx
assumes es,INTDS
	cli		; Disable interrupts while diddling hwEventHook
	xchg	ax,word ptr es:[hwEventHook]
	xchg	dx,word ptr es:[hwEventHook+2]
	sti
	retf
assumes es,NOTHING

ifdef DISABLE

;===========================================================================
;
; BOOL SetHotKeyHook(FARPROC pfn, HANDLE hmodule, BOOL fHook)
;
cProc	ISetHotKeyHook,<PUBLIC, FAR, LOADDS>
ParmD	pfn
ParmW	hmodule
ParmW	fHook
cBegin
	cli			; disable interrupts

	mov	cx,off_pfn
	mov	dx,seg_pfn

	mov	ax,_INTDS
	mov	es,ax
	assumes es,_INTDS

	xor	ax,ax		; assume FALSE return

	cmp	fHook,ax	; fHook == FALSE?
	jz	shkunhook	; yes: go unhook.

	mov	bx,es:cHotKeyHooks ; If no room in table, return FALSE
	cmp	bx,CHOTKEYHOOKMAX
ifdef DEBUG
	jge	shktoomany
else
	jge	shkexit
endif
	mov	ax,bx
	add	bx,bx		; bx = bx * sizeof
	add	bx,ax
	add	bx,bx
	errnz	<(size HOTKEYHOOK)-6>

	add	bx,offset rghkhHotKeyHooks
	mov	ax,hmodule

	mov	word ptr es:[bx].hkhPfn,cx
	mov	word ptr es:[bx].hkhPfn+2,dx
	mov	es:[bx].hkhHmodule,ax

	inc	es:cHotKeyHooks
	jmps	shktrue 	; return TRUE

shkunhook:
	mov	ax,cx		; dx:ax == lpfn
	mov	cx,es:cHotKeyHooks  ; If no entries in table, just return.
ifdef DEBUG
	jcxz	shkbadpfn
else
	jcxz	shkerror
endif
	lea	bx,rghkhHotKeyHooks
ueh100:
	cmp	word ptr es:[bx].hkhPfn,ax  ; function addrs match?
	jnz	ueh150
	cmp	word ptr es:[bx].hkhPfn+2,dx
	jz	ueh200
ueh150:
	add	bx,size HOTKEYHOOK ; advance to next
	loop	ueh100		; and try again.
ifdef DEBUG
	jmps	shkbadpfn	; Can't find function: invalid function ptr
endif
shkerror:
	xor	ax,ax		; return FALSE
	jmps	shkexit
ueh200:
	jcxz	shktrue 	; if at end, skip.
ueh210:
	; Copy remaining entries down...
	mov	ax,word ptr es:[bx+size HOTKEYHOOK].hkhPfn
	mov	word ptr es:[bx].hkhPfn,ax
	mov	ax,word ptr es:[bx+size HOTKEYHOOK].hkhPfn+2
	mov	word ptr es:[bx].hkhPfn+2,ax
	mov	ax,es:[bx+size HOTKEYHOOK].hkhHmodule
	mov	es:[bx].hkhHmodule,ax
	add	bx,size HOTKEYHOOK
	loop	ueh210
ueh300:
	dec	es:cHotKeyHooks ; decrement hook count
shktrue:
	mov	ax,TRUE
shkexit:
	sti			; re-enable interrupts

	assumes es,NOTHING
cEnd

ifdef DEBUG

shktoomany:
        DebugErr    DBF_ERROR,"Too many hooks"
	jmps	shkerror
shkbadpfn:
        DebugErr    DBF_ERROR,"Invalid Hook Proc Addr"
	jmp	shkerror
endif

;===============================================================
;
; void UnhookHotKeyHooks(HANDLE hmodule)
;
LabelNP <PUBLIC, UnhookHotKeyHooks>
	    pop     ax
	    pop     dx
	    push    ax

	    mov     ax,_INTDS
	    mov     es,ax
	    assumes es,_INTDS

	    lea     bx,rghkhHotKeyHooks
	    xor     cx,cx
	    jmps    uhkh250
uhkh100:
	    cmp     dx,es:[bx].hkhHmodule ; module handles match?
	    jnz     uhkh200

	    push    es
	    push    bx
	    push    cx
	    push    dx

	    pushd   es:[bx].hkhPfn	; SetHotKeyHook(phkh->pfn, hmod, FALSE);
	    push    dx
	    xor     ax,ax
	    push    ax
	    call    ISetHotKeyHook

	    pop     dx
	    pop     cx
	    pop     bx
	    pop     es
	    jmps    uhkh250		; don't advance pointer or count!
uhkh200:
	    add     bx,size HOTKEYHOOK
	    inc     cx
uhkh250:
	    cmp     cx,es:cHotKeyHooks
	    jl	    uhkh100

	    assumes es,NOTHING
	    ret

;===============================================================
;
; BOOL PostHotKeyEvent(HANDLE hTask)
;
LabelFP     <PUBLIC, IPostHotKeyEvent>
	    pop     ax
	    pop     dx

	    pop     bx		    ; bx = hTask

	    push    dx
	    push    ax

	    push    bx		    ; map task to an HQ
	    call    HqFromTask
	    or	    ax,ax	    ; if invalid, return ERROR.
ifdef DEBUG
	    jnz     phke100
            DebugErr    DBF_ERROR,"Invalid task handle"
	    jmps    phkeexit
phke100:
else
	    jz	    phkeexit
endif
	    mov     es,ax	    ; es = hq
	    mov     ax,QS_HOTKEYEVENT
	    call    SetWakeBit2     ; "post" WM_HOTKEYEVENT

	    mov     ax,TRUE
phkeexit:
	    retf

endif	;DISABLE

sEnd TEXT

end
