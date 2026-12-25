	page	,132
;-----------------------------Module-Header-----------------------------;
; Module Name:	NOMOUSE.ASM
;
; Windows mouse driver when no mouse exists for the system.
;
; Created: Yester-year
; Author:  Walt Moore [waltm], Mr. Mouse, and a cast of tens.
;
; Copyright (c) 1985-1987  Microsoft Corporation
;
; Exported Functions:
;	Inquire
;	Enable
;	Disable
;	MouseGetIntVect
; Public Functions:
;	None
; Public Data:
;	None
; General Description:
;
;-----------------------------------------------------------------------;

	title	No Mouse

	.xlist
	?NODATA = 1
	include cmacros.inc
	include windefs.inc
	.list

	??_out	nomouse


sBegin	Code
assumes cs,Code
assumes ds,nothing


inquireData MOUSEINFO   <0,,1,0,2,2,,> ; relative coord
page

;--------------------------Exported-Routine-----------------------------;
; int Inquire(lp_mouse_info);
;
; Information regarding the mouse is returned to the caller.
;
; Entry:
;	None
; Returns:
;	AX = # bytes returned in lp_mouse_info
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	None
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,nothing


cProc	Inquire,<FAR,PUBLIC,WIN,PASCAL>,<si,di>

	parmD	lp_mouse_info

cBegin	<nogen>

	mov	bx,sp			;Set up a frame pointer in BX

	push	ds			;Save caller's DS,SI,and DI
	push	si			;
	push	di

	les	di,ss:[bx][4]		;Get far pointer of destination area
	assumes es,nothing

        push    cs
        pop     ds
	assumes ds,Code

	mov	si,CodeOFFSET inquireData
	mov	ax,size MOUSEINFO	;Get number of bytes to move
        mov     cx,ax
	rep	movsb			;Move the bytes

	pop	di
	pop	si
	pop	ds
;	ret	4
	errn$	Enable			;Use this guy's retf 4

cEnd	<nogen>
page

;--------------------------Exported-Routine-----------------------------;
; void Enable(lp_event_proc);
;
; Enable hardware mouse interrupts, with the passed procedure address
; being the target of all mouse events.
;
; This routine may be called while already enabled.  In this case the
; passed event procedure should be saved, and all otehr initialization
; skipped.
;
; Entry:
;	None
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	None
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,nothing

cProc	Enable,<FAR,PUBLIC,WIN,PASCAL>,<si,di>

	parmD	new_event_proc

cBegin	<nogen>

	ret	4			;Also used by Inquire

cEnd	<nogen>

page

;--------------------------Exported-Routine-----------------------------;
; int MouseGetIntVect();
;
; The interrupt vector used by the mouse is returned to the caller.
; If no mouse is found, then -1 is returned.
;
; Entry:
;	None
; Returns:
;	AX = -1 if no mouse
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	None
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,nothing

cProc	MouseGetIntVect,<FAR,PUBLIC,WIN,PASCAL>

cBegin	<nogen>

	mov	ax,-1
;	ret				;Will be -1 if mouse wasn't found
	errn$	Disable 		;Just use his ret

cEnd	<nogen>

page
;--------------------------Exported-Routine-----------------------------;
; void Disable();
;
; This routine may be called while already disabled.  In this case the
; disabling should be ignored.
;
; Entry:
;	None
; Returns:
;	None
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,BP
; Registers Destroyed:
;	AX,BX,CX,DX,ES,FLAGS
; Calls:
;	None
; History:
;	Fri 21-Aug-1987 11:43:42 -by-  Walt Moore [waltm] & Mr. Mouse
;	Initial version
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,nothing

cProc	Disable,<FAR,PUBLIC,WIN,PASCAL>

cBegin	<nogen>

	ret				;Also used by MouseGetIntVect

cEnd	<nogen>

sEnd	Code
end
