	page	,132
;-----------------------------Module-Header-----------------------------;
; Module Name:	APPLET.ASM
;
; Definition of CplApplet() procedure and supporting routines.
;
; Copyright (c) 1986,1987,1990	Microsoft Corporation
;
; Exported Functions:
;	CplApplet
; Public Functions:
;	None
; Public Data:
;	None
; General Description:
;	This module contains the CplApplet subroutine.
;-----------------------------------------------------------------------;


	title	CplApplet() code

	.xlist
	include cmacros.inc
	include mouse.inc
	include windefs.inc
	include init.inc
	include	applet.inc
	.list

	externFP GlobalAlloc
	externFP GlobalFree
	externFP GlobalLock
	externFP GlobalUnlock
	externFP OpenFile
	externFP LoadLibrary
	externFP FreeLibrary
	externFP GetProcAddress
	externNP FindEnvironmentPaths
	externNP GetNextPath
	externNP AppendFileName
	externNP FindPathToDriver
	externFP GetModuleHandle

sBegin	Data
externB	fBallpoint			;Ballpoint presence flag.
externW	hInst				;Instance handle of MOUSE.
sEnd	Data

sBegin	Code
assumes cs,Code

;--------------------------Exported-Routine-----------------------------;
; long CplApplet(hWnd,wCode,dw1,dw2);
;
; Launch 3rd party mouse dialog box.
;
; Entry:
;	hWnd	Control panel window handle - use as parent window
;	wCode	Action that CplApplet() should take
;	dw1	Action specific data
;	dw2	Action specific data
;
; Possible actions are:
;	CPL_INIT	- sent to indicate CplApplet() found
;			- returns TRUE or FALSE indicating whether CPANEL
;			  should proceed
;	CPL_GETCOUNT	- sent to determine # applets to be displayed
;			- returns # applets to be displayed in CPANEL
;	CPL_INQUIRE	- sent for information about each applet
;			- dw1 is the applet #
;			- dw2 is a far pointer to a CPLINFO structure
;	CPL_SELECT	- sent when applet's icon has been clicked on
;			- dw1 is the applet #
;			- dw2 is the applet specific data
;	CPL_DBLCLK	- sent when applet's icon has been double-clicked on
;			- dw1 is the applet #
;			- dw2 is the applet specific data
;	CPL_STOP	- sent for each applet when CPANEL is exitting
;			- dw1 is the applet #
;			- dw2 is the applet specific data
;	CPL_EXIT	- sent just before CPANEL calls FreeLibrary
;	CPL_NEWINQUIRE	- sent for information about each applet
;			- sent before any CPL_INQUIRE call, and if responded
;			  to, CPL_INQUIRE will not be sent
;			- dw1 is the applet #
;			- dw2 is a far pointer to a NEWCPLINFO structure
;
; Note that Win 3.1's CPANEL only uses a subset of the above actions, namely
;  the CPL_NEWINQUIRE, CPL_INQUIRE and CPL_DBLCLK. They act as above, except
;  that they all also return a TRUE/FALSE return value, indicating whether
;  CPANEL should use the applet defined values/dialog box or the default
;  ones in CPANEL.
;
; Returns:
;	DX:AX	return code based on wCode action
;		CPL_NEWINQUIRE - non-zero, indicating NEWCPLINFO structure
;				 filled in
;			       - zero, indicating NEWCPLINFO structure not
;				 filled in
;			(Actually, it appears that Control Panel checks the
;			 size field in the NEWCPLINFO structure to determine
;			 if this call was done or not.)
;		CPL_INQUIRE - non-zero, indicating CPLINFO structure filled in
;			    - zero, indicating CPLINFO structure not filled in
;		CPL_DBLCLK - non-zero, indicating applet's dialog box run
;			   - zero, indicating CPANEL should run its own dialog
; Error Returns:
;	None
; Registers Preserved:
;	SI,DI,DS,ES,BP
; Registers Destroyed:
;	AX,BX,CX,DX,FLAGS
; Calls:
;	FindAndLoadLibrary
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

ProcName	DB	'MouseControlPanel',0
UserModuleName	DB	'USER',0
CopyIconName	DB	'CopyIcon',0

cProc	CplApplet,<FAR,PUBLIC,WIN,PASCAL>,<si,di,es>
	parmW	hWnd
	parmW	wCode
	parmD	dw1
	parmD	dw2

	localW	HLib
	localD	lpfnProcAddress
	localD	lpfnCopyIcon
cBegin	CplApplet

; For both CPL_INQUIRE and CPL_DBLCLK, if POINTLIB.DLL doesn't exist with
;  the proper entry point, return a failure indication (FALSE).

	call	FindAndLoadLibrary	;Does POINTLIB.DLL exist?
	or	ax,ax			;NULL handle returned?
	jnz	@F			;Yes, return back error indication.
	jmp	ca_leave		;...
@@:					;...

	mov	[HLib],ax		;Save handle returned.

	mov	bx,CodeOFFSET ProcName	;CS:BX points at procedure name.
	cCall	GetProcAddress,<ax,cs,bx>
	mov	cx,ax			;If null pointer returned, free
	or	cx,dx			; library and return error.
	jz	ca_free_library 	; ...
	mov	[seg_lpfnProcAddress],dx;Save entry point returned.
	mov	[off_lpfnProcAddress],ax;...

IF 0
; POINTLIB.DLL exists and it exports the "MouseControlPanel" entry point, so
;  we can proceed normally.

	mov	ax,[wCode]		;Get action to do.
	cmp	al,CPL_DBLCLK		;Should we launch the dialog box?
	je	ca_dblclk		;Yes, go do it.
	cmp	al,CPL_INQUIRE		;If it is the INQUIRE action, do it.
	je	ca_inquire		;...
	mov	al,1			;For all others, return a TRUE value
	jmp	short ca_return		; and leave (returning 1 as the TRUE
					; value also has the effect of
					; returning the correct value for a
					; CPL_GETCOUNT function).

ca_inquire:				;We are doing a CPL_INQUIRE message.
	les	di,[dw2]		;Point at the CPLINFO structure.
	assumes	es,nothing		;...
	mov	ax,IDI_MOUSE		;Assume we have a mouse.
	mov	bx,IDS_MOUSE_NAME	;...
;	mov	cx,IDS_MOUSE_INFO	;...

.ERRNZ	(IDI_MOUSE AND 0FF00h)		;We assume that AX has 0.

	cmp	[fBallpoint],ah		;Do we have a Ballpoint?
	jz	@F			;Nope, values are set correctly.
	mov	ax,IDI_BALLPOINT	;Set up values for a Ballpoint.
	mov	bx,IDS_BALLPOINT_NAME	;...
;	mov	cx,IDS_BALLPOINT_INFO	;...
@@:
	mov	es:[di].cpli_idIcon,ax	;Fill in CPLINFO structure.
	mov	es:[di].cpli_idName,bx	;...
;	mov	es:[di].cpli_idInfo,cx	;...

	inc	ax			;Make sure we return a non-zero value!
	jmp	short ca_return		;...

ca_dblclk:				;AX has CPL_DBLCLK
	cCall	lpfnProcAddress,<hWnd,ax,dw1,dw2>
					;It returns with proper return value
					; in AX.
ELSE	;NOT 0
	cCall	lpfnProcAddress,<hWnd,wCode,dw1,dw2>
	cmp	[wCode],CPL_NEWINQUIRE	;If this is the NEWINQUIRE message, we
	jne	ca_return		; need to copy the icon being returned
	or	ax,ax			; because it disappears when we free
	jz	ca_return		; POINTLIB.DLL!

	push	ax			;Save return value from POINTLIB.

; Get the entry point for the CopyIcon procedure which is in USER.

	mov	ax,CodeOFFSET UserModuleName	;Get the procedure
	cCall	GetModuleHandle,<cs,ax>		; address for the
	or	ax,ax				; CopyIcon function.
	jz	ca_error			; ...
	mov	bx,CodeOFFSET CopyIconName	; ...
	cCall	GetProcAddress,<ax,cs,bx>	; ...
	mov	[seg_lpfnCopyIcon],dx		; ...
	mov	[off_lpfnCopyIcon],ax		; ...
	or	ax,dx				; ...
	jnz	ca_copy_icon			; ...

ca_error:				;Error. AX=0.
	pop	bx			;Throw away saved return value.
	jmp	short ca_return		;Return error indication.

ca_copy_icon:
	les	di,[dw2]		;Point at the NEWCPLINFO structure.
	assumes	es,nothing		;...

	mov	ax,es:[di].ncpli_hIcon	;Copy the icon.
	save	<es,di>			;...
	cCall	lpfnCopyIcon,<hInst,ax>	;...
	or	ax,ax			;Fail if copy was not successful.
	jz	ca_error		;...

	mov	es:[di].ncpli_hIcon,ax	;Save handle of copied icon.

	pop	ax			;Restore return value.
ENDIF	;NOT 0

ca_return:
ca_free_library:			;AX has return value.
	save	<ax>
	cCall	FreeLibrary,<HLib>	;Free library.

ca_leave:				;AX has return value.
	cwd				;Returning a long.

cEnd	CplApplet

;---------------------------Private-Routine------------------------------;
; FindAndLoadLibrary - Find POINTLIB.DLL and load it
;
; POINTLIB.DLL will be searched for, and if found, it will be loaded. We will
;	first search in the directory given by the MOUSE environment
;	variable. If not set or if it doesn't contain a valid path, we
;	will search the directory from where the
;	driver was loaded. If unable to find it, we will let Windows
;	perform its default search for the library.
;
; Entry:
;	None
; Returns:
;	AX		Handle of library that was loaded
; Error Returns:
;	AX		0
; Registers Preserved:
;	DS
; Registers Destroyed:
;
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

PointFilename	DB	'\POINTLIB.DLL',0
SIZE_PointFilename EQU	$-PointFilename

cProc	FindAndLoadLibrary,<NEAR,PUBLIC,WIN,PASCAL,NODATA>,<ds>
	localW	HMem
	localW	HLib
cBegin	FindAndLoadLibrary

	xor	ax,ax			;Set HLib to NULL in case of error.
	mov	[HLib],ax		;...

; Allocate a block of memory to be used to build paths in and for structures
;	needed for OpenFile.

	mov	bx,GMEM_MOVEABLE		 ;Allocation flags.
	mov	ax,SIZE_PATH_BUFFER+SIZE OFSTRUCT;Size to allocate as a long.
	cwd					 ;...
	cCall	GlobalAlloc,<bx,dx,ax>
	or	ax,ax			;NULL handle returned?
	jz	fall_leave		;Yes, leave with error.
	mov	[HMem],ax		;Save handle.

	cCall	GlobalLock,<ax>		;Lock memory and get pointer to block.
	mov	cx,dx			;If lock failed, free the memory and
	or	cx,ax			; leave with an error.
	jz	fall_free_memory	; ...

	mov	es,dx			;Point at block of memory.
	mov	di,ax			;...
	assumes es,nothing		;...

	mov	es:[di+SIZE_PATH_BUFFER].of_cBytes,SIZE OFSTRUCT

; Search for POINTLIB.DLL in path given by MOUSE environment variable.

	push	ds			;Save DS.
	call	FindEnvironmentPaths	;Get list of paths from environment.
	assumes ds,nothing		;DS:SI points at list.
	jc	fall_try_where_loaded_a	;MOUSE environment variable not found.

fall_try_next_path:
	call	GetNextPath		;ES:DI has next path from DS:SI.
	pop	ds			;Restore addressability.
	assumes	ds,Data
	jc	fall_try_where_loaded	;No path given - try where loaded.

fall_add_filename:			;BX has offset following path.
	mov	ax,CodeOFFSET PointFilename
	mov	cx,SIZE_PointFilename
	call	AppendFileName		;Append filename given by AX and CX.
	call	DoesLibraryExist	;Determine if library exists.
	jnc	fall_found_library	;Yes, return handle.
	jmp	short fall_try_default	;No, try default search.

fall_try_where_loaded_a:
	pop	ds			;Restore DS.
	assumes	ds,Data
	
fall_try_where_loaded:
	call	FindPathToDriver	;Fill in path to directory where
	jnc	fall_add_filename	; the driver was loaded from.

fall_try_default:				;Let Windows do default search.
	mov	ax,CodeOFFSET PointFilename+1	;Fill in path as POINTLIB.DLL
	mov	cx,SIZE_PointFilename-1		; with no leading \.
	xor	bx,bx				;Index into ES:DI.
	call	AppendFileName
	call	DoesLibraryExist	;Did Windows find it for us?
	jc	fall_unlock_memory	;Nope, leave with error.

fall_found_library:			;AX has handle to library.
	mov	[HLib],ax

fall_unlock_memory:
	cCall	GlobalUnlock,<HMem>	;Unlock memory block.

fall_free_memory:
	cCall	GlobalFree,<HMem>	;Free allocated memory.

fall_leave:
	mov	ax,[HLib]		;Return back handle.
	assumes	ds,Data			;Because DS is restored!

cEnd	FindAndLoadLibrary

;---------------------------Private-Routine------------------------------;
; DoesLibraryExist - Check to see if library exists.
;
; This procedure will attempt to load the library given by the path passed
;	in. If successful, it will return back the handle to the library.
;
; Entry:
;	ES:DI		Contains file name to load.
; Returns:
;	Carry clear	No error
;	AX		Handle of library that was loaded
; Error Returns:
;	Carry set
; Registers Preserved:
;
; Registers Destroyed:
;
; Calls:
;
; History:
;-----------------------------------------------------------------------;

;------------------------------Pseudo-Code------------------------------;
; {
; }
;-----------------------------------------------------------------------;

	assumes cs,Code
	assumes ds,Data
	assumes es,nothing
	assumes ss,nothing

KeyboardModuleName	DB	'KEYBOARD',0
OemToAnsiName		DB	'OemToAnsi',0

cProc	DoesLibraryExist,<NEAR,PUBLIC,WIN,PASCAL,NODATA>
	localD	lpBuffer
	localD	lpfnOemToAnsi
cBegin	DoesLibraryExist

	mov	[seg_lpBuffer],es		;Save pointer to buffer.
	mov	[off_lpBuffer],di		;...

	mov	ax,CodeOFFSET KeyboardModuleName	;Get the procedure
	cCall	GetModuleHandle,<cs,ax>			; address for the
	or	ax,ax					; OemToAnsi function.
	jz	dle_test_invalid_handle			; ...
	mov	bx,CodeOFFSET OemToAnsiName		; ...
	cCall	GetProcAddress,<ax,cs,bx>		; ...
	mov	[seg_lpfnOemToAnsi],dx			; ...
	mov	[off_lpfnOemToAnsi],ax			; ...
	or	ax,dx					; ...
	jz	dle_test_invalid_handle			; ...

	les	di,[lpBuffer]
	cCall	lpfnOemToAnsi,<es,di,es,di>

	les	di,[lpBuffer]
	mov	ax,OF_EXIST		;Just test for existence.
	lea	bx,[di+SIZE_PATH_BUFFER];ES:BX points at OFSTRUCT.
	cCall	OpenFile,<es,di,es,bx,ax>
	inc	ax			;Test for failure.
	stc				;Assume error.
	jz	dle_leave		;Leave if error.

	les	di,[lpBuffer]
	cCall	LoadLibrary,<es,di>	;Attempt to load the library.

dle_test_invalid_handle:
	cmp	ax,32			;Set carry if handle is invalid.

dle_leave:
	les	di,[lpBuffer]		;Restore ES:DI upon leaving.

cEnd	DoesLibraryExist

sEnd	Code

end
