;****************************************************************************
;*									    *
;*  INENTRY.ASM -							    *
;*									    *
;*	USER's Initial Entry Point					    *
;*									    *
;****************************************************************************

	title INENTRY.ASM - USER's Initial Entry Point

include user.inc
include int31.inc
include int2fapi.inc

STR_TSRCAPTION EQU	   205
STR_TSREXECERR EQU	   206
STR_TSRLLIBERR EQU	   207
STR_TSRDRIVERR EQU	   208

;
; GP fault exception handler table definition
;
sBegin  GPFIX0
__GP	label	word
public __GP
sEnd    GPFIX0

sBegin  GPFIX1
gpend	dw	0
sEnd    GPFIX1

sBegin  DATA

; When we use C6.0 compiler, we must have the following defined; Otherwise,
; the first 16 bytes of the data segment are not initialised properly;

ExternW	 <__acrtused>
ExternD  <lpWin386ShellCritSection>
ExternW  <hInstanceWin>
sEnd	DATA

ExternFP <SignalProc>
ExternFP <LocalInit>
ExternFP <GlobalUnlock>
ExternFP <GlobalPageLock>
ExternFP <GlobalFix>
ExternFP <GlobalWire>
ExternFP <WinExec>
ExternFP <LoadLibrary>
ExternFP <OpenDriver>
ExternFP <SysErrorBox>
ExternFP <LoadString>

createSeg _%SEGNAME, %SEGNAME, BYTE, PUBLIC, CODE
sBegin %SEGNAME

assumes CS,_%SEGNAME

ExternNP <LoadWindows>
ExternFP <GetCurrentTask>
ExternA <__WinFlags>

;*--------------------------------------------------------------------------*
;*									    *
;*  UserEntry() -							    *
;*									    *
;*	USER's Entry Point						    *
;*									    *
;*--------------------------------------------------------------------------*

; NOTE: Upon entry from KERNEL:
;	  CX = size of heap
;	  DI = module handle
;	  DS = automatic data segment
;	  ES:SI = address of command line (not used)

cProc UserEntry,<FAR, PUBLIC>

cBegin
	    ; Return zero if we don't have a heap.
	    xor     ax,ax
	    jcxz    LoadExit

	    ; Call KERNEL's LocalInit((LPSTR)NULL, cbHeap) to setup our heap.
	    push    ax
	    push    ax
	    push    cx
	    call    LocalInit
	    jcxz    LoadExit		    ; Did it fail?

            ; Fix/Pagelock our intds
            ; Do before calling LoadWindows because we will set interrupts
            ; which need pagelocked data.
            mov     ax, _INTDS
            push    ax
            push    ax
            call    GlobalWire
            call    GlobalFix
            mov     ax,__WinFlags      ; get the kernel flags so we can
            test    ax,WF_WIN386       ; pagelock intds in 386 pmode
            jz      contLoadWin
            push    _INTDS
            call    GlobalPageLock

contLoadWin:
	    ; Call LoadWindows(hInst) to init the rest of USER
	    push    di
	    call    LoadWindows

	    ; Unlock our DS.
	    push    ds
	    call    GlobalUnlock

            ; In 386 pmode, we need to page lock our DS so that things used
            ; at INT24 time are never paged out.  So we both really lock
            ; the DS and page lock it.  The local memory manager handles
            ; growing the DS.

            mov     ax,__WinFlags      ; get the kernel flags
            test    ax,WF_WIN386
            jz      LoadExit
            push    ds
            call    GlobalPageLock
assumes ds,DATA
            ; Get the various callbacks we will need from Win386

            ; Get the USER critical section callback from the Shell VxD
            ; while will allow us to inform winoldapp etc of activation
	    ; critical sections
            mov     bx,0017h 
	    mov	    ax,1684h
	    int	    2fh
	    mov	    word ptr [lpWin386ShellCritSection],di
	    mov	    word ptr [lpWin386ShellCritSection.2],es


norebootdev:
            mov     ax,1
assumes ds,NOTHING
LoadExit:

cEnd


;=========================================================================
; OldExitWindows()
;
; This function is at the same ordinal value as the old 2.x ExitWindows.  This
; does nothing more than terminate the app.  If it is the only app running the
; system will go away too.

LabelFP <PUBLIC, OldExitWindows>
	mov	ax,4c00h
	int	21h
	retf			; just in case the int21 returns...

;
; this function displays an error message if WinExec, LoadLibrary or
; OpenDriver fail (using SysErrBox)
;

cProc PrintError,<NEAR, PUBLIC>
	    parmw   MsgID
	    parmw   Selector

MAX_TSR_NAME_LEN    EQU 127
MAX_MSG_LEN   EQU 2*MAX_TSR_NAME_LEN
LocalV	    szCaption	128
LocalV	    szErrorMsg	MAX_MSG_LEN+1

cBegin
	    push    ds
	    push    es
	    push    di

	    mov     si, WORD PTR es:[di.TSR_ID_Block] ; get offset of ID str
	    mov     cx, WORD PTR es:[di.TSR_ID_Block+2] ; real-mode segment
	    cmp     cx, WORD PTR es:[di.TSR_Exec_Cmd+2] ; Q: same segment ?
	    je	    short error_got_sel 		 ;   Y: don't change sel.
	    mov     dx, cx
	    shr     cx, 12
	    shl     dx, 4		    ; cx:dx = linear address
	    mov     bx, [Selector]	    ; re-use this selector
	    mov     ax, 0007h		    ; set descriptor base address
	    int     31h 		    ; assume won't fail!!!
error_got_sel:
	    ;; now [Selector]:si -> TSR_ID_Block

	    lea     di, szErrorMsg
	    FarPtr  lpszErrorMsg,ss,di
	    mov     ax, _DATA
	    mov     es, ax
assumes es,DATA
	    mov     ax, es:[hInstanceWin]
	    ccall   LoadString,<ax,MsgID,lpszErrorMsg,MAX_MSG_LEN>
assumes es,nothing
	    add     di, ax		    ; add # of chars copied

	    mov     ds, [Selector]
	    push    ss
	    pop     es
	    ;; now ds:si -> TSR_ID_Block, es:di -> within error string
	    mov     cx, ds:[si] 	    ; get count (including term. 0)
	    cmp     cx, MAX_TSR_NAME_LEN    ; Q: too big?
	    jbe     short exec_copy_name    ;	N: copy string
	    mov     cx, MAX_TSR_NAME_LEN    ;	Y: copy max. # of chars
exec_copy_name:
	    add     si, 2		    ; ds:si -> ID string
	    cld
	    rep     movsb		    ; copy string

	    lea     si, szCaption
	    FarPtr  lpszCaption,ss,si
	    mov     ax, _DATA
	    mov     es, ax
assumes es,DATA
	    mov     ax, es:[hInstanceWin]
	    ccall   LoadString,<ax,STR_TSRCAPTION,lpszCaption,127>
assumes es,nothing

	    lea     di, szErrorMsg
	    FarPtr  lpszText,ss,di
	    ccall   SysErrorBox,<lpszText, lpszCaption, 0, 1, 0>

	    pop     di
	    pop     es
	    pop     ds
cEnd


;*--------------------------------------------------------------------------*
;*									    *
;*  AutoLoadTSRApps() - 						    *
;*									    *
;*	Accept requests from TSRs to load and execute apps		    *
;*									    *
;*--------------------------------------------------------------------------*
;
; Broadcast an int2f to the TSRs in the system. The TSR adds a TSR_Info_Struc
; node to a linked list, containing the name of an App, DLL or driver
; it wants executed on its behalf.

cProc AutoLoadTSRApps,<FAR, PUBLIC>

LocalV	    sRModeRegs, %size Real_Mode_Call_Struc
LocalW	    Sel_List
LocalW	    Sel_Cmd

cBegin
	    push    es
	    push    ds
	    pusha

	    ; simulate a real-mode int2F, to get linked list from TSRs
	    mov     ax, ss
	    mov     es, ax
	    mov     ds, ax
	    lea     di, sRModeRegs
	    xor     cx, cx
	    mov     [di.RealMode_ss], cx	; no particular stack...
	    mov     [di.RealMode_sp], cx
	    mov     [di.RealMode_ax], 0160Bh
	    mov     [di.RealMode_es], cx	; clear es:di...
	    mov     [di.RealMode_di], cx
	    pushf
	    pop	    [di.RealMode_Flags]		; nice flags

	    mov     ax, 0300h		    ; simulate real-mode int
	    mov     bl, 02Fh		    ; int 2F
	    xor     bh, bh		    ; flags
	    int     31h
	    jnc     short wehavelist	    ; OK - proceed
	    jmp     NoTSRRequests	    ; error - linked list unavailable

wehavelist:
	    mov     ax, [di.RealMode_di]
	    or	    ax, [di.RealMode_es]    ; Q: Is linked list empty?
	    jnz     short listnotempty	    ;	N: proceed
	    jmp     NoTSRRequests	    ;	Y: done

listnotempty:
	    ; Allocate 2 LDT selectors: 1 for the list pointer, 1 to point
	    ; to pathname of programs to execute
	    xor     ax, ax		    ; 0 = Allocate LDT Selector
	    mov     cx, 1		    ; allocate 1 selector
	    int     31h 		    ; go do it
	    jnc     short savesel1	    ; OK - proceed
	    jmp     NoTSRRequests	    ; error - couldn't get selectors

savesel1:
	    mov     [Sel_List], ax

	    xor     ax, ax
	    int     31h 		    ; allocate another selector
	    jnc     short savesel2	    ; OK - proceed
	    jmp     _freeSel1

savesel2:
	    mov     [Sel_Cmd], ax

	    ; set both selectors' limit to 64K
	    mov     ax, 0008h		    ; set segment limit
	    xor     cx, cx
	    mov     dx, 0FFFFh		    ; cx:dx = 64K limit
	    mov     bx, [Sel_Cmd]	    ; set limit of Sel_Cmd first
	    int     31h 		    ; assume can't fail!!!
	    mov     bx, [Sel_List]	    ; set limit of Sel_List
	    int     31h

	    ; Initialize pointer to list, ie: set base address (must convert
	    ;	a real-mode segment to a linear address)
	    mov     ax, 0007h		    ; set segment base address
	    mov     cx, [di.RealMode_es]
	    mov     dx, cx
	    shr     cx, 12
	    shl     dx, 4		    ; cx:dx = linear address
	    int     31h 		    ; assume won't fail!!!

	    mov     di, [di.RealMode_di]
	    mov     es, bx		    ; es:di -> 1st entry in list

ProcessEntry:
	    mov     cx, WORD PTR es:[di.TSR_Exec_Cmd]
	    or	    cx, WORD PTR es:[di.TSR_Exec_Cmd+2] ; Q: something to exec?
	    jnz     short GotRequest			;   Y: process request
	    jmp     short NextEntry			;   N: go to next TSR

PUBLIC GotRequest
GotRequest:
	    ; This TSR want to exec a program - get executable pathname
	    ;; mov     ax, 0007h	       ; set descriptor base address
	    mov     bx, [Sel_Cmd]
	    mov     cx, WORD PTR es:[di.TSR_Exec_Cmd+2]
	    mov     dx, cx
	    shr     cx, 12
	    shl     dx, 4		    ; cx:dx = linear address
	    int     31h 		    ; assume won't fail!!!

	    mov     ax, es:[di.TSR_Exec_Flags]
	    mov     dx, WORD PTR es:[di.TSR_Exec_Cmd]
	    test    ax, TSR_WINEXEC	    ; Q: WinExec requested?
	    jz	    short LoadLibReq	    ;	N: go test next case

	    ; TSR wants to WinExec
	    mov     cx, es:[di.TSR_Exec_Cmd_Show]
	    push    es			    ; save it
	    FarPtr  pPathName,bx,dx
	    ccall   WinExec,<pPathName, cx>
	    pop     es			    ; restore
	    ;; check error return
	    cmp     ax, 32		    ; Q: is return value < 32 ?
	    jnb     short NextEntry	    ;	N: then no error, continue
					    ;	Y: print error message
	    ccall   PrintError,<STR_TSREXECERR,[Sel_Cmd]>
	    jmp     short NextEntry

LoadLibReq:
	    test    ax, TSR_LOADLIBRARY     ; Q: LoadLibrary requested?
	    jz	    short OpenDriverReq     ;	N: go test next case

	    ; TSR wants to load a DLL
	    push    es			    ; save it
	    FarPtr  pPathName,bx,dx
	    ccall   LoadLibrary,<pPathName>
	    pop     es
	    ;; check error return
	    cmp     ax, 32		    ; Q: is return value < 32 ?
	    jnb     short NextEntry	    ;	N: then no error, continue
					    ;	Y: print error message
	    ccall   PrintError,<STR_TSRLLIBERR,[Sel_Cmd]>
	    jmp     short NextEntry

OpenDriverReq:
	    test    ax, TSR_OPENDRIVER	    ; Q: OpenDriver requested?
	    jz	    short InvalidRequest    ;	N: no other possibility!!!

	    ; TSR wants to open a driver
	    xor     cx, cx
	    push    es			    ; save it
	    FarPtr  pPathName,bx,dx
	    ccall   OpenDriver,<pPathName, cx, cx, cx, cx>
	    pop     es
	    ;; check error return
	    or	    ax, ax		    ; Q: is there an error?
	    jnz     short NextEntry	    ;	N: then no error, continue
					    ;	Y: print error message
	    ccall   PrintError,<STR_TSRDRIVERR,[Sel_Cmd]>
	    jmp     short NextEntry

InvalidRequest:
	    ;; appropriate error-handling???

NextEntry:
	    mov     cx, WORD PTR es:[di.TSR_Next]
	    or	    cx, WORD PTR es:[di.TSR_Next+2]; Q: Is there a next entry?
	    jz	    short _freeSel2		   ;   N: done walking list

	    mov     si, WORD PTR es:[di.TSR_Next] ; offset
	    mov     ax, 0007h		    ; set descriptor base address
	    mov     bx, es		    ; descriptor = Sel_List
	    mov     cx, WORD PTR es:[di.TSR_Next+2] ; rmode segment
	    mov     dx, cx
	    shr     cx, 12
	    shl     dx, 4		    ; cx:dx = linear address
	    int     31h 		    ; assume won't fail!!!
	    mov     di, si		    ; es:di -> next entry
	    jmp     ProcessEntry

_freeSel2:
	    xor     bx, bx
	    mov     es, bx
	    mov     bx, [Sel_Cmd]
	    mov     ax, 1
	    int     31h

_freeSel1:
	    xor     bx, bx
	    mov     es, bx
	    mov     bx, [Sel_List]
	    mov     ax, 1
	    int     31h

NoTSRRequests:
	    popa
	    pop     ds
	    pop     es

cEnd

;=========================================================================
; WEP()
;
; Library exit proc for this library.
;
;   int EXPORTED WEP(int i);
;   {
;	return(1);
;   }
;
LabelFP <PUBLIC, WEP>
	mov	ax,1
	retf	2

sEnd %SEGNAME

    ; NOTE: This makes UserEntry() the initial entry point for USER
    end     UserEntry
