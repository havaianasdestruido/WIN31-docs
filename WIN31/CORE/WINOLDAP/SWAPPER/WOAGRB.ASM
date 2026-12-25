;----------------------------------------------------------------------------;
; Copyright (C) Microsoft Corporation 1985-1991. All Rights Reserved.        ;
;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; This file will hold all fuctions necessary for handling the grabber module ;
; and also code to implement certain aspects of pasting and context saveing  ;
;									     ;
; History:								     ;
;									     ;
;	 Mon Feb-25-1991.	-by-  Sandeep Sahasrabudhe [sandeeps]	     ;
;	 added code for screen exchange, Seperated winswap/dosswap to reduce ;
;	 footprint of switcher.						     ;
;									     ;
;        Tue June-20-1989.  	-by-  Amit Chatterjee [amitc]		     ;
;        Created for Windows. (Added the History legend)      		     ;
;----------------------------------------------------------------------------;


	?win = 0

	?DF = 1
	.xlist
	include cmacros.inc
	include woasegs.inc
	include	woagrab.inc
	include grabber.inc
	include macros.mac
	include	njmp.mac
	include	woaerr.inc
	include woapif.inc
	.list

;----------------------------------------------------------------------------;
; declare any public function or varaiable names here.			     ;
;----------------------------------------------------------------------------;

IFDEF BADAPP

	public	Int16PasteISR
	public	GetNextPasteCharacter
ENDIF


createSeg   _WOARLMSEG,StubSeg,word,public,code
sBegin	StubSeg

	assumes	cs,StubSeg
	assumes	ds,StubSeg

;----------------------------------------------------------------------------;
; define the external function calls.		          		     ;
;----------------------------------------------------------------------------;

	;-------------------------------------------------------;
	; external OLDAPP procedures.			        ;
	;-------------------------------------------------------;

	externNP	DosCall			;(WOARLM.ASM)
IFDEF BADAPP
	externNP	GetMouseStateSize	;(WOAMOUSE.ASM)
	externNP	SaveMouseState		;(WOAMOUSE.ASM)
	externNP	RestoreMouseState	;(WOAMOUSE.ASM)
	externNP	EnableMouse		;(WOAMOUSE.ASM)
	externNP	DisableMouse		;(WOAMOUSE.ASM)
	externFP	Int16ISR		;(WOARLM.ASM)
	externNP	DisableInt15Mouse	;(WOARLM.ASM)
	externNP	EnableInt15Mouse	;(WOARLM.ASM)
ENDIF
	externNP	FindVectra		;(WOAHP.ASM)
	externNP	GetSizeOfInstanceBuffer	;(WOAINSTD.ASM)
	externNP	GetInstanceDataSnapShot	;(WOAINSTD.ASM)

;----------------------------------------------------------------------------;
; declare the variables which are defined elsewhere.			     ;
;----------------------------------------------------------------------------;

externW		WoaStubSize		;size of the real mode stub
externW		WoaSegResizeBlock	;segment of block to resize
externW		WoaSizeReservedArea	;reserved area at start of block
externW		GrabberParaSize		;size in para of grabber context
externB		WoaBehavior		;pif behavior flag
externB	        WoaHotKeys		;hot key disabling info
IFDEF BADAPP
externB		WoaGrabberSwapPath	;grabber data swap path
externB		WoaGrabberName		;grabber load name
ENDIF
externB		WoaSwapDrive		;swap drive to be used
externW		InstDataSeg		;buffer for instance data management
IFDEF BADAPP
externB		WoaPrintScreenFileName	;fixed name for print screen file
externB		WoaPasteFileName	;fixed name for paste buffer file
externB		WoaPasteActive		;paste active or not
externW		MouseSeg		;segment where mouse context is saved
externD		ActualInt16		;original int 16 code
ENDIF
externB		TestWoaInt16InChain	;is our INT 16 handler in the chain ?

;----------------------------------------------------------------------------;
; define the grabber related variables.				             ;
;----------------------------------------------------------------------------;
GrabberSeg		dw	?	;segment where grabber is loaded
GrabberScreenBufSeg	dw	?	;segment for saving the screen
GrabberScreenBufSize	dw	?	;size of the above segment
GrabberSize		dw	?	;size of the grabber.(<64k)
lpGrabberEntry		dd	?	;long pointer grabber call address
IFDEF BADAPP
GrabberInfo		GrabInfo <>	;grabber info structure

;----------------------------------------------------------------------------;
; define more paste related variables.					     ;
;----------------------------------------------------------------------------;

WoaPrintScreenBufSize	dw	?	;size of print screen buffer
WoaPasteHandle		dw	?	;handle of paste data file
WoaPasteBufSize		dw	?	;size of data in paste buffer
WoaPastePtr		dw	?	;current paste pointer in buffer
WoaAH0JustDone		db	0	;will be 0ffh if a AH=0 int 16 done
ENDIF

;----------------------------------------------------------------------------;
; define some variables necessary for saving and restoring HP vectra state   ;
;----------------------------------------------------------------------------;

globalW HPsize,?			;size needed for saving HP state
globalB fVectra,0			;HP Vectra PC or not
globalW HPWindowsSeg,?			;HP state buffer for windows
globalW HPDosAppSeg,?			;HP state buffer for dos app

;----------------------------------------------------------------------------;

;----------------------------------------------------------------------------;
; LoadGrabberAndInit						  	     ;
;									     ;
; This is the first call related to the grabber that WOA makes and it does   ;
; the following:							     ;
;									     ;
;           .  If the machine is a HP Vectra, we will allocate two buffers   ;
;              right after the real mode stub code for saving the state of   ;
;              windows HP state and the old app HP state. If the PC is not a ;
;	       Vectra, these buffers will not be allocated.		     ;
;           .  Just after the place where the real mode stub is loaded (and  ;
;              the buffers for saving/restoring vectra state, if present, we ;
;              will be saving the mouse state, it saves the segment where    ;
;              the mouse state is to be saved and get the size of the state  ;
;              buffer.							     ;
;	    .  A buffer would be reserved for Instance data management after ;
;	       this.							     ;
;	    .  The grabber will be loaded into the space after the buffer    ;
;	       reserved for the Instance Data.				     ;
;	    .  It then finds out the size of the buffer needed for grabbing  ;
;              the screen and saves the address of the segment just after the;
;	       grabber code, where the buffer will be located.		     ;
;	    .  Invokes the grabber to tell it about the swapdrive and path.  ;
;----------------------------------------------------------------------------;


cProc	LoadGrabberAndInit,<NEAR,PUBLIC,PASCAL>

cBegin

; calculate the segment where the HP state buffers, mouse and grabber will be 
; loaded.

	call	FindVectra		;get the size of HP save area
	mov	ax,WoaSizeReservedArea	;get the size of the resrved area
	add	ax,WoaSegResizeBlock	;take past reserved area
	cmp	HPsize,0		;do we have a HP vectra PC ?
	jz	@f			;no.

; we have a vectra PC, allocate two buffers of AX paragraphs each and save the
; segment addresses.

	mov	HPWindowsSeg,ax		;save HP state for windows here
	add	ax,HPsize		;size of the buffer
	mov	HPDosAppSeg,ax		;segment for storing app HP state
	add	ax,HPsize		;size of the buffer

; add the size of the two buffers to GrabberParaSize

	push	ax			;save
	mov	ax,HPsize		;get the size in paras
	shl	ax,1			;two buffres so double it
	mov	GrabberParaSize,ax	;size of save area context till now
	pop	ax			;restore
@@:
IFDEF BADAPP

	mov	MouseSeg,ax		;mouse state will be saved here
	push	ax			;save start of mouse save area
	cCall	GetMouseStateSize	;get the size of the buffer needed
	pop	bx			;get back the start segment
	add	GrabberParaSize,ax	;save size of gtabber related context
	add	ax,bx			;Instance data buffer will be here
ENDIF
	mov	InstDataSeg,ax		;for instance data segment

; find out the size of the instance data buffer.

	push	ax			;save start of instance data save area
	cCall   GetSizeOfInstanceBuffer	;size in AX (could be 0)
	pop	bx			;get back start segment

; Note: If AX is 0, the aove routine would have reset InstaDataSeg to 0.

	add	GrabberParaSize,ax	;save size of gtabber related context
	add	ax,bx			;here the grabber will be loaded
	mov	GrabberSeg,ax		;grabber will be loaded here

; create a snap shot of the current instance data state

	save	<ax>			;save
	cCall   GetInstanceDataSnapShot

IFDEF BADAPP

; if switching is disabled, we need not load the grabber
; at all.

	test	WoaBehavior, fNoGrabber
	jz	@f			;grabber is required.

; grabber is not required

	clc				;no error
	jmp	short LoadGrabberAndInitRet;go back

@@:
	
; set up the call vector to start of grabber code

	mov	wptr [lpGrabberEntry+2],ax
	mov	wptr [lpGrabberEntry],0

; load in the grabber.

	cCall	LoadGrabber		;load in the grabber
	jc	LoadGrabberAndInitRet	;return back, cannot load grabber

; get the segment where we will have the screen save buffer

	mov	ax,GrabberSize		;get the size of the code 
	shiftr	ax,4			;get paragraphs
	inc	ax			;align to next paragraph
	add	ax,10h			;add 256 bytes for parameter area
	push	ax			;save the number of paragraphs
	add	ax,GrabberSeg		;ax now has buffer's segment
	mov	GrabberScreenBufSeg,ax	;save it
	pop	ax			;get back the no of paragraphs
	add	GrabberParaSize,ax	;save current size of grabber context

; now invoke the grabber to set the swapdrive and path. 

	mov	di,StubSegOFFSET WoaGrabberSwapPath
	smov	es,ds			;ES:DI points to the swap name
	mov	si,GR_INQUIREGRAB	;main function number
	mov	ax,GR_SETSWAPDRIVE	;subfunction
	mov	bl,WoaSwapDrive		;set up drive C for swap.
	cCall	InvokeGrabber		;invoke the grabber

;----------------------------------------------------------------------------;
; get the size of the buffer needed for saving the context of the screen     ;
; we will need a graphics sized buffer if fGraphics bit is set in the        ;
; WoaBehavior byte.				                             ;
;----------------------------------------------------------------------------;

	mov	ax,2			;assume graphics mode buffer size
	test	WoaBehavior,fGraphics	;marked for graphics screen exchange ?
	jnz	@f			;yes, we need graphics sized buffer
	mov	ax,1			;text sized buffer will suffice
@@:
	mov	si,GR_INQUIRESAVE	;function to get size of buffer
	cCall	InvokeGrabber		;get back size in DX:AX

; the size with the present grabber will never exceed 64k, so just use the
; low word

	mov	GrabberScreenBufSize,ax	;save buffer size

; now calculate the total size in paragraphs being taken up by the grabber
; and the screen save buffer.
		   
	shiftr	ax,4			;get the buffer size in paragraphs
	inc	ax			;update to the next para
	add	GrabberParaSize,ax	;save the total size

ENDIF

	clc				;no error detected

LoadGrabberAndInitRet:

cEnd

IFDEF BADAPP

;----------------------------------------------------------------------------;
;GrabberSaveScreen:							     ;
;									     ;
; This routine invokes the grabber (which is resident as a part of the stub) ;
; to save the old app screen.		         			     ;
;----------------------------------------------------------------------------;

cProc	GrabberSaveScreen,<NEAR,PUBLIC,PASCAL>

cBegin

; save the mouse state first

	cCall	SaveMouseState		;mouse state variables saved

; now disable the mouse

	cCall	DisableMouse		;mouse disabled

; invoke the save screen function

	test	WoaBehavior,fNoGrabber + fNoSaveScreen
	jz	@F
	clc
	jnc	SaveScreenDone		;skip over save screen.
@@:
	mov	es,GrabberScreenBufSeg	;get the segment for the save area
	mov	ax,GrabberScreenBufSize ;the size of save area allocated
	xor	di,di			;offset in buffer starts at 0
	mov	si,GR_SAVESCREEN	;save screen call
	cCall	InvokeGrabber		;call the grabber function

SaveScreenDone:

	pushf				;save the carry flag

; now enable and initialize the mouse and return

	cCall	EnableMouse		;reenable the mouse
	popf				;get back save screen status
	jc	SaveScreenFails		;save screen call failed

; Disable INT 15 Mouse if a local INT 15 mouse handler is active.

	call	DisableInt15Mouse	
	clc				;success.
	jmp	short GrabberSaveScreenRet;go back.

SaveScreenFails:

; the save screen call failed, must restore mouse state


	cCall	EnableMouse		;reenable the mouse
	cCall	RestoreMouseState	;restore mouse state
	stc				;save screen has failed.

GrabberSaveScreenRet:

cEnd

;----------------------------------------------------------------------------;
; GrabberRestoreScreen:							     ;
;								             ;
; This routine invokes the grabber (which is a part of the old app context)  ;
; and asks it to restore the old app screen from the saved image.	     ;
;----------------------------------------------------------------------------;

cProc	GrabberRestoreScreen,<NEAR,PUBLIC,PASCAL>

cBegin

; disable the mouse so that it does not interfere with restore screen

	cCall	DisableMouse		;disable the mouse

; call the RestoreScreen function

	test	WoaBehavior, fNoGrabber + fNoSaveScreen
	jnz	RestoreScreenDone

	mov	es,GrabberScreenBufSeg	;get the segment for the save area
	mov	ax,GrabberScreenBufSize ;size of the buffer area allocated
	xor	di,di			;offset in buffer starts at 0
	mov	si,GR_RESTORESCREEN	;save screen call
	cCall	InvokeGrabber		;call the grabber function

RestoreScreenDone:

; enable the mouse befor retoring it's state

	cCall	EnableMouse		;reeneable the mouse

; enable the INT 15 mouse if the INT 15 mouse had been disabled.

	call	EnableInt15Mouse

; now restore the mouse state

	cCall	RestoreMouseState	;restore mouse state

cEnd

;----------------------------------------------------------------------------;
; GrabberEnableSave:							     ;
;									     ;
; Calls the EnableSave function in the grabber if it is loaded.		     ;
;----------------------------------------------------------------------------;

cProc	GrabberEnableSave,<NEAR,PUBLIC,PASCAL>

cBegin

; if the grabber is not loaded, we cannot execute this function

	test	WoaBehavior, fNoGrabber
	jnz	GrabberEnableSaveRet	;no grabber loaded
	mov	si,GR_INQUIREGRAB	;the main function code
	mov	ax,GR_ENABLESAVE	;the sub function code
	cCall	InvokeGrabber		;call the grabber function

GrabberEnableSaveRet:

cEnd

;----------------------------------------------------------------------------;
; GrabberDisableSave:							     ;
;									     ;
; Calls the grabber DisableSave function if the grabber is loaded            ;
;----------------------------------------------------------------------------;

cProc	GrabberDisableSave,<NEAR,PUBLIC,PASCAL>

cBegin

; if the grabber is not loaded, we cannot execute this function

	test	WoaBehavior,fNoGrabber
	jnz	GrabberDisableSaveRet	;no grabber loaded
	mov	si,GR_INQUIREGRAB	;main function code
	mov	ax,GR_DISABLESAVE	;sub function code
	cCall	InvokeGrabber		;call the grabber function

GrabberDisableSaveRet:

cEnd

;----------------------------------------------------------------------------;
; GrabberInitScreen:							     ;
;									     ;
; Initailizes and clears the screen by seting it to a known text state.      ;
;----------------------------------------------------------------------------;

cProc	GrabberInitScreen,<NEAR,PUBLIC,PASCAL>

cBegin

; if the grabber is not loaded, we cannot execute this function

	test	WoaBehavior,fNoGrabber
	jnz	GrabberInitScreenRet	;no grabber loaded 
	mov	si,GR_INITSCREEN	;the function code
	cCall	InvokeGrabber		;invoke the grabber

GrabberInitScreenRet:

	clc				;can be no error, grabbers don't do this

cEnd

;----------------------------------------------------------------------------;
; This routine is responsible for loading the grabber in from the load time  ;
; grabber file.								     ;
;----------------------------------------------------------------------------;


cProc	LoadGrabber,<NEAR,PUBLIC,PASCAL>

cBegin

; open the grabber file

	mov	dx,StubSegOFFSET WoaGrabberName
	mov	ax,3d00h		;need to open a r/o file
	int	21h			;try to open file
	jc	LoadGrabberRet		;load failure
	mov	bx,ax			;have the handle in BX

; get the size of the file by doing an LSEEK of 0 bytes from the end and
; looking at the offset

	xor	cx,cx			;need zero for start offset
	xor	dx,dx			;so cx=dx=0
	mov	ax,4202h		;need to seek from end
	int	21h			;does the seek, DX:AX = size
	mov	GrabberSize,ax		;save low word of size, ignore DX

; now rewind and read the file.

	xor	cx,cx			;set to 0
	xor	dx,dx			;cx:dx = 0
	mov	ax,4200h		;lseek from the start
	int	21h			;rewound.

; now read in the file in one go. Code size will be less than 64k

	push	ds			;save
	xor	dx,dx			;start offset = 0
	mov	cx,GrabberSize		;size of read data
	mov	ds,GrabberSeg		;segment to load data into
	mov	ah,3fh			;read code
	int	21h			;read in the file
	pop	ds			;get back data segment

; close the file
	
	mov	ah,3eh			;close code
	int	21h			;file closed

LoadGrabberRet:

cEnd
;----------------------------------------------------------------------------;
; This routine invokes the grabber in real mode. All resgisters (incl ES)    ;
; set up the way the grabber expects it. Particularly, SI must have the      ;
; offset of the function being called.					     ;
;----------------------------------------------------------------------------;

cProc	InvokeGrabber,<NEAR,PUBLIC,PASCAL>

cBegin

	push	ds			;save
	mov	wptr [lpGrabberEntry],si;set the offset of entry
	mov	ds,GrabberSeg		;have ds same as cs
	assumes	ds,nothing

	call	lpGrabberEntry		;invole the grabber
	pop	ds
	ret

InvokeGrabber	endp

;----------------------------------------------------------------------------;
; This routine implements the first part of the copy screen to clipboard act-;
; -ion. It invokes the grabber to copy out the old app screen in either a    ;
; text or bitmap format into the buffer reserved for saving the screen. We   ;
; then swap the buffer out into the alt prt sc swap file for later processing;
; when windows is swapped back.						     ;
;----------------------------------------------------------------------------;

cProc	GetPrintScreenData,<NEAR,PASCAL,PUBLIC>

cBegin

; call begin paint to initialize grabber DC and IC structures.

	mov	si,GR_INQUIREGRAB	;main function code
	mov	ax,GR_BEGINPAINT	;sub function code
	cCall	InvokeGrabber		;call the grabber function

; initialize grabbers data structure by calling GetInfo, we will not be
; using the returned block though. Set up the es:di in real mode frame
; such that the info is copied into the area for saving screen buffer

	smov	es,cs			;get the code segment
	mov	di,StubSegOFFSET GrabberInfo

; now call the getinfo function

	mov	si,GR_INQUIREGRAB	;main function code
	mov	ax,GR_GETINFO		;subfunction code
	cCall	InvokeGrabber		;call the grabber function

; The preferred method of finding out if Block operations are supported
; should be followed. The following code does not follow that method.
; If this code is removed, the data xferred is not displayable by the
; clipboard. It is also not possible to xfer that data.

; check to see if block operations are supported or not

	cmp	ax,1			;is the block operation supported ?
	jz	@f			;yes, it is

; block operations not supported in this mode, return back

	stc				;mark error
	jmp	GetPrintScreenDataRet	;cannot do the function.

@@:

; set up the GrabberRequest block for first inquiring about the size of the
; buffer needed.
	
	xor	ax,ax			;need a whole lot of zeros
	mov	es,GrabberSeg		;the grabber segment
	mov	di,GrabberSize		;offset just past size of grabber

; set data pointer to zero first

	mov	wptr es:[di].grlpData,0
	mov	wptr es:[di].grlpData+2,0

; set origin and extents to zero to imply full screen grab

	mov	es:[di].grXorg,al	
	mov	es:[di].grYorg,al	
	mov	es:[di].grXext,al	
	mov	es:[di].grYext,al 

; set the format of the requested data to FMT_OTHER

	mov	es:[di].grStyle,FMT_OTHER

; now invoke the grabber to get the size of the buffer needed

	mov	si,GR_INQUIREGRAB	;main function code
	mov	ax,GR_GETBLOCK		;subfunction code
	cCall	InvokeGrabber		;call the grabber function

; save the size of the data block

	mov	WoaPrintScreenBufSize,ax;save buffer size it
	jc	GetPrintScreenDataRet	;cannot do the function.

; if the buffer size is greater than the buffer allocated for saving the
; screen image we will not be able to do the operation

	cmp	ax,GrabberScreenBufSize	;is it more than what is allocated?
	jbe	@f			;no, we can proceed
	stc				;error.
	jmp	short GetPrintScreenDataRet
@@:

; now load the data by invoking the grabber, this time the 'grlpdata' field
; in the grabber request packet will be set to the actual buffer.
	
	xor	ax,ax			;need a whole lot of zeros
	mov	es,GrabberSeg		;the grabber selector
	mov	di,GrabberSize		;offset just past size of grabber

; all other values are intact, just setup grlpdata.

	mov	ax,GrabberScreenBufSeg	;get the segment for the save area
	mov	wptr es:[di].grlpData+2,ax
	xor	ax,ax			;offset at zero
	mov	wptr es:[di].grlpData,ax;set it up

; now invoke the grabber to get the the data 

	mov	si,GR_INQUIREGRAB	;main function code
	mov	ax,GR_GETBLOCK		;subfunction code
	cCall	InvokeGrabber		;call the grabber function

; exit if we have a grabber error

	jc	GetPrintScreenDataRet	;cannot do the function.

; the data has been read in, we will now strip off the trailing spaces

	call	TrimTrailingSpaces	;removes  trailing spaces

; the data is ready, now we have to save it into a disk file. First try to
; set normal sttributes for the file.

	mov	dx,StubSegOFFSET WoaPrintScreenFileName
	mov	ax,4301h		;set attributes
	xor	cx,cx			;normal attributes
	call	DosCall			;in case it exists
	mov	ax,3c00h		;create a normal file code
	xor	cx,cx			;want to create a normal file
	call	DosCall			;try to create the file
	mov	bx,ax			;save handle
	jc	GetPrintScreenDataRet	;cannot proceed with error

; write out the data in one block.

	push	ds			;save
	mov	ax,GrabberScreenBufSeg	;get the segment for the save area
	mov	cx,WoaPrintScreenBufSize;size of data to write out
	xor	dx,dx			;start offset in segment
	mov	ds,ax			;ds:dx has data to be written out
	mov	ah,40h			;write code
	call	DosCall			;write the data out
	pop	ds			;restore ds
	mov	ah,3eh			;close code
	call	DosCall			;close the file
	jc	GetPrintScreenDataRet	;failure to complete operation

; set hidden and read-only attributes for the file.

	mov	dx,StubSegOFFSET WoaPrintScreenFileName
	mov	ax,4301h		;set file attributes
	mov	cx,3			;read-only and hidden
	call	DosCall 		;marked as read-only and hidden
	clc				;clear carry to mark success

GetPrintScreenDataRet:

; call the end paint function

	pushf				;save the state of carry
	mov	si,GR_INQUIREGRAB	;main function code
	mov	ax,GR_ENDPAINT	;sub function code
	cCall	InvokeGrabber		;call the grabber function
	popf				;get back carry (set or reset)
	

cEnd

;----------------------------------------------------------------------------;
; TrimTrailingSpaces:							     ;
;									     ;
; This routine removes trailing spaces from the print screen data.	     ;
;----------------------------------------------------------------------------;

TrimTrailingSpaces  proc near

	pushem	es,ds,si,di,ax,bx,cx	;save all values
	mov	ax,GrabberScreenBufSeg	;data is saved here
	mov	bx,WoaPrintScreenBufSize;get the size of the block
	mov	ds,ax			;point to the data buffer segment
	mov	es,ax			;this one too.
	mov	si,4			;bypass the count and data type now
	mov	di,4			;DS:SI and ES:DI point to buffer
	sub	bx,4			;no of remaining bytes in the buffer

CheckForSpaceLoop:

	lodsb				;get the next byte
	cmp	al,20h			;is it space
	jz	IsItTrailingSpace	;check to see if it is at end of line
	inc	di			;space not yet reached

CheckForSpaceContinue:

	dec	bx			;entire buffer has been inspected ?
	jz	UpdateBufferLength	;set up correct length
	jmp	short CheckForSpaceLoop ;continue processing

IsItTrailingSpace:

	dec	bx			;account for the last lodsb
	jz	UpdateBufferLength	;done.
	lodsb				;get the next character
	cmp	al,0dh			;did we reach end of line ?
	jz	TrailingSpacesHit	;we have found a stretch of spaces
	or	al,al			;is the null hit ?
	jz	TrailingSpacesHit	;end of buffer
	cmp	al,20h			;was it a space
	jnz	NotTrailingSpace	;no
	jmp	short IsItTrailingSpace	;keep looking ahead

NotTrailingSpace:

	mov	di,si			;bring up the second pointer
	jmp	short CheckForSpaceContinue;keep looking ahead

TrailingSpacesHit:

	dec	si			;get back to the carriage return
	mov	cx,bx			;get the number of characters left
	push	di			;save first pointer
	rep	movsb			;move the rest of the buffer up
	pop	di			;restore the first pointer
	mov	si,di			;set back the second pointer
	jmp	short CheckForSpaceloop ;keep looking ahead

UpdateBufferLength:

	mov	bptr es:[di],0		;terminate the buffer
	mov	ax,di			;value of di is the new length
	inc	ax			;actually length is one more
	mov	es:[2],ax		;save the length
	mov	WoaPrintScreenBufSize,ax;save updated length
	popem	es,ds,si,di,ax,bx,cx	;restore all values
	ret

TrimTrailingSpaces endp
;----------------------------------------------------------------------------;
; ActivatePaste:							     ;
;									     ;
; This routine tests to see if a paste file has been created or not and if   ;
; it has been, it reads in a hunk of the file that will fit the screen grab  ;
; buffer (may be all of it). It will then set up pointer and counts necessary;
; for managing the buffer, and also saves the file handle if not everything  ;
; has been read.						             ;
;									     ;
; There will be some applications which will do their own keyboard buffer    ;
; handling and never chain down INT 16's. For these pasting will never work  ;
; bacause our INT 16 handler will never see INT 16 calls. If we go ahead with;
; our strategy of pasting, then not only pasting never work, but we will also;
; have disabled all hot keys as we cannot let them work while pasting is act-;
; -ve. So we will do a test to see whether our INT 16 handler is in the chain;
; or not. We will set a flag and do a INT 16/get status call and if the flag ;
; is still set then we will not do any paste and will not bother to delete   ;
; the paste file even if it exits.					     ;
;----------------------------------------------------------------------------;

cProc	ActivatePaste,<NEAR,PUBLIC,PASCAL>

cBegin

	smov	ds,cs			;load back StubSeg
	assumes	ds,StubSeg

; reset PasteActive flag.

	mov	WoaPasteActive,0      	;paste is not active

; test to see whether our INT 16 handler is in the chain or not.

	mov	TestWoaInt16InChain,0ffh;our INT 16 handler zeros this flag
	mov	ah,1			;get status code
	int	16h			;try to get to our handler
	cmp	TestWoaInt16InChain,0ffh;was it reset ?
	jnz	ActivatePasteContinue	;yes, proceed.

; our INT 16 handler is not in the chain, we will not try to paste if a paste
; exists. Instead we will delete the file (if it exists) and return.

	mov	dx,StubSegOFFSET WoaPasteFileName
	mov	ax,4301h		;set file attributes
	xor	cx,cx			;normal attributes
	int	21h			;file set to read write (if exists)
	jc	ActivatePasteRet	;no file.
   	mov	ax,4100h		;try to delete the file
	int	21h			;try to open file
	jmp	short ActivatePasteRet	;get out.

ActivatePasteContinue:

; try to open the paste file, if failure then there is nothing to paste.First
; set normal attributes for the file.

	mov	dx,StubSegOFFSET WoaPasteFileName
	mov	ax,4301h		;set file attributes
	xor	cx,cx			;normal attributes
	int	21h
	jc	ActivatePasteRet	;file not found
   	mov	ax,3d00h		;open read only file
	int	21h			;try to open file
	jc	ActivatePasteRet	;no paste request active

; save the file handle.

	mov	WoaPasteHandle,ax	;need later access to it.

; now read in as much of the file that will fit in the screen grab buffer, 
; (maybe whole of the file)
	

	call	ReadNextPasteBuffer	;read in data for pasting

ActivatePasteRet:

cEnd
;----------------------------------------------------------------------------;
; ReadNextPasteBuffer:	        				             ;
;									     ;
; This routine is invoked once the data in the current paste buffer has been ;
; exhausted. It refills the buffer from the paste file. If the file can be   ;
; read in completely, the file is closed and deleted too.		     ;
;----------------------------------------------------------------------------;

ReadNextPasteBuffer  proc near

; try to fill the grab screen buffer fully with the paste data.

	mov	WoaPasteActive,0	;in case no data left to read
	mov	bx,WoaPasteHandle	;get handle in bx
	mov	cx,GrabberScreenBufSize	;the size of the buffer
	and	cx,0fffeh		;make it even
	push	ds			;save data segment
	mov	ds,GrabberScreenBufSeg	;segment where we will store data
	xor	dx,dx			;starting at offset 0
	mov	ah,3fh			;want to read the file
	int	21h			;ax has data read in.
	pop	ds			;restore ds
	jc	CloseAndDeletePasteFile	;error in read, abort paste if active
	or	ax,ax			;could we read in some data ?
	jz	CloseAndDeletePasteFile ;file exhausted, close and delete it.

; reinitialize the paste control variables.

	mov	WoaPasteActive,0ffh	;paste is still active
	mov	WoaPastePtr,0		;set up pointer to start of buffer
	mov	WoaPasteBufSize,ax	;amount of data read in.
	cmp	ax,cx			;have we read what we asked ?
	jz	ReadNextPasteBufferRet	;yes, file mayhave more data

CloseAndDeletePasteFile:

; either we has an error in reading the file or the complete file has been 
; read in. In any case, close and delete the file.

	mov	bx,WoaPasteHandle	;get the handle to the data
	mov	ah,3eh			;close file code
	int	21h			;close the file
       	mov	dx,StubSegOFFSET WoaPasteFileName
	mov	ah,41h			;want to delete the file
	int	21h			;file deleted

ReadNextPasteBufferRet:

	ret

ReadNextPasteBuffer  endp
;----------------------------------------------------------------------------;
; GetNextCharacter:							     ;
;									     ;
; This routine gets the next character,scan code from the paste buffer and if;
; buffer is exhausted, tries to fill it up, if file is exhausted, it resets  ;
; the INT 16 vector.							     ;
;----------------------------------------------------------------------------;

GetNextPasteCharacter  proc near

	assumes	ds,nothing

	pushem	ds,es,si,di,cx,dx,bx	;save resgister to be destroyed
	mov	cx,cs			;get value of ds from cs and save
	mov	ds,cx			;load ds
	assumes	ds,StubSeg

; load the next character from the paste buffer

	mov	si,WoaPastePtr		;get the current pointer
	mov	ds,GrabberScreenBufSeg	;the buffer where data is stored
	lodsw				;get the next haracter/scan pair
	mov	ds,cx			;get back own data segment
	mov	WoaPastePtr,si		;save the updated pointer

UpdatePasteBufferPtr:

; now compare to see if buffer is exhausted or not

	cmp	si,WoaPasteBufSize	;compare with buffer size
	jb	CheckFor0D0Ah		;more characters in buffer, look for 0Dh

; fill up the buffer now.

	push	ax			;save the character we fetched
	call	ReadNextPasteBuffer	;read in the next buffer
	pop	ax			;get back character
	cmp	WoaPasteActive,0ffh	;is paste still active ?
	je	CheckFor0D0Ah		;yes,look for 0d0a combination

	jmp	short GetNextPasteCharacterRet

CheckFor0D0Ah:

; if the current character is 0Dh and the next is 0Ah, eat up the 0Ah, by 
; updating the pointer and refilling the buffer if necessary

	cmp	al,0dh			;this character carriage return ?
	jne	GetNextPasteCharacterRet;no
	mov	si,WoaPastePtr
	push	ds			;save
	mov	ds,GrabberScreenBufSeg	;load segment of buffer
	cmp	bptr [si],0ah		;next character line feed ?
	pop	ds			;reload stubseg into ds
	jnz	GetNextPasteCharacterRet;no, all is ok

; 0d0a combination found, bump pointer and refill it if necessary

	add	si,2			;update pointer
	mov	WoaPastePtr,si		;save it
	jmp	short UpdatePasteBufferPtr

GetNextPasteCharacterRet:

	popem	ds,es,si,di,cx,dx,bx	;restore all saved resgisters
	assumes	ds,nothing
	ret

GetNextPasteCharacter  endp
;----------------------------------------------------------------------------;
; PeekNextPasteCharacter:						     ;
;									     ;
; Peeks at the next paste character and returns the code in AX, does not     ;
; remove it from the paste buffer.					     ;
;----------------------------------------------------------------------------;

PeekNextPasteCharacter proc near

	assumes	ds,nothing
	assumes	es,nothing

	pushem	ds,si			;save 
	mov	si,GrabberScreenBufSeg	;get the segment of the data
	mov	ds,si			;have it in ds
	mov	si,WoaPastePtr		;get the current paste pointer
	mov	ax,[si]			;get the data
	popem	ds,si			;restore 
	ret

PeekNextPasteCharacter endp
;----------------------------------------------------------------------------;
; Int16PasteISR:							     ;
;								             ;
; This routine traps the int 16 calls aslong as paste is active.	     ;
;----------------------------------------------------------------------------;

Int16PasteISR  proc far

	cmp	ah,12h			;is this a normal bios call ?
	jbe	PasteValidInt16		;process the call

PastePassOffToBios:

; this is a special call and must be passed off to the previous INT 16 handler

	jmp	cs:[ActualInt16]	;jump off to previous handler

PasteValidInt16:

	cmp	ah,2			;is it a get shift status call ?
	je	PasteGetFlags		;get keyboard flags routine
	cmp	ah,12h			;extended get flags call ?
	jne	@f			;no

PasteGetFlags:

	pushf				;pasrt of call-iret protocall
	call	cs:[ActualInt16]	;get the flags
	and	al,11110111b		;shut off the ALT flag
	iret				;get back to caller

@@:

	or	ah,ah			;read key board call ?
	jz	PasteGetKey		;read a key call
	cmp	ah,10h			;extended get key call ?
	jz	PasteGetKey		;yes.

	cmp	ah,01h			;get status call ?
	jz	PasteGetStatus		;yes
	cmp	ah,11h			;extended get status call ?
	jz	PasteGetStatus		;yes

; the call is notof interest to us, pass it off to BIOS

	jmp	short PastePassOffToBios

PasteGetStatus:

; if just before this call an AH = 0 read has been done, return no character
; ready, this will make them not think some one is typing in very fast

	cmp	cs:[WoaAH0JustDone],0	;was a block read done ?
	jz	@f			;no
	dec	cs:[WoaAH0JustDone]	;must do two waits

; yes, let them know that no character is ready

	xor	ax,ax			;zero flag set
	retf	2			;return to caller

@@:

; we have a get status call, peek at the next paste character and return back

	call	PeekNextPasteCharacter	;do not remove from buffer
	or	ax,ax			;character ready

; we need to retfar without the flags
     	
	retf	2

PasteGetKey:

; we must get the next keyboard character, get it from the buffer.

	call	GetNextPasteCharacter	;get the next character
	mov	cs:[WoaAH0JustDone],2   ;block read just done
	iret				;go back to caller

Int16PasteISR  endp

ENDIF
;----------------------------------------------------------------------------;


sEnd  StubSeg

end


	
