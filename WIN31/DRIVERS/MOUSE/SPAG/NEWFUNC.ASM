;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include	mousevar.inc
	include function.inc
	include local.inc
	include cursor.inc
	include setmasks.inc
	include	isr2.inc

if	comdrv
	include	init.inc
else	; NOT comdrv
	include	entry.inc
endif	; NOT comdrv

code	segment	byte public 'CODE'

;
; P U B L I C S
;
	public	GetInformation37, GetInformation38, GetInformation39
	public	GetInformation42, ChangeLoadedParameters
	public	SetMaskOverrideSwitch
	public  SetAltUserVect, MouseHardwareReset,GetInformation49
	public	GetSupportedFuncs, LoadAccelCurves, SetGetActiveCurveNumber
	public	GetSwitchSettings, GetMouseIniPath
	public	PatchCallIBMHardwareReset
	public	SpecifyVideoModeNumber,	EnumerateVideoModeNumbers
	public	SetNarcoticMouseSwitch
	public	ReadAccelCurves, SetAccelCurveNames
	public	SetGetOrientation, CalculateSinCos

ifdef	HISTORICAL
	public	GetMouseHistory
endif	; HISTORICAL

ifdef	LCD
	public	LCDParameters
endif	; LCD

;
; E Q U A T E S
;

SupportedFunctions	=	0
SupportedSubFunctions	=	0	; Sub-functions of function 46
SupportedFunctions2	=	0

;*************************************************************************
;
; FUNCTION 37: Get mouse information
;
;   Input:  AX = 37
;
;   Output: AH = General information (6.26 or better)
;	    AL = Number of active MDDs (6.26 or better)
;		       	(Segmented driver only)
;	    BX = fCursorLock (6.26 or better)
;	    CX = fInMouseCode (6.26 or better)
;	    DX = fMouseBusy (6.26 or better)
;
; Function 37 general information is contained in M1%.
;	The high order 8 bits contain general information defined as follows:
;
; Bit 7 - Driver Type (1=sys, 0=com)
; Bit 6 - 0 = Non segment mouse driver (old style),
;	  1 = Segmented mouse driver
; Bits 4 to 5 - Cursor type (Version 7.02 or better)
;	  00 = Software text cursor
;	  01 = Hardware text cursor
;	  1X = Graphics cursor
;
; Bits 0 to 3 - Function 28 mouse interrupt rate
;
;   Alters: AX
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 1000000000000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetInformation37	proc	near

	mov	al,[TimerRate]		; Get current timer rate

if	sysdrv
	or	al,ComSysBit		; Indicate .SYS driver
endif	; sysdrv

	xor	ah,ah
	cmp	[fText],ah		; Is it software text cursor?
	je	@F			;  Yes - skip
	or	al,TextTypeBit		; Indicate hardware text cursor

@@:
	cmp	byte ptr [celly_size],1	; Text mode?
	jne	@F			;  Yes - skip
	or	al,TextGraphicsBit	; Indicate graphics cursor

@@:
	mov	ah_reg[bp],al		; Return general info back to user
	mov	al,[fCursorLock]
	mov	bx_reg[bp],ax
	mov	al,[fInMouseCode]
	inc	al			; Don't count this call
	mov	cx_reg[bp],ax
	mov	al,[fMouseBusy]
	inc	al			; Don't count this call
	mov	dx_reg[bp],ax
	ret

GetInformation37	endp

;*************************************************************************
;
; Version 6.26 or better
;
; FUNCTION 38: Get mouse information
;
;   Input:  AX = 38
;
;   Output: BX = Mouse disabled flag
;		 0 if mouse is enabled
;		 !0 if mouse is disabled
;	    CX = Absolute virtual X coordinate max for current video mode
;	    DX = Absolute virtual Y coordinate max for current video mode
;
;   Note: CX and DX fixed in version 7.05.  Used to be CX and DX
;	  for function 49.
;
;   Alters: AX
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0100000000000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetInformation38	proc	near

	xor	ah,ah			; No high byte
	mov	al,[fMseDisable]	; Mouse disable flag
	mov	bx_reg[bp],ax
	mov	ax,[max_horizontal]	; Virtual X max coordinate
	dec	ax
	mov	cx_reg[bp],ax
	mov	ax,[max_vertical]	; Virtual Y max coordinate
	dec	ax
	mov	dx_reg[bp],ax
	ret

GetInformation38	endp

;*****************************************************************************
;
; Version 7.01 or better
;
; FUNCTION 39: Get mouse information
;
;   Input:  AX = 39
;
;   Output: AX = Screen mask value or scan line start (7.02 or better)
;	    BX = Cursor mask value or scan line stop (7.02 or better)
;	    CX = Raw horizontal mickey count
;	    DX = Raw vertical mickey count
;
;   Alters: AX
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0010000000000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetInformation39	proc	near

	xor	ax,ax
	cli				; Critical section
	xchg	ax,[RawXCount]		; Get raw horiz mickeys and clear
	mov	cx_reg[bp],ax
	xor	ax,ax
	xchg	ax,[RawYCount]		; Get raw vert mickeys and clear
	sti				; Critical section done
	mov	dx_reg[bp],ax

ifdef	DEBUG
	add	[dbgy],ax		; Add to debug counter
endif	; DEBUG

	mov	ax,[text_and_mask]	; Get mask values
	mov	ax_reg[bp],ax
	mov	ax,[text_xor_mask]
	mov	bx_reg[bp],ax
	ret

GetInformation39	endp

;************************************************************************
; SpecifyVideoModeNumber						*
;									*
; FUNCTION 40: Application specifies a video mode number.		*
;									*
; Input				Output					*
; M1% = 40			M3% = 0 if successful			*
; M3% = Requested video		      Requested video mode number	*
;       mode number or		      if mode not supported		*
;       0 to turn off feature						*
; M4% = Font size, 0 for default					*
;									*
; Function 40 allows applications to inform the	mouse driver of the 	*
; currently active video mode.  The application can find valid video	*
; mode numbers by performing function 41 to enumerate video mode 	*
; numbers.  Illegal values (unsupported video mode numbers) will be 	*
; ignored and the last legal video mode number (if any) will be used.  	*
; Legally set video mode numbers will override any video assumptions 	*
; in the mouse driver.  Video mode number 0 is special, and can be 	*
; used to disable functions 40 and 41.  Currently, requested video 	*
; mode number will be returned for the segmented mouse driver if no	*
; video drivers are active.  M4% should contain the font size in 	*
; pixels.  The high byte contains the y font size value and the low 	*
; byte contains the x font size value.  A value of 0 will use the	*
; internally defined default value.  Setting M3% to 0 (turn off 	*
; feature) will also make the font size 0, and thus use the internal 	*
; default value.							*
;									*
; Example usage:							*
;									*
; Hide mouse cursor (function 2)					*
; Switch to new video mode in hardware					*
; Set video mode number (function 40)					*
; Optionally perform mouse driver software reset (function 33)		*
;									*
; IF mouse driver supports new video mode				*
; Show mouse cursor (function 1)					*
; ENDIF									*
;									*
; Assembly language interface:						*
;									*
; Input				Output					*
; AX = 40			CX = 0 if successful			*
; CX = Requested video		     Requested video mode number	*
;      mode number or		     if mode not supported		*
;      0 to turn off feature						*
; DL = X font size, 0 for default					*
; DH = Y font size, 0 for default					*
;									*
;   Alters:								*
;	AX, BX, CX, DX, DI, ES						*
;									*
;************************************************************************

SupportedFunctions	=	SupportedFunctions + 0001000000000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SpecifyVideoModeNumber	proc	near

	mov	di,offset mouse:UserCharX
	jcxz	Enable_INT10		; Skip if request to enable INT 10
	mov	al,cl			; Get video mode number
	mov	cx,VideoModeTableSize	; Get table size
	mov	bx,offset MOUSE:VideoModeTable ; DS:BX -> Video mode #s

@@:
	cmp	al,MOUSE:[bx]		; Is requested mode supported?
	je	@F			; Yes - skip
	inc	bx			; Check next video mode number
	loop	@B			; Keep checking
	ret				; Error return

@@:
	mov	mouse:[di],dx		; Save X and Y values
	mov	cl_reg[bp],0		; Indicate video mode # is supported
	mov	[fDisableINT10],al	; Now must disable INT 10H interface
	cmp	al,SpecialMode0		; Is it special case?
	jne	@F			; No - skip
	xor	al,al			; Video mode number 20H is 0 internally

@@:
	mov	[videoMode],al		; New video mode number
	jmp	SetMasks		; Set mode dependent variables

Enable_INT10:
	mov	mouse:[di],cx		; Use default font size again
	mov	[fDisableINT10],cl	; Back to old method again
	mov	[videoMode],SpecialMode0 ; "Tri-state" the video mode number
	ret

SpecifyVideoModeNumber	endp

;************************************************************************
; EnumerateVideoModeNumbers						*
;									*
; FUNCTION 41: Enumerates through a list of supported video modes.	*
;									*
; Input				Output					*
; M1% = 41			M2% = Segment of named string		*
; M3% = 0 for find first	M3% = Video mode number			*
;      <> 0 for find next	M4% = Offset of named string		*
;									*
; Function 41 allows applications to find out which video		*
; modes are supported by the currently installed mouse			*
; driver.  Each call will enumerate through the internal		*
; list of supported video modes, until the end of the list		*
; is reached, at which point a zero will be returned			*
; in M3%.  Currently, end of list will be returned for the		*
; segmented mouse driver if no video drivers				*
; are active.								*
;									*
; The named string is an optional return far pointer to			*
; an identifying string for the video mode.  This string		*
; will be terminated by a '$' (ASCII 36 decimal) for easy		*
; display via DOS function AH=9, INT 21H and then terminated		*
; by a zero for easy ASCIIZ string manipulations.			*
; This named string is valid if the far pointer is not			*
; NULL (0), meaning both segment and offset values are zero.		*
;									*
; Example usage:							*
;									*
; do									*
;   Enumerate (function 41) video modes					*
;   Display video mode							*
;   Display named string (if pointer != NULL)				*
; while (video mode != 0)						*
;									*
; This allows a user to choose from a list of				*
; available video modes.						*
;									*
; Assembly language interface:						*
;									*
; Input				Output					*
; AX = 41			CX = Video mode number			*
; CX = 0 for find first		ES:DX -> Named string			*
;      NOT 0 for find next						*
;									*
; Currently defined video mode numbers:					*
;									*
;   0  End of enumeration list for function 41				*
;   0  Disable feature for function 40					*
;									*
;   1  40-by-25 16-color alphanumeric, color burst enabled		*
;   2  80-by-25 16-color alphanumeric, color burst disabled		*
;   3  80-by-25 16-color alphanumeric, color burst enabled		*
;   4  320-by-200 4-color graphics, color burst enabled			*
;   5  320-by-200 4-color graphics, color burst disabled		*
;   6  640-by-200 2-color graphics, color burst enabled			*
;   7  80-by-25 monochrome alphanumeric					*
;      (MDA, Hercules, EGA, and VGA only)				*
;   8  160-by-200 16-color graphics (PCjr only)				*
;   9  320-by-200 16-color graphics (PCjr only)				*
; 0AH  640-by-200 4-color graphics (PCjr only)				*
; 0BH  Reserved (used by EGA BIOS function 11H)				*
; 0CH  Reserved (used by EGA BIOS function 11H)				*
; 0DH  320-by-200 16-color graphics (EGA and VGA only)			*
; 0EH  640-by-200 16-color graphics (EGA and VGA only)			*
; 0FH  640-by-350 monochrome graphics (EGA and VGA only)		*
; 10H  640-by-350 16-color graphics					*
;      (VGA, EGA with at least 128 KB)					*
;      640-by-350 4-color graphics (64 KB EGA)				*
; 11H  640-by-480 2-color graphics (MCGA, VGA only)			*
; 12H  640-by-480 16-color graphics (VGA only)				*
; 13H  320-by-200 256-color graphics (MCGA and VGA only)		*
;									*
; 20H  40-by-25 16-color alphanumberic, color burst disabled		*
;      (Internally video mode 0)					*
; 21H  720-by-348 2-color graphics, Hercules card page 0		*
; 22H  720-by-348 2-color graphics, Hercules card page 1		*
; 23H  1008-by-728 2-color graphics, Genius VHR				*
; 24H  HP Vectra							*
; 25H  1024-by-768 16-color graphics, IBM 8514 or IBM XGA		*
;      (Unknown by BIOS)						*
; 26H  66 line text mode, Genius card					*
; 30H  PC 3270								*
; 40H  640-by-400 16-color grey scale graphics, ATT/Olivetti		*
; 40H  Video7 Extended 80x43  16-color Text Mode			*
; 41H  Video7 Extended 132x25 16-color Text Mode			*
; 42H  Video7 Extended 132x43 16-color Text Mode			*
; 43H  Video7 Extended 80x60  16-color Text Mode			*
; 44H  Video7 Extended 100x60 16-color Text Mode			*
; 45H  Video7 Extended 132x28 16-color Text Mode			*
; 60H  Sprite Extended 132x25 Text Mode					*
; 60H  Video7 Extended 752x410x16 color Graphics Mode			*
; 61H  Sprite Extended 132x50 Text Mode					*
; 61H  Video7 Extended 720x540x16 color Graphics Mode			*
; 62H  Video7 Extended 800x600x16 color Graphics Mode			*

ifdef	V820
; 63H  Video7 Extended 1024x768x2 Color Graphics Mode			*
; 64H  Video7 Extended 1024x768x4 Color Graphics Mode			*
; 65H  Video7 Extended 1024x768x16 Color Graphics Mode			*
; 66H  Video7 Extended 640x400x256 Color Graphics Mode			*
; 67H  Video7 Extended 640x480x256 Color Graphics Mode			*
; 68H  Video7 Extended 720x540x256 Color Graphics Mode			*
; 69H  Video7 Extended 800x600x256 Color Graphics Mode			*
; 6AH  Video7 Extended 1024x768x256 Color Graphics Mode			*
else	; NOT V820
; 66H  Video7 Extended 640x400x256 color Graphics Mode	(not supported)	*
; 67H  Video7 Extended 640x480x256 color Graphics Mode	(not supported)	*
endif	; NOT V820

; 6EH  Sprite Extended 720x540x16 color Graphics Mode			*
; 6FH  Sprite Extended 768x576x16 color Graphics Mode			*
; 70H  Sprite Extended 800x600x16 color Graphics Mode			*
; 71H  Sprite Extended 960x720x16 color Graphics Mode			*
; 72H  Sprite Extended 1024x768x16 color Graphics Mode			*
; 74H  640-by-400 16-color grey scale graphics,				*
;      Toshiba T2100/T3100						*
; 78H  Sprite Extended 640x400x256 color Graphics Mode			*
; 79H  Sprite Extended 640x480x256 color Graphics Mode			*
; 7AH  Sprite Extended 720x540x256 color Graphics Mode			*
; 7BH  Sprite Extended 768x576x256 color Graphics Mode			*
; 7CH  Sprite Extended 800x600x256 color Graphics Mode  (not supported)	*
; 7EH  Ericsson								*
;									*
; 18H  Compaq StarLight 132x43 mono Text Mode				*
; 19H  Compaq StarLight 132x25 mono Text Mode				*
; 1AH  Compaq StarLight 132x28 mono Text Mode				*
; 1BH  Compaq StarLight 132x50 mono Text Mode				*
; 1CH  Compaq StarLight 132x60 mono Text Mode				*
; 22H  Compaq StarLight 132x43 color Text Mode				*
; 23H  Compaq StarLight 132x25 color Text Mode				*
; 24H  Compaq StarLight 132x28 color Text Mode				*
; 27H  Compaq StarLight 132x50 color Text Mode				*
; 28H  Compaq StarLight 132x60 color Text Mode				*
;									*
;   Alters:								*
;	AX, BX, CX, DI							*
;									*
;************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000100000000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

EnumerateVideoModeNumbers	proc	near

	mov	di,offset mouse:pVideoModeTable
	or	cx,cx			; Find first request?
	jnz	@F			; No - skip
	mov	word ptr mouse:[di],offset MOUSE:VideoModeTable ; Reset

@@:
	mov	bx,mouse:[di]		; DS:BX -> Desired video mode number
	xor	ch,ch			; No high byte
	mov	cl,MOUSE:[bx]		; Get video mode number
	jcxz	@F			; Skip if end of list
	inc	word ptr mouse:[di]	; Move to next video mode number

@@:
	mov	cx_reg[bp],cx		; Return video mode number
	xor	ax,ax			; No named string supported
	mov	dx_reg[bp],ax		; Return 0 offset
	mov	es_reg[bp],ax		; Return 0 segment
	ret

EnumerateVideoModeNumbers	endp


;*****************************************************************************
;
; Version 7.02 or better
;
; FUNCTION 42: Get mouse information
;
;   Input:  AX = 42
;
;   Output: AX = fCursor (internal flag)
;	    BX = Horizontal cursor hot spot
;	    CX = Vertical cursor hot spot
;	    DX = Type of mouse
;
;	Type of mouse is one of the following:
;
;	0 - No mouse
;	1 - Bus mouse
;	2 - Serial mouse
;	3 - InPort mouse
;	4 - IBM mouse
;	5 - Hewlett Packard mouse (HP mouse driver only)
;
;   Alters: AX
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000010000000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetInformation42	proc	near

	mov	ax,[x_cur_center]	; Horizontal hot spot
	mov	bx_reg[bp],ax
	mov	ax,[y_cur_center]	; Vertical hot spot
	mov	cx_reg[bp],ax
	xor	ah,ah
	mov	al,MOUSE:[MouseStateVars].SVMouseType ; Mouse type
	mov	dx_reg[bp],ax
	mov	al,[fCursor]		; Cursor on flag
	mov	ax_reg[bp],ax
	ret

GetInformation42	endp

;*************************************************************************
; ChangeLoadedParameters
;
; FUNCTION 46, Dispatching function to change parameters in an already
;	installed mouse driver.  This function is intended to be used by
;	the mouse driver only.  It is used to pass parameters from an
;	executing mouse driver to an already installed mouse driver.  This
;	is necessary to change variables and pass values due to command line
;	switches.
;
; Entry from mouse driver internally:
;
;	AX = 46
;	DI = SS46, where SS is sub-function number.
;	     Currently defined sub-functions are:
;		00 = SetAccelCurveNames
;		01 = SetMaskOverrideSwitch
;		02 = SetNarcoticMouseSwitch
;		03 thru FF = Reserved
;	Other register usage is sub-function specific
;
; Exit:	
;	AX = -1 if not a valid sub-function number, other return values
;	are sub-function specific.
;
;   Alters: All
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000000001000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

ChangeLoadedParameters	PROC	NEAR

	mov	ax_reg[bp],-1		; Assume failure
	mov	ax,di			; AL = Function, AH = Sub-function
	cmp	ah,NumSubFunctions	; Is sub-func number in range?
	jae	CLPDone			; No, exit with error
	mov	al,ah
	xor	ah,ah			; AX = Sub-function number
	shl	ax,1			; Convert to word
	mov	di,offset MOUSE:SubFuncJumpTable ; Get address of jump table
	add	di,ax			; Move pointer to desired vector
	jmp	MOUSE:[di]		; Execute function

ChangeLoadedParameters	ENDP

;*************************************************************************
; SetMaskOverrideSwitch
;
; FUNCTION 46, Sub-Function 1:
;
;   Input:  AL = 46
;	    AH = 01, SetMaskOverrideSwitch
;	    BL = cursor mask override switch, either TRUE or FALSE
;
;   Output: AX = 0 if success, 4601h otherwise.
;
;   Alters: None
;
;*************************************************************************

SupportedSubFunctions	=	SupportedSubFunctions + 0100000000000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SetMaskOverrideSwitch	PROC	NEAR

	mov	[mask_override],bl	; Set override switch
	mov	ax_reg[bp],0		; Success

CLPDone:				; Share ret with main function 46
	ret

SetMaskOverrideSwitch	ENDP

;*************************************************************************
; SetNarcoticMouseSwitch
;
; FUNCTION 46, Sub-Function 2:
;
;   Input:  AL = 46
;	    AH = 02, SetNarcoticMouseSwitch
;	    BL = narcotic mouse delay count from /n switch
;
;   Output: AX = 0 if success, 4602h otherwise.
;
;   Alters: None
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SupportedSubFunctions	=	SupportedSubFunctions + 0010000000000000b

SetNarcoticMouseSwitch	PROC	NEAR

	mov	[narc_curs_cnt],bl	; Set narcotic mouse switch
	mov	ax_reg[bp],0		; Success
	ret

SetNarcoticMouseSwitch	ENDP


;*************************************************************************
;
; FUNCTION 24: SET ALTERNATE USER INTERRUPT MASK
;   Input:  AX	  = 24
;	    ES:DX = subroutine vector (or 0 to disable)
;	    CX	  = interrupt mask(note that the shift bits in the
;		    mask uniquely define the type of alternate subr).
;		    If the shift bits are all zero, this is a noop.
;	    NOTE: There is a maximum of 3 alternate user subroutines
;
;   Output: AX	  = Negative if no more room for more subroutines
;	    NOTE: Setting a vector for an existing shift mask to zero
;		  frees up a slot for another subroutine.
;
;   Alters: All
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SetAltUserVect	proc	near

	mov	ax,cx
	call	FindAltUsrVect		; SI = addr of slot in table
	jc	StAltVe 		; No slot available
	mov	bx,es
	or	bx,dx			; Is vector 0
	jnz	@F			;  No - skip
	mov	cx,bx			; Vector is zero, so clear slot

@@:
	cli				; Leave these two lines
	mov	MOUSE:[si].AltVect,dx	; ... intact!
	mov	MOUSE:[si].AltSeg,es	; Set alternate user vector
	mov	MOUSE:[si].AltMask,cx	; Set alternate user mask
	mov	byte ptr MOUSE:[si].AltLock,0
	sti
	ret

StAltVe:				; Bad parameters or table full
	mov	ax_reg[bp],-1		; Return error code
	ret

SetAltUserVect	endp

;*************************************************************************
; LoadAccelCurves
; 
; FUNCTION 43:  Load the table of acceleration curves into the
; mouse driver tables.
;
;   Input:  AX = 43
;	    BX = -1 means restore to default curves,
;	         else
;	    BX = Curve number to make as currently active curve (1-4 valid)
;	 ES:SI ==> Four arrays containing mouse curve data.  The layout of
;		   the arrays is as follows:
;
;   Offset   Length 	Description
;  (decimal) (bytes)
;	0	1	Number of counts in the first curve
;	1	1	Number of counts in the second curve
;	2	1	Number of counts in the third curve
;	3	1	Number of counts in the fourth curve
;-----------------------------------------------------------------------
;	4	32	Array of counts (threshold steps) for the
;			 first curve. Must be in ascending order.  
;	36	32	Array of counts for the second curve.
;	68	32	Array of counts for the third curve.
;	100	32	Array of counts for the fourth curve.
;-----------------------------------------------------------------------
;	132	32	Array of scale factors corresponding to the threshold
;			steps for the first curve.  The values in these arrays
;			must be multiplied by 16 from what there actual scale
;			factor is (they will be divided by 16 later)
;	164	32	Array of scale factors for the second curve
;	196	32	Array of scale factors for the third curve
;	228	32	Array of scale factors for the fourth curve
;------------------------------------------------------------------------
;	260	16	ASCII string for the name of the first curve.
;			The name is used in CPANEL to select a curve.
;			The string must be padded with spaces, and is
;			NOT null terminated.
;	276	16	Name string for the second curve.
;	292	16	Name string for the third curve.
;	308	16	Name string for the fourth curve.
;-------------------------------------------------------------------------
;
;   Output: AX = 0	if successful.
;	    AX = -1	if failure.
;
;   Alters: All
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000001000000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

LoadAccelCurves	PROC	NEAR

	cmp	bx,-1			; Restore defaults?
	jne	@F			;  No - skip
	call	RestoreBallisticDefaults ; Restore the default values
	mov	al_reg[bp],0		; Store exit code in ax
	ret

@@:
	cmp	bx,NUM_CURVES		; Valid curve number?
	ja	LACError		;  No - error
	dec	bx			; 1-4 curve numbers become 0-3

;-----------------------------------------------------------------------
; Update NumCounts, ActiveCurve, CurveCounts, CountTable, AccelTable,
;   and NamesTable.
;
; This is a critical section, we cannot have mouse interrupts while
; this values are being updated or we will have erratic mouse motion.
;-----------------------------------------------------------------------

	pushf				; Save interrupt flag
	cli				; Critical section
	mov	dx,ds			; store DS in DX since it's not used
	mov	ax,es
	mov	ds,ax			; DS:SI => New Arrays
	assume	ds:nothing
	mov	es,dx
	assume	es:mouse
	mov	di,offset MOUSE:CurveCounts	; ES:DI => Arrays in driver
	mov	cx,OpSIZE_ActiveArrays / 2 ; CX = count of words
rep	movsw

	mov	ds,dx
	assume	ds:mouse
					; BX = new active curve number
	mov	[ActiveCurve],bl	; Update the active curve number
	mov	di,offset mouse:CountTablePtr
	mov	si,offset mouse:AccelTablePtr
	mov	word ptr mouse:[di],offset MOUSE:CountTable
	mov	word ptr mouse:[si],offset MOUSE:AccelTable
	mov	al,MAX_COUNTS
	mov	[fUserCurves],al	; Set user define curves flag
	mul	bl			; AX = MAX_COUNTS * ActiveCurve
	add	mouse:[di],ax	
	add	mouse:[si],ax
	mov	al,[CurveCounts][bx]
	mov	[NumCounts],al
	popf				; Restore interrupt flag

;-----------------------------------------------------------------------
; End of critical section.
;-----------------------------------------------------------------------

	mov	al_reg[bp],cl		; Store exit code in ax
	ret
	
LACError:
	mov	ax_reg[bp],-1		; Return error code
	ret

LoadAccelCurves ENDP


;*************************************************************************
; ReadAccelCurves
; 
; FUNCTION 44: Read the table of acceleration curves from the
; mouse driver tables.
;
;   Input:  AX = 44
;
;   Output: AX = 0 if successful.
;	    BX = Current Active Acceleration curve number, 1 thru 4.
;	 ES:SI ==> Four arrays containing mouse curve data.  The layout of
;		   the arrays is described in function 43, LoadAccelCurves
;
;   Alters: AX
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000000100000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

ReadAccelCurves	PROC	NEAR

	xor	ax,ax
	mov	al_reg[bp],al		; Indicate success
	mov	al,[ActiveCurve]
	inc	ax			; 0-3 internal becomes curves 1-4
	mov	bx_reg[bp],ax
	mov	es_reg[bp],ds		; ES:SI = pointer to curve data
	mov	si_reg[bp],offset MOUSE:CurveCounts
	ret

ReadAccelCurves ENDP


;*************************************************************************
; SetGetActiveCurveNumber
;
; FUNCTION 45:  Set or get the currently active acceleration curve
; number.
;
;   Input:  AX = 45
;	    BX = Curve number to become the active acceleration curve, OR
;	       = -1 to get the current active accelration curve number.
;
;   Output: AX =  0 if successful.
;	    AX = -2 if curve number specified in BX not in range 1 to 4
;	    BX = Current active acceleration curve number.
;	 ES:SI ==> ASCII string (total length of 16 bytes, padded with spaces
;		   and NOT null terminated) containing the name of the current
;		   active acceleration curve.
;
;   Alters: AX, BX, CX, DI, SI
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000000010000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SetGetActiveCurveNumber	PROC	NEAR

	xor	cx,cx			; CX = Error code
	mov	di,offset mouse:ActiveCurve
	mov	al,mouse:[di]		; AX = active curve number
	cmp	bx,-1			; Is this a get curve call?
	je	@F			;  Yes, exit
	dec	bx			; Map curve number to 0-3 range
	mov	cx,-2			; Assume error with curve number
	cmp	bx,NUM_CURVES - 1	; Is curve number in 0 - NUM_CURVES-1?
	ja	@F			;  No, exit with error
					;  Yes, update current curve variables
	pushf				; Critical Section
	cli
	mov	mouse:[di],bl		; Update the active curve number
	mov	di,offset mouse:CountTablePtr
	mov	si,offset mouse:AccelTablePtr
	mov	word ptr mouse:[di],offset MOUSE:CountTable
	mov	word ptr mouse:[si],offset MOUSE:AccelTable
	mov	al,MAX_COUNTS
	mul	bl			; AX = MAX_COUNTS * ActiveCurve
	add	mouse:[di],ax	
	add	mouse:[si],ax
	mov	al,[CurveCounts][bx]
	mov	[NumCounts],al
	mov	ax,bx			; AX = active curve number
	popf				; Restore interrupt flag
	xor	cx,cx

@@:
	xor	ah,ah			; High byte is always 0
	inc	ax			; Map active curve number to 1-4 range
	mov	bx_reg[bp],ax		; Active curve number
	dec	ax			; Map active curve number to 0-3 range
	mov	ax_reg[bp],cx		; Error code

	shl	ax,1			; AX = active curve * 16 (MAX_NAME_LEN)
	shl	ax,1
	shl	ax,1
	shl	ax,1

	add	ax,offset MOUSE:NamesTable	; AX = ptr to active curve name
	mov 	si_reg[bp],ax		; ES:SI points to active curve name
	mov	es_reg[bp],ds
	ret

SetGetActiveCurveNumber	ENDP


;*************************************************************************
; SetAccelCurveNames
;
; FUNCTION 46, Sub-Function 0:  Loads the acceleration curve names.  Does
;	not change the curve names if user defined acceleration curves have
;	already been loaded.
;
;   Input:  AL = 46
;	    AH = 00, SetAccelCurveNames
;
;	    BX = 00, Change active curve names only, or
;	       = 01, Change active and default acceleration curve names.  If
;		     this is specified, then these default curve names will 
;		     replace the active curve names whenever Restore Ballistic
;		     Defaults is called (Function 43, BX = -1)
;	 ES:SI => An array of 4 ASCII strings of length 16 bytes each.
;	          The strings contain the names of the 4 acceleration curves.
;		  The strings are NOT null terminated, but are padded with
;		  spaces instead.  Total length is 64 bytes.
;
;   Output: AX =  0 if successful.
;	    AX = 4300h if not supported
;	    AX = -2 if failure, user curve names already defined
;
;   Alters: AX, CX, DI, SI
;
;*************************************************************************

SupportedSubFunctions	=	SupportedSubFunctions + 1000000000000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SetAccelCurveNames	PROC	NEAR

	cmp	[fUserCurves],FALSE	; User defined curves loaded?
	jne	SACNError		;  Yes - error

;
; Copy the array of names passed in ES:SI to the active NamesTable array.
;

	push	ds			; Save DS for now
	mov	ax,es
	mov	ds,ax			; DS:SI => New curve names
	assume	ds:nothing
	pop	es
	assume	es:mouse
	mov	cx,(NUM_CURVES * MAX_NAME_LEN) / 2
	mov	di,offset MOUSE:NamesTable	; ES:DI => Active names table
	mov	ax,si			; Save pointer
rep	movsw

;
; Copy the array of names passed in ES:SI to the DefaultCurveNames array.
;

	or	bl,bl			; Copy to DefaultNamesTable too?
	jz	@F			;  no, exit
	mov	si,ax			; Restore pointer
	mov	di,offset MOUSE:DefaultNamesTable ; ES:DI => Default names table
	mov	cl,(NUM_CURVES * MAX_NAME_LEN) / 2
rep	movsw

@@:
	mov	ax,es
	mov	ds,ax
	assume	ds:mouse
	mov	ax_reg[bp],0		; Return success
	ret

SACNError:
	mov	ax_reg[bp],-2		; Return user curve names defined
	ret

SetAccelCurveNames	ENDP


;*************************************************************************
;
; Version 7.02 or better
;
; MouseHardwareReset
;
; FUNCTION 47:  Same as function 0, but just resets the mouse hardware
;
;   Input:  AX = 47
;
;   Output: AX = -1 (or value set by calling program if first time through)
;		 if successful mouse reset
;	    AX = 0 if error
;
;   Alters: All
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000000000100000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

MouseHardwareReset	PROC	NEAR

	mov	ax,-1			; Assume success
	mov	ax_reg[bp],ax
	pushf				; Save interrupt state
	mov	di,offset mouse:MouseStateVars.SVMouseType
	cli				; No interrupts allowed
	cmp	byte ptr MOUSE:[di],MouseTypeIBM
	jne	CheckInportInit		; Jump if not IBM mouse

;
; Init IBM mouse hardware
;

PatchCallIBMHardwareReset	equ	$ + 1

	call	IBMHardwareReset	; Init the IBM hardware
	jnc	MHRDone			; Skip if initialized correctly
	mov	ax_reg[bp],0		; Indicate that mouse is disconnected

MHRDone:
	popf				; Restore interrupt state
	ret


CheckInportInit:
	cmp	byte ptr MOUSE:[di],MouseTypeChip
	jne	CheckSerialInit		; Jump if not mouse chip

;
; Initialize Chip mouse
;

	popf				; Restore interrupt state
	jmp	ChipReInit

CheckSerialInit:
	cmp	byte ptr MOUSE:[di],MouseTypeSer
	jne	MHRDone

if	VMMouse
	cmp	[fVMCursorOn],FALSE	; window allows drawing the cursor?
	je	MHRDone
endif	; VMMouse

	mov	si,offset mouse:DelayTime1
	mov	al,mouse:[si]		; Save original value
	push	ax			; "
	mov	al,[DelayTime2]		; Save original value
	push	ax			; "
;
; Initialize serial mouse
;

SerialReinit:
	mov	dx,[io_base]
	add	dl,3fbh - 3f8h		; Line control reg
	xor	al,al			; Access interrupt enable reg
	out	dx,al
	IODelay
	dec	dx			; Int enable reg
	dec	dx
	out	dx,al			; Disable 8250 interrupts
	IODelay
	cmp	[fExist],1		; First time through?
	je	ValidVect		;  Yes - skip
	mov	al,[vector]
	mov	ah,35h
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h
	assume	es:nothing
	dec	[fInMouseCode]		; Indicate we're executing
	mov	ax,es
	cmp	ax,[ActiveSegment]
	jne	@F			; Vector not valid, set again
	cmp	bx,[Current_HW_int]
	je	ValidVect		; Vector still valid, don't set again

@@:
	mov	word ptr [int_HW_vector],bx     ; Save interrupt vector
	mov	word ptr [int_HW_vector + 2],es
	mov	ax,ds
	mov	es,ax
	assume	es:mouse
	mov	al,[vector]
	mov	dx,[Current_HW_int]
	mov	cx,[ActiveSegment]
	mov	ds,cx
	assume	ds:nothing
	mov	ah,25h
	inc	[fInMouseCode]		; Indicate we're leaving
	int	21h			; Set the interrupt vector again
	mov	ax,es
	mov	ds,ax
	assume	ds:mouse
	dec	[fInMouseCode]		; Indicate we're executing

ValidVect:
	mov	dx,[io_base]
	add	dl,3fbh - 3f8h		; Line control reg
	mov	al,80h			; Access divisor latches
	out	dx,al
	IODelay
	dec	dx			; High order divisor latch
	dec	dx
	xor	al,al
	out	dx,al
	IODelay
	dec	dx			; Low order divisor latch
	mov	al,96
	out	dx,al
	IODelay
	add	dl,3			; Line control
	mov	al,00000010b		; 7 bits, no parity, 1 stop
	out	dx,al
	IODelay
	inc	dx			; Modem control reg.
	mov	al,00000001b		; Set RTS, reset DTR
	out	dx,al			; POWER DOWN the MOUSE
	IODelay
	sub	dl,3fch - 3f8h		; Data reg
	pushf				; Save DS and interrupt enable
	sti				; Let those timer interrupts in
	xor	cx,cx
	mov	es,cx
	assume	es:abs0
	mov	di,offset abs0:timer_low
	mov	cl,abs0:[di]
	in	al,dx

@@:
	cmp	cl,abs0:[di]		; Get stray data for 0-55msec
	je	@B			; Line up at beginning of next tick
	mov	ah,mouse:[si]		; Get desired delta time
	in	al,dx

@@:
	mov	al,abs0:[di]		; Get current time
	sub	al,cl			; Calc current delta time
	cmp	ah,al			; Get stray data for full FASTDELAY1
					; or SLOWDELAY1
	jae	@B

	add	dl,3fch - 3f8h
	mov	al,00001011b		; Reset RTS, reset DTR, and
					; enable hardware interrupt enable
	out	dx,al			; POWER UP the MOUSE
	IODelay
	sub	dl,03fch - 03f8h	; Receive data
	in	al,dx
	push	dx			; Save environment
	call	LookForM		; See if mouse responds
	pushf				; Get the return status (carry flag)

@@:
	mov	al,abs0:[di]		; Get current time
	sub	al,cl			; Calc current delta time
	cmp	ch,al			; Get stray data for full FASTDELAY2
					; or SLOWDELAY2
	jae	@B
	pop	cx			; Save return status in CX
	pop	dx			; Restore environment
	popf				; Restore interrupt enable
	add	dl,3fdh - 3f8h		; Line status
	in	al,dx			; Clear error flags
	IODelay
	sub	dl,3fdh - 3f9h		; Int enable reg
	mov	al,00000001b
	out	dx,al			; Enable 8250 interrupts
	mov	di,offset mouse:DelayTime2
	test	cl,1			; Was the carry flag clear (M found)?
	jz	SerialDone		; Yes - skip
	cmp	byte ptr mouse:[si],FASTDELAY1 ; Are we using FASTDELAY1?
	mov	al,SLOWDELAY1
	mov	mouse:[si],al		; Try a slow delay next time
	mov	al,SLOWDELAY2
	mov	mouse:[di],al		; Try a slow delay next time
	jne	@F			; No - skip
	jmp	SerialReinit		; Yes - skip

@@:
	mov	ax_reg[bp],0		; Indicate that mouse is disconnected

SerialDone:
	pop	ax			; Restore original value
	mov	mouse:[di],al		; "
	pop	ax			; Restore original value
	mov	mouse:[si],al		; "
	popf				; Restore interrupt state
	ret
	
MouseHardwareReset	ENDP


;*************************************************************************
;
; Version 7.05 or better
;
; FUNCTION 49: Get mouse information
;
;   Input:  AX = 49
;
;   Output:
;	    AX = Current set virtual X coordinate min for current video mode
;	    BX = Current set virtual Y coordinate min for current video mode
;	    CX = Current set virtual X coordinate max for current video mode
;	    DX = Current set virtual Y coordinate max for current video mode
;
;   Alters: AX
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000000000001000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetInformation49	proc	near

	mov	ax,[virtual_x_min]	; Virtual X min coordinate
	mov	ax_reg[bp],ax
	mov	ax,[virtual_y_min]	; Virtual Y min coordinate
	mov	bx_reg[bp],ax
	mov	ax,[virtual_x_max]	; Virtual X max coordinate
	mov	cx_reg[bp],ax
	mov	ax,[virtual_y_max]	; Virtual Y max coordinate
	mov	dx_reg[bp],ax
	ret

GetInformation49	endp

comment \ !!!!!!!!!!!!!!!!!! Reserved for now !!!!!!!!!!!!!!!!!
;************************************************************************
; EnableDisableCursorScreenUpdates					*
;									*
; Function 52:  Enable/Disable Cursor Screen Updates			*
;									*
; Input				Output					*
; M1% = 52			M2% = 0 if no error			*
; M2% = 0 to enable		      -1 if error			*
;	cursor screen updates						*
;	!0 to disable							*
;	cursor screen updates						*
;									*
; Function 52 allows applications to "freeze" the cursor		*
; in order to avoid screen contention problems.				*
; Certain video displays cannot handle "simultaneous"			*
; screen updating.  All other functionality will			*
; still be active, just no redrawing of the cursor.			*
; When cursor screen updating is enabled again, the			*
; cursor will "jump" to the current position.				*
; Function 52 increments and decrements an internal			*
; screen update "freeze" flag in the same fashion			*
; that functions 1 and 2 work.  Currently, a -1 error will		*
; be returned for the segmented mouse driver if no video drivers	*
; are active.								*
;									*
; Example usage:							*
;									*
; Disable cursor screen updates (function 52)				*
; Redraw the screen with a new menu					*
; Enable cursor screen updates (function 52)				*
;									*
; Assembly language interface:						*
;									*
;   Input:  AX = 52							*
;	    BX = 0 to enable cursor screen updates			*
;		!0 to disable cursor screen updates			*
;									*
;   Output: BX = 0 if no error						*
;		-1 if error						*
;									*
;   Alters: All								*
;									*
;************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000000000000001b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

EnableDisableCursorScreenUpdates	proc	near

	mov	di,offset mouse:fCursorLock
	or	bx,bx			; Enable request?
	jz	@F			;  Yes - skip
	inc	byte ptr mouse:[di]	; One more level of disable
	mov	bx_reg[bp],0		; Return no error
	ret

@@:	; Enable
	xor	al,al                   ; AL must be zero for call4_2
	cmp	mouse:[di],al		; Is it already enabled?
	je	@F			;  Yes - skip
	dec	byte ptr mouse:[di]	; One more level of enable
	jnz	@F			; Jif not enabled
	jmp	call4_2			; If fully enabled display it

@@:
	ret

EnableDisableCursorScreenUpdates	endp

\

;*************************************************************************
; FUNCTION 48: Sets or returns BallPoint device orientation and
;	       primary/secondary button masks
;
;   Input:  AX = 48
;	    CX = Non Zero, then
;
;		if BallPoint present:
;
;		BX = Rotation angle, from -32768 to +32767 degrees from
;		     the internal device orientation.
;		CH = Primary button mask, in the form: 0 0 b1 b3 b2 b4 0 0
;	  	CL = Secondary button mask
;		DL = Enables ClickLock if non-zero, 0 disables clicklock
;
;		if Mouse present:
;
;		CH = Primary button mask, in the form: 0 0 b1 b3 b2 b4 0 0
;	  	CL = Secondary button mask
;
;	    CX = 0 means status query only
;
;   Output: if BallPoint present
;
;	 AL = raw button press info in the form: 0 0 b1 b3 b2 b4 0 0
;	 BX = RotationAngle from 0 to 360 degrees
;	 CH = Primary button mask, in the form:  0 0 b1 b3 b2 b4 0 0
;	 CL = Secondary button mask
;	 DL = Drag key
;
;          if Mouse present
;
;	 AX = -1
;        BL = raw button press info in the form: 0 0 b1 b3 b2 b4 0 0
;	 CH = Primary button mask, in the form:  0 0 b1 b3 b2 b4 0 0
;	 CL = Secondary button mask
;
;   Alters: AX, BX, CX, DX, DI
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000000000010000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

SetGetOrientation	proc	near

ifdef	V820
	jcxz	SO_ReturnStatus		; Jump if status query only?

	mov	dh,3Ch			; Legal button bits for BallPoint
	cmp	[fBallPoint],FALSE	; Are we a ballpoint device?
	jne	@F			;  Yes - skip
	mov	dh,30h			; Legal button bits for mouse

@@:
	and	ch,dh			; Mask legal bits of primary mask
	jz	SO_SetAngle		; If illegal don't change defaults
	and	cl,dh			; Mask legal bits of secondary mask
	jz	SO_SetAngle		; If illegal don't change defaults
	test	cl,ch			; Are primary & secondary buttons different
	jnz	SO_SetAngle		;  No - don't change
	mov	[PrimaryMask],ch	; Set primary button mask
	mov	[SecondaryMask],cl	; Set secondary button mask

SO_SetAngle:
	cmp	[fBallPoint],FALSE	; Are we a ballpoint device?
	je	SO_ReturnStatus		;  No, do only Buttons

	mov	[DragKey],dl		; Set Drag Key

	mov	di,offset mouse:RotationAngle
	mov	mouse:[di],bx		; Set angle of rotation
	call	CalculateSinCos		; Set sine and cosine values

SO_ReturnStatus:
	mov	ax,[BallPointButtonMask] ; ah = PrimaryMask, al = SecondaryMask
	mov	cx_reg[bp],ax		; return ch = PrimaryMask
					;        cl = SecondaryMask
	cmp	[fBallPoint],FALSE	; Are we a ballpoint device?
	je	SO_Done			;  No, do only Buttons

	xor	dl,dl
	cmp	[DragKey],0		; Draglock enabled?
	je	@F			;  No - skip
	or	dl,1			; Return drag key enabled
	cmp	[fDragLock],false	; Currently dragging?
	je	@F			;  No - skip
	or	dl,2			; Return currently dragging

@@:
	mov	dl_reg[bp],dl
	mov	di,offset mouse:RotationAngle
	mov	ax,mouse:[di]		; return rotation angle in bx
	mov	bx_reg[bp],ax
	mov	al,[RawButtons]		; Return raw button info
	and	al,3Ch			; Mask irrelevant bits
	xor	ah,ah			; Make sure ax not -1
	jmp	short SO_Exit

SO_Done:
	mov	al,[RawButtons]		; Return raw button info in BL
	and	al,30h			; Mask irrelevant bits
	xor	ah,ah
	mov	bx_reg[bp],ax
	mov	ax,-1			; Flag no BallPoint present

SO_Exit:
	mov	ax_reg[bp],ax		; Return to user
	ret
else	; NOT V820
	mov	ax,-1
	cmp	[fBallPoint],FALSE	; Are we a ballpoint device?
	je	SO_Exit			;  No, exit with AX = -1
	mov	di,offset mouse:RotationAngle
	jcxz	SO_ReturnStatus		; Jump if status query only?
    
	mov	[DragKey],dl		; Set Drag Key

	and	ch,3Ch			; Mask legal bits
	jz	SO_Secondary		; If illegal don't change defaults
	mov	[PrimaryMask],ch

SO_Secondary:
	and	cl,3Ch			; Mask legal bits
	jz	SO_SetAngle		; If illegal don't change defaults
	mov	[SecondaryMask],cl

SO_SetAngle:
	mov	mouse:[di],bx		; Set angle of rotation
	call	CalculateSinCos		; Set sine and cosine values

SO_ReturnStatus:
	mov	ax,mouse:[di]		; return rotation angle in bx
	mov	bx_reg[bp],ax
	mov	ax,[BallPointButtonMask] ; ah = PrimaryMask, al = SecondaryMask
	mov	cx_reg[bp],ax		; return ch = PrimaryMask
					;        cl = SecondaryMask
	mov	al,[RawButtons]		; Return raw button info
	and	al,3Ch			; Mask irrelevant bits

	xor	dl,dl
	cmp	[DragKey],0		; Draglock enabled?
	je	@F			;  No - skip
	or	dl,1			; Return drag key enabled
	cmp	[fDragLock],false	; Currently dragging?
	je	@F			;  No - skip
	or	dl,2			; Return currently dragging

@@:
	mov	dl_reg[bp],dl
	xor	ah,ah			; Make sure ax not -1

SO_Exit:
	mov	ax_reg[bp],ax		; Return to user
	ret
endif	; NOT V820

SetGetOrientation	endp

;*************************************************************************
; CalculateSinCos -- Calculates the sine and cosine of an angle.
; The result is two fractions, each composed of two integer words,
; one for the numerator, one for the denominator.
;-----------------------------------------------------------------------
;	Uses the following rules:
;
;	FullAngle = angle from 0 to 360
; 	theta     = remainder(FullAngle / 90)
;	quadrant  = integer  (FullAngle / 90)
;
; quadrant 0:
;		    sine  (FullAngle) =    sine(theta)
;		    cosine(FullAngle) =    sine(90 - theta)
; quadrant 1:
;		    sine  (FullAngle) =    sine(90 - theta)
;		    cosine(FullAngle) =  - sine(theta)
; quadrant 2:
;		    sine  (FullAngle) =  - sine(theta)
;		    cosine(FullAngle) =  - sine(90 - theta)
; quadrant 3:
;		    sine  (FullAngle) =  - sine(90 - theta)
;		    cosine(FullAngle) =    sine(theta)
;
;-----------------------------------------------------------------------
; Entry:  [RotationAngle] has the angle in degrees, from -32768 to 32767
;
; Exit:   [RotationAngle] is angle in degrees normalized to 0 to 359
;	  [sin_numerator] is the numerator of the sine   of the angle
;	  [cos_numerator] is the numerator of the cosine of the angle
;	  [denominator]   is the denominator for both sine and cosine
;	  DI = offset of RotationAngle, so ok side-effect for SetGetOrientation
;
; Alters: AX, BX, CX, DX, DI (see Exit note)
;
;*************************************************************************

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

CalculateSinCos	PROC	NEAR

	mov	di,offset mouse:RotationAngle
	mov	ax,mouse:[di]
	mov	cx,360
	cmp	ax,cx			; RotationAngle >= +360?
	jge	CSC_Normalize		;  Yes, go normalize it
	cmp	ax,-360			; RotationAngle <= -360
	jg	CSC_MakeAnglePositive	;  No, go map it into 0 to +360 degrees

CSC_Normalize:
	cwd				; DX:AX = angle
	idiv	cx			; divide by 360
	mov	ax,dx			; AX = angle from -359 to +359

CSC_MakeAnglePositive:
	or	ax,ax			; Is angle negative?
	jns	CSC_MapTo90		;  No, skip
	add	ax,cx			;  Yes, map to 0 to + 359

CSC_MapTo90:
	mov	mouse:[di],ax		; 0 <= RotationAngle < 360
	mov	cx,90
	idiv	cl			; AH = angle 0 to 90, al = quadrant
	sub	cl,ah			; CL = 90 - angle
	mov	bx,cx
	mov	cl,SineTable[bx]
	mov	bl,ah			; BX = angle
	mov	bl,SineTable[bx]

;
; BX = Sine numerator,
; CX = Cosine numerator,
; AL = quadrant, 0-3
;

	test	al,1			; Is it quadrant 1 or 3?
	jnz	CSC_Quad1or3		;  Yes, skip
	or	al,al			; Is it quadrant 0?
	jz	CSC_Exit		;  Yes, skip
	jmp	short CSC_NegateBoth	;  No, numst be quadrant 2, negate both
	
CSC_Quad1or3:
	xchg	bx,cx
	neg	bx			; Assume quadrant 3, negate cosine
	test	al,2			; Is it quadrant 3?
	jnz	CSC_Exit		;  Yes, skip

CSC_NegateBoth:
	neg	cx			;  No, quadrant 1 or 2
	neg	bx
	jmp	short CSC_Exit
	
CSC_Quad3:
	neg	bx

CSC_Exit:
	mov	[cos_numerator],cx
	mov	[sin_numerator],bx
	ret

CalculateSinCos	ENDP


;*************************************************************************
; GetSupportedFuncs
;
; FUNCTION 50:  Returns a bit field representing which functions
;		beyond 36 are supported for a particular implementation
;		of the mouse driver.
;
;   Input:  AX = 50
;
;   Output: AX = Bit pattern representing functions beyond 36 supported
;		 1 = Supported, 0 = Not supported
;		MSB = Function 37, LSB = Function 52
;	    BX = Bit pattern representing functions 53 - 68
;		 1 = Supported, 0 = Not supported
;		MSB = Function 53, LSB = Function 68
;	    CX = Reserved, 0.
;	    DX = Bit pattern representing
;		 sub-functions of function 46
;		 1 = Supported
;		 0 = Not supported
;		 MSB = Sub-function 0
;		 LSB = Sub-function 15
;
;   Alters: AX
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000000000000100b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetSupportedFuncs	PROC	NEAR

	mov	ax,SupportedFunctions
	mov	ax_reg[bp],ax

ifdef	LCD
	mov	ax,SupportedFunctions2
	mov	bx_reg[bp],ax
	mov	ax,SupportedSubFunctions
	mov	dx_reg[bp],ax
	xor	ax,ax
	mov	cx_reg[bp],ax
else	; NOT LCD
	mov	ax,SupportedSubFunctions
	mov	dx_reg[bp],ax
	xor	ax,ax
	mov	bx_reg[bp],ax
	mov	cx_reg[bp],ax
endif	; NOT LCD

	ret
	
GetSupportedFuncs	ENDP


;*************************************************************************
; GetSwitchSettings
;
; FUNCTION 51:  Returns the current setting of switch values which can
;		be passed to the mouse.
;
;   Input:  AX = 51
;	    CX = Length of output buffer
;	    ES:DX = Pointer to output buffer
;
;   Output: AX = 0
;	    CX = Length of data returned
;	    ES:DX = Pointer to output buffer
;
;   Contents of complete output buffer:
;
;	Byte Offset	Contents				Range
;	-----------	--------				-----
;	     0		MouseType (low nibble) MousePort (high)	0-5, 0-4
;	     1		Language				0-10
;	     2		Horizontal Sensitivity			0-100
;	     3		Vertical Sensitivity			0-100
;	     4		Double Threshold			0-100
;	     5		Ballistic Curve				1-4
;	     6		Interrupt Rate				1-4
;	     7		Cursor Override Mask			0-255
;	     8		LapTop Adjustment			0-255
;	     9		Memory Type				0-2
;	    10		Super VGA Support			0-1
;	    11		Rotation Angle		 		0-359
;	    13		Primary Button 				1-4
;	    14		Secondary Button		 	1-4
;	    15		Click Lock Enabled 			0-1
;	    16-339	Ballistic Curve Data (see Function 43 for a description)
;          340		Cursor size				0-2
;	   341		Cursor color				0-2
;	   342		Grow flag				0-1
;	   343		LCD Threshold				1-100
;	   344		Delay (measured in 4 timer ticks)	1-100
;	   345		Phoenix BIOS patch			0-1
;
;   Alters: AX, CX, DI
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000000000000010b

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

GetSwitchSettings	proc	near

	xor	ax,ax
	mov	ax_reg[bp],ax		; Flag function exists
	cmp	cx,ax			; Want length of buffer?
	jne	@F			;  No - want buffer
	mov	cx_reg[bp],16+OpSIZE_ActiveArrays ; Return number of bytes in output buffer

ifdef	LCD
	add	cx_reg[bp],5		; Add in size of LCD variables
endif	; LCD

	ret

@@:
	mov	di,dx			; Point ES:DI to output buffer

	mov	al,[MousePortNum]	; Get Mouse Port Number
	shl	al,1			; Put it into the high nibble
	shl	al,1
	shl	al,1
	shl	al,1
	or	al,[MouseStateVars].SVMouseType ; Get Mouse Type
	stosb
	dec	cx
	jnz	@F

ToGotSwitches:
	jmp	GotSwitches

@@:
if	Intl
	mov	ax,[Language]		; Get Language
else	; NOT Intl
	xor	al,al			; English
endif	; NOT Intl
	stosb
	dec	cx
	jz	ToGotSwitches

	mov	al,[x_scale_num]	; Get Horizontal Sensitivity
	stosb
	dec	cx
	jz	ToGotSwitches

	mov	al,[y_scale_num]	; Get Vertical Sensitivity
	stosb
	dec	cx
	jz	ToGotSwitches

	mov	al,[ThrSclNum]		; Get Double Threshold
	stosb
	dec	cx
	jz	ToGotSwitches

	mov	al,[ActiveCurve]	; Get Ballistic Curve Number
	inc	al
	stosb
	dec	cx
	jz	ToGotSwitches

	mov	al,[TimerRate]		; Get Interrupt Rate
	stosb
	dec	cx
	jz	ToGotSwitches

	mov	al,[mask_override]	; Get Cursor Override Mask
	stosb
	dec	cx
	jz	ToGotSwitches

	mov	al,[narc_curs_cnt]	; Get Laptop Adjustment
	stosb
	dec	cx

ifdef	V820
	jz	ToGotSwitches
else	; NOT V820
ifdef	LCD
	jz	ToGotSwitches
else	; NOT LCD
	jz	GotSwitches
endif	; NOT LCD
endif	; NOT V820

ifdef	V820
	xor	al,al
else	; NOT V820
	mov	al,2			; Assume Mouse in EMM
	cmp	[fEMM],false
	jne	@F
	dec	al			; Assume Mouse in HiMem
	cmp	[fInHiMem],false
	jne	@F
	dec	al			; Mouse is in LowMem
@@:
endif	; NOT V820

	stosb				; Save Memory Location of Mouse
	dec	cx

ifdef	LCD
	jz	ToGotSwitches
else	; NOT LCD
	jz	GotSwitches
endif	; NOT LCD

	xor	al,al			; Assume No Hardware Cursor support
	cmp	[fNoSpriteVideo7],al
	jne	@F
	inc	al			; Hardware Cursor support
@@:
	stosb
	dec	cx

ifdef	LCD
	jz	ToGotSwitches
else	; NOT LCD
	jz	GotSwitches
endif	; NOT LCD

	cmp	cx,1
	je	GotSwitches		; Need 2 bytes for Rotation Angle
	mov	ax,[RotationAngle]
	stosw
	sub	cx,2
	jz	GotSwitches
	mov	ah,[PrimaryMask]	; Get Primary Button
	mov	bx,offset MOUSE:MouseButtons-1
	xor	al,al			; Look up 1-4 value

@@:
	inc	bx
	inc	al
	cmp	[bx],ah
	jne	@B
	stosb
	dec	cx
	jz	GotSwitches
	mov	ah,[SecondaryMask]	; Get Secondary Button
	mov	bx,offset MOUSE:MouseButtons-1
	xor	al,al			; Look up 1-4 value

@@:
	inc	bx
	inc	al
	cmp	[bx],ah
	jne	@B
	stosb
	dec	cx
	jz	GotSwitches

	xor	al,al			; Get ClickLock
	cmp	[DragKey],al
	je	@F
	inc	al
@@:
	stosb
	dec	cx
	jz	GotSwitches

	cmp	cx,OpSIZE_ActiveArrays	; Enough room for Ballistic curves
	jb	GotSwitches		;  No - done
	push	cx
	mov	si,offset MOUSE:CurveCounts ; DS:SI => Arrays in driver
	mov	cx,OpSIZE_ActiveArrays	    ; CX = count of bytes
	rep movsb			; Get Ballistic curves
	pop	cx
	sub	cx,OpSize_ActiveArrays

ifdef	LCD
	jz	GotSwitches
	mov	al,[fLCDType]		; Cursor size
	stosb
	dec	cx
	jz	GotSwitches
	mov	al,[fLCDColor]		; Cursor color
	stosb
	dec	cx
	jz	GotSwitches
	mov	al,[fLCDGrow]		; Grow flag
	stosb
	dec	cx
	jz	GotSwitches
	mov	ax,[LCDThreshold]	; LCD Grow Threshold
	stosb
	dec	cx
	jz	GotSwitches
	mov	ax,[LCDTimerReset]	; Delay
	stosb
	dec	cx
endif	; LCD

	jz	GotSwitches
	mov	al,[PhoenixBIOS]	; Phoenix BIOS patch
	stosb
	dec	cx
;	jz	GotSwitches

GotSwitches:
	sub	cx_reg[bp],cx		; Return number of bytes in output buffer
	ret

GetSwitchSettings	endp


;*************************************************************************
; GetMouseIniPath
;
; FUNCTION 52:  Returns a pointer to the variable MouseIniPath.
;
;   Input:  AX = 52
;
;   Output: AX = 0
;	    ES:DX = Pointer to MouseIniPath
;
;*************************************************************************

SupportedFunctions	=	SupportedFunctions + 0000000000000001b

	assume	cs:MOUSE, ds:MOUSE, es:nothing, ss:nothing

GetMouseIniPath	proc	near

	mov	es_reg[bp],ds
	mov	dx_reg[bp],offset MOUSE:MouseIniPath
	ret

GetMouseIniPath	endp


ifdef	LCD
;*************************************************************************
; LCDParameters
;
; FUNCTION 53: Sets/Gets LCD cursor parameters
;
;   Input:  AL = 53
;	    BX = -1 => return LCD cursor values
;	    BL = Cursor size (0 = NORMAL, 1 = MEDIUM, 2 = LARGE)
;	    BH = Cursor color (0 = NORMAL, 1 = INVERSE, 2 = XOR)
;	    CL = Grow Flag (0 => Always the same size, !0 => Size changes)
;	    CH = Threshold (1 - 100)
;	    DX = Delay (1 - 100, in 4 timer ticks - 2/9th of a second)
;
;   Output: AX = 0 if success, 0035h otherwise.
;
;   Alters: None
;
;*************************************************************************

SupportedFunctions2	=	SupportedFunctions2 + 1000000000000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

LCDParameters	PROC	NEAR

	cmp	bx,-1			; Return LCD values?
	jne	@F			;  No - Set LCD values
	mov	al,[fLCDType]		; Get LCD values
	mov	ah,[fLCDColor]
	mov	bx_reg[bp],ax
	mov	al,[fLCDGrow]
	mov	ah,byte ptr [LCDThreshold]
	mov	cx_reg[bp],ax
	mov	ax,[LCDTimerReset]
	shr	ax,1			; Convert from 2 - 200 to 1 - 100
	mov	dx_reg[bp],ax
	mov	ax_reg[bp],0		; Success
	ret

@@:
ifndef	Arabic				; Can't set these parameters w/ Arabic
	cmp	bl,LARGE		; Check parameters
	ja	SLP_error
	cmp	bh,XORCOLOR
	ja	SLP_error
	cmp	ch,100
	ja	SLP_error
	cmp	ch,0
	je	SLP_error
	cmp	dx,100
	ja	SLP_error
	cmp	dx,0
	je	SLP_error
	mov	[fLCDType],bl		; Set valid parameters
	mov	[fLCDColor],bh
	mov	[fLCDGrow],cl
	mov	byte ptr [LCDThreshold],ch
	shl	dx,1			; Convert from 1 - 100 to 2 - 200
	mov	[LCDTimerReset],dx
	mov	[LCDTimerCount],dx
	call	ResetMouseDefaults
	mov	ax_reg[bp],0		; Success

SLP_error:

endif	; NOT Arabic

	ret

LCDParameters	ENDP
endif	; LCD


ifdef	HISTORICAL
;*************************************************************************
; GetMouseHistory
;
; FUNCTION 54:  Returns a pointer to the mouse history data structure.
;		The structure consists of 8 double words followed by 2
;		arrays of 256 double words each.
;
;		All values are accumulations from when the driver was
;		installed.
;
;   Input:  AX = 54
;
;	    CX = Reserved, 0.
;	    DX = Reserved, 0.
;
;   Output: AX = 0 if mouse history valid, non-zero if a counter has overflowed
;	 ES:SI ==> Pointer to 6 double words and 2 arrays, defined as
;	           0 Number of hardware interrupts since installation
;	           4 Summation of absolute value of raw X counts.
;	           8 Summation of absolute value of raw Y counts.
;		  12 Number of left button state changes.
;		  16 Number of right button state changes.
;		  20 Number of button 2 state changes (ballpoint)
;		  24 Number of button 4 state changes (ballpoint)
;		  28 Summation of distance moved SQRT(DX**2 + DY**2)
;		  32 Array of X count History.  256 elements, each element
;		     is a double word.  Each element represents a mouse count,
;		     from 0 the 255, unsigned.  The contents of each element
;		     is the number of times that mouse count has occured.
;		1056 Array of Y count History.
;		2080 Index into HistFuncCalls
;		2084 Mouse function calls (first 2048 after mouse loaded)
;
;   Alters: none
;
;*************************************************************************

SupportedFunctions2	=	SupportedFunctions2 + 0100000000000000b

	assume	cs:mouse, ds:mouse, es:nothing, ss:nothing

GetMouseHistory PROC	NEAR

	mov	al,[HistOverflow]		; Get overflow flag
	mov	al_reg[bp],al
	mov	es_reg[bp],ds			; Set pointer to history data
	mov 	si_reg[bp],offset MOUSE:HistTotalInt
	ret
	
GetMouseHistory	ENDP

endif	; HISTORICAL

code	ends

	end
