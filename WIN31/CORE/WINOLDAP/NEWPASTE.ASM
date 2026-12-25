;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1990. All Rights Reserved.        ;
;----------------------------------------------------------------------------;
;----------------------------------------------------------------------------;
; This file has most of the initialization code. All the procedures in this  ;
; file are needed only during the initialization phase and are defined in a  ;
; main code segment. WOA will ignore this segment when it does swapping etc  ;
; as all of the code in this segment id discardable in any case.             ;
;                                                                            ;
; History:								     ;
;									     ;
;        Thu May-03-1990.  	-by-  Amit Chatterjee [amitc]		     ;
;        Created. (Added the History legend)				     ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; define PMODE and PMODE32 bit flags depending on the type of machine.       ;
;----------------------------------------------------------------------------;

	PMODE32 = 0	   		;1 only for win386 pmode
ifdef	PROTECTEDMODE
	PMODE	= 1
else
	PMODE	= 0
endif
IFNDEF	MINOLDAP
;----------------------------------------------------------------------------;

	.xlist
	include	cmacros.inc
	include windows.inc
	include macros.mac
	include	njmp.mac
	include woaerr.inc
	include woakeys.inc
	include dosx.inc
	include	winkern.inc
	include woaids.inc
	include pdb.inc
	include woapif.inc
	include	grabber.inc
	.list

;----------------------------------------------------------------------------;
; define the external windows function calls.				     ;
;----------------------------------------------------------------------------;

	;-------------------------------------------------------;
	; external WINDOWS calls.				;
	;-------------------------------------------------------;

	externFP GlobalAlloc		;allocates global memory
	externFP GlobalFree	     	;frees allocated global memory
	externFP GlobalLock		;locks global memory
	externFP GlobalUnlock		;unlocks locked global memory
	externFP OpenClipboard	   	;opens clipboard
	externFP EmptyClipBoard	   	;clears clipboard contents
	externFP SetClipboardData   	;sets new data into clipboard
	externFP CloseClipBoard		;closes clipboard
	externFP GetPrivateProfileString;reads files like system.ini
	externFP GetPrivateProfileInt	;read numbers from system.ini
	externFP OpenFile		;opens a file
	externFP LoadString		;read string from resource file
	externFP MessageBox		;puts up a message box
	externFP GlobalMasterHandle	;resturns handle/sel for burger master
	externFP WinOldApCall		;returns address of heaps,int 21
	externFP OpenComm		;opens comm port
	externFP CloseComm		;closes comm port
	externFP GetCurrentPDB		;returns current tasks PDB
	externFP GlobalFree		;frees global memory block
	externFP FreeSelector		;frees up selectors
        externFP GetInstanceData	;gets data from indicated instance
	externFP ShowWindow		;used to activate iconic window
	externFP IsIconic		;tells whether a window is iconic
	externFP GetWindowWord		;used to get act wnd in owner-ownee chn.
	externFP SendMessage		;send a window a message
	externFP SetWindowPos		;acivates specified window
	externFP GetTempDrive		;gets temp drive letter
	externFP GetTempFileName	;prepares temp file name

	;-------------------------------------------------------;
	; external FAR OLDAPP procedures.                       ;
	;-------------------------------------------------------;

	externFP FarSetNormalAttributes		;(WOAFILE.ASM)
	externFP FarSetHiddenAttributes		;(WOAFILE.ASM)
	externNP GetPrintFileName		;(WINOLDAP.C)
	externFP FarReadFile			;(WOAFILE.ASM)
	externFP FarWriteFile			;(WOAFILE.ASM)
	externFP FarCloseFile			;(WOAFILE.ASM)
	externFP FarDeleteFile			;(WOAFILE.ASM)
	externFP FarCreateFile			;(WOAFILE.ASM)
	externFP FarOpnFile			;(WOAFILE.ASM)

;----------------------------------------------------------------------------;

sBegin	Data

	;-------------------------------------------------;
	; declare all external data seg variables.        ;
	;-------------------------------------------------;

externW		hWnd			;window handle for this instance
externB 	TickBuf		    	;tick appended file name (WINOLDAP.C)
externB 	TempBuf      		;error string load buffer
externW 	hGlobalInstance	   	;this instance (WINOLDAP.C)
externW 	hPreviousInstance 	;hPrevInstance value (WINOLDAP.C)
externB		PasteFileName		;paste file name stored here
externB 	PrintScreenFileName 	;print screen file name scaved here
externB		PifBehavior		;pif behavior
externW		ScratchSel		;for >64k io
externB		LowMemMsg		;generic low memory message

	;-------------------------------------------------;
	;  declare public variables			  ;
	;-------------------------------------------------;


	;-------------------------------------------------;
	;  declare public variables			  ;
	;-------------------------------------------------;

	public	CopyClipBoardData	;copy print screen to clipboard

	;-------------------------------------------------------;
	; define any locally used constants.			;
	;-------------------------------------------------------;


	;-------------------------------------------------------;
	; define any external constants.       			;
	;-------------------------------------------------------;

		externA		__F000h		;rom bios seg
		externA		__WINFLAGS	;cpu type and windows flags

	;-------------------------------------------------;
	; define locally used data areas.                 ;
	;-------------------------------------------------;

szTempValue	db	3 dup (?)	;read yes/no value here.

sEnd	Data

_TEXT segment word public 'CODE'

 	assumes	cs,_TEXT
	assumes	ds,Data
	assumes	es,nothing

;----------------------------------------------------------------------------;
; AllowPaste:								     ;
;								             ;
; This routine decides whether pasting will be allowed or not by testing the ;
; 'modifies keyboard' bit in the PIF settings. If the bit is set, pasting    ;
; will not be allowed and this routine will return FALSE.		     ;
;----------------------------------------------------------------------------;

cProc	AllowPaste,<NEAR,PUBLIC,PASCAL>

	assumes	ds,Data
	assumes	es,nothing

cBegin

	xor	ax,ax			;assume it modifies keyboard
	test	pifBehavior,fKeyboard	;is the key board bit set ?
	jnz	@f			;yes, return FALSE
	mov	ax,1			;pasting can proceed
@@:

cEnd

;----------------------------------------------------------------------------;
; This routine is responsible for copying print screen data into the clip    ;
; board.								     ;
;----------------------------------------------------------------------------;

cProc	CopyClipBoardData,<FAR,PUBLIC,PASCAL>

	localW	FileHandle		;handle of the file which has data
	localD	BufferType		;buffer type and size
	localW	ClipBoardBufHandle	;handle for clipboad buffer
	localD	ClipBoardBuf		;long pointer to the buffer
	localW	ClipFormat		;the format of the data to copy
	localB	Status			;status of the operation

cBegin

	cld				;do not take chances with this

; if no print screen buffer is pending, return

	xor	ax,ax			;want to reset the following flag
	mov	Status,al		;set status to successful

; open the file which has the buffer saved in it. Remember to set normal
; file attributes first.

	cCall	GetPrintFileName	;returns zero if no file.
	or	ax,ax			;set Z flag
	jnz	@F
	jmp	CopyClipBoardDataExit	;No file, get out

@@:
	lea	si,PrintScreenFileName	;ds:si -> printscreenfilename

	cCall	FarSetNormalAttributes,<ds,si>
	xor	ax,ax			;will only be reading the file
	cCall	FarOpnFile,<ds,si,ax>	;try to open the file
	mov	Status,0ffh		;mark for failure
	mov	FileHandle,ax		;save the handle

; read in the first 4 bytes of the file to obtain the type of buffer and size

	lea	si,BufferType
	mov	bx,4			;just want to read 4 bytes
	xor	ax,ax			;hiword of count is 0
	cCall	FarReadFile,<FileHandle,ss,si,ax,bx,ScratchSel>
	njc	CopyClipBoardCloseRet	;error exit

; obtain a global buffer of the size of the print screen buffer

	mov	ax,seg_BufferType	;get the size of the buffer
	xor	dx,dx			;dx:ax is the size to allocate
	mov	bx,GMEM_MOVEABLE	;will allocate moveable memory
	cCall	GlobalAlloc,<bx,dx,ax>	;allocate a fixed buffer
	or	ax,ax			;could the buffer be allocated
	njz	CopyClipBoardCloseRet	;cannot proceed to copy
	mov	ClipBoardBufHandle,ax	;save the handle

; lock the handle and get back a long pointer to it

	cCall	GlobalLock,<ax>		;dx:ax has the long pointer
	mov	off_ClipBoardBuf,ax	;save the offset for the buffer.
	mov	seg_ClipBoardBuf,dx	;save the segment

; read in the rest of the clip board data buffer

	mov	ax,seg_BufferType	;get the size of the buffer
	sub	ax,4			;4 bytes already read in
	xor	dx,dx			;dx:ax is the size to read
	cCall	FarReadFile,<FileHandle,ClipBoardBuf,dx,ax,ScratchSel>
	jnc	@f			;no error

; we failed to read in the buffer, release buffer and exit

	cCall	GlobalUnlock,<ClipBoardBufHandle>
	cCall	GlobalFree,<ClipBoardBufHandle>	
	jmp	short CopyClipBoardCloseRet
@@:

; now we need to decide on the type of data and get a proper handle to it.

	mov	ax,CF_OEMTEXT		;assume data to be copied in text mode
	cmp	off_BufferType,GT_TEXT	;is it in text format
	jz	@f			;yes it is

; the data is in a bitmap format, so we must first format the data buffer to
; be in the format of a BITMAP data structure.

	push	es			;save
	mov	es,seg_ClipBoardBuf	;load the segment of the buffer
	mov	di,off_ClipBoardBuf	;es:di points to buffer start

; buffer is almost in the correct format except that the pointer to the
; bits has to be set in place of gbWidth2 and gbHeigh2

	lea	ax,es:[di].gbBits	;get the start of the bits
	mov	es:[di].gbWidth2,ax	;offset of data
	mov	es:[di].gbHeigh2,es	;segment of data
	pop	es			;restore

@@:

; we are ready for copying the data into the clip board. AX has the type of data
; to be copied

	mov	ClipFormat,ax		;save the format of the data

; now open the clip board and empty it.

	cCall	OpenClipboard,<hWnd>	;try to open the clip board
	or	ax,ax			;could it be opened ?
	jnz	@f			;yes,proceed.

; clipboard open fails, release buffer and exit

	cCall	GlobalUnlock,<ClipBoardBufHandle>
	cCall	GlobalFree,<ClipBoardBufHandle>
	jmp	short CopyClipBoardCloseRet
@@:

; unlock the buffer

	cCall	GlobalUnlock,<ClipBoardBufHandle>
	cCall	EmptyClipboard		;empty the clipboard

; now copy the data into the clipboard and close it

	cCall	SetClipBoardData,<ClipFormat,ClipBoardBufHandle>
	cCall	CloseClipBoard		;the operation is complete
	mov	Status,0		;operation successful

CopyClipBoardCloseRet:

; close and delete the file which held the data

	cCall	FarCloseFile,<FileHandle>;the file is closed
	lea	si,PrintScreenFileName	;ds:si -> printscreenfilename
	cCall	FarDeleteFile,<ds,si>	;delete the file

CopyClipBoardDataRet:

; if the operation was not successful, put up a message box.

	cmp	Status,0		;was it successful ?
	jz	CopyClipBoardDataExit	;yes

; set up the error message box.	First load in the error string

	mov	ax,IDS_CLIPBOARD	;error id
	mov	di,DataOFFSET TempBuf	;load string here
	mov	bx,MAXSTRING		;max length of string
	cCall	LoadString,<hGlobalInstance,ax,ds,di,bx>

	or	ax,ax			;if we can't get the real msg,
	jnz	@f			;  give him a generic one
	mov	di,DataOFFSET LowMemMsg
@@:
	mov	si,DataOFFSET TickBuf	;the name of the application
	mov	ax,MB_ICONEXCLAMATION	;chose the exclamation ICON

	arg	hWnd			;the handle of the window
	arg	ds
	arg	di			;long pointer to error message
	arg	ds
	arg	si			;long pointer to caption string
	arg	ax			;type of message box
	cCall	MessageBox		;set up the message box

CopyClipBoardDataExit:

cEnd

;----------------------------------------------------------------------------;
; ForceClose:							             ;
;									     ;
; This routine force close an iconic oldapp by deleting it's swap file.      ;
; If the terminating instance owns INT 15, then class word should be reset.  ;
;----------------------------------------------------------------------------;

cProc	ForceClose,<NEAR,PUBLIC,PASCAL>,<si>

cBegin

;;	cCall	FarResetClassInt15Word,<hWnd>

cEnd

cProc	CheckPasteBuffer,<NEAR,PUBLIC,PASCAL>,<di,si>

	parmD	lpPointer		;address in low mem
cBegin

	push	ax
	mov	ax,word ptr lpPointer
	mov	ax,word ptr lpPointer+2
	pop	ax

cEnd
	
;----------------------------------------------------------------------------;
; SavePasteBuffer:							     ;
;									     ;
; This routine saves the translated paste buffer in the file reserved for    ;
; this action. It would set AX to 0 if operation fails.			     ;
;									     ;
; When called expects the pastefilename to point to actual file name	     ;
;----------------------------------------------------------------------------;

cProc	SavePasteBuffer,<NEAR,PUBLIC,PASCAL>,<di,si>

	parmD	lpPointer		;address in memory to copy from
	parmD	dwCount			;size of the buffer

cBegin

	cld				;do not take chances with this

; create the file.

	mov	si,DataOFFSET PasteFileName
	xor	ax,ax			;want to create a normal file
	cCall	FarCreateFile,<ds,si,ax>;create the file
	jc	SavePasteBufFail	;operation fails
	push	ax			;save the handle for CloseFile below

; write out the data in one big hunk.

	cCall	FarWriteFile,<ax,lpPointer,dwCount,ScratchSel>
	cCall	FarCloseFile   		;handle was pushed into stack
	jc	SavePasteBufFail	;operation failed

; now set the attributes of the file to be read-only and hidden

	mov	si,DataOFFSET PasteFileName
	cCall	FarSetHiddenAttributes,<ds,si>

	mov	ax,1			;file successfully saved
	jmp	short SavePasteBufRet	;go back

SavePasteBufFail:

	xor	ax,ax			;operation failed

SavePasteBufRet:

cEnd
;----------------------------------------------------------------------------;
; TranslateColor:							     ;
;									     ;
; Takes as parameter a DWORD worth of logical color and translates them into ;
; one nibble worth of text mode attribute value. If the second parameter is  ;
; 1, a foreground translation is requested, else a background translateion is;
; done. The result is returned in the appropriate nibble of AL.		     ;
;----------------------------------------------------------------------------;

cProc	TranslateColor,<NEAR,PUBLIC,PASCAL>,<si,di>

	parmD	LogicalColor		;the logical RGB to tranlate
	parmW	FrgBck			;for ground or back ground

cBegin

	mov	dx,seg_LogicalColor	;DL has blue
	mov	ax,off_LogicalColor	;AH has green, AL has red
	mov	dh,8			;set the intensity to 1

; if there is any red, set the red bit to 1 

	or	al,al			;is there any red
	jz	@f			;no red
	or	dh,00000100b		;set red bit 1
@@:

; if there is any green, set the green bit to 1

	or	ah,ah			;is there any green ?
	jz	@f			;no green
	or	dh,00000010b		;set green bit on
@@:

; if there is any blue, set the blue bit on.

	or	dl,dl			;is there any blue ?
	jz	@f			;no blue
	or	dh,00000001b		;set blue on

@@:

; if we needed the forground translation, we are set, else we need more

	cmp	FrgBck,1		;for ground ?
	je	@f			;yes
	mov	cl,4			;need to move it into high nibble
	shl	dh,cl			;get it into the high nibble
	and	dh,01110000b		;mask out blink bit
@@:
	mov	al,dh			;get retun value

cEnd

_TEXT ends

ENDIF
	end

