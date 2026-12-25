
NO LONGER USED

;****************************************************************************
;*									    *
;*  WINSEM.ASM -							    *
;*									    *
;*	Windows Semaphore Routines					    *
;*									    *
;****************************************************************************

NOTIMER equ 1

include user.inc

ExternFP <CreateSystemTimer>
ExternFP <DestroySystemTimer>
ExternFP <WaitEvent>
ExternFP <PostEvent>

createSeg _%SEGNAME, %SEGNAME, byte, public, CODE

assumes cs,%SEGNAME
assumes ds,DATA

sBegin %SEGNAME

ExternNP <UnlinkQ>
ExternNP <HqCur2DS>
ExternNP <HqCur2ES>


;*--------------------------------------------------------------------------*
;*									    *
;*  DosSemWait() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Set up a semaphore and wait on it.

; Returns 1 on timeout.
; Returns 0 if semaphore is cleared.

cProc DosSemWait, <FAR, PUBLIC>,<SI>

ParmD lpsem
ParmD msecsTimeout

cBegin
	    xor     ax,ax		    ; Zero AX

	    ; Is this semaphore already clear?
	    les     bx,lpsem		    ; ES:BX = lpSem
	    cmp     word ptr es:[bx],ax
	    jz	    dceExit		    ; Yup, just exit

ifndef NOTIMER
	    ; Does msecsTimeout == 0?
	    mov     ax,off_msecsTimeout
	    mov     dx,seg_msecsTimeout
	    mov     cx,ax
	    or	    cx,dx
	    jz	    dceExit		    ; Yup, just exit
endif

	    ; Set the semaphore wait flag.
	    call    HqCur2ES		    ; ES = hqCurrent
	    mov     si,es		    ; SI = hqCurrent
	    or	    es:[qFlags],QF_SEMWAIT

ifndef NOTIMER
	    ; If msecsTimeout == -1, do not timeout.
	    mov     cx,ax
	    and     cx,dx
	    inc     cx
	    jz	    dce50

	    ; Create a timer which will clear the semaphore's wait flag.
	    call    CreateSemTimer
endif

dce50:
	    les     bx,lpsem
	    inc     bx
	    inc     bx			    ; ES:BX = lpSem.hqList

	    EnterCrit
	    push    ds			    ; Preserve DS

	    mov     ds,si
assumes ds,NOTHING
	    mov     ax,es:[bx]
	    mov     ds:[qHqSemNext],ax	    ; Link in HQ waiting
	    mov     es:[bx],ds

	    pop     ds			    ; Restore DS
	    LeaveCrit

dce100:
	    ; Here the current task spins until either hq.flags & QF_SEMWAIT == 0 (because
	    ; of a timer), or the dependent semaphore is cleared.

	    ; Is the semaphore cleared?
	    les     bx,lpsem
	    mov     ax,word ptr es:[bx]
	    or	    al,al
	    jz	    dce200		    ; Yup, exit

ifndef NOTIMER
	    ; Has the semaphore timed out?
	    mov     es,si		    ; ES = hqCurrent
	    mov     ax,es:[qFlags]	    ; AX = hqCurrent.qFlags

	    and     ax,QF_SEMWAIT	    ; Get the SEM_WAIT flag
	    xor     ax,QF_SEMWAIT	    ; Is it clear?
	    jnz     dce200		    ; Yup, return 1
else
	    xor     ax,ax
endif
	    push    ax			    ; NOTE: AX = 0 at this point
	    call    WaitEvent		    ; Wait on the current thread
	    jmps    dce100

dce200:
	    ; Now unlink this guy from the wake list.
	    push    ax			    ; Preserve AX (the return value)

	    les     bx,lpsem		    ; ES:BX = lpSem
	    inc     bx
	    inc     bx			    ; ES:BX = lpSem.hqStart
	    push    es
	    push    bx
	    push    si
	    mov     ax,qHqSemNext
	    push    ax
	    call    UnlinkQ

	    pop     ax			    ; Restore the return value

dceExit:
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  DosSemClear() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Clear the semaphore.
; Note: The order in which apps wait on semaphores will not necessarily
;       be the order in which they start up once the semaphore is cleared.

LabelFP <PUBLIC, DosSemClear>
	    xor     cx,cx
	    EatTwoBytes
	    errn$ DosSemSet


;*--------------------------------------------------------------------------*
;*									    *
;*  DosSemSet() -							    *
;*									    *
;*--------------------------------------------------------------------------*

LabelFP <PUBLIC, DosSemSet>
	    mov     cl,1

	    pop     ax			    ; pop return addr
	    pop     dx
	    pop     bx			    ; get lpsem into es:bx
	    pop     es
	    push    dx
	    push    ax
	    mov     es:[bx],cx		    ; store flag
	    jcxz    dss100		    ; if clear, go wake up dependent guys
	    retf			    ; else just return
dss100:
	    errn$   DosSemWake		    ; Fall thru & wake everyone


;*--------------------------------------------------------------------------*
;*									    *
;*  DosSemWake() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Wakes all guys waiting on the lpsem semaphore.
;
; Called with lpsem to semaphore in ES:BX

LabelFP <PUBLIC, DosSemWake>
	    push    word ptr es:[bx+2]	    ; Get the first hq on list
dsw100:
	    pop     cx
	    jcxz    dswExit
	    mov     es,cx

	    push    es:[qHqSemNext]	    ; Save the next one for next time

	    push    es:[qHTask]
	    call    PostEvent		    ; wake this guy up.
	    jmps    dsw100

dswExit:
	    retf

ifndef NOTIMER
;*--------------------------------------------------------------------------*
;*									    *
;*  TimerProc() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; 5 timers for timed semaphores. If more that 5 timed semaphores are entered
; at once, the system will RIP. When the timer expires, hq.flags & QF_SEMWAIT
; gets cleared, the task gets awakened, and next time the task is scheduled
; it'll leave DosSemWait.

hqTimer         dw  0,      0,      0,      0,      0
rghTimer        dw  0,      0,      0,      0,      0
rglpfnTimers    dd  Timer0, Timer1, Timer2, Timer3, Timer4

LabelFP <PUBLIC, Timer0>
	    mov     cl,0
	    EatTwoBytes

LabelFP <PUBLIC, Timer1>
	    mov     cl,2
	    EatTwoBytes

LabelFP <PUBLIC, Timer2>
	    mov     cl,4
	    EatTwoBytes

LabelFP <PUBLIC, Timer3>
	    mov     cl,6
	    EatTwoBytes

LabelFP <PUBLIC, Timer4>
	    mov     cl,8
	    EatTwoBytes

LabelFP <PUBLIC, TimerProc>
	    mov     bl,cl
	    xor     bh,bh		    ; bx now has the timer # * 2.

	    push    bx			    ; save timer # * 2.

ifndef userhimem
	    push    cs:[rghTimer+bx]
else
            push    ds
            mov	    ax, _INTDS
            mov     ds,ax
assumes ds,INTDS
            mov     ax,fffedelta
            pop     ds
assumes ds,DATA
            add     bx,ax
            push    cs:[rghTimer+bx]
endif
	    call    DestroySystemTimer	    ; Destroy this timer.

	    pop     bx			    ; restore timer # * 2.

	    xor     ax,ax
	    xchg    ax,cs:[hqTimer+bx]	    ; zero out hq that owned timer.
	    or	    ax,ax
	    jz	    tp100
	    mov     es,ax
	    and     es:[qFlags],NOT QF_SEMWAIT ; Clear hq's Wait flag.

	    push    es:[qHTask] 	    ; Wake this thread.
	    call    PostEvent
tp100:
	    retf

endif

ifndef NOTIMER
;*--------------------------------------------------------------------------*
;*									    *
;*  CreateSemTimer() -							    *
;*									    *
;*--------------------------------------------------------------------------*

; Create a timed semaphore.
;   Timer count in DX:AX

LabelNP <PUBLIC, CreateSemTimer>
	    push    ds
	    push    di

	    call    HqCur2DS		    ; ds = hqCurrent.

	    push    ax			    ; save msecsTimout
	    push    dx

	    xor     ax,ax		    ; look for an open timer.
	    mov     cx,5
	    push    cs
	    pop     es
	    mov     di,FFFEOffset rghTimer-2
	    std
	    repnz   scasw
	    cld 			    ; Some code assumes cld.
	    jz	    st100		    ; if can't find an open timer, RIP.

	    RIP_FATAL -5		    ; Random RIP

st100:
	    inc     di			    ; Get back to the timer we found.
	    inc     di
	    mov     es:[di],ds		    ; store away hq.
;
; Now set the system timer, and save away the timer handle.
;
	    mov     bx,cx
	    add     bx,bx		    ; mult by two

	    pop     dx			    ; get back msecsTimeout
	    pop     ax

	    push    bx			    ; push timer # * 2

;;;	    push    dx			    ; push msecsTimeout
	    push    ax			    ; (only a word!)

	    add     bx,bx		    ; push the lpfn.
	    push    word ptr cs:[rglpfnTimers+bx+2]
	    push    word ptr cs:[rglpfnTimers+bx]

	    call    CreateSystemTimer

	    pop     bx
	    mov     cs:[rghTimer+bx],ax     ; save away the timer handle.

	    pop     di			    ; restore di.
	    pop     ds			    ; restore DS.
	    ret
endif


sEnd %SEGNAME

end
