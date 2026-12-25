;***************************************************************************
;                                                                          *
;   Copyright (C) 1983,1984 by Microsoft Inc.                              *
;                                                                          *
;***************************************************************************
;
;	History -- last first
;
;	22 jun 89	peterbe		Added some comments.
;	19 jun 89	------		Received from Olivetti
;
;***************************************************************************

        TITLE   Initialize - initialize mouse hardware

.xlist
include kbdmouse.inc
.list
        ExternFP LocalInit              ;Initialize local heap
	ExternFP GetProfileInt
	ExternFP GetProfileString
	ExternFP WriteProfileString

sBegin  DATA        ; Beginning of data segment

        EXTRN   inquireData:WORD
	EXTRN	logitech_present:WORD
	EXTRN   mouse_mode:WORD
	EXTRN	exit_mode:WORD

sEnd    DATA        ; End of data segment

;
; Initialize() initialize mouse hardware.
;
; CX = size of heap
; DI = module handle
; DS = automatic data segment
; ES:SI = address of command line (not used)
;

; Beginning of init segment (only need this stuff once)

createSeg _INIT, INIT, BYTE, PUBLIC, CODE
sBegin INIT
assumes CS,INIT
assumes DS,DATA

; stuff for Win.INI file
;
Nullstr		db	0
AppName		db	'Mouse',0
use		db	'use',0	
buttons		db	'buttons',0
exit		db	'exit',0

DEFSIZE	= $ - use + 1

usestr		db	'1',0
buttonstr	db	'2',0
exitstr		db	'1',0

cProc   Initialize,<PUBLIC,FAR>,<si,di>
	LocalV	keystrings, DEFSIZE
cBegin
        xor     ax,ax
        jcxz    noheap
        cCall   LocalInit,<ax,ax,cx>        ; set up data segment
noheap:
        mov     [inquireData].msExists,0	; Assume we dont find mouse
	mov	ax,DEFSIZE			; see if win.ini has something
	mov	bx,initOffset AppName
	mov	cx,initOffset Nullstr
	lea	dx,keystrings
	mov	si,0
	regptr	PIFPTR,cs,bx			; app name
	regptr	KEYPTR,si,si			; null pointer
	regptr	DEFPTR,cs,cx			; null default string
	regptr	RETPTR,ss,dx
	cCall	GetProfileString, <PIFPTR, KEYPTR, DEFPTR, RETPTR, ax>
	or	ax,ax
	jnz	ReadWinIni

; nothing found in win.ini, set up defaults and write them out
        dec     [inquireData].msExists		; show one exists
	mov	InquireData.msNumButtons,2
	mov	bx,initOffset AppName
	mov	cx,initOffset Use
	mov	dx,initOffset usestr
	regptr	PIFPTR,cs,bx
	regptr	KEYPTR,cs,cx
	regptr	VALPTR,cs,dx
	cCall	WriteProfileString, <PIFPTR, KEYPTR, VALPTR>
	mov	bx,initOffset AppName
	mov	cx,initOffset buttons
	mov	dx, initOffset buttonstr
	regptr	PIFPTR,cs,bx
	regptr	KEYPTR,cs,cx
	regptr	VALPTR,cs,dx
	cCall	WriteProfileString, <PIFPTR, KEYPTR, VALPTR>
	mov	bx, initOffset AppName
	mov	cx, initOffset exit
	mov	dx, initOffset exitstr
	regptr	PIFPTR,cs,bx
	regptr	KEYPTR,cs,cx
	regptr	VALPTR,cs,dx
	cCall	WriteProfileString, <PIFPTR, KEYPTR, VALPTR>
	jmp	short LookForDriver

ReadWinIni:
	mov	ax,1
	mov	bx, initOffset AppName
	mov	si, initOffset Use
	regptr	PIFPTR,cs,bx
	regptr  KEYPTR,cs,si
	cCall	GetProfileInt, <PIFPTR, KEYPTR, ax>	
	or	ax,ax
	jz	initdone			; no 6300 information
        dec     [inquireData].msExists		; show one exists

	mov	ax,2
	mov	bx, initOffset AppName
	mov	si, initOffset Buttons
	regptr	PIFPTR,cs,bx
	regptr  KEYPTR,cs,si
	cCall	GetProfileInt, <PIFPTR, KEYPTR, ax>	; see how many buttons
	cmp	ax,3
	jne	GetExitMode
	mov	InquireData.msNumButtons,ax
GetExitMode:
	mov	ax,1
	mov	bx, initOffset AppName
	mov	si, initOffset exit
	regptr	PIFPTR,cs,bx
	regptr  KEYPTR,cs,si
	cCall	GetProfileInt, <PIFPTR, KEYPTR, ax>
	or	ax,ax
	jnz	LookForDriver
	mov	[exit_mode],ax

; What we're looking for here is the Logitech DOS mouse driver, which
; emulates the Microsoft MOUSE.SYS.  A Logitech copyright exists at
; a certain address offset.

LookForDriver:
	mov	ax,3533h			; see if Logitech driver there
	int	21h
	cmp	es:[bx+10h],'OL'
	jne	initdone
	mov	ax,'.1'
	cmp	es:[bx+27h],ax
	je	FoundDriver
	cmp	es:[bx+28h],ax
	jne	initdone
FoundDriver:
	mov	[logitech_present],-1
	mov	ax,32			; get the mode
	int	33h
	mov	[mouse_mode],bx		; save it
initdone:
	mov	ax,1			;should always show success

cEnd    Initialize
sEnd    INIT

END Initialize
