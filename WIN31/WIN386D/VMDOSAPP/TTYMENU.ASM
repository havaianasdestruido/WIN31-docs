;-------------------------------------------------------------------------
;
; MODULE TTYMENU.ASM - Helper routines for Menu stuff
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
	.list

createSeg _CDATA,CDATA,PARA,PUBLIC,DATA

;-----------------------------------------------
;
; External Windows Procedures
;
externFP	GetWindowText
externFP	SetWindowText
externFP	EnableMenuItem
externFP	LoadString
externFP	ShowCursor
externFP	ReleaseCapture

;-----------------------------------------------
;
; External WINOLDAP Procedures
;
externNP	SetPhysState
externNP	TTYSuspend
externNP	ShowError

;-----------------------------------------------
;
; Per task data stored in app DS
;
sBegin		data

externW 	hInst			; Instance handle
externB 	OutBuf			; Buffer
externB 	InBuf			; Buffer
externW 	hMenu			; Menu handle
externW 	hHeirMenu		; Handle to system menu popup of app
externW 	hTTYWnd 		; Window handle for apps in a Window
externW 	VisiCol 		; Display X origin in 80X25 screen
externW 	VisiRow 		; Display Y origin in 80X25 screen
externW 	mCaretX 		; Screen X coord of Mark Caret
externW 	mCaretY 		; Screen Y coord of Mark Caret
externB 	lpPS			; Paint structure
externD 	StatusFlags		; Status bits

sEnd		data

;-----------------------------------------------
;
; Global task data stored in CDATA segment
;
sBegin	cdata

sEnd	cdata

sBegin	code
	assumes cs,code

	public	MyEnableItem
	public	MyEnableItemMain
	public	MyDisableItem
	public	MyDisableItemMain
	public	SetScrollText
	public	ResetWinText
	public	SetWinText
	public	MyGetText

;**
;
; MyDisableItem - Disable System menu item
;
; ENTRY:
;	DS = Data of app to stop selection of
;	hMenu is menu handle of windows system menu
;	AX is menu item ID of menu item in system menu to disable
; EXIT:
;	Menu item grayed (disabled)
; USES:
;	ALL but DS,SS,BP
;
MyDisableItemMain:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	dx,[hMenu]
	jmp	short DisabEnt

MyDisableItem:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	dx,[hHeirMenu]
DisabEnt:
	mov	bx,MF_GRAYED
	jmp	short MenuChange

;**
;
; MyEnableItem - Enable system menu item
;
; ENTRY:
;	DS = Data of app to stop selection of
;	hMenu is menu handle of windows system menu
;	AX is menu item ID of menu item in system menu to modify
; EXIT:
;	Indicated action performed on menu item
; USES:
;	ALL but DS,SS,BP
;
MyEnableItemMain:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	dx,[hMenu]
	jmp	short EnabEnt

MyEnableItem:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	dx,[hHeirMenu]
EnabEnt:
	mov	bx,MF_ENABLED
MenuChange:
	cCall	EnableMenuItem,<dx,ax,bx>
McR:	ret

;**
;
; SetScrollText - Prepend Scroll to Window caption and set scroll mode
;
; ENTRY:
;	DS = Data of app to set scroll mode of
; EXIT:
;	fScroll = 1
;	Scroll Prepended to caption name if not already done
; USES:
;	ALL but DS,SS,BP
;
SetScrollText:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	bt	[StatusFlags],fWindowedBit
	jnc	short McR		; Full Screen guys don't work this way.
	bts	[StatusFlags],fScrollBit ; Set fScroll
	jc	short McR		; don't change caption again
    ;
    ; Suspend the app while scrolling so that we don't get in a cursor
    ;  tracking race......
    ;  NOTE THAT IF THIS FAILS THE APPS DISPLAY WILL CONTINUE TO CHANGE
    ;  WHILE Scrolling... Oh Well.....
    ;
	call	TTYSuspend
	call	SetPhysState
	mov	ax,cmScroll		; Prepend scroll to caption
	errn$	SetWinText		; Fall into SetWinText
;**
;
; SetWinText - Prepend string to Window caption name
;
; ENTRY:
;	DS = Data of app to change caption of
;	AL = WINOLDAP.RC string ID of string to prepend to caption name
; EXIT:
;	Indicated string prepended to caption title
; USES:
;	ALL but DS,SS,BP
;
SetWinText:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	cbw				; ax = menu command
	mov	si,dataOffset OutBuf	; Build new title here
	regptr	dssi,ds,si
	cCall	LoadString,<hInst,ax,dssi,msgMax>
	or	ax,ax
	jnz	short swtOK
	mov	ax,msgNoMem			; No Memory?
	call	ShowError
	jmp	swt5

    ;
    ; Scan to end of Prepend string, also filter out '&' character
    ;
swtOK:
	push	ds
	pop	es
	mov	di,si
	cld
swt1:	lodsb
	cmp	al,"&"			; Filter out "&"
	jz	short swt1
ifdef	KOREA
	cmp	al,"("
	jnz	@F
swt1_H:
	lodsb
	cmp	al,")"
	jnz	short swt1_H
	lodsb
@@:
endif

	stosb
	or	al,al
	jnz	short swt1
ifdef	KOREA
	mov	word ptr [di-1],0DFC1h	  ; Stick in "Сп: " after prepend string
	inc	di
	mov	ax,' :'
	stosw
else
	mov	byte ptr [di-1],' '	; Stick in a space after prepend string
endif
    ;
    ; Tack current caption title onto end
    ;
	call	MyGetText
    ;
    ; New caption is string now built
    ;
	jmp	short swt4

;**
;
; ResetWinText - Remove prependage to Window caption name
;
; ENTRY:
;	DS = Data of app to reset caption of
;	AX = WINOLDAP.RC string ID of string to remove from caption name
; EXIT:
;	prependage of caption removed
; USES:
;	ALL but DS,SS,BP
;
ResetWinText:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	push	ax
	mov	di,dataOffset OutBuf	; Build new title here
	call	MyGetText		; Get current title
	pop	ax

	mov	si,dataOffset InBuf    ; Get the text to remove
	cCall	LoadString,<hInst,ax,dssi,msgMax>
	or	ax,ax
	jnz	short rwtOK
	mov	ax,msgNoMem			; No Memory?
	call	ShowError
	jmp	short swt5

rwtOK:
	push	ds
	pop	es
	cld
	mov	di,si
	mov	cx,si
swt9:
	lodsb
	cmp	al,"&"			; Filter out "&"
	jz	short swt9
ifdef	KOREA
	cmp	al,"("
	jnz	@F
swt9_H:
	lodsb
	cmp	al,")"
	jnz	short swt9_H
	lodsb
@@:
endif
	stosb
	or	al,al
	jnz	short swt9
ifdef	KOREA
	mov	word ptr [di-1],0DFC1h	; Stick in "Сп: " after prepend string
	inc	di
	mov	ax,' :'
	stosw
else
	mov	word ptr [di-1],0020H	; Change NUL to Space NUL
endif
	sub	di,cx			; DI is len including NUL (now a space)
	mov	si,cx			; SI points back to string
	mov	cx,di			; CX is its len
	mov	di,dataOffset OutBuf	; Build new title here
swt2:
	push	si
	push	di
	push	cx
	cld
	repe	cmpsb
	je	short swt3		; Found it
	mov	ax,cx			; Save how far we went
	pop	cx
	pop	dx			; Discard saved DI
	pop	si
	sub	ax,cx
	neg	ax			; Processed this many chars
	cmp	ax,1			; If we only moved one, don't go back
	jbe	short swt6
	dec	di			; Point to first char that didn't match
swt6:
	cmp	byte ptr [di],0 	; Get to end?
	jz	short swt5		; Yes, didn't find the string
	jmp	short swt2		; Keep looking

    ;
    ; Found the string
    ;
swt3:
	pop	cx			; Don't care about this
	mov	si,di
	pop	di			; Store rest of string starting here
	pop	ax			; Discard saved SI
swt7:
	lodsb
	stosb
	or	al,al
	jnz	short swt7
    ;
    ; Set caption title to prev title without prependage
    ;
swt4:	mov	di,dataOffset OutBuf	; Build new title here
	regptr	dsdi,ds,di
	cCall	SetWindowText,<hTTYWnd,dsdi>
swt5:	ret

;**
;
; MyGetText - Get the current caption title
;
; ENTRY:
;	DS = Data of app to get caption title of
;	DS:DI -> Buffer to place caption in (ASSUMED AT OutBuf!!!!!!)
; EXIT:
;	SI = Window handle of this app
;	Caption Title copied into buffer
; USES:
;	ALL but DS,DI,SS,BP
;
MyGetText:
    assumes ds,data
    assumes ss,data
    assumes es,nothing
	mov	si,[hTTYwnd]
	mov	bx,dataOffset OutBuf+MaxCol
	sub	bx,di				; BX is max size can handle
	cCall	GetWindowText,<si,dsdi,bx>
	ret

sEnd	code
	end
