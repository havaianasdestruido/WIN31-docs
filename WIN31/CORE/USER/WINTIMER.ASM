title   Timer - Windows timer stuff

	include user.inc

assumes cs,TEXT

sBegin	TEXT

ExternNP        <WakeSomeone>
ExternNP        <SetWakeBit2>
ExternNP        <WriteMessage>
ExternNP        <CheckHwndFilter2, CheckMsgFilter2>
ExternNP	<HqCur2ES, HqCur2DS>
ExternFP	<HqCurrent>
ExternFP        <CreateSystemTimer, DestroySystemTimer, GetSystemMsecCount>
ExternFP        <_lwrite>

;============================================================================
;
; DWORD GetTickCount() - Returns current system time, in timer ticks
;
LabelFP <PUBLIC, GetCurrentTime>
LabelFP <PUBLIC, GetTickCount>
        jmp     GetSystemMsecCount      ; get msec count from system.drv

;;;;;;;;;;;;;;;;;;;;;;;;;;  START OF SPECIFICATION  ;;;;;;;;;;;;;;;;;;;;;;;;;;;
COMMENT $   LOCAL

ScanTimers() - process timer notifications.

LINKAGE:    LOCAL PLM
ENTRY:      nothing.
EXIT:
EFFECTS:    ES, AX, BX, CX, DX.
INTERNAL:   ResetTimer, StopTimer
EXTERNAL:
WARNINGS:
REVISION HISTORY:
        SRL 4/20 - Created.

IMPLEMENTATION:
        dtInterrupt = time since the last timer notification.
        Loop (through all the timers set by applications) {
            /* Add dtSysTimer to the timers current tick count */
            timer.count += dtInterrupt;

            /* If the count is >= the timer rate, it needs to go off,
               otherwise remember how many ticks before this timer
               goes off. The next system timer needs to be set to the
               min of all these differences. */
            dtNext = timer.rate - timer.count;

            /* the timer has gone off if dtNext is less than or equal to
               zero (the count is greater than the rate) */
            if (dtNext <= 0) {
                Mark the timer as ready.
                dtNext = timer.rate;
            }

            /* remember the smallest dtNext */
            if (dtNext < dtSmallest)
                dtSmallest = dtNext;
        }

        /* Make a new timer set to go off in dtSmallest timer ticks. If
           dtSmallest == dtInterrupt, we don't need to set the timer */

        if (dtSysTimer != dtSmallest) {
             StopTimer();
             StartTimer(dtSmallest);
        }
$
;;;;;;;;;;;;;;;;;;;;;;;;;;  END OF SPECIFICATION  ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

;==========================================================================
;
; Timer interrupt procedure
;
LabelFP <PUBLIC, TimerInterrupt>
        push    ds
        push    ax
        mov     ax,_INTDS
        mov     ds,ax
        pop     ax
assumes ds,INTDS
        cmp     [fInScanTimers],0
        jnz     tint100
        xor     bx,bx                   ; fSettingTimer = FALSE
        mov     cx,0f000h               ; use max f000
        call    ScanTimers
tint100:
assumes ds,DATA
        pop     ds
        retf

;==========================================================================
;
; ScanTimers(), ScanTimers2()
;
; Scan timer table and determine when (and if) the system timer should go off
; next.
;
; Parameters:
;   bx = TRUE if we're setting a timer, FALSE if from interrupt or killing
;   cx = Maximum timer rate (0f000h), or rate of timer about to be set
;   ax,dx = Reference time to sync to (ScanTimers2() only)
;
; Note that we generally use 0f000h as the maximum system timer value.
; In DOS5, we won't necessarily recieve the "interrupt" when the timer
; goes off; it may be delayed awhile due to scheduler latency.  So this way,
; we leave a 0fffh millisecond "slop".  This isn't necessarily a big problem
; or anything, but it doesn't hurt.
;
LabelNP <PUBLIC, ScanTimers>
        push    bx                      ; save input parameters
        push    cx
        call    GetSystemMsecCount      ; get current time in ax:dx
        pop     cx
        pop     bx

LabelNP <PUBLIC, ScanTimers2>
        push    ds
        push    es
        push    si
        push    di                      ; Save these registers.

        push    ax
        mov     ax,_INTDS
        mov     ds,ax
        pop     ax
assumes ds,INTDS

        inc     [fInScanTimers]         ; flag that we're inside this routine

        sub     ax,word ptr [tSysTimer] ; calc dt since last scan
        sbb     dx,word ptr [tSysTimer+2]
        add     word ptr [tSysTimer],ax ; now advance tSysTimer
        adc     word ptr [tSysTimer+2],dx

        or      dx,dx                   ; if > 64k, pin at 0xffff
        jz      sct100
        mov     ax,0ffffh
sct100:
        push    bx                      ; save fSettingTimer

        mov     di,ax                   ; di = dtInterrupt
        mov     si,cx                   ; set initial max time
        xor     dx,dx                   ; zero active timer count

        mov     bx,[TimerTableMax]      ; Loop through all the timers
ti100:
        cmp     bx,OFFSET TimerTable  ; and see if they've gone off.
        jz      ti300
ti200:
        sub     bx,size TIMER
;
; Calculate time till this timer goes off:
; count - dtInterrupt
;
        mov     cx,[bx].tmrRate         ; if rate == 0, then disabled
        jcxz    ti100

        sub     [bx].tmrCount,di        ; cx = count - dtC
        ja      ti250                   ; if not ready, continue
;
; Timer has gone off.
;
        mov     [bx].tmrCount,cx        ; reset count to rate
        cmp     byte ptr [bx].tmrReady,0 ; has timer already gone off?
        jz      ti225

; A race condition exists where we can get a timer that is ready but the
; wake bit clear.  Rather than spend ANOTHER 2 days trying to find the
; problem, we simply make sure the QS_TIMER bit is set.

        mov     es,[bx].tmrHq
        jmps    ti226

ti225:
        mov     es,[bx].tmrHq
        inc     es:[qCTimersReady]      ; inc the HQ's timer count.
        inc     byte ptr [bx].tmrReady  ; Mark the timer as ready.
ti226:
	mov	ax,QS_TIMER
        push    bx                      ; Save timer pointer
        push    dx                      ; and active timer count
	call	SetWakeBit2		; Set the HQ's QS_TIMER wake bit.
        pop     dx
        pop     bx
ti250:
        mov     ax,[bx].tmrCount
ti275:
        inc     dx                      ; inc active timer count
        cmp     ax,si                   ; Is this dt smaller than the current
        jae     ti100                   ; smallest?
        xchg    ax,si                   ; yes - update min
        jmps    ti100
;
; Handle journal DT
;
ti300:
        mov     ax,word ptr [dtJournal] ; Keep low word in ax for later.
        mov     bx,word ptr [dtJournal+2]
        mov     cx,bx
        or      cx,ax
        jz      ti400

        sub     ax,di                   ; subtract off dt
        sbb     bx,0
        jl      ti350                   ; if it goes negative, set to 0
ti320:
;
; The following hack is to account for the fact that the system time does
; not monotonically increase if the tick rate is not an exact multiple of
; a millisecond.  So if we're within a few milliseconds, we assume we've
; timed out.  A better idea would be to compare it to 1/2 the timer resolution,
; rather than the constant 5.
;
        jnz     ti355                   ; > 64K?
        cmp     ax,5                    ; if we're within 5 msecs, time out.
        ja      ti355
ti350:
        xor     ax,ax                   ; timeout: set to 0.
        xor     bx,bx
ti355:
        mov     word ptr [dtJournal],ax
        mov     word ptr [dtJournal+2],bx

        or      bx,ax                   ; are we done?
        jnz     ti360                   ; no - go adjust dt.

        mov     cx,msgJournal           ; Journal event has timed out. Using
        push    dx                      ; save active timer count
        call    WakeSomeone             ; the journal message, go wake
        pop     dx
        jmps    ti400
ti360:
        inc     dx                      ; inc active timer count
        cmp     ax,si                   ; see if delta is smaller
        jae     ti400
        mov     si,ax
ti400:
        pop     cx                      ; cx = fSettingTimer
        or      dx,dx                   ; any active timers?
        jnz     ti450
        jcxz    ti500                   ; if !fSettingTimer, stop timer
ti450:                                  ; otherwise, kill the timer.
        cmp     hSysTimer,NULL          ; any timer in effect?
        jz      ti460                   ; nope: start one.
        cmp     si,dtSysTimer           ; same rate as one currently in use?
        jz      tiexit                  ; yes - nothing to do.
ti460:
        call    StopTimer               ; shut down any existing timer

        push    si                      ; CreateSystemTimer(dt, &TimerInterrupt)

	mov	ax,TEXTOffset TimerInterrupt

        push    cs
        push    ax
        call    CreateSystemTimer
        mov     dtSysTimer,si           ; store new timer dt
        mov     hSysTimer,ax            ; save handle
        jmps    tiexit

ti500:
        call    StopTimer

tiexit:
        dec     [fInScanTimers]
ifdef RPD
        call    DoProfile
endif
        pop     di
        pop     si
        pop     es
        pop     ds
        ret

assumes ds,DATA

;;;;;;;;;;;;;;;;;;;;;;;;;;  START OF SPECIFICATION  ;;;;;;;;;;;;;;;;;;;;;;;;;;;
COMMENT $   LOCAL

StopTimer - Destroy the current system timer.

LINKAGE:    LOCAL PLM

ENTRY:      none.

EXIT:       The system timer represented by hSysTimer will be destroyed.

EFFECTS:    ES, AX, BX, CX, DX.

INTERNAL:

EXTERNAL:   DestroySystemTimer.

WARNINGS:

REVISION HISTORY:
        SRL 4/20 - Created.

IMPLEMENTATION:
        if (hSysTimer != NULL) {
            DestroySystemtimer(hSysTimer);
            hSysTimer = NULL;
        }
$
;;;;;;;;;;;;;;;;;;;;;;;;;;  END OF SPECIFICATION  ;;;;;;;;;;;;;;;;;;;;;;;;;;;;;

;===========================================================================
;
; StopTimer() - ASSUMES DS = CODE.
;
LabelNP <PUBLIC, StopTimer>
assumes ds,INTDS
        mov     cx,hSysTimer            ; if hTimer == NULL, exit.
        jcxz    stm100
        push    cx
        call    DestroySystemTimer      ; Destroy this timer.
        xor     ax,ax
        mov     hSysTimer,ax            ; Zero out hTimer.
stm100:
        ret
assumes ds,DATA

;============================================================================
;
; DoTimer(hwndFilter, msgMin, msgMax) - called from Get/Peek Message. Post
; the timer that's ready for this guy into his HQ.
;
; ret = 2
; msgMax = 4
; msgMin = 6
; hwndFilter = 8
;
LabelNP <PUBLIC, DoTimer>
        push    si
        mov     si,sp
        push    di
        push    ds
        push    ax
        mov     ax,_INTDS
        mov     ds,ax
        pop     ax
ifdef RPD
        call    ProfWriteCheck
endif

assumes ds,INTDS
        call    HqCurrent
        mov     cx,ax                   ; cx = hqCurrent.
        mov     di,[TimerTableMax]      ; Loop to find a ready timer.
        xor     ax,ax                   ; Assume FALSE.
dtr100:
        cmp     di,OFFSET TimerTable    ; while ptimer != TimerTable
        jz      dtrExit
        sub     di,size TIMER

        cmp     cx,[di].tmrHq           ; See if it's our HQ and it's ready.
        jnz     dtr100
        cmp     [di].tmrReady,0
        jz      dtr100

        mov     bx,[di].tmrHwnd         ; See if our hwndFilters match.
        mov     cx,ss:[si+8]
        call    CheckHwndFilter2
        jz      dtrExit
;
; See if our message matches the filter.
;
        mov     ax,WM_TIMER
        cmp     byte ptr [di].tmrFSys,0 ; System Timer?
        jz      dtr150                  ; nope.
        add     al,WM_SYSTIMER-WM_TIMER
dtr150:
        mov     cx,ax                   ; move message to CX
;
; Post into application queue.
;
;
;   WriteMessage(hqCurrentShadow, tmrLpfn, tmrID, WM_TIMER, tmrHwnd));
;
        call    HqCurrent
        push    ax                      ; Save a copy.
        push    ax
        pushd   [di].tmrLpfn
        push    [di].tmrID
        push    cx
        push    [di].tmrHwnd
	xor	ax, ax			; dwExtraInfo is zero
	push	ax			; push dwExtraInfo
	push	ax
        call    WriteMessage

        EnterCrit

        dec     byte ptr [di].tmrReady  ; fReady = FALSE

        pop     ds                      ; Pop hqCurrent into DS.
        dec     ds:[qCTimersReady]      ; Dec cTimersReady and clear TIMER
        cmp     ds:[qCTimersReady],0    ; flag if no timers left.
        jnz     dtr200
	and	ds:[qWakeBits],NOT QS_TIMER
dtr200:
        LeaveCrit
        or      al,1                    ; True return.
dtrExit:
        pop     ds
assumes ds,DATA
        pop     di
        pop     si
        ret     6

;==========================================================================
;
; DWORD GetTimerResolution() - Returns time in microseconds per timer tick
;
LabelFP         <PUBLIC, GetTimerResolution>
        mov     ax,_INTDS
        mov     es,ax
assumes es,INTDS
        mov     ax,word ptr es:[timerInfo.tiResolution]
        mov     dx,word ptr es:[timerInfo.tiResolution+2]
assumes es,NOTHING
        retf

;==========================================================================
;
; WORD SetTimer(hwnd, ID, rate, lpfn)   - set a timer
;
LabelFP <PUBLIC, ISetTimer>
        xor     cx,cx
        jmps    SetTimer2

;==========================================================================
;
; WORD SetSystemTimer(HWND, ID, rate, lpfn)
;
;
LabelFP <PUBLIC, SetSystemTimer>
        mov     cx,TRUE
        errn$   SetTimer2

cProc	SetTimer2,<PUBLIC,FAR>,<si, di, DS>
ParmW   hwnd
ParmW   ID
ParmW   rate
ParmD   lpfn
cBegin
        cmp     rate,0                  ; 1.0 weirdness. if rate = 0
        jnz     st55                    ;
        inc     rate                    ; rate is set to 1.
st55:

        mov     si,cx                   ; save system flag in si
        call    HqCurrent
        push    ax                      ; save hqCurrent on stack.
        mov     cx,_INTDS
        mov     ds,cx
assumes ds,INTDS
        mov     cx,hwnd                 ; go find the timer
        mov     dx,ID			; dx = id
        call    FindTimer               ; see if timer already exists
        jz      st200                   ; nope, continue

        EnterCrit

        cmp     byte ptr [bx].tmrReady,0  ; was it about to go off?
        jz      st60                    ; no, go reset timer
        mov     es,[bx].tmrHq           ; yes- adjust ready count.
        dec     es:[qCTimersReady]

st60:
        LeaveCrit

        jmps    st400                   ; go reset timer

st200:
        xor     ax,ax                   ; search TimerTable for free entry

        mov     bx,(OFFSET TimerTable) - size TIMER

st220:
        add     bx,size TIMER
        or      si,si                   ; system timer?
        jne     st224                   ; yes.
        cmp     bx,(OFFSET TimerTable) + (CPUBLICTIMERS * size TIMER)
        jmps    st226
st224:
        cmp     bx,(OFFSET TimerTable) + (CTIMERSMAX * size TIMER)
st226:
        jb      st230                   ; at end yet?
        pop     cx                      ; pop off saved hq
        jmps    stexit                  ; and go return NULL

st230:
        cmp     [bx].tmrRate,ax         ; if rate == 0, then entry is free
        jnz     st220
;
; Calculate the ID to store in dx:
; If hwnd == 0, use ptimer; otherwise, use ID parameter
;
        or      cx,cx                   ; if hwnd != 0, use ID parameter
        jnz     st400
        mov     dx,bx                   ; otherwise id == ptimer
st400:
        mov     di,bx                   ; point at table entry to use
        push    ds                      ; set up for stosw
        pop     es

        push    dx                      ; save ID & hwnd
        push    cx
        push    bx                      ; and return value

        mov     cx,rate
        mov     bl,TRUE                 ; fSettingTimer = TRUE
        call    ScanTimers              ; go scan & reset system timer

        pop     bx
        pop     cx                      ; restore ID & hwnd
        pop     dx

assumes es,INTDS
        pop     ax                      ; pop off current hq
        stosw                           ; store tmrHq
        errnz   tmrHq-0
        mov     ax,cx                   ; store hwnd
        stosw
        errnz   tmrHwnd-2
        mov     ax,dx                   ; store ID
        stosw
        errnz   tmrID-4
        mov     cx,rate                 ; get rate around in cx.
        mov     ax,cx
        stosw                           ; store Count.
        errnz   tmrCount-6
        stosw                           ; store Rate.
        errnz   tmrRate-8
        mov     ax,si
        stosw
        errnz   tmrFSys-10
        errnz   tmrReady-11
        mov     ax,off_lpfn             ; store procedure pointer
        stosw
        mov     ax,seg_lpfn
        stosw
        errnz   tmrLpfn-12
        cmp     di,[TimerTableMax]      ; has timer table grown?
        jb      st425                   ; no, leave size alone
        mov     [TimerTableMax],di      ; yes: update length

st425:
;
; Now return the timer pointer.  For hwnd == 0 case, this is the ID we want
; him to use.  For hwnd != 0 case, this is a non-zero (TRUE) value.
;        xchg    ax,bx                   ; return timer ptr or id

; FIX: For 3.1, ax is always going to be the timer id if successful.
        xchg    ax,dx                   ; return timer id
        or      ax,ax
        jnz     stexit			; However, if the app specified
        inc     ax			; an hwnd and an id of 0, lets return 1
					; for success otherwise they will assume 
					; they failed

stexit:
assumes es,NOTHING
assumes ds,DATA
cEnd

;==========================================================================
;
; BOOL KillTimer(hwnd, ID)  - Remove a timer
;
LabelFP <PUBLIC, IKillTimer>
        xor     cx,cx
        jmps    KillTimer2

;==========================================================================
;
; BOOL KillSystemTimer(hwnd, ID)  - Remove a timer
;
LabelFP <PUBLIC, KillSystemTimer>
        mov     cx,TRUE
        errn$   KillTimer2

cProc	KillTimer2,<PUBLIC, FAR>,<SI, DS>
ParmW   hwnd
ParmW   ID
cBegin
        mov     si,_INTDS
        mov     ds,si
assumes ds,INTDS

        mov     si,cx
        mov     cx,hwnd
        mov     dx,ID
        call    FindTimer               ; see if the timer exists
        jz      ktexit                  ; no timer: quit with ax = 0
        call    zaptimer
        call    killscan                ; scan for new end of table
ktexit:
cEnd
assumes ds,DATA
;
; Find end of table and adjust TimerTableMax if possible
; assumes ax == 0, returns AX != 0
;
killscan:
assumes ds,INTDS
        mov     bx,[TimerTableMax]
        jmps    kt250
kt200:
        cmp     [bx-(size TIMER)].tmrRate,ax    ; is the guy below killed?
        jnz     kt300                   ; nope: then this is the end
        sub     bx,size TIMER           ; point at next entry down
kt250:
        cmp     bx,OFFSET TimerTable
        ja      kt200
kt300:
        mov     [TimerTableMax],bx

        mov     cx,0f000h
        xor     bx,bx                   ; fSettingTimer = FALSE
        call    ScanTimers

        mov     al,TRUE                 ; ax returns with non-zero.
        ret
assumes  ds,DATA

;============================================================================
;
; mark a timer as killed
;
; Preserves all registers but ax
;
zaptimer:
        xor     ax,ax                   ; ax = 0
        mov     [bx].tmrRate,ax         ; turn the thing off

        cmp     al,byte ptr [bx].tmrReady ; was it about to go off?
        jz      zt100

        EnterCrit
        mov     es,[bx].tmrHq
        dec     es:[qCTimersReady]
	cmp	es:[qCTimersReady],ax
        jnz     zt50
	and	es:[qWakeBits],NOT QS_TIMER
zt50:
        mov     byte ptr [bx].tmrReady,al ; mark as not ready
        LeaveCrit
zt100:
        ret

assumes ES,NOTHING
;============================================================================
;
; DestroyTimers(hqDestroy, hwndDestroy): Kill all timers associated with hqDestroy
; HQ hqDestroy;
; HWND hwndDestroy;
;
LabelFP <PUBLIC, DestroyTimers>
        pop     bx                  ; pop return addr
	pop	ax
        pop     dx                  ; get hwnd
        pop     cx                  ; get hq

	push	ax		    ; replace return addr
	push	bx

        push    ds
        push    si                  ; si = fKilled
        xor     si,si               ; assume no timers killed

        mov     bx,_INTDS
        mov     ds,bx
assumes ds,INTDS

        mov     bx,[TimerTableMax]
dt100:
        cmp     bx,OFFSET TimerTable
        jbe     dt950
        sub     bx,size TIMER

        jcxz    dt150               ; if hq == 0, skip hq test
        cmp     [bx].tmrHq,cx
        jz      dt900
dt150:
        or      dx,dx               ; if hwnd == 0, skip hwnd test
        jz      dt100
        cmp     [bx].tmrHwnd,dx     ; hwnd's match?
        jnz     dt100
dt900:
        inc     si                  ; si = fKilled = TRUE
        call    zaptimer
        jmps    dt100
dt950:
        or      si,si               ; did we kill any timers?
        jz      dtexit              ; nope: don't do killscan
        call    killscan            ; go reset top of timer table
dtexit:
        pop     si
        pop     ds                  ; restore ds

	retf
assumes  ds,DATA


;============================================================================
;
; Search for a timer entry.  cx has window handle, dx has ID, si has sys flag
;       Sets CC's on AX.
;
; NOTE: assumes DS == CS
;
LabelNP <PUBLIC, FindTimer>
assumes ds,INTDS
        mov     bx,[TimerTableMax]      ; point at end of table
        xor     ax,ax                   ; assume FALSE
ftloop:
        cmp     bx,OFFSET TimerTable
        jbe     ftexit                  ; return NULL
        sub     bx,size TIMER
        cmp     [bx].tmrRate,ax         ; active entry?
        jz      ftloop                  ; no, try next guy
        cmp     cx,[bx].tmrHwnd         ; window handles match?
        jnz     ftloop                  ; nope.
        cmp     dx,[bx].tmrID           ; IDs match?
        jnz     ftloop                  ; nope.
        push    ax                      ; preserve ax (which has 0)
        mov     ax,si                   ; if tmrFSys != system flag
        cmp     al,[bx].tmrFSys
        pop     ax
        jnz     ftloop                  ; then keep looking
ft200:
        inc     al                      ; return TRUE
ftexit:
        or      ax,ax                   ; set CC's
assumes ds,DATA
        ret

;===========================================================================
assumes ds,DATA

ifdef RPD

public  cProfNZ
cProfNZ   dw  0
iProfNZ   dw  0
public  cProfZ
cProfZ      dw 0
public  rgsem
rgsem   dw  512 dup (0)

cProc ProfWriteCheck,<PUBLIC, NEAR>
cBegin  nogen
assumes ds,INTDS
    cmp     word ptr [iProfNZ],0
    jz      pwExit
    mov     ax,5
    push    ax
ifndef userhimem
    mov     ax, TEXTOffset rgsem
else
    mov     ax, TEXTOffset rgsem
    add     ax, fffedelta
endif
    push    cs
    push    ax
    mov     ax,[iProfNZ]
    add     [cProfNZ],ax
    shl     ax,1
    shl     ax,1
    push    ax
    call    _lwrite
    xor     ax,ax
    mov     [iProfNZ],ax
pwExit:
    ret
cEnd    nogen

cProc	ProfInit,<PUBLIC, FAR, NODATA>
cBegin
    xor     ax,ax
    push    ax
    push    ax
    inc     ax
    push    ax
    dec     ax
    push    ax
    push    ax
    call SetTimer
cEnd

cProc	DoProfile,<PUBLIC, NEAR>
cBegin
assumes ds,INTDS
    call    HqCurrent
    jz      dpExit
    mov     ax, word ptr es:[qSemBits]
    or      ax, word ptr es:[qSemBits+2]
    jz      dp100
    mov     bx,[iProfNZ]
    cmp     bx,128
    jge     dpExit
    shl     bx,1
    shl     bx,1
    mov     ax, word ptr es:[qSemBits]
    mov     [bx+rgSem],ax
    mov     ax, word ptr es:[qSemBits+2]
    mov     [bx+rgSem+2],ax
    inc     word ptr ds:[iProfNZ]
    jmp     dpExit
dp100:
    inc     word ptr ds:[cProfZ]
dpExit:
cEnd

cProc	ProfTerm,<PUBLIC, FAR, NODATA>,<DS>
cBegin
    push    di
    push    ax
    mov     ax,_INTDS
    mov     ds,ax
    pop     ax
    call    ProfWriteCheck
ifndef userhimem
    mov     es,cs:TextAliasCS
else
    push    ax
    mov     ax, TEXTOffset
    add     ax, TextAliasCS
    mov     es, cs:ax
    pop     ax
endif
ifndef userhimem
    mov     di, TEXTOffset rgsem
else
    mov     di, TEXTOffset rgsem
    add     di, fffedelta
endif
    mov     ax,0abh
    stosw
    stosw
    mov     ax,[cProfZ]
    stosw
    mov     ax,[cProfNZ]
    stosw
    mov     ax,2
    mov     [iProfNZ],ax
    call    ProfWriteCheck
    pop     di
cEnd

endif
sEnd	TEXT
End
