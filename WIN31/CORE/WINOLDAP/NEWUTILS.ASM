;************************************************************************
TITLE NEWUTILS.ASM
;************************************************************************
;	(C) Copyright MICROSOFT Corp., 1990-1991, All Rights Reserved
;
;   Title:	NewUtils.asm - utility functions used by winnewap.
;		This file Contains routines to get and manipulate the   
;		switcher's structure. It also contains routines to find 
;		out the result of the old app switched to by the switcher
;		in response to SetSwitchFlag
;
;   Version:	3.01
;
;   Date:	29-Dec-1990
;
;   Author:	SandeepS
;------------------------------------------------------------------------
;
;   Change log:
;	   DATE	        REV		Description
;	-----------   --------  -----------------------------------		
;
;========================================================================

PMODE32 = 0
PMODE	= 1			;we are blowing off 8086.

;************************************************************************
;			I N C L U D E S
;************************************************************************

	include cmacros.inc
	include pdb.inc
	include macros.mac
	include switch.inc
	include windows.inc
	include	woapif.inc

;*************************************************************************
;			M A C R O S
;*************************************************************************

smov	MACRO	s1,s2
	push	s2
	pop	s1
ENDM

;*************************************************************************
;			C O N S T A N T S
;*************************************************************************

SHFT_DOWN	equ	1
CTRL_DOWN	equ	2
ALT_DOWN	equ	4
ENHANCED_KEY	equ	8
CTRL_ALT_DOWN	equ	6
SHFT_CTRL_ALT	equ	7

;*************************************************************************
; 			External WINDOWS  calls
;*************************************************************************

	ExternFP	GetCurrentPDB	
	ExternFP	WinoldapCall
	ExternFP	GetWinoldapHooks	;kernel

;*************************************************************************
;			External function calls
;*************************************************************************

	ExternNP	GetOemChar		;newwlist.c
	ExternNP	Ctryoptimize		;winnewap.c	

;*************************************************************************
;			E X T E R N A L S
;*************************************************************************

	ExternW		MinDiskSpaceReq		;winnewap.c	
	ExternW		Scratch_Handle		;winnewap.c
	ExternW		hGlobalInstance		;winnewap.c
	ExternW		pifMaxMem		;newpif.asm
	ExternW		pifMinMem		;newpif.asm
	ExternW		pifMaxXmsK		;-do-
	ExternW		pifMinXmsK		;-do-
	ExternB		pifExtraFlags		;-do-
	ExternB		pifFlags		;-do-
	ExternB		pifMsFlags		;-do-
	ExternB		pifBehavior		;-do-
	ExternB		pifHotKeys		;-do-
	ExternB		DosAppNumber		;winnewap.c
	ExternB		SwapPath1		;winnewap.c
	ExternB		SwapPath2		;winnewap.c
	ExternB		C_SwitcherID		;(WINNEWAP.C)
	ExternW		index			;newwlist.c
	ExternB		TempBuf			;newwlist.c
	ExternW		shell_active		;newwlist.c
	ExternB		Pgm_List		;newwlist.c
	ExternB		num_pgms		;newwlist.c
	ExternD		switchinfoaddr		;winnewap.c
	ExternW		Send_To			;winnewap.c
	ExternB		ErrorType		;winnewap.c
	ExternB		ErrorSubType		;winnewap.c
	ExternW		gmhWnd			;winnewap.c
	ExternW		Send_Error		;winnewap.c
	ExternA		__WINFLAGS		;from kernel.
	ExternB		SaveExeName		;from winnewap.c
	ExternB		CtrlEscPressed		;winnewap.c
	ExternD		SetXmsSizeTo		;winnewap.c
	ExternB		SwitcherColor		;winnewap.c
	ExternB		GrabberName		;winnewap.c
	ExternB		SysIniFlags		;winnewap.c
	ExternW		AppExitCode		;winnewap.c
IFDEF	WINRUN
	ExternB		nextaction		;winnewap.c
	ExternB		wxexe			;winnewap.c
	ExternW		wxnCmdShow		;winnewap.c
	ExternB		shcurntdir		;winnewap.c
	ExternB		wxcmdline		;winnewap.c
ENDIF
	ExternW		lowheapsize		;winnewap.c
	ExternB		emm386			;winnewap.c
	ExternW		xmsoptsize		;winnewap.c

;-----------------------------------------------------------


_TEXT	segment word public 'CODE'

	assume	cs:_TEXT		

IFDEF	DEBUG

cProc DebugOut,<NEAR,PUBLIC,PASCAL>,<ds,dx,cx,bx,ax>
	parmD	debugstr
	parmB	strlength
cBegin
	lds	dx,debugstr
	xor	bx,bx
	mov	bl,strlength
	add	bx,dx
	mov	ax,0a0dh
	mov	[bx],ax
	xor	cx,cx
	mov	cl, strlength
	add	cx,2
	mov	bx, 0003h
	mov	ah,040h
	int	21h
cEnd

ENDIF	

;**************************************************************************
; NAME:	TranslateFlags
; DESCRIPTION:
;	This function provides a translation between pif flags and switcher
;	structure flags.
; Entry: ES:DI -> Correct program entry in the switcher struct.
; Exit:	 None
; Uses:  NONE
;**************************************************************************

TranslateFlags proc near

	mov	es:[di].Program_Flags,0		;initialize

	test	pifBehavior,fNoSwitch		;switch disabled ?
	jz	@F				
	or	es:[di].Program_Flags,F_NO_SWITCH ;disable switching
@@:

	test	pifBehavior,fGraphics		;graphics mode app ?
	jz	@F				
	or	es:[di].Program_Flags,F_GRAPHICS ;graphics app.
@@:

	test	pifHotKeys,fNoAltTab		;is alt tab disabled ?
	jz	@F
	or	es:[di].Program_Flags,F_NO_ALT_TAB ;disable alt tab
@@:

	test	pifHotKeys,fNoAltEsc		;is alt-esc disabled ?
	jz	@F
	or	es:[di].Program_Flags,F_NO_ALT_ESC ;disable alt esc
@@:

	test	pifHotKeys,fNoCtrlEsc		;CTRL-ESC disabled ?
	jz	@F
	or	es:[di].Program_Flags,F_NO_CTRL_ESC ;disable ctrl-esc
@@:

	test	pifHotKeys, fNoAltPrtSc or fNoPrtSc ;prt sc disabled ?
	jz	@F
	or	es:[di].Program_Flags,F_NOPRTSC	    ;disable printscreen.
@@:

	test	pifHotKeys,fNoSaveVid286	;do we want avoid saving video ?
	jz	@F				;NO
	or	es:[di].Program_Flags,F_NOSAVESCREEN	;don't save scrren.
@@:

	test	pifMsFlags,fDestroy		;close on exit ?
	jz	@F
	or	es:[di].Program_Flags,F_NO_PAUSE   ;enable fdestroy.	
@@:
	ret

TranslateFlags endp	


;*********************************************************************
; NAME: InitializeWoaMagic(void)
;
; DESCRIPTION:
;	Sets a bit in the PDB struct for the benefit of kernel so 
;	that kernel can succed IsWinoldapTask call on the old app.
;	Also call kernel to uncache file handles so that old app can
;	use them.
; ENTRY: None
; Exit:  None
; Uses:  None
;*********************************************************************

cProc	InitializeWoaMagic,<NEAR,PUBLIC,PASCAL>,<es,ax>

cBegin
	cCall	GetCurrentPDB		;returns current PDB in AX
	mov	es,ax			;es:00 points to PSP.
	or	byte ptr es:[PDB_GlobalHeap],1
	mov	ax,1
	cCall	WinoldapCall,<ax>	;ask kernel to uncache file handles.
cEnd

;*********************************************************************
; NAME: MakeDummyCall(void)
;
; DESCRIPTION:
;	sets the WoaHotKeyState flag in the switcher.Makes a 
;	getkeystatus call to allow the switcher to switch out.
;	It also swaps back the old program_name field in the
;	global switcher struct so that restart will work.
; ENTRY: None
; EXIT: None
; USES: None 
;*********************************************************************

cProc MakeDummyCall,<NEAR,PUBLIC,PASCAL>,<ax,cx,es,si,di>
	
cBegin
	mov	ax,4b80h		;set the switch req. bit.
	int	2fh
	mov	ah,0bh
	int	21h
; Now replace the earlier program name. Useful for Exit and Restart.
	lea	si,SaveExeName		
	les	di,switchinfoaddr
	push	di
	lea	di,es:[di].Program_Name
	mov	cx,80
	rep	movsb
	pop	di
	lea	di,es:[di].Parameters
	mov	word ptr es:[di],0D00h
cEnd

;************************************************************************
; NAME: ZeroOutBlock(hWnd, Size)
;
; DESCRIPTION:
; 	Zeros out the block pointed to by hWnd of size Size.
; ENTRY: None
; Exit:	 None
; Uses:  None
;************************************************************************

cProc	ZeroOutBlock,<NEAR,PUBLIC,PASCAL>,<es,di,ax,cx>

	parmW	BlockhWnd
	parmW	BlockSize

cBegin
	mov	ax,BlockhWnd
	mov	es,ax
	xor	di,di	
	mov	cx,BlockSize
	shr	cx,1		; convert to words.
	mov	ax,0
	rep	stosw
cEnd

IFDEF	0
.386
cProc	ZeroOutSp,<NEAR,PUBLIC,PASCAL>,<es,edi,ax,ecx>
	parmW	Block
	parmD	Blocksz
cBegin
	mov	ax,Block
	mov	es,ax
	xor	edi,edi
	mov	ecx,Blocksz
	shr	cx,1
	mov	ax,'XX'
	rep	stosw
cEnd
.8086
ENDIF

;*********************************************************************
; NAME: SetSwitchFlag(void)
;
; DESCRIPTION:
;	Makes all windows apps have same pgm id etc.brings the last
;	task to the top of the list, later we will set the flag in 
;	the switcher for WOA_ALT_ESC. This functions also sets 
;	XMSSaveSize field from the switcher to the largest XMS user 
;	from the old apps.
; ENTRY: None
; EXIT:  None
; USES:  None
;**********************************************************************

cProc SetSwitchFlag,<NEAR,PUBLIC,PASCAL>,<ax,bx,cx,dx,es,si,ds,di,bp>

cBegin
 	cCall	Ctryoptimize			
	cCall	_C_MAKE_LOOK_ALIKE		;make windows entries alike.
	mov	dx,xmsoptsize			;get size for optimization
	lds	di,switchinfoaddr		;setup for totop_ith_list
	push	dx				;save size of optimization.
	mov	bl,[di].Num_Programs		;make last entry first.
	call	_TOTOP_ITH_LIST_PROGRAM_ENTRY	;make last entry first.
	pop	dx
	mov	word ptr [di][0].XMSSaveSize,0
	mov	word ptr [di][2].XMSSaveSize,0
	or	dx,dx				;do we want a save XMS ?
	jz	NoAdjustXMS_Size		;No.
	mov	ax,dx				;convert kb to bytes.
	mov	bx,1024	
	add	ss:MinDiskSpaceReq, ax		;
	jnc	SHORT @F
	sub	ss:MinDiskSpaceReq, ax
	pushem	dx,ax
	mov	dx, word ptr [di][2].XMS_Size
	mov	ax, word ptr [di][0].XMS_Size
	div	bx
	add	ss:MinDiskSpaceReq, ax
	popem	dx,ax
@@:
	mul	bx				;dx:ax contains fixed XMS.	
	mov	word ptr [di][0].XMSSaveSize, ax
	mov	word ptr [di][2].XMSSaveSize, dx
	
NoAdjustXMS_Size:
cEnd

;*************************************************************************
; Word ShouldXmsOpt(void)
;  Sets the GF_XMS_TOBE_SWAPPED flag if required thru SetXMSFlag.
;  Also returns the size of the largest XMS user
;*************************************************************************

cProc	ShouldXmsOpt,<NEAR,PUBLIC,PASCAL>,<bx,si,cx,dx,ds,di>
cBegin
	lds	di,switchinfoaddr
	call	SetXmsFlag
	mov	ax,dx		;will return size.
cEnd

;*************************************************************************
; NAME: SetXMSFlag
; DESCRIPTION:
;	looks if more than one apps use xms, if yes, then we set the 
; 	global flag GF_XMS_TOBE_SWAPPED
; Entry:
;	DS:DI -> SwitchInfoAddr
; Exit:
;	DX = the value to be set for XMSSaveSize in KB
; USES: BX,SI,CX,AX
;*************************************************************************

SetXMSFlag	proc near

	xor	bx,bx				;count for #XMS users.
	mov	dx,bx				;XMS_SIZE in kb
	lea	si,[di].Program_List
	mov	cx,MAX_NUM_PROGRAMS
SXF_Loop:	
	test	[si].Program_Flags,F_FREE
	jnz	SXF_NEXT			;no need to test.
	test	[si].Program_Flags,F_SHELL	;is this shell
	jnz	SXF_Shell
	test	[si].Program_Flags,F_WINDOWS_TASK 
	jnz	SXF_Next			;we know all behave similarly.
SXF_Shell:
	mov	ax,[si].XMS_Req			;we have an old app/Shell
	or	ax,[si].XMS_Want
	jz	SXF_Next
	inc	bx				;old app, could use XMS.
	test	[si].Program_Flags,F_WINDOWS_TASK
	jnz	SXF_Next			;We don't care about Shell ?
	mov	ax,[si].XMS_Req			;Now only old app.
	cmp	ax,[si].XMS_Want
	jae	ReqMoreThanWanted
	mov	ax,[si].XMS_Want
ReqMoreThanWanted:				;We have ax=max(req, wanted)
	cmp	dx,ax
	jae	SXF_Next
	mov	dx,ax
SXF_Next:
	add	si,SIZE Switch_Entry		;go to next entry
	loop	SXF_Loop			;check all except last entries
	cmp	bx,1				;how many users ?
	ja	SXF_Set				;more than 1.
	and	[di].Global_Flags,NOT GF_XMS_TOBE_SWAPPED
	xor	dx,dx				;We don't want any hacks.
	ret
SXF_Set:
	or	[di].Global_Flags,GF_XMS_TOBE_SWAPPED
	ret
SetXMSFlag	endp

;*********************************************************************
; NAME: Get_Window_On_Top(hWnd)
;
; DESCRIPTION:
;	Gets the task with window hwnd to top
; ENTRY: None
; Exit: None
; USES: None
;*********************************************************************

cProc	Get_Window_On_Top,<NEAR,PUBLIC,PASCAL>,<ax,dx,di,ds,es,bx,cx,si>
	parmW	Win_Hwnd
cBegin
	lds	di,switchinfoaddr	;ds:di -> switcher struct.
	mov	dx,Win_Hwnd		;setup for _GET_ON_TOP.
	call	_GET_INDEX		
	or	bl,bl			;already on top/nonexistent.
	jz	@F
	call	_TOTOP_ITH_LIST_PROGRAM_ENTRY
@@:
cEnd

;**********************************************************************
; NAME: _GET_INDEX
;
; DESCRIPTION:
;	 given a window handle, we get the Z-order index of the window.
; ENTRY:
;	 dx = window handle to be searched.
;	 ds:di -> gresswitchinfo.
; EXIT:
;	 bl = index
; USES: ax,cx,bx,si,dx
;**********************************************************************

_GET_INDEX proc

	xor	cx,cx	
	mov	cl,[di].Num_Programs
	inc	cx				;Get number of programs(base 0)
	xor	bx,bx
loop_Top:
	push	bx
	push	cx				;save cx,bx
	call	Get_Ith_List_Program_Entry	;get the ith entry
	pop	cx
	pop	bx
;ds:si -> entry
	cmp	word ptr [si].Window_Handle,dx	;is this the right entry ?
	jz	@F				
	inc	bl				;No, Get next entry
	loop	loop_Top
	mov	bl,0				;window handle absent.
@@:
	ret
_GET_INDEX endp

;*************************************************************************
; NAME: _TOTOP_ITH_LIST_PROGRAM_ENTRY
; DESCRIPTION:
;	Given a Z-Order Index, get the entry to the top.  
; ENTRY:
;	ds:di -> Switch_Info struct
;	bl = index to the program in the linked list
; EXIT:
;	ds:si -> bl'th program entry and that is moved to the top
; USES:  ax,dx,cx 
;*************************************************************************

_TOTOP_ITH_LIST_PROGRAM_ENTRY proc 

      push bx		       		;save logical node number
      or   bl,bl			;is it already at top ?
      jz   totop_exit			;yes, not much to do 

      cmp  bl,[di].Num_Programs		;last in the list ?
      jnz  neither_first_nor_last	;no.
      dec  bl				;previous node
      call Get_Ith_List_Program_Entry	;DS:SI -> previous node.
      mov  al,[si].Next_In_List	        ;node # of node we wanna move to top
      mov  [di].First_In_List,al	;new top node all other links OK
      xor  bl,bl			;need pointer to top node
      jmp  short totop_exit		;done

neither_first_nor_last:

      push bx				;save
      mov  bl,[di].Num_Programs		;last node in list
      call Get_Ith_List_Program_Entry	;DS:SI -> last node in the list
      mov  dx,si			;save pointer
      pop  bx				;restore
      push dx				;save pointer to last node

; get a pointer to the desired node.

      push bx				;save
      call Get_Ith_List_Program_Entry	;DS:SI -> node we want to move to top
      pop  bx				;get back node number
      mov  al,[si].Next_In_List	   	;get the node following it

; link the previous node to the next node.

      push si				;save the pointer to the node.
      push ax			   	;al has pointer to next node
      dec  bl				;prev node, can't be < 0
      call Get_Ith_List_Program_Entry	;ptr to prev node
      pop  ax				;get back saved ptr to next node
      mov  ah,[si].Next_In_List		;get the physical node num of this node
      mov  [si].Next_In_List,al		;link prev to next, skiping this node

; make the desired node the head of the list.

      mov  al,ah			;save desired nodes physical index
      xchg [di].First_In_List,ah	;point start to this node

; chain the desired node to the original top of the list

      pop  si				;get back ptr to this node
      mov  [si].Next_In_List,ah 	;chain to the original top node

; make last node point to the desired node.

      pop  si				;was pushed into DX, ptr to last node
      mov  [si].Next_In_List,al		;last points to new first

; need pointer to top node.

      xor  bl,bl			;now the node is at top

totop_exit:

      call Get_Ith_List_Program_Entry	;get back a pointer to the top node
      pop  bx				;restore original node number

      ret

_TOTOP_ITH_LIST_PROGRAM_ENTRY endp

;************************************************************************
; NAME: _C_DEL_XK_TASKS
; DESCRIPTION:
;	deletes all windows task entries from the global switcher struct.
; ENTRY: NONE
; EXIT: NONE
; USES: NONE
;************************************************************************
cProc	_C_DEL_XK_TASKS,<NEAR,PUBLIC,PASCAL>,<ax,bx,cx,dx,es,di,si,bp,ds>
cBegin
	lds	di,switchinfoaddr	;ds:di -> gresswitchinfo
	call	_DEL_WINDOWS_TASKS	
cEnd

;************************************************************************
; NAME: _C_MAKE_LOOK_ALIKE
;
; DESCRIPTION:
; 	Makes all the etries corresponding to the windows tasks LOOK like
; 	they are same except for the title bar and hotkeys.
;
;************************************************************************
cProc	_C_MAKE_LOOK_ALIKE,<NEAR,PUBLIC,PASCAL>,<ax,cx,es,di,si,ds>
cBegin
	lds	di,switchinfoaddr
	call	_MAKE_ALIKE
cEnd

;*************************************************************************
; NAME: _C_ADD_PARAMS:
; DESCRIPTION:
; 	Given parameters and their length, adds them in the switcher 
;	structure.
;
;*************************************************************************
cProc _C_ADD_PARAMS,<NEAR,PUBLIC,PASCAL>,<ax,bx,cx,dx,ds,es,di,si>
	parmD	ParamString
	parmB	PLen
cBegin	
	les	di,switchinfoaddr	;es:di -> switchinfo.
	lea	si, SwitcherColor
	push	di
	lea	di, es:[di].Screen_Back
	mov	cx,3
	rep	movsb
	pop	di

	mov	es:[di].Exit_Code,0	;reset exit code
	mov	es:[di].ExitCodeOwner,-1;to detect If we were started.
	mov	al,es:[di].Switcher_ID	;get the switcher ID
	mov	C_SwitcherID,al		;save it 	

	and	es:[di].Global_Flags, not GF_NET_ASYNC_SWITCH_OK
	test	SysIniFlags, ASYNCSWITCHOK
	jz	@f
	or	es:[di].Global_Flags, GF_NET_ASYNC_SWITCH_OK
@@:
	push	di			;save di
	lds	si,ParamString		;ds:si points to parameters.
	lea	di,es:[di].Parameters	;es:di -> parameters in switch info.
	xor	cx,cx
	mov	cl,ds:[si]		;get length
	add	cl,2
	rep	movsb

	pop	di			;get back di. Now get the swap paths.
	
cEnd

;**************************************************************************
; NAME: IsWindowFresh (Wnd hWindow);
; DESCRIPTION:
;	returns ZERO iff hWindow is in the switcher's task list. 
; ENTRY = EXIT = USES = NONE.
;**************************************************************************

cProc IsWindowFresh,<NEAR, PUBLIC, PASCAL>,<ds,cx,di>
	parmW	hWindow
cBegin

	lds	di,switchinfoaddr
	mov	cx, MAX_NUM_PROGRAMS
	lea	di,[di].Program_List
	mov	ax, hWindow
@@:
	cmp	ax, [di].Window_Handle
	jz	@F
	add	di, SIZE Switch_Entry
	loop	@B
@@:
	sub	ax, [di].Window_Handle	; returns zero if 
cEnd	

;***********************************************************************
; NAME: Task_Finished
; DESCRIPTION:
;	Finds the window to be activated,
;	Finds the window, if any, to send a message and the error code.
; ENTRY = EXIT = USES = NONE	
;***********************************************************************
cProc	Task_Finished,<NEAR,PUBLIC,PASCAL>,<ax,bx,cx,dx,si,di,es,ds>
cBegin
	push	ds
	lds	di,switchinfoaddr
IFDEF	WINRUN
	test	[di].Global_Flags, GF_WINRUN
	jz	@F
	and	[di].Global_Flags, NOT GF_WINRUN
	and	[di].Global_Flags, NOT GF_CTRLESCSWTCH
	mov	cx,[di].nCmdShow		;Winexec param
	pop	ds
	mov	wxnCmdShow,cx
	or	nextaction, GF_WINRUN		;next action is to winexec. 
	smov	es,ds				;es = data seg
	lea	di,wxexe			;es:di = exename for shellexec
	lea	ax,wxcmdline			;es:ax = cmdline for shellexec
	lea	bx,shcurntdir			;es:bx = curntdir for shellexe
	push	ds				;done for later pop
	lds	si,switchinfoaddr
;copy exe to shellexec
	push	si
	lea	si,[si].WXExeName
	mov	cx,80
	rep	movsb				;copy it.
	pop	si
;copy current directory for shellexec
	push	si
	lea	si,[si].WXCurntDir
	mov	di,bx
	mov	cx,68
	rep	movsb
	pop	si
;copy cmdline for shellexec
	push	si
	lea	si,[si].Parameters
	mov	di,ax
	mov	cx,130
	rep	movsb
	pop	di				;ds:[di] = switchinfoaddr
@@:
ENDIF
	test	[di].Global_Flags, GF_CTRLESCSWTCH
	jz	@F
	and	[di].Global_Flags, NOT GF_CTRLESCSWTCH 
	pop	ds
	mov	CtrlEscPressed,TRUE
	push	ds
	lds	di,switchinfoaddr
@@:
	call	_GET_DELETED
	mov	cx,[di].Exit_Code		;get exit code
	mov	[di].Exit_Code,0		;make exit code 0
	mov	bx,[di].ExitCodeOwner
	mov	[di].ExitCodeOwner,-1		;reset.
	smov	es,ds
	pop	ds

;ax = Window Handle of exited oldapp. (if dx != -1)
;dx = Window Handle of new app to be activated.
;cx = exit_code.
;bx = window handle of the culprit.

	mov	Scratch_Handle,dx		;task to be activated.
	mov	Send_To,ax			;send message to
	mov	ErrorType,ch			;the error code.
	mov	ErrorSubType,cl			;error subtype
	mov	Send_Error,bx
	mov	cx,es:[di].ExitCode
	mov	AppExitCode,cx
cEnd

;************************************************************************
; NAME: Started_App(hWnd)
; DESCRIPTION: finds out if a particular app has been started by the 
;	       switcher.
; ENTRY: NONE
; EXIT:  AX = 0 iff the app has not started.
; USES: NONE
;************************************************************************

cProc Started_App,<NEAR,PUBLIC,PASCAL>,<ds,di,cx,bx>
	
	parmW	hWindow

cBegin

	xor	ax,ax				;assume app wasn't started.
	mov	bx,hWindow
	lds	di,switchinfoaddr
	lea	di,[di].Program_List
	mov	cx,MAX_NUM_PROGRAMS
@@:
	cmp	[di].Window_Handle,bx
	jz	@F				;get out.
	add	di,SIZE Switch_Entry
	loop	@B
	mov	ax,1				;we couldn't find our entry.
	jmp	short SA_Ret			;this => deleted app.
	
@@:
	mov	ax,[di].Program_Id		;ax != 0 => App was started.
SA_Ret:

cEnd

;**********************************************************************
; NAME: _C_ADD_PROGRAM
; DESCRIPTION:
; 	adds the given program and changes the flags accordingly.
; ENTRY = EXIT = USES = NONE
;********************************************************************

cProc	_C_ADD_PROGRAM,<NEAR,PUBLIC,PASCAL>,<ax,bx,cx,dx,ds,es,si,di>

	parmD	TitleStr		;Program_Title
	parmB	Len
	parmD	ExeStr			;Exe name
	parmB	ELen
	parmB	Windows_Flag		;Is this oldapp ?
	parmW	Flags			;flags
	parmW	Win_hwnd		;window handle of pgm.
	parmD	A_Hotkey

cBegin

	cld

	push	ds
	lds	di,switchinfoaddr
	call	_ADD_ENTRY		;entry is added, ds:si -> new entry.

	smov	es,ds			
	mov	di,si			;es:di -> 0th entry.
	pop	ds

;;Now es:di -> ith entry.

	mov	cx,Win_hwnd		;copy the window handle of the app.
	mov	word ptr es:[di].Window_Handle,cx
	
	mov	es:[di].HK_Shift_State,0	;initialize.
	mov	es:[di].HK_Scan_Code_1,0
	mov	es:[di].HK_Scan_Code_2,0

	mov	ax,word ptr A_Hotkey	;get loword of hotkey.
	or	ax,ax			;is there a hotkey ?
	jz	HK_Done			;No
	
	test	ah,SHFT_DOWN		;is shift key down
	jz	@F			;No
	or	es:[di].HK_Shift_State,2
@@:
	test	ah,CTRL_DOWN
	jz	@F
	or	es:[di].HK_Shift_State,4
@@:
	test	ah,ALT_DOWN
	jz	@F
	or	es:[di].HK_Shift_State,8
@@:
	push	es			;save es
	push	di

	cCall	GetOemChar,<ax>		;get oemchar, ax = extended scancode
	
	pop	di			;es,di are important.
	pop	es			;get back es

	mov	es:[di].HK_Scan_Code_1,ah
	mov	es:[di].HK_Scan_Code_2,al	;initialize the scan codes.

HK_Done:
	
	lds	si,TitleStr		;ds:si to the title
	cmp	Windows_Flag,1		;is this a Windows pgm ?
	jz	Handle_WProgram		;handle windows program

;Not a windows program. Copy title name into
;Program_Title.

	push	di

	lea	di,es:[di].Program_Title
	xor	cx,cx
	mov	cl,Len
	inc	cx
	rep	movsb	

	pop	di

;Now save the exe name

	pushem	si,di,ds,es
	lea	di,SaveExeName
	smov	es,ds
	lds	si,switchinfoaddr
	lea	si,[si].Program_Name
	mov	cx,80
	rep	movsb			;save exename

	popem	si,di,ds,es
	
;Now copy the the exe name.

	push	di

	les	di,switchinfoaddr
	mov	al, es:[di].First_In_List
	mov	DosAppNumber, al
	lds	si,ExeStr
	lea	di,es:[di].Program_Name
	xor	cx,cx
	mov	cl,ELen
	inc	cx
	rep	movsb

	pop	di

;Now set the Flags: remember es:di points to the switch_info entry

	call	TranslateFlags		;xlate pif flags into global flags

;These will be added only once.

	mov	cx,pifMinXmsK
	mov	es:[di].XMS_Req,cx		;min xms required
	mov	cx,pifMaxXmsK
	mov	es:[di].XMS_Want,cx		;max xms desired.
	mov	cx,pifMinMem
	mov	es:[di].Conv_Req,cx		
	jmp	Program_Added

Handle_WProgram:

;Copy the title 
;No other parameters need be set.

	push	di
	
	lea	di,es:[di].Program_Title
	xor	cx,cx
	mov	cl,Len
	inc	cx
	rep	movsb

	pop	di

	mov	ax,0

Program_Added:

cEnd

;************************************************************************
; NAME: _C_GET_LIST_LENGTH:
; DESCRIPTION:
;	gets the length of the switcher list.
; ENTRY = USES = NONE
; EXIT: al = # entries in the list (BASE = 0)
;************************************************************************

cProc _C_GET_LIST_LENGTH,<NEAR,PUBLIC,PASCAL>,<ds,di>
cBegin
	lds	di,switchinfoaddr		
	xor	ax,ax
	mov	al,[di].Num_Programs		;return number of programs.
cEnd

;*************************************************************************
; NAME: _C_FORCE_CLOSE:
; DESCRIPTION: 
; 	given a window handle, walks the list of all the switcher entries and
; 	deletes the entry with the given window handle. It is also expected that
; 	this will be called with old app only. This would also call to delete
;	ALL windows program entries in the switcher.
; ENTRY = EXIT = USES = NONE
;***************************************************************************

cProc _C_FORCE_CLOSE,<NEAR,PUBLIC,PASCAL>,<ax,bx,cx,dx,si,di,es,ds>

	parmW	Win_Hwnd
	
	localB	list_length

cBegin

	cCall	_C_GET_LIST_LENGTH		;get length of list.
	mov	list_length,al
	xor	cx,cx
	mov	cl,al
	inc	cx

loop_look_in_list:				;look at all entries.
	mov	bx,cx
	dec	bx

;get bl'th entry

	pushem	ds,cx,bx
	lds	di,switchinfoaddr
	call	Get_Ith_List_Program_Entry	;ds:si -> entry
	mov	di,si
	smov	es,ds
	popem	ds,cx,bx

;Now es:di -> ith entry

	mov	ax,es:[di].Window_Handle
	cmp	ax,Win_Hwnd			;is this the designated node ?
	jz	@F				;YES, get out
	loop	loop_look_in_list
	jmp	short Force_Close_Ret		;failure

@@:

;we have found the right guy, bl contains the right index

	mov	es:[di].Window_Handle,-1	;erase handle.
	lds	di,switchinfoaddr
	push	bp
	call	_DELETE_PROGRAM_FROM_LIST	;delete the entry.
	pop	bp
Force_Close_Ret:
	
cEnd

;***********************************************************************
; NAME: SetCommandFlag
; DESCRIPTION: sets a flag in program flags of the first program in the
;	       list conveying that this is command.com
; ENTRY = EXIT = USES = NONE
;***********************************************************************
cProc	SetCommandFlag,<NEAR,PUBLIC,PASCAL>,<ds,si,bx,ax,cx,di>
cBegin
	lds	di, switchinfoaddr
IFDEF MINOLDAP
	or	byte ptr [di].cmdcom,1			; set flag.
ELSE
	mov	bx,0
	call	Get_Ith_List_Program_Entry		;
	or	[si].Program_Flags, F_COMMANDCOM	; set flag.
ENDIF
cEnd


cProc	int3,<NEAR,PUBLIC,PASCAL>
cBegin

	int	3

cEnd

;************************************************************************
; NAME: GetSwitcherInfo
; DESCRIPTION: 
;	gets SwapPath1, SwapPath2, C_Switcher_Id etc. from the switcher
;	structure.
; ENTRY = EXIT = USES = NONE
;*************************************************************************

cProc GetSwitcherInfo,<NEAR,PUBLIC,PASCAL>,<di,si,ax,es,cx>
cBegin
	les	di,switchinfoaddr	;es:di -> switcher's info.

	mov	ax,es:[di].LowHeapSizeK
	mov	lowheapsize,ax		;size in paras.
	mov	cl,6
	shr	ax,cl			;convert to kilos.
	inc	ax			;round it off
	mov	MinDiskSpaceReq, ax	;save this mindiskspacereq.

	push	di
	lea	si,SwapPath1		;ds:si -> swappath1 ?
	lea	di,es:[di].Swap_Path1	;es:di -> swappath1
	call	Copyesditodssi		;copy swap path
	pop	di			;es:di -> switcher struct

	push	di
	lea	si,SwapPath2		;second swap path
	lea	di,es:[di].Swap_Path2	;es:di -> second swap path
	call	Copyesditodssi
	pop	di	

	test	es:[di].Global_Flags,GF_EMM386
	jz	@F
	mov	emm386,1		;emm386 is present.
@@:
cEnd

;*************************************************************************
; NAME: GetSwitchInfoAddr
; DESCRIPTION:
;	gets the global switch data's address and sets switchinfoaddr.
;	Also carries out some tests to check if correct switcher is running
;	below windows.
; ENTRY: None
; EXIT:
;	AX = 0	No error
;	   = -1 No switcher
;	   = -2 Second instance of std/real mode.
; USES: NONE
;**************************************************************************

cProc GetSwitchInfoAddr,<NEAR,PUBLIC,PASCAL>,<ds,es,si,di,bx,cx,dx,bp>

cBegin
	xor	dx,dx
	mov 	ax,4a05h			;for the switcher stub.
	mov 	si,CGET_GLOBAL_SWITCH_DATA	
	int	2fh				;gets the address in dx:ax

	cmp	ax,4a05h			;did ax change ?
	jnz	@F				;yes.
	or	dx,dx				;did dx change ?
	jnz	@F				;yes.
	mov	ax,-1				;no switcher.
	jmp	short GetSwitchInfoAddrRet
@@:
	mov	word ptr switchinfoaddr,ax	;save the offset.
	mov	di,ax
	call	getselfromseg			;ax = selector / segment.
	mov	es,ax				;es:di -> gbswitchinfo
	mov	word ptr switchinfoaddr + 2,ax
	mov	ax,-1				;assume error.
	cmp	word ptr es:[di].Signature, '30'
	jnz	GetSwitchInfoAddrRet
	cmp	word ptr es:[di][2].Signature, '01'
	jnz	GetSwitchInfoAddrRet
	mov	ax,-2				;assume error.
	cmp	es:[di].Num_Wpgms,0		;windows programs.
	jnz	short GetSwitchInfoAddrRet	;incorrect switcher.
	xor	ax,ax
GetSwitchInfoAddrRet:
ifdef	DEBUGG
	or	ax,ax
	jz	GSIAOK
	int	3
GSIAOK:
endif
cEnd

;***********************************************************************
; NAME: _C_ADD_ALL_ENTRIES
; DESCRIPTION:
;	Takes entries from Pgm_List and adds them in switcher struct.
; ENTRY = EXIT= USES= NONE
;***********************************************************************

cProc	_C_ADD_ALL_ENTRIES,<NEAR,PUBLIC,PASCAL>,<es,di,ds,si,ax,bx,cx,dx,bp>

cBegin

	mov	cx,index			;loop count.
	lea	si,Pgm_List			;ds:si -> list

CAddLoop:

	les	di,switchinfoaddr		;es:di -> address.
	mov	al,[si].WinApp			
	or	al,al				;is this a windows app ?
	jnz	WinAppCase			;yes.

;this is an old app. We find the entry and copy the hotkey status
	
	push	cx
	lea	di,es:[di].Program_List		
	mov	cx,MAX_NUM_PROGRAMS
	mov	ax,[si].WinHwnd			;will search for WinHwnd
@@:	
	cmp	es:[di].Window_Handle,ax
	jz	@F
	add	di,SIZE Switch_Entry		;go to next entry.
	loop	@B				;may not succeed.
	jmp	short NoOldApp
@@:
	call	HK_Status			;copy hotkey status.

NoOldApp:

	pop	cx
	add	si,SIZE WinInfoStruc		;go to next
	loop	CAddLoop			;loop
	jmp	short List_Finished		;loop is done.
	
WinAppCase:

;we have to add an entry. For this, we need HotKey,App_Title and
;WinHwnd. right now, es:di -> gresswitchinfo,  ds:si -> entry in pgm_list

	pushem	ds,si,cx

	smov	ds,es				;ds:di -> gresswitchinfo
	inc	[di].Num_Wpgms
	call	_ADD_ENTRY			;ds:si -> new added entry.
	mov	[si].Program_Flags,F_WINDOWS_TASK	;put default flags in.
	or	[si].Program_Flags,F_NOSAVESCREEN ;dont save scrren.
	or	[si].Program_Flags,F_GRAPHICS	;put default flags in.
	or	[si].Program_Flags,F_NO_PAUSE
	mov	di,si				;es:di -> entry

	popem	ds,si,cx			;es:di -> entry			

	push	cx
	call	Fill_Common_Info		;fill apptitle,hotkey,winhwnd
	pop	cx
	
	add	si,SIZE WinInfoStruc		;next entry.
	loop	CAddLoop			;go back.

List_Finished:

;we have finished the list. Check if shell_active == 0.
;if not, then we have to copy DefTitle to program_title of
;the last entry and or F_WINDOWS_TASK.

	les	di,switchinfoaddr		;es:di -> gresswitchinfo
	lea	di,es:[di].Program_List
	add	di,MAX_NUM_PROGRAMS * SIZE Switch_Entry
	sub	di,SIZE Switch_Entry

	cmp	shell_active,0			;is shell_active = 0 ?
	jnz	@F				;yes.

	or	es:[di].Program_Flags,F_NOTITLE
	jmp	short	CAdd_Ret

@@:	
;yes, copy the default title, and set shell's flags properly
	
	push	di
	lea	di,es:[di].Program_Title	;TempBuf MUST contain
	lea	si,TempBuf			;MORE WINDOWS APPLICATIONS
	mov	cx,MAX_TITLE
	rep	movsb
	pop	di
	
	and	es:[di].Program_Flags,NOT F_NOTITLE

CAdd_Ret:
	
cEnd
;*********************************************************************
; NAME: CopyGrbName
; DESCRIPTION: copies grabbername from system.ini into global struct
; Entry: NONE
; Exit: NONE
; USES: NONE
;*********************************************************************

cProc	CopyGrbName,<NEAR,PUBLIC,PASCAL>,<si,di,es,cx>
cBegin
	lea	si,GrabberName
	les	di,switchinfoaddr
	lea	di,es:[di].Grabber_Name
	mov	cx,80
	rep	movsb
cEnd

;*********************************************************************
; NAME: ReorderTaskList();
; DESCRIPTION:
;	Will look at Pgm_List and index. and go thru it reordering the
;	switcher's task list.
; ENTRY: DS = Data segment.
; EXIT:  NONE
; USES:  NONE
;*********************************************************************

cProc	ReorderTaskList,<NEAR,PASCAL,PUBLIC>,<ds,si,di,es,bx,cx,ax,dx>
cBegin

	smov	es,ds			;es -> ds.
	lea	si,Pgm_List		;the list compiled in GetListOfWindows
	mov	cx,index		;count # pgms.	
	lds	di,switchinfoaddr	;ds:di-> switcher struct.
@@:
	pushem	es,cx,si
	mov	dx, es:[si].WinHwnd	;get the handle.
	call	_GET_INDEX		;retuns in bl the index.
	call	_TOTOP_ITH_LIST_PROGRAM_ENTRY
	popem	es,cx,si		;bl contains the index.
	add	si, SIZE WinInfoStruc	;next entry.
	loop	@B			;loop thru all entries.
	mov	al,[di].First_In_List	;for testing.
cEnd

;*********************************************************************
; NAME: Fill_Common_Info
; DESCRIPTION:
;	Fills application title, hotkey status, window handle
; Entry: es:di -> entry, ds:di -> WinInfo struct
; EXIT:  None
; Uses:	 CX,AX
;**********************************************************************

Fill_Common_Info proc near

;es:di -> new entry ds:si -> WinInfo struct

;copy program_title.

	pushem	si,di				;save si,di.
	lea	di,es:[di].Program_Title
	lea	si,[si].App_Title
	mov	cx,MAX_TITLE
	rep	movsb				;copy title
	popem	si,di				;get back si and di

;copy window handle.

	mov	ax,[si].WinHwnd
	mov	es:[di].Window_Handle,ax	;save handle.

;copy hotkey information. 

HK_Status:

	mov	es:[di].HK_Shift_State,0
	mov	es:[di].HK_Scan_Code_1,0
	mov	es:[di].HK_Scan_Code_2,0

	mov	ax,word ptr [si].HotKey		;get lowword of hotkey.
	or	ax,ax				;is there a hotkey ?
	jz	HKey_Done			;No

	test	ah,SHFT_DOWN			;is shift key down
	jz	@F				;No
	or	es:[di].HK_Shift_State,2
@@:
	test	ah,CTRL_DOWN
	jz	@F
	or	es:[di].HK_Shift_State,4
@@:
	test	ah,ALT_DOWN
	jz	@F
	or	es:[di].HK_Shift_State,8
@@:
	pushem	es,di,ds,si			;save es,di
	cCall	GetOemChar,<ax>			;ax = extended scancode
	popem	es,di,ds,si

	mov	es:[di].HK_Scan_Code_1,ah
	mov	es:[di].HK_Scan_Code_2,al	;initialize the scan codes.	

HKey_Done:
	
	ret

Fill_Common_Info endp


;************************************************************************
; NAME: _ADD_ENTRY
; DESCRIPTION:
;	adds an entry to the switcher struct.
; ENTRY:
;	DS:DI -> gresswitchinfo
; EXIT:	
;	DS:SI -> new entry.
; USES: CX,BX,AX,DX
;*************************************************************************

_ADD_ENTRY proc

	call 	_GET_FREE_ENTRY		;error condition taken care of already.

;ds:di -> gresswitchinfo

	inc 	[di].Num_Programs
     	mov 	cl,[di].First_In_List
     	call 	DoGet_Ith_Program_Entry

;ds:si -> new entry

     	mov 	[si].Next_In_List,cl 
     	mov 	[si].Conv_Req,0		;0k conventional memory needed
     	mov 	[si].XMS_Req,0		;XMS memory needed
     	mov 	[si].XMS_Want,0		;XMS memory desired
     	mov 	[di].First_In_List,bl

;set that last guy to point to front

	push	si
     	push 	bx
     	mov 	bl, [di].Num_Programs
     	call 	Get_Ith_List_Program_Entry
     	pop 	dx
     	mov 	[si].Next_In_List,dl
	pop	si			;ds:si -> added entry.
		
     	ret

_ADD_ENTRY endp

;*********************************************************************
; NAME: _GET_FREE_ENTRY
; DESCRIPTION:
; Entry:
;	ds:di -> gresswitchinfo
; Exit:
;	bl = index of free entry, -1 if none
;	carry set if error
; Uses: CX,BX
;**********************************************************************

_GET_FREE_ENTRY proc

     	mov 	cx,MAX_NUM_PROGRAMS		

continue_find_free:
	dec	cl
     	mov 	bl,cl				;get cl'th entry
     	call 	DoGet_Ith_Program_Entry
     	test 	[si].Program_Flags,F_FREE	;is it free ?
     	jne 	found_one
	inc	cl								
    	loop 	continue_find_free			
no_free:
	mov 	bl,-1				;No free entries
     	stc					;set carry
     	ret
found_one:					;free entry found.
     	clc
     	ret

_GET_FREE_ENTRY endp

;************************************************************************
; Name: DoGet_Ith_Program_Entry:
; DESCRIPTION:
; Entry:
; 	ds:di -> Switch_Info struct
;	bl = index to the program array
; Exit:
;	ds:si -> bl'th program entry
; Uses:	ax 
;*************************************************************************

DoGet_Ith_Program_Entry proc

     	mov 	al,SIZE Switch_Entry	;get size of switch entry.
     	mul 	bl    			;ax= offset of ith entry
     	lea 	si,[di].Program_List	;get the first position
     	add 	si,ax			;ds:si bl'th first entry in list
     	ret

DoGet_Ith_Program_Entry endp

;***************************************************************************
; NAME: Get_Ith_List_Program_Entry:
; DESCRIPTION: 
; Entry:
;	ds:di -> Switch_Info struct
;	bl = index to the program in the linked list
; Exit:
;	ds:si -> bl'th program entry
; Uses:	AX,CX,BX
;-----------------------------------------------------------------------------

Get_Ith_List_Program_Entry proc

      	xor 	ch,ch
      	mov 	cl,bl				;save bl
      	mov 	bl,[di].First_In_List
      	call 	DoGet_Ith_Program_Entry		;Get the first entry.
      	or 	cx,cx				;Did we want first entry ?
      	jz 	got_ith				;yes

walk_link:
      	
	mov 	bl,[si].Next_In_List		;Get the next entry
      	call 	DoGet_Ith_Program_Entry
      	loop 	walk_link			;is this the right one ?

got_ith:
     	ret					;return

Get_Ith_List_Program_Entry endp

;**********************************************************************
; NAME: _DEL_WINDOWS_TASKS
;
; DESCRIPTION: deletes all windows task entries from the global struct.
; Entry: ds:di -> gresswitchinfo
; Exit:  all tasks with F_WINDOWS_TASK flag are deleted.
; Uses:  ax,bx,cx,dx,bp,si
;**********************************************************************

_DEL_WINDOWS_TASKS proc
	xor	cx,cx
	mov	cl,[di].Num_Programs
loop_delete:
	mov	bl,cl
	push	cx
	call	Get_Ith_List_Program_Entry 	;ds:si points to ith entry
	pop	cx
	test	[si].Program_Flags,F_WINDOWS_TASK
	jz	@F				;we do not delete old app
	test	[si].Program_Flags,F_SHELL
	jnz	@F				;we do not delete shell.	
	mov	[si].Window_Handle,-1		;erase window handle.
	mov	bl,cl
	push	cx
	dec	[di].Num_Wpgms	
	call	_DELETE_PROGRAM_FROM_LIST	;delete windows program.
	pop	cx
@@:
	or	cl,cl				;any more pgms ?
	jz	deleted_tasks			;No
	dec	cl			
	jmp	short loop_delete		;yes

deleted_tasks:
	
	ret

_DEL_WINDOWS_TASKS endp

;*************************************************************************
; NAME: _Delete_Program_From_List
; DESCRIPTION: given index into the list, deletes that entry.
; Entry:
;	ds:di -> Switch_Info struct
;	bl = index in the list of the element to delete.
; Exit:	None
; Uses:	ax,bx,cx,dx,bp,si
;---------------------------------------------------------------------------
	
_DELETE_PROGRAM_FROM_LIST proc

	or 	bl,bl
    	jz 	special				;if deleting F_I_L,special case
    	dec 	bl				;dec index

dodelete:
    	call 	Get_Ith_List_Program_Entry	;get the predecessor pgm entry
    	mov 	bl,[si].Next_In_List		;get entry index(to be deleted)
    	mov 	bp,si				;save previous address
    	call 	DoGet_Ith_Program_Entry		;get entry ds:si(to be deleted)
    	mov 	dl,[si].Next_In_List		;save the successor
    	mov 	[si].Program_Flags,F_FREE	;free the entry
    	mov 	word ptr [si].Program_Id,0	;some initialization
    	mov 	byte ptr [si].Path_Id,0		;
    	mov 	si,bp				;ds:si -> predecessor
    	mov 	[si].Next_In_List,dl		;predecessor -> successor.
    	dec 	[di].Num_Programs		;reflect the deletion
    	ret						;get out.

special:
    	call 	_GO_Z_NEXT			;switch 1st and second entries.
    	mov 	bl,0				;Now case similar to deleting
    	jmp 	short dodelete			;second entry.

_DELETE_PROGRAM_FROM_LIST endp

;*************************************************************************
; NAME: _GO_Z_NEXT:
; DESCRIPTION:
;	Reorder the program list such that the next Z order program is
;	brought to front and the Z order is maintained.
;	ie first in list is second and second is first
; Entry: ds:di -> Switch_Info struct
; Exit:	NO CY
;	ds:di -> Switch_Info struct
;	CY
;        Less than two programs in list
; Uses:	ax,bx,cx,dx,bp,si
;------------------------------------------------------------------------

_GO_Z_NEXT proc

	cmp 	[di].Num_Programs,1
	jb  	outofhere		;if Num_pgms < one NO ACTION

	mov 	bl,[di].First_In_List	
	call 	DoGet_Ith_Program_Entry	;ds:si -> first in list. used ax,bx
	mov 	bl,[si].Next_In_List	;get second
	mov 	al,SIZE Switch_Entry
	mul 	bl	 		;ax=offset in pgm list of second entry
	lea 	bp,[di].Program_List	;used bp
	add 	bp,ax  			;ds:bp holds second entry in list
	xchg 	si,bp			;ds:si -> 2nd entry.ds:bp->first in list
	mov 	cl,[si].Next_In_List	;get 3rd in list.
	xchg 	si,bp			;again ds:bp -> 2nd entry.ds:si->first
	mov 	dl,[si].Next_In_List	;cl = 3rd, dl = 2nd
	mov 	[si].Next_In_List,cl	;link first point to third.

;HEAD -> SI=First->third ; BP=Second->third	

	mov 	al,[di].First_In_List	;get first.
	xchg 	si,bp			;ds:bp ->first,ds:si->2nd
	mov 	[si].Next_In_List,al	;make second point to first.
	xchg 	si,bp			;ds:bp->2nd, ds:si->1st

;HEAD -> SI=First->third ; BP=Second->First

	mov 	[di].First_In_List,dl	;make 2nd entry first.
	clc				;no error

;HEAD=Second -> SI=First->third ;
;set that last guy to point to front

	mov 	bl,[di].Num_Programs	;prepare to get last program.
	push 	dx	
	call 	Get_Ith_List_Program_Entry	;get it
	pop 	dx
	mov 	[si].Next_In_List,dl	;ds:si->last, make it point to first.

outofhere:

	ret

_GO_Z_NEXT endp

IFDEF	WINRUN
;***********************************************************************
; NAME: StuffExitCode(exCode)
; DESCRIPTION: stuff the exitcode of Winexec into switcher structure.
; Entry: NONE
; Exit:  NONE
; USES:  NONE
;***********************************************************************
cProc StuffExitCode,<NEAR,PUBLIC,PASCAL>,<ds,di,ax,cx>
	parmW	exCode
cBegin
	mov	cl,DosAppNumber
	lds	di,switchinfoaddr
	mov	ax,SIZE Switch_Entry
	mul	cl			;get our entry.
	lea	di,[di].Program_List
	add	di,ax
	mov	ax,exCode
	mov	[di].WXExeCode,ax
cEnd
ENDIF
;***********************************************************************
; NAME: _MAKE_ALIKE
; DESCRIPTION: Make all windows entries look alike.
; Entry: ds:di -> switcher info
; Exit:
;	ALL windows tasks will have the same flags 
;	as the the shell, WHICH IS ASSUMED TO BE THE LAST TASK.
; Uses:
;	ax,cx,si,di
;***********************************************************************

_MAKE_ALIKE	proc

	mov	ax,SIZE Switch_Entry
	mov	cl,MAX_NUM_PROGRAMS - 1
	mul	cl				;ax = offset of last entry
	lea	si,[di].Program_List		;ds:si -> pgm_list
	mov	di,si				;ds:di ->pgm_list
	add	si,ax				;ds:di -> last entry in array.
	mov	cx,MAX_NUM_PROGRAMS - 1		

loop_alike:

	test	[di].Program_Flags,F_WINDOWS_TASK	;is it a windows' task	
	jz	@F
	mov	ax,[si].Program_Id		;yes, go to work
	mov	[di].Program_Id,ax		;copy pgm id
	mov	al,[si].Path_Id
	mov	[di].Path_Id,al			;path id
	mov	ax,[si].XMS_Req	
	mov	[di].XMS_Req,ax
	mov	ax,[si].XMS_Want		;save this also.	
	mov	[di].XMS_Want,ax

@@:
	add	di,SIZE Switch_Entry		;go to next entry
	loop	loop_alike
	ret

_MAKE_ALIKE	endp

;*************************************************************************
; NAME: _GET_DELETED
; DESCRIPTION: 	get handle of window to be terminated and handle of window
;	       	to be activated. 
; ENTRY: ds:di-> gresswitchinfo 
; EXIT:	dx = Window to be activated 
;	ax = Window to be killed (-1 => no window to be killed)
; USES: cx,bx,si
;*************************************************************************

_GET_DELETED proc 

	mov	ax,-1				;assume no window to be killed
	lea	si,[di].Program_List		;point to start.
	mov	cx,MAX_NUM_PROGRAMS		;Max number of programs

loop_get_del:	

	test	[si].Program_Flags,F_FREE	;is entry free ?
	jz	@F				;it is not free.
	cmp	[si].Window_Handle,-1		;does it have a window handle ?
	jz	@F
	mov	ax,[si].Window_Handle		;get it
	mov	[si].Window_Handle,-1		;erase the window handle
	jmp	short Now_Find_First		;get out
@@:
	add	si,SIZE Switch_Entry		;Go to next entry
	loop	loop_get_del			

Now_Find_First:

	push	ax				;save the handle
	mov	bl,0				;get the first entry
	call	Get_Ith_List_Program_Entry
	mov	dx,[si].Window_Handle		;ds:si -> the entry
						;get the window to be activated
	pop	ax				;get the window to be killed.

	ret

_GET_DELETED endp

;**********************************************************************
; NAME: Copyesditodssi
; DESCRIPTION: Copy es:di to ds:si, null terminated.
; USES: al
;**********************************************************************

Copyesditodssi	proc	near
	mov	al,es:[di]
	mov	byte ptr ds:[si],al
	inc	si
	inc	di
	or	al,al
	jnz	Copyesditodssi
	ret
Copyesditodssi	endp

;**********************************************************************
; NAME: GetSelBaseAndCopy(WORD Handle);
;
; DESCRIPTION: gets the 32 bit address of the selector and 
;	       copies this into switcher struct.
; ENTRY: highhWnd = handle
; EXIT:  NONE
; USES:
;**********************************************************************	
cProc GetSelBaseAndCopy,<NEAR,PUBLIC,PASCAL>,<ds,di,bx,cx,dx,ax>
	parmW	highhWnd
cBegin
	mov	ax,__WINFLAGS
	test	ax,WF_STANDARD
	jz	notstdmode
	mov	bx,highhWnd
	xor	cx,cx
	xor	dx,dx
	or	bx,bx			;maybe handle is zero.
	jz	skip31
	mov	ax,06h			;code for get address
	int	31h			;cx:dx has address.
skip31:
	lds	di,switchinfoaddr
	mov	word ptr [di].SwapAddrInXMS,dx
	mov	word ptr [di][2].SwapAddrInXMS,cx ;save the address
notstdmode:
cEnd

hook_str STRUC
next_low	dw	0
next_hi		dw	0
addr		dd	0
hook_str ends

;**********************************************************************
; CallHookList(WORD OpCode)
; Description:
;	Calls kernel to get a list of hooks winapps may have put in the
;	kernel for oldapps. Kernel returns a dword pointer to a list
;	of hook_strs. The addr is an address of an int FAR PASCAL type
;	C function.(next_hi,next_lo) is a pointer to next hook in the list.
;	The end of the list is marked by a null pointer.
;	If any of the called hooks returns a nonzero value, then
;	CallHookList returns with ZERO. In this case, the switch is prevented.
; Entry: 
;	OpCode = 1, switching away else switching back!
; EXIT: AX = 0 => go ahead with the switch,
;	AX != 0 => prevent the switch...
; USES: Flags.
;**********************************************************************

cProc	CallHookList,<NEAR,PUBLIC,PASCAL>,<ds,si,dx>
	parmW	OpCode
cBegin

	cCall	GetWinoldapHooks	; dx:ax => ptr to list
CHL_walklist:
	mov	si,ax
	or	ax,dx
	jz	CHL_nohook		; no one has hooked
	mov	ds,dx			; ds:si => pointer to list
	pushem	ds,si
	mov	ax,OpCode		; what to do.
	push	ax			; call the guy with this parameter.
	cCall	[si].addr		; call the handler
	popem	ds,si
	cmp	OpCode,0		; Q:switching back?
	jz	SHORT NoFailCond	;  Y: No failure, call next hook.
	or	ax,ax			;  N: did anyone fail?
	jnz	CHL_FailCall		;   Y: Yes
NoFailCond:
	mov	ax,[si].next_low
	mov	dx,[si].next_hi
	jmp	short CHL_walklist
CHL_nohook:
	xor	ax,ax

CHL_FailCall:

cEnd

;**********************************************************************
; NAME: getselfromseg
;
; DESCRIPTION:
;	Converts segment to selector if in standard mode else return 
;	segment value.
; ENTRY: DX = segment
; EXIT:  AX = selector/segment.
; USES:  AX
;**********************************************************************
getselfromseg  proc near
	mov	ax,__WINFLAGS
	test	ax,WF_STANDARD
	jz	@F
	mov	ax,02h
	mov	bx,dx				;DPMI service to get a selector.
	int	31h				;for the segment returned by 
	jmp	short getselfromsegEnd
@@:
	mov	ax,dx			
getselfromsegEnd:
	ret
getselfromseg endp

_TEXT	ends

	end
