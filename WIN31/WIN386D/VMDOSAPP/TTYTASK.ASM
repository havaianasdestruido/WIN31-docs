;-------------------------------------------------------------------------
;
; MODULE TTYTASK.ASM - Code for starting a VM. Full Screen VMs are the
;			interesting case
;
;
;    (C) Copyright MICROSOFT Corp. 1986-1990
;
;    ************* MICROSOFT CONFIDENTIAL ******************
;

	.xlist
	include tty.inc
	include wcmacros.inc

	NOTEXT		= 1
	NOGDICAPMASKS	= 1
	NOMB		= 1
	NOVK		= 1
	NOWH		= 1
	NOMST		= 1
	NORASTOPS	= 1
	NOMETAFILE	= 1
	NOWM		= 1
	NOMDI		= 1
	NOWINMESSAGES	= 1
	NOSYSMETRICS	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1

	include windows.inc
	include spsize.inc
	include wshelloc.inc
	include vmda.inc

	.list

createSeg _CDATA,CDATA,BYTE,PUBLIC,DATA


;-----------------------------------------------
;
; External Windows Procedures
;
externFP	ShowWindow
externFP	UpdateWindow
externFP	Yield

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	DoShellSetFocus
externFP        RestoreOldMaximizedState        ;FONTDLG.C
;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin	data

externW 	hTTYWnd 	; Window handle of Window app is running in
externW 	ShowParm	; This is the nCmdShow parameter to ShowWindow
externD 	StatusFlags	; Status bits
externD 	StatusFlags2	; More Status bits
externD 	ThisVM		; VM handle for this new app

sEnd	data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;

sBegin	cdata

sEnd	cdata


sBegin	code
	assumes cs,code

	public	BeginExecution

;**
;
; BeginExecution - Start up an old app
;
;	Window apps get their Windows displayed and startup
;	Full Screen apps get started
;		if not ICONIC, they get a RESUME and a SETFOCUS
;		else they just get a RESUME
;
; ENTRY:
;	DS = SS = Data of app to start
; EXIT:
;	App is ready to start
;	NOTE: WINDOWS WILL BE DISABLED for Full Screen VMs
; USES:
;	ALL but DS,SS,BP
;
BeginExecution:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	si,[hTTYWnd]			; Window handle
	mov	di,[ShowParm]			; ShowWindow argument
	cmp	di,SW_SHOWMINNOACTIVE		; does the user want ICON start?
	jz	short ICONStart 		; Yes
	bt	[StatusFlags],fWindowedBit	; is this a non-window app?
	jc	short WndResSetGo		; no, start it up
	cCall	ShowWindow,<si,SW_SHOWMINIMIZED>; Show the ICON, activate it
	bts	[StatusFlags2],fShowMainWndBit
	jmp	short ResSetGo			; and go

WndResSetGo:
	cCall	ShowWindow,<si,di>		; Show the window
	bts	[StatusFlags2],fShowMainWndBit
	cCall	UpdateWindow,<si>		; Make it current
ResSetGo:
    ;
    ; If this is an exclusive app this call is basically not going
    ;	to return for a LONG time. We want to make sure Windows (KERNEL
    ;	actually) is in a "happy" state.
    ;
    ;	NOTE that this yield CAN cause us to loose the activation!!!!
    ;
	cCall	Yield
	bt	[StatusFlags],fActiveBit	; Am I still the active Window?
	jnc	short aret			; Nope, lost activation
	mov	ebx,[ThisVM]
	call	DoShellSetFocus
	bts	[StatusFlags],fOwnKbdBit	; Have keybrd.....
	jmp	short aret

ICONStart:
	cCall	ShowWindow,<si,di>		; Show the ICON, don't activate
	bts	[StatusFlags2],fShowMainWndBit
	cCall	UpdateWindow,<si>		; Make it current
        cCall   RestoreOldMaximizedState        ; Resets maximized-before-min.
aret:
	ret

sEnd	code
	end
