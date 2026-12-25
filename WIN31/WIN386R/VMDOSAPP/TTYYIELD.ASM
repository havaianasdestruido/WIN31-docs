;-------------------------------------------------------------------------
;
; MODULE YIELD.ASM - Perform Yield function for old app VMs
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
	NORASTOPS	= 1
	NOMETAFILE	= 1
	NOMDI		= 1
	NOWINMESSAGES	= 1
	NOSYSMETRICS	= 1
	NOCOLOR 	= 1
	NOCOMM		= 1

	include windows.inc
	include dde.inc
	include wshelloc.inc
	include vmda.inc

	.list

createSeg _CDATA,CDATA,BYTE,PUBLIC,DATA

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	PeekMessage
externFP	TranslateMessage
externFP	DispatchMessage
externFP	GetMessage
externFP	Yield
externFP	GetQueueStatus
externFP	PostMessage
externFP	SendMessage

;-----------------------------------------------
;
; External WINOLDAP Procedures
;

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin	data

externB 	Msg			; Message structure
externD 	StatusFlags		; Status bits
externW 	fIcon			; ICONic flag
externW 	Anchor			; Flag used in selection logic
externD 	ThisVM			; VMID of this app
externW 	hTTYWnd 		; Window handle of app
externB 	ExitCode		; Exit code

sEnd	data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;

sBegin	cdata


sEnd	cdata


sBegin	code
	assumes cs,code

	public	ProcessMessage
	public	FlushMessage
	public	FlushMessageMSG
	public	FlushMessageDDE


;**
;
; ProcessMessage - Process Windows messages
;
;   This is the main message loop of Winoldap
;
;    NOTE: This routine DOES NOT RETURN
;
; ENTRY:
;	DS = DATA
; EXIT:
;	None
; USES:
;	ALL but DS,BP
;
ProcessMessage:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	si,dataOffset Msg	; general setup
	regptr	pMsg,ds,si
	xor	ax,ax			; we want it for all windows
	cCall	GetMessage,<pMsg,ax,ax,ax> ; filter max = filter min = 0, all messages
	or	ax,ax			; Quit message?
	jz	short pm1		; Yes
	cCall	TranslateMessage,<pMsg>
	cCall	DispatchMessage,<pMsg>
	jmp	short ProcessMessage

    ;
    ; Here if WM_QUIT message is detected
    ;
pm1:	mov	ah,4CH				; EXIT call
	mov	al,[ExitCode]			; ret code
	int	21h


;**
;
; FlushMessage - Process Windows messages till the app queue is empty
;
; ENTRY:
;	DS = DATA
; EXIT:
;	None
; USES:
;	ALL but DS,BP
;
FlushMessage:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	si,dataOffset Msg	; general setup
	xor	ax,ax			; we want it for all windows
	regptr	pMsg3,ds,si
	cCall	PeekMessage,<pMsg3,ax,ax,ax,PM_REMOVE> ; filter max = filter min = 0, all messages
	or	ax,ax			; Any messages?
	jz	short FM1		; No, done
	cmp	[si.msMESSAGE],WM_QUIT
	jz	short pm1
	cCall	TranslateMessage,<pMsg3>
	cCall	DispatchMessage,<pMsg3>
	jmp	short Flushmessage

FM1:
	ret

;**
;
; FlushMessageMSG - Flush out Prot Mode messages only
;
; ENTRY:
;	DS = DATA
; EXIT:
;	None
; USES:
;	ALL but DS,BP
;
FlushMessageMSG:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	si,dataOffset Msg	; general setup
	regptr	pMsg4,ds,si
	cCall	PeekMessage,<pMsg4,[hTTYWnd],WM_USER+25,WM_USER+25,PM_REMOVE>
	or	ax,ax			; Any messages?
	jz	short FM2		; No, done
	cCall	TranslateMessage,<pMsg4>
	cCall	DispatchMessage,<pMsg4>
	jmp	short FlushmessageMSG

FM2:
	ret

;**
;
; FlushMessageDDE - Flush out DDE messages only
;
; ENTRY:
;	DS = DATA
; EXIT:
;	None
; USES:
;	ALL but DS,BP
;
FlushMessageDDE:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	si,dataOffset Msg	; general setup
	regptr	pMsg4,ds,si
	cCall	PeekMessage,<pMsg4,[hTTYWnd],WM_DDE_FIRST,WM_DDE_LAST,PM_REMOVE>
	or	ax,ax			; Any messages?
	jz	short FM2		; No, done
	cCall	TranslateMessage,<pMsg4>
	cCall	DispatchMessage,<pMsg4>
	jmp	short FlushmessageDDE

sEnd	code
	end
