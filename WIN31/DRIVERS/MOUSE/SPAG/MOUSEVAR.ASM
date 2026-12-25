;
; I N C L U D E S
;

	include equates.inc		; Equates
	include structs.inc		; Structures
	include macros.inc		; Macros

	include	entry.inc
	include mouse.inc		; Extrn's in other modules
	include function.inc
	include newfunc.inc
	include local.inc
	include isr.inc
	include cursor.inc

if	HP
	include	hpbios.inc	    ; HP mouse specific code
endif	; HP

	include	egaint10.inc
	include	sprite2.inc
	include video7.inc
	include	init.inc
	include	isr2.inc
	include mousestr.inc

ifdef	Arabic
	include	aramouse.inc
endif	; Arabic

data	segment word public 'DATA'

;
; P U B L I C  variables
;

	public	QuickInitStart, x_count, y_count, RawXCount, RawYCount
	public	p_button_press, p_p_x, p_p_y, p_button_rel, p_r_x, p_r_y
	public	s_button_press, s_p_x, s_p_y, s_button_rel, s_r_x, s_r_y
	public	virtual_x_min, virtual_y_min, int_mask, fConditionalOff
	public	SenTable, fEricssonHiRes, EgaMiscReg, fEgaOddEven, latch_loc
	public	AltUsrMasks, virtual_x, virtual_y, virtual_x_max
	public	virtual_y_max, XMickeyTo8PixelRatio, YMickeyTo8PixelRatio
	public	reg_minx, reg_miny, reg_maxx, reg_maxy, int_cond
	public	user_proc, fInMouseCode, fCursor, fMouseBusy, TimerRate
	public	DelayTime1, DelayTime2, ThreshNum, ThreshScale, ThrSclNum
	public	x_scale, y_scale, RemainderXCounts, RemainderYCounts
	public	x_scale_num, y_scale_num, shift_state, cursor_save, fOldValid
	public	button_state, max_horizontal, max_vertical, rotation
	public	MaxPhysicalVertical, OddEven, bytes_per_line, screen_size
	public	charx, chary, UserCharX, UserCharY, cellx_size, celly_size
	public	bank_mask, bank_shift, fEgaMode, fVectra
	public	SaveStateIndex, EgaSaveState, EgaGrphxSet, EgaModeReg
	public	CardType, fRetrace, fVGACode, fVGACodeSave, fMonoPresent
	public	IntRoutine, TickCount, PacketData, Byte_1, Byte_2, Byte_3
	public	Byte_4, PacketIndex, PacketSize, fmsx, ChipVersion
	public	fIBMDataValid, IBMDataX, IBMDataY, IBMDataStatus
	public	fLpen_on, curht, curwd, cursize, cursor_and_mask

	public	cursor_xor_mask, fInverseCursor, fEgaSYS, MousePortNum
	public	cursor_hardware, text_and_mask, text_xor_mask, fText
	public	XMickeyTo8PixelRemainder, YMickeyTo8PixelRemainder, x_cursor
	public	y_cursor, x_cur_center, y_cur_center, x_cell, y_cell
	public	mask_override, old_x_cursor, old_y_cursor, OffsetSaveArea
	public	x_buffer, y_buffer, bufht, MaxBufHeight, screen_pointer
	public	screen_seg, page_0_seg, page_seg_size, active_page, vcbuf1
	public	vcbuf2, OffsetBuffer, fCursorLock, fUserLock, videoMode
	public	fDisableINT10, pVideoModeTable, StoreAttr, fShiftXMode
	public	SegmentBuffers, move_x_cursor, move_y_cursor, old_screen
	public	fExist, vector, mask_8259, paintJr, io_base, old_x_cell
	public	fMseDisable, MaskPort, AckPort, SizeStBlocks, Orig_mask_8259
	public	MoveAction, PutAction, int_10_vector, Int10Vector
	public	SubFuncJumpTable, NumSubFunctions, com_jmp, Max_Func
	public	NumFunctions, VideoModeTable, VideoModeTableSize
	public	StartOfStates, LengthOfStates, cExtraMovs, screen_buffer
	public	old_y_cell, Win386_Startup_Info, RegData, egaint10Data
	public	int_33_vector, int_2f_vector, int_hw_vector
	public	NumOfSkippedInts, narc_curs_cnt, MouseIniPath

	public	int33handler, int10handler, HWintHandler, int2Fhandler
	public	Current_int_10, Current_int_33, Current_HW_int
	public	Current_int_2F, ActiveSegment, ContinueVector 

if	Intl
	public	Language
endif	; Intl

ifdef	HISTORICAL
	public	HistTotalInt, HistTotalX, HistTotalY, HistTotalLeft
	public	HistTotalRight, HistTotalDist, HistArrayX, HistArrayY
	public	HistOverflow, HistFuncIndex, HistFuncCalls, HistTotalInt
        public  HistTotalButton2, HistTotalButton4, HistLastRawButtons
endif	; HISTORICAL

ifdef	V820
	public	BasicAddr
else	; NOT V820
	public	MousePages, EMM_Handle, BasicAddr, fEMM, fSwapped_in
endif	; NOT V820

if	AMSTRAD
	public	Current_int_09, int09handler
endif	; AMSTRAD

if	HP
	public	Current_HP_int, HPinthandler
endif	; HP

	public	DefaultCurve, NumCounts, ActiveCurve, AccelTablePtr
	public	CountTablePtr, fUserCurves, DefaultCurveCounts
	public	EndDefaultCurveCounts, DefaultCountTable, CURVE_0_COUNTS
	public	CURVE_1_COUNTS, CURVE_2_COUNTS, CURVE_3_COUNTS, NamesTable
	public	EndDefaultCountTable, DefaultAccelTable, EndDefaultAccelTable
	public	DefaultNamesTable, CurveCounts, CountTable, AccelTable

if	HP
	public	m_button_press, m_p_x, m_p_y, m_button_rel, m_r_x, m_r_y
	public	old_abs_x, old_abs_y, fParent, fSaveParent, number_buttons
	public	HP_devtab, HP_mse_ID, HP_mse_dev_num, HP_old_mse_parent
	public	HP_data_valid, HP_delta_x, HP_delta_y, HP_driver_header
	public	HP_DS_Save, HP_hw_vector, HP_hw_vector_num, HP_global_seg
endif	; HP

	public	fSprite, fSpriteSave
	public	fUltraVision
	public	fVideo7, fVideo7Save
	public	fNoSpriteVideo7, SuperVGAData
	public	MouseStateVars, StateList, secret_message2
	public	secret_message1

if	AMSTRAD
	public	int_09_vector
endif	; AMSTRAD

	public	fBallPoint, fDragLock, DragKey, RawButtons, BallPointButtonMask
	public	SecondaryMask, PrimaryMask, RotationAngle, x_cos_remainder
	public	y_cos_remainder, x_sin_remainder, y_sin_remainder
	public	cos_numerator, sin_numerator, denominator, SineTable
	public	MouseButtons

ifndef	V820
	public	XMScontrol, fInHiMem
endif	; NOT V820

ife	IBM
	public	PatchStart
endif	; NOT IBM

ifdef	LCD
	public	fLCDSolution, Current_int_08, int08handler, int_08_vector
	public	LCDTimerCount, LCDTimerReset, LCDThreshold, fLCDType, fLCDColor
	public	SmallCursor, LargeCursor, fLCDGrow, LCDGraphicsMask
endif	; LCD

	public	DosBox, PhoenixBIOS

if	VMMouse
	public	fVMCursorOn
endif	; MVMouse

ifdef	V820
	public	SystemTime
endif	; V820

;**************************************************************************
;
; V A R I A B L E S
;
;**************************************************************************

	EVEN	     		; Make it even for fast data access

StartOfData	equ	$

ifndef	V820
XMScontrol	dd	0	; address of HiMem.Sys control function
endif	; NOT V820

ContinueVector	dd	0	; The address in mouse to which return after
				;    chaining to a previous interrupt vector
int10handler	dd	0	; Address of Mouse video interrupt handler
int2fhandler	dd	0	; Address of Mouse data instance Handler
int33handler	dd	0	; Address of Mouse Functions Handler
HWintHandler	dd	0	; Address of Mouse Hardware interrupt handler

if	AMSTRAD
int09handler	dd	0	; Address of Mouse Keyboard handler
endif	; AMSTRAD

ifdef	LCD
int08handler	dd	0	; Address of Mouse Timer handler
endif	; LCD

if	HP
HPinthandler	dd	0	; Address of HPHIL interrupt handler
endif	; HP

if	AMSTRAD
int_09_vector	dd	0	; The int 09 vector we intercepted at init
endif	; AMSTRAD

ifdef	LCD
int_08_vector	dd	0	; The int 08 vector we intercepted at init
endif	; LCD

int_10_vector	dd	0	; The int 10 vector we intercepted at init
int_2F_vector	dd	0	; The int 2F vector we intercepted at init
int_33_vector	dd	0	; The int 33 vector we intercepted at init
Int10Vector	dd	0	; Int 10 handler when EGA.SYS is not present
int_HW_vector	dd	0	; The hardware vector intercepted at init

if	HP
HP_DS_Save	dw	0		; HP ExBios vectors are 6 bytes
HP_hw_vector	dd	0		; Hardware vector for cpanel fakeout
.errnz	($ - int_HW_vector) - 10   	; Keep variables together
endif	; HP

ifdef	V820
BasicAddr	dd	0		; Address of HandleBasic routine
else	; NOT V820
fInHiMem	db	FALSE	; TRUE if mouse code moved to HiMem
MousePages	dw	?		; Number of pages of EMM for mouse code
EMM_Handle	dw	?		; EMM handle for Mouse code
BasicAddr	dd	0		; Address of HandleBasic routine
fEMM		db	FALSE		; Indicate if code was moved to EMM
fSwapped_in	db	0		; Indicate if memory already swapped in
endif	; NOT V820

ActiveSegment	dw	?	 	; Page frame address of mouse code

fEgaSYS		db	FALSE		; If ega.sys exist, disable driver 
					; only (6.12 up)
					; (But fixed correctly 7.00 up)

MousePortNum	db	0		; Port number on which mouse was
					;   found (1 - 4 for Serial or
					;   Inport Mice, 0 otherwise)

	EVEN				; Make it even for fast data access

;
; The following "states" should be kept together whenever possible
;	This is for "backward" compatibility reasons, but it's
;	unclear who really cares about this, and we definately
;	don't want to do this in the future (old way = provide
;	program with a pointer to our data area and let
;	them look at hardcoded offsets for data of interest - Yuck!)
;	(New way = provide program with function call (get info)
;	for anything they may need)
;
; Variables accessable to the application program
;

StartOfStates	equ	$

		BgState 1

;
; The following vars must stay together for quick init
;

QuickInitStart	equ	$

x_count 	dw	0		; [mickey counts since last get mickey]
y_count 	dw	0		; [... counts" call]
RawXCount	dw	0		; Raw horizontal mickey count
RawYCount	dw	0		; Raw vertical mickey count

;
; The following three variables MUST stay together
;

p_button_press	dw	0		; Primary button pressed count
p_p_x		dw	-1		; Primary pressed x loc [granular]
p_p_y		dw	-1		; Primary pressed y loc [granular]

.errnz		($ - p_button_press) - 6 ; Keep variables together

;
; The following three variables MUST stay together
;

p_button_rel	dw	0		; Primary button release count
p_r_x		dw	-1		; Primary release x loc [granular]
p_r_y		dw	-1		; Primary release y loc [granular]

.errnz		($ - p_button_rel) - 6	; Keep variables together

;
; The following three variables MUST stay together
;

s_button_press	dw	0		; Secondary button pressed count
s_p_x		dw	-1		; Secondary pressed x loc [granular]
s_p_y		dw	-1		; Secondary pressed y loc [granular]

.errnz		($ - s_button_press) - 6 ; Keep variables together

;
; The following three variables MUST stay together
;

s_button_rel	dw	0		; Secondary button release count
s_r_x		dw	-1		; Secondary release x loc [granular]
s_r_y		dw	-1		; Secondary release y loc [granular]

.errnz		($ - s_button_rel) - 6	; Keep variables together

virtual_x_min	dw	0		; Cursor x lower limit on a virt
					; 640x200 scr
virtual_y_min	dw	0		; Cursor y lower limit on a virt
					; 640x200 scr
int_mask	db	0		; User-Proc int mask:
					; [|...|0|0|0|sr|sp|pr|pp|m|]
fConditionalOff db	FALSE		; TRUE if conditional off region defined

QuickInitLength	EQU	($ - QuickInitStart)

.ERRNZ		QuickInitLength - OpQuickInitLength ; Keep variables together

; Code is dependent on the following constants being even or odd
.errnz	(OpSIZE_ActiveArrays AND 1)
.errnz	(OpQuickInitLength AND 1)
.errnz	(OpSRLength AND 1)
.errnz	(OpEricssonLength4 AND 1)
.erre	(OpVHRPutLength AND 1)

;
; Alternate user routine vector and mask
;

AltUsrMasks	db	(NumAltUsr * SIZE AltUsrStruc) dup (0)

virtual_x	dw	?		; Cursor x position on a virtual
					;   640x200 screen [not granular]
virtual_y	dw	?		; Cursor y position on a virtual
					;   640x200 screen [not granular]
virtual_x_max	dw	?		; Cursor x upper limit on a virt
					;   640x200 screen [not granular]
virtual_y_max	dw	?		; Cursor y upper limit on a virt
					;   640x200 screen [not granular]

XMickeyTo8PixelRatio	dw	DEFAULT_X_MICKEY_TO_8_PIXEL_RATIO
YMickeyTo8PixelRatio	dw	DEFAULT_Y_MICKEY_TO_8_PIXEL_RATIO

reg_minx	dw	?		; These vars define the conditional
reg_miny	dw	?		; off rectangle
reg_maxx	dw	?
reg_maxy	dw	?



user_proc	label	dword

		dw	0, "cb"		; ? what is 'cb' for ?

.ERRNZ		($ - user_proc) - 4	; Keep table together

int_cond	db	0		; Reason for Hardware Interrupt
					; Bit #	  Reason
					;   0	  Mouse has moved
					;   1     Left button pressed
					;   2	  Left button released
					;   3	  Right button pressed
					;   4	  Right button released
					;   5	  Middle button pressed (HP)
					;   6	  Middle button released (HP)
					;   7	  NOT USED
fInMouseCode	db	false		; 0 (false) if not currently executing
					; mouse driver code, non 0 negative
					; (true) if mouse code is executing
					; (This used to be LockTest, which
					; didn't appear to be used, so
					; we used it as a placeholder)
fCursor		db	-1		; 0 if cursor on
					; Any value less than 0 if cursor off
					; Values can be stacked and unstacked
					; (e.g. a value of -4 means turned off
					; 4 deep, requiring being turned on
					; 4 times to show cursor again)
fMouseBusy	db	false		; 0 (false) if not currently executing
					; mouse driver code, non 0 negative
					; (true) if mouse code is executing
					; This is like fInMouseCode, except
					; fInMouseCode is false whenever
					; the mouse driver calls external code

;
; New additions for MOUSE 6.0
;

TimerRate	db	Hz30		; 0=0Hz / 1=30Hz / 2=50Hz /
					; 3=100Hz / 4=200Hz

DelayTime1	db	FASTDELAY1 / 2	; Default timer for DelayLoop 1=55ms
DelayTime2	db	FASTDELAY2 / 2	; Default timer for DelayLoop 1=55ms
ThrSclNum	db	50		; Ordinal for ThreshScale

ThreshNum	dw	default_Thresh	; Threshold before int rate
					; normalization
ThreshScale	dw	100h		; Scale factor for double speed
					; threshold

;-----------------------------------------------------------------------
;  'x_scale' and 'y_scale' are the scale factors set by Function 26, 
; Set Mouse Sensitivity.  The sensitivity value (0-100 by steps of 5)
; is mapped to an index from 0 - 20.  This index is used with SenTable,
; to get a scaling factor.  The default sensitivity value is 50 (index 10),
; SenTable[10] = 100h.  All the values in SenTable are multiplied by 100h,
; the scaling routine divides by 100h, thus a sensitivity of 50 is a 1:1
; scaling.
;-----------------------------------------------------------------------

x_scale 	dw	SENS_SCALAR	; X scale factor from function 26
y_scale 	dw	SENS_SCALAR	; Y scale factor from function 26

RemainderXCounts dw	0		; Remainder of scaled counts divided
RemainderYCounts dw	0		; by the COUNT_DIVISOR value.

;
; Language added for international version of the driver
;

if	Intl
Language	dw	0		; Language in use
					; 0=English  1=French    2=Dutch
					; 3=German   4=Swedish   5=Finnish
					; 6=Spanish  7=Portugese 8=Italian
					; 9=Taiwanese 10=Chinese
endif	; Intl

x_scale_num	db	50		; Ordinal(0-100, by 5) for x_scale

y_scale_num	db	50		; Ordinal(0-100, by 5) for y_scale

shift_state	db	0		; Current BIOS shift state(bits 5-7)

if	HP
fParent		db	0		; Flag to indicate if we are parent of
					; of HDW interrupt (this cures the
					; HIL mouse bug for some TSRs)
fSaveParent	db	0		; Reflects state of fParent when 
					;   save state is done
number_buttons	db	2		; 2 unless changed by HP stuff
m_button_press	dw	0		; Middle button pressed count
m_p_x		dw	-1		; Middle pressed x loc [granular]
m_p_y		dw	-1 		; Middle pressed y loc [granular]
m_button_rel	dw	0		; Middle button release count
m_r_x		dw	-1		; Middle release x loc [granular]
m_r_y		dw	-1		; Middle release y loc [granular]

old_abs_x	dw	0		; Scaled and adjusted absolute
old_abs_y	dw	0		; coordinates - new abs - old abs
					; = relative movement
endif	; HP

		EnState 1

		BgState 2

fEgaMode 	db	false		; In EGA display mode?
SaveStateIndex	db	0		; Index into EgaSaveState
;		Area to save EGA register information
EgaSaveState	db	(EgaSaveRecursionLimit * SIZE EgaSaveStruc) dup (?)
EgaGrphxSet	db	0, 0, 0, 0, 0   ; Grphx controller reg values
EgaModeReg	db	EgaDefMode	; Grphx controller Mode reg
EgaMiscReg	db	EgaDefMisc, 0fh, 0ffh ; Remainder of grphx controller
					      ;   registers

.errnz		($ - EgaGrphxSet) - 9	; Variables MUST stay together

fEgaOddEven	db	false		; True if EGA mode f or 10 is
					; in effect (not f* or 10*)
latch_loc	dw	MouseLatchOff_F_10 ; Offset into seg A000 for
					; Storage of hardware latches

		EnState 2

	EVEN				; Make it even for fast data access

		BgState 3

curht		dw	maxcurht	; 16 scan lines tall

curwd		dw	3		; 3 bytes for AND & XOR buffers
					; (This should be maxcurwd)

cursize 	dw	maxcurht * 3	; Size of AND & XOR buffers
					; (This should be maxcursize)

cursor_and_mask db	maxcursize dup (11111111b)
cursor_xor_mask db	maxcursize dup (00000000b)

fLpen_on 	db	0FFH		; True if light pen emulation 
					; [then filters int 10s]

fInverseCursor	db	FALSE		; If <> 0, use slow EGA cursor update 

		EnState 3

	EVEN				; Make it even for fast data access

		BgState 4

cursor_hardware dw	addrPort_6845	; 6845 address
text_and_mask	dw	DfltTextAndMask
text_xor_mask	dw	DfltTextXorMask
rotation	db	0		; Bits of rotation
fText		db	false		; True if soft[hard]ware
					; text cursor

;
;  Internal variables
;

XMickeyTo8PixelRemainder dw	0	; Remainder from last X mickey to
					; 8 pixel ratio divide
YMickeyTo8PixelRemainder dw	0	; Remainder from last Y mickey to
					; 8 pixel ratio divide

x_cursor	dw	?		; 0..639, granular
y_cursor	dw	?		; 0..199, granular

x_cur_center	dw	0		; Hot spot of cursor center,
					; modified by mode
y_cur_center	dw	0		; (granular)

x_cell		dw	0		; Upper left point of place to mask
					; in cursor
y_cell		dw	0

old_x_cell	dw	0		; Upper left point of previous cursor
					; location
old_y_cell	dw	0

NumOfSkippedInts db	0		; Delay display
narc_curs_cnt	db	0		; Set non-zero by /n switch, it is
					; the number of timer tick to delay
					; before redrawing the mouse cursor
					; in the new latest position.

old_x_cursor	dw	?		; Last location cursor was drawn
old_y_cursor	dw	?
OffsetSaveArea	dw	offset MOUSE:old_screen ; Pointer to area to save data
					  ;   under the cursor

x_buffer	dw	0		; Screen coord of upper-left of buffer
y_buffer	dw	0

bufht		dw	maxbufht	; Current buf height changes on redraw
MaxBufHeight	dw	maxbufht	; Max buf height for curr cursor shape

screen_pointer	dw	0		; Screen addr of (x_buffer, y_buffer)
screen_seg	dw	screen_segment	; Segment of graphics screen
page_0_seg	dw	screen_segment	; Segment of graphics screen
page_seg_size	dw	0		; Display page size in paragraphs
active_page	dw	1		; Active display page #
vcbuf1		dw	-1		; Bytes per line (curwd + 2) [temp var?]
vcbuf2		dw	-1		; Buffer height  (curht)     [temp var?]
OffsetBuffer	dw	offset MOUSE:screen_buffer
mask_override	db	false		; True if /m switch set

fCursorLock	db	false		; false if ready to draw graphics cursor
fUserLock	db	false		; 0 if okay to call user proc 
					; [avoids reentrancy]
videoMode	db	SpecialMode0	; Contains internal definition of
					; currently active video mode number
					; Initialize to "tri-state" floating
pVideoModeTable	dw	offset MOUSE:VideoModeTable
fDisableINT10	db	FALSE		; TRUE if app is using functions 40
					; and 41, and we should trust them

StoreAttr	db	false		; 0 to restore attribute byte only, 
					; 1 to restore word
SegmentBuffers	dw	0		; Normally = ds, but ega uses 
					; offscreen so a000
fShiftXMode	db	false		; TRUE if in display modes d or 13

		EnState 4

	EVEN				; Make it even for fast data access

		BgState 5

MoveAction	dw	offset MOUSE:NormalMove ; Address of cursor move routine
PutAction	dw	offset MOUSE:NormalPut  ; Address of put curson into screen
					  ;   buffer routine
cExtraMovs	dw	1		; Number of extra word movs + 1 (move3)
fEricssonHiRes	db	false		; TRUE if Hi Res mode for Ericsson
					; (Which activates some routines)
		EnState 5

LengthOfStates	=	397

if	Intl
LengthOfStates	=	LengthOfStates + 2
endif	; Intl

if	HP
LengthOfStates	=	LengthOfStates + 20
endif	; HP

.errnz		($ - StartOfStates) - LengthOfStates ; Keep this data together

;***********************************************************************
; Variables that need to be "patched"  (ADD AT END OF THIS SECTION)
;***********************************************************************

	EVEN				; Make it even for fast data access

ife	IBM

PatchStart	equ	$

endif	; NOT IBM

;-----------------------------------------------------------------------
; Jump table for the sub-functions of Function 46, ChangeLoadedParameters
;-----------------------------------------------------------------------

SubFuncJumpTable	label word

	dw	offset MOUSE:SetAccelCurveNames		; Sub-function 0
	dw	offset MOUSE:SetMaskOverrideSwitch	; Sub-function 1
	dw	offset MOUSE:SetNarcoticMouseSwitch	; Sub-function 2

NumSubFunctions	equ	($ - SubFuncJumpTable) / 2

;-----------------------------------------------------------------------
; Jump table for the INT 33 function interface
;-----------------------------------------------------------------------

com_jmp		dw	offset MOUSE:call0		; Function 0
		dw	offset MOUSE:call1		; Function 1
		dw	offset MOUSE:call2		; Function 2
		dw	offset MOUSE:call3		; Function 3
		dw	offset MOUSE:call4		; Function 4
		dw	offset MOUSE:call5		; Function 5
		dw	offset MOUSE:call6		; Function 6
		dw	offset MOUSE:call7		; Function 7
		dw	offset MOUSE:call8		; Function 8
		dw	offset MOUSE:call9		; Function 9
		dw	offset MOUSE:call10		; Function 10
		dw	offset MOUSE:call11		; Function 11
		dw	offset MOUSE:call12		; Function 12
		dw	offset MOUSE:emulation_on	; Function 13
		dw	offset MOUSE:emulation_off	; Function 14
		dw	offset MOUSE:call15		; Function 15
		dw	offset MOUSE:call16		; Function 16
		dw	offset MOUSE:ReservedFunction	; Function 17 (Place Holder)
		dw	offset MOUSE:call18		; Function 18
		dw	offset MOUSE:ReservedFunction	; Function 19 (Place Holder)
		dw	offset MOUSE:SwapUserVect	; Function 20
		dw	offset MOUSE:GetMseStateLen	; Function 21
		dw	offset MOUSE:GetMseState	; Function 22
		dw	offset MOUSE:RestorMseState	; Function 23
		dw	offset MOUSE:SetAltUserVect	; Function 24
		dw	offset MOUSE:GetAltUserVect	; Function 25
		dw	offset MOUSE:SetMseSpeed	; Function 26
		dw	offset MOUSE:GetMseSpeed	; Function 27
		dw	offset MOUSE:SetMseRate		; Function 28
		dw	offset MOUSE:SetCrtPage		; Function 29
		dw	offset MOUSE:GetCrtPage		; Function 30
		dw	offset MOUSE:MouseDisable	; Function 31
		dw	offset MOUSE:MouseEnable	; Function 32
		dw	offset MOUSE:call33		; Function 33
		dw	offset MOUSE:SetLanguage	; Function 34
		dw	offset MOUSE:GetLanguage	; Function 35
		dw	offset MOUSE:GetVersion		; Function 36
		dw	offset MOUSE:GetInformation37	; Function 37
		dw	offset MOUSE:GetInformation38	; Function 38
		dw	offset MOUSE:GetInformation39	; Function 39
		dw	offset MOUSE:SpecifyVideoModeNumber     ; Function 40
		dw	offset MOUSE:EnumerateVideoModeNumbers  ; Function 41
		dw	offset MOUSE:GetInformation42		; Function 42
		dw	offset MOUSE:LoadAccelCurves 		; Function 43
		dw	offset MOUSE:ReadAccelCurves	  	; Function 44
		dw	offset MOUSE:SetGetActiveCurveNumber   	; Function 45
		dw	offset MOUSE:ChangeLoadedParameters	; Function 46
		dw	offset MOUSE:MouseHardwareReset    	; Function 47
		dw	offset MOUSE:SetGetOrientation		; Function 48
		dw	offset MOUSE:GetInformation49		; Function 49
		dw	offset MOUSE:GetSupportedFuncs		; Function 50
		dw	offset MOUSE:GetSwitchSettings		; Function 51
		dw	offset MOUSE:GetMouseIniPath		; Function 52

ifdef	LCD
		dw	offset MOUSE:LCDParameters		; Function 53
endif	; LCD

ifdef	HISTORICAL
		dw	offset MOUSE:GetMouseHistory		; Function 54
endif	; HISTORICAL

;		dw	offset MOUSE:EnableDisableCursorScreenUpdates ; Function 53

Max_Func	EQU	($ - com_jmp) / 2

ifdef	LCD
ifdef	HISTORICAL
NumFunctions	=	55			; Base # of functions
else	; NOT HISTORICAL
NumFunctions	=	54			; Base # of functions
endif	; NOT HISTORICAL
else	; NOT LCD
ifdef	HISTORICAL
NumFunctions	=	54			; Base # of functions
else	; NOT HISTORICAL
NumFunctions	=	53			; Base # of functions
endif	; NOT HISTORICAL
endif	; NOT LCD

.ERRNZ		($ - com_jmp) - (NumFunctions * 2) ; Just in case

ife	IBM

PatchLength	equ	($ - PatchStart)

.ERRNZ		PatchLength - OpPatchLength ; Keep variables together

endif	; NOT IBM


;***********************************************************************
; Add variables that need to be "patched" above this marker
;***********************************************************************

if	AMSTRAD
Current_int_09	dw	?		; INT 9 vector that mouse expects
endif	; AMSTRAD

ifdef	LCD
Current_int_08	dw	?		; INT 8 vector that mouse expects
endif	; LCD

Current_int_10	dw	?		; INT 10 vector that mouse expects
Current_int_2F	dw	?		; INT 2F vector that mouse expects
Current_int_33	dw	?		; INT 33 vector that mouse expects
Current_HW_int	dw	?		; Hardware vector that mouse expects

if	HP
Current_HP_int	dw	?		; HP vector that mouse expects
endif	; HP


;-----------------------------------------------------------------------
; The following table is used to adjust the sensitivity of the mouse
; motion.  There are 21 entries, corresponding to sensitivity values 
; of 0 to 100 by steps of 5 (0, 5, 10, 15...85, 90, 100).
;
; Each value in the table has been multiplied by 256, and must be divided
; by 256 to get the correct scaling when using a value.
;
; Sensitivities: 0, 1/32,1/16,1/8,2/8,3/8,...,7/8,1,5/4,6/4,...,14/4
;
;-----------------------------------------------------------------------

		EVEN			; Make even for fast data access

SenTable	dw 	0
		dw	( 1 * SENS_SCALAR) / 32
		dw	( 1 * SENS_SCALAR) / 16
		dw	( 1 * SENS_SCALAR) / 8
		dw	( 2 * SENS_SCALAR) / 8
		dw	( 3 * SENS_SCALAR) / 8
		dw	( 4 * SENS_SCALAR) / 8
		dw	( 5 * SENS_SCALAR) / 8
		dw	( 6 * SENS_SCALAR) / 8
		dw	( 7 * SENS_SCALAR) / 8
		dw	( 8 * SENS_SCALAR) / 8		; 1:1
		dw	( 5 * SENS_SCALAR) / 4
		dw	( 6 * SENS_SCALAR) / 4
		dw	( 7 * SENS_SCALAR) / 4
		dw	( 8 * SENS_SCALAR) / 4
		dw	( 9 * SENS_SCALAR) / 4
		dw	(10 * SENS_SCALAR) / 4
		dw	(11 * SENS_SCALAR) / 4
		dw	(12 * SENS_SCALAR) / 4
		dw	(13 * SENS_SCALAR) / 4
		dw	(14 * SENS_SCALAR) / 4

;
; These variables define the screen hardware
;

max_horizontal	dw	640		; Pixels per scan line
max_vertical	dw	200		; Number of scan lines
MaxPhysicalVertical dw	200		; Number of scan lines (physical)
OddEven 	dw	odd_even	; Bytes between even and odd scans
bytes_per_line	dw	80		; Number of bytes separating scan lines
screen_size	dw	16 * 1024 	; Number of bytes in screen
charx		db	8, 0		; Width of char
chary		db	8, 0		; Height of char

;
; UserCharX and UserCharY MUST be contiguous for fast reinit
;

UserCharX	db	0		; User defined in function 40
UserCharY	db	0		; User defined in function 40

.errnz		($ - UserCharX) - 2	; Keep variables together

cellx_size	dw	8		; Size of a cell
celly_size	dw	8
bank_mask	db	1		; [this is used for screen address gen]
bank_shift	db	1		; [this is used for screen address gen]

;
; initial_boot is used to protect disabling
;

;initial_boot	db	1

;
; These variables were added to support the EGA and 3270 pc
;

CardType	db	CardTypeUnknown	; Type of video card in system
fRetrace	db	FALSE		; Flag for retrace waits

fVGACode	db	false		; For egaint10.inc use only
fVGACodeSave	db	false		; Exact copy of [fVGACode] or FALSE at
					; all times (used in dual display mode)
fMonoPresent	db	0		; When a VGA card is present this byte
					;   contains:
					;   0 if no mono card is present
					;   1 if mono card but mouse loaded
					;      on VGA
					;   2 if mono card and mouse loaded
					;      on mono card
fVectra		db	false		; TRUE if on HP Vectra machine

;fGADCard	db	false		; For IBM GAD card

;
; These variables were added to combine bus and ser drivers
;

IntRoutine	dw	?		; Address of hdw interrupt routine
TickCount	dw	?		; Tick count

PacketData	label byte		; Raw packet data from mouse

Byte_1		db 	0		; First  byte of serial mouse packet
Byte_2		db 	0		; Second byte of serial mouse packet
Byte_3		db 	0		; Third  byte of serial mouse packet
Byte_4		db 	0		; Fourth byte of serial mouse packet

.ERRNZ	($ - PacketData) - 4		; Packet data must stay together

PacketIndex	db	0		; Index into PacketData, determines
					; where serial data is placed. Valid
					; range is 0-3, (0-4 for BallPoint)
PacketSize	db	3		; Number of bytes in the serial packet
					; Changed to 4 if BallPoint found

;
; These variables were added to support the mouse chip
;

fmsx		db	false		; True [false? (0)] if msx mouse,
					; otherwise quadrature mouse in use
ChipVersion	db	?		; Version # read from the InPort
					; (if present)

;
; These variables were added to support the IBM GAD/8514A
;

;GAD_seg 	dw	?		; Segment and
;GAD_off 	dw	?		; offset for GAD link table's address

button_state	db	0		; [data in format returned to app]
					; Bit 0 = primary button
					; Bit 1 = secondary button
					; Bit 2 = middle button (HP)
					; Bit Set => button pressed
					; Bit Not Set => button not pressed

;
; These variables were added to support the IBM mouse
;

fIBMDataValid	db	false		; Following IBM data valid flag
IBMDataX	dw	?		; Delta X movement of IBM mouse
IBMDataY	dw	?		; Delta Y movement of IBM mouse
IBMDataStatus	dw	?		; Button status of IBM mouse

	EVEN				; Make it even for fast data access

;
; A constant - the default cursor
;

cursor_save	dw	0011111111111111b
		dw	0001111111111111b
		dw	0000111111111111b
		dw	0000011111111111b
		dw	0000001111111111b
		dw	0000000111111111b
		dw	0000000011111111b
		dw	0000000001111111b
		dw	0000000000111111b
		dw	0000000000011111b
		dw	0000000111111111b
		dw	0001000011111111b
		dw	0011000011111111b
		dw	1111100001111111b
		dw	1111100001111111b
		dw	1111110001111111b

		dw	0000000000000000b
		dw	0100000000000000b
		dw	0110000000000000b
		dw	0111000000000000b
		dw	0111100000000000b
		dw	0111110000000000b
		dw	0111111000000000b
		dw	0111111100000000b
		dw	0111111110000000b
		dw	0111110000000000b
		dw	0110110000000000b
		dw	0100011000000000b
		dw	0000011000000000b
		dw	0000001100000000b
		dw	0000001100000000b
		dw	0000000000000000b

.ERRNZ		($ - cursor_save) - (16 * 2 * 2) ; Keep cursor block together

ifdef	LCD
SmallCursor	dw	0011111111111111b
		dw	0001111111111111b
		dw	0000111111111111b
		dw	0000011111111111b
		dw	0000001111111111b
		dw	0000000111111111b
		dw	0000000011111111b
		dw	0000000001111111b
		dw	0000000000111111b
		dw	0000000000011111b
		dw	0000000111111111b
		dw	0001000011111111b
		dw	0011000011111111b
		dw	1111100001111111b
		dw	1111100001111111b
		dw	1111110001111111b

		dw	0000000000000000b
		dw	0100000000000000b
		dw	0110000000000000b
		dw	0111000000000000b
		dw	0111100000000000b
		dw	0111110000000000b
		dw	0111111000000000b
		dw	0111111100000000b
		dw	0111111110000000b
		dw	0111110000000000b
		dw	0110110000000000b
		dw	0100011000000000b
		dw	0000011000000000b
		dw	0000001100000000b
		dw	0000001100000000b
		dw	0000000000000000b

.ERRNZ		($ - SmallCursor) - (16 * 2 * 2) ; Keep cursor block together

LargeCursor	dw	1110000000000111b
		dw	1000000000000001b
		dw	1000000000000001b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	1000000000000001b
		dw	1000000000000001b
		dw	1110000000000111b

		dw	0000000000000000b
		dw	0100000000000000b
		dw	0110000000000000b
		dw	0111000000000000b
		dw	0111100000000000b
		dw	0111110000000000b
		dw	0111111000000000b
		dw	0111111100000000b
		dw	0111111110000000b
		dw	0111110000000000b
		dw	0110110000000000b
		dw	0100011000000000b
		dw	0000011000000000b
		dw	0000001100000000b
		dw	0000001100000000b
		dw	0000000000000000b

.ERRNZ		($ - LargeCursor) - (16 * 2 * 2) ; Keep cursor block together

LCDGraphicsMask	dw	1110000000000111b
		dw	1000000000000001b
		dw	1000000000000001b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	0000000000000000b
		dw	1000000000000001b
		dw	1000000000000001b
		dw	1110000000000111b

.ERRNZ		($ - LCDGraphicsMask) - (16 * 2) ; Keep cursor block together

fLCDSolution	db	SMALL		; Current size of the cursor
fLCDType	db	SMALL		; Largest size cursor can grow to
fLCDColor	db	NORMAL		; Current color of the cursor
fLCDGrow	db	0		; 0 => cursor always on size
					; !0 => cursor grows and shrinks
LCDTimerCount	dw	0		; Counter of non-movement of mouse
LCDTimerReset	dw	0		; Reset value for LCDTimerCount
LCDThreshold	dw	0		; Velocity threshold for growing
endif	; LCD

DosBox		db	FALSE		; Running in a DOS box?
PhoenixBIOS	db	FALSE		; Using Phoenix BIOS patch for PS/2 BallPoints?

if	VMMouse
fVMCursorOn	db	0FFh		; Is a Windows VM allowing the cursor
					;   to be drawn?
endif	; VMMouse

move_x_cursor	dw	?		; 0..639, granular
move_y_cursor	dw	?		; 0..199, granular

old_screen	db	maxcursize dup (?) ; Screen image of old cursor position

;	Buffers to save cursor data in (planes 0 & 1 and planes 2 & 3)
screen_buffer	db	(maxbufsize + 1) dup (?) ; [why "+1"?]

fExist		dw	1		; 0 if no mouse
					; 1 if not yet initialized
					; -1 if mouse exists.
					; Must be 0, 1 or -1

fOldValid	db	false		; True if old cursor position is valid
					; (Used to be inside BgState 4)

vector		db	?		; Int. vector num. for mouse hw int.

mask_8259	db	0		; Int. enable mask
Orig_mask_8259	db	0		; Original mask before mouse loaded
paintJr 	db	0		; Flag paintJr present

;
;	Default serial card values
;

io_base		dw	0		; Base port address

MaskPort	dw	MaskPort1	; IRQ enable/disable port
AckPort		dw	AckPort1	; IRQ acknowledge port

;	Size of block to reserve for Save/Restore State (Function 22-23)
SizeStBlocks	dw	LengthOfStates

;
; Supported video modes for functions 40 and 41
; IBM8514Mode not supported
;

VideoModeTable	db	Mode1, Mode2, Mode3, Mode4, Mode5, Mode6, Mode7
		db	Mode8, Mode9, Mode0AH, Mode0DH, Mode0EH, Mode0FH
		db	Mode10H, Mode11H, Mode12H, Mode13H, SpecialMode0
		db	HerculesPage0Mode, HerculesPage1Mode, GeniusVHRMode
		db	VectraMode, Genius66Mode, PC3270Mode, OlivettiMode
		db	ToshibaMode, EricssonMode

			; Video7 Modes

		db	Mode40H, Mode41H, Mode42H, Mode43H, Mode44H, Mode45H
		db	Mode60H, Mode61H, Mode62H

ifdef	V820
		db	Mode63H, Mode64H, Mode65H, Mode66H, Mode67H
		db	Mode68H, Mode69H, Mode6AH
else	; NOT V820
;			(Mode66H,Mode67H) Not Supported By VIDEO7
endif	; NOT V820

			; Sprite Modes

		db	Mode60H, Mode61H, Mode6EH, Mode6FH, Mode70H
		db	Mode71H, Mode72H, Mode78H, Mode79H, Mode7AH
		db	Mode7BH 
;			(Mode 7CH not supported by C & T)

			; Compaq StarLight Video Board Modes

		db	Mode18H, Mode19H, Mode1AH, Mode1BH, Mode1CH
		db	Mode22H, Mode23H, Mode24H, Mode27H, Mode28H
		db	0

VideoModeTableSize	EQU	($ - VideoModeTable)

fMseDisable	db	false		; Is mouse disabled?
;ChipIntMode	db	10h		; 10h=timer/08h=data

;
; Put new non-conditional data here
;

Win386_Startup_Info	Win386_Startup_Info_Struc	<, ?, 0, ?, offset MOUSE:Instance_Item, ?>

Instance_Item		label	byte

RegData		Instance_Item_Struc	<offset MOUSE:StartOfData, ?, SizeOfData>
egaint10Data	Instance_Item_Struc	<0, 0, egaint10DataSize>
SuperVGAData	Instance_Item_Struc	<0, 0, Video7DataSize>

		dd	0		; Termination code

.errnz		($ - Instance_Item) - (4 + (3 * SIZE Instance_Item_Struc))

MouseIniPath	db	80 dup (0)	; Complete path to MOUSE.INI

;-----------------------------------------------------------------------
;		BALLISTIC MOUSE DRIVER VARIABLES
;-----------------------------------------------------------------------

DefaultCurve	DB	DEFAULT_CURVE	; Can be changed by /Pn switch
NumCounts	DB	?		; Number of counts in active curve
ActiveCurve	DB	?		; Current curve number, 0-3 valid
AccelTablePtr	DW	?		; Ptr to active AccelTable curve
CountTablePtr	DW	?		; Ptr to active CountTable curve
fUserCurves	DB	FALSE		; TRUE if user defined curves loaded

;-----------------------------------------------------------------------
; Acceleration curve counts array.  This array has one byte for each
; curve, the byte is the number of counts for the curve.
;-----------------------------------------------------------------------

DefaultCurveCounts	LABEL BYTE

	db	CURVE_0_COUNTS
	db	CURVE_1_COUNTS
	db	CURVE_2_COUNTS
	db	CURVE_3_COUNTS

EndDefaultCurveCounts	EQU	$

;-----------------------------------------------------------------------
; Mouse counts index table.  Contains NumCounts bytes (up to a
; maximum of MAX_CURVE_POINTS).  Each byte represents a raw mouse count.
; The counts are arranged in ascending order.  When a mouse count comes
; in, scan this table until the table value is greater than the mouse
; counts.  Then use the position in the table as an index into the current
; acceleration curve defined in the Acceleration Curves Table to get the
; scale factor for the mouse count.
;-----------------------------------------------------------------------

DefaultCountTable	LABEL	BYTE

.ERRNZ	$ - EndDefaultCurveCounts	; This table must follow directly

    ;Curve 0:
	DB   1,   5,   7,   9,  11,  37,  39,  41,  43
CURVE_0_COUNTS	EQU $ - (DefaultCountTable + MAX_COUNTS * 0)
	DB	(1 * MAX_COUNTS) - ($ - DefaultCountTable)  dup (127)

    ;Curve 1:
	DB   1,   9,  12,  15,  18,  21,  24,  27,  30,  33,  37,  41
	DB  46
CURVE_1_COUNTS	EQU $ - (DefaultCountTable + MAX_COUNTS * 1)
	DB	(2 * MAX_COUNTS) - ($ - DefaultCountTable)  dup (127)

    ;Curve 2:
	DB   1,   2,   3,   4,   5,   7,   9,  11,  13,  16,  19,  22
	DB  25,  28,  31,  35,  39,  43,  48,  53,  60
CURVE_2_COUNTS	EQU $ - (DefaultCountTable + MAX_COUNTS * 2)
	DB	(3 * MAX_COUNTS) - ($ - DefaultCountTable)  dup (127)

    ;Curve 3:
	DB   1
CURVE_3_COUNTS	EQU $ - (DefaultCountTable + MAX_COUNTS * 3)
	DB	(4 * MAX_COUNTS) - ($ - DefaultCountTable)  dup (127)

EndDefaultCountTable	EQU	$

.ERRNZ	($ - DefaultCountTable) - MAX_COUNTS * NUM_CURVES

;-----------------------------------------------------------------------
; Acceleration Curves Table.  Contains 4 default acceleration curve
; tables.  Each acceleration curve table contains NumCounts bytes;
; each byte is a scale factor to multiply the mouse counts by.
;
; NOTE: All scale factors in this table have been multiplied by ACCEL_SCALAR,
; to get scaled mouse counts: (mouse_counts*scale_factor)/ACCEL_SCALAR.
;-----------------------------------------------------------------------

DefaultAccelTable	LABEL	BYTE

.ERRNZ	$ - EndDefaultCountTable	; This table must follow directly

    ;Curve 0:
	DB  16,  20,  24,  28,  32,  36,  40,  44,  48
	DB	(1 * MAX_COUNTS) - ($ - DefaultAccelTable) dup (ACCEL_SCALAR)

    ;Curve 1:
	DB  16,  20,  24,  28,  32,  36,  40,  44,  48,  52,  56,  60
	DB  64
	DB	(2 * MAX_COUNTS) - ($ - DefaultAccelTable) dup (ACCEL_SCALAR)

    ;Curve 2:
	DB  16,  20,  24,  28,  32,  36,  40,  44,  48,  52,  56,  60
	DB  64,  68,  72,  76,  80,  84,  88,  92,  96
	DB	(3 * MAX_COUNTS) - ($ - DefaultAccelTable) dup (ACCEL_SCALAR)

    ;Curve 3:
	DB  16
	DB	(4 * MAX_COUNTS) - ($ - DefaultAccelTable) dup (ACCEL_SCALAR)

EndDefaultAccelTable	EQU	$

.ERRNZ	($ - DefaultAccelTable) - (MAX_COUNTS * NUM_CURVES)

;-----------------------------------------------------------------------
; Acceleration curve names table.  This table consists of null terminated
; ASCII strings for the name of each of the acceleration curves.  The
; name is displayed in Control Panel, so that the user may pick a curve
; by name.  The name is also used in SETCURVES, to set the name of the
; curve data being defined.
;
; This array is filled at initialization time, with the strings for the
; language that the mouse driver is being installed in.  Since the Control
; Panel messages do not change if a language switch ( /L? ) is passed to
; an allready loaded mouse driver, it is okay if the messages here only
; reflect the language that the mouse was installed in.
;-----------------------------------------------------------------------

DefaultNamesTable	LABEL BYTE

.ERRNZ	$ - EndDefaultAccelTable	; This table must follow directly

;CURVE 0 NAME
		DB	(MAX_NAME_LEN * NUM_CURVES) dup (0)


SIZE_DefaultArrays 	EQU  $ - DefaultCurveCounts	; Size of all default
							; arrays.

;-----------------------------------------------------------------------
; The following four array correspond to the above four arrays.  They
; are used to hold the currently active copies of the above described 
; arrays.  The procedure RestoreBallisticDefaults copies the default
; arrays to these active arrays.
;-----------------------------------------------------------------------
; NOTE: DO NOT CHANGE THE ORDER OF THE FOLLOWING FOUR ARRAYS.
;-----------------------------------------------------------------------

CurveCounts	db	SIZE_CurveCounts dup (?)
CountTable	db	SIZE_CountTable dup (?)
AccelTable	db	SIZE_AccelTable dup (?)
NamesTable	db	SIZE_NamesTable dup (?)

SIZE_ActiveArrays	EQU $ - CurveCounts		; Size of all active
							; arrays.
.ERRNZ	SIZE_ActiveArrays - SIZE_DefaultArrays
.ERRNZ	SIZE_ActiveArrays - OpSIZE_ActiveArrays


;
; Start of conditional data
;

ifdef	HISTORICAL
;-----------------------------------------------------------------------
; These variables are used to keep track of historical data for mouse
; counts, interrupts, and button presses.  These values are initialized
; to zero, and never reset.  All count data is raw counts from the mouse,
; prior to any scaling.  The button data record the number of button state
; changes (press-release is two state changes).  The distance value is
; calculated as summation of SQRT (DX**2 + DY**2).
;
; The values are stored in unsigned doubles words, the limits are:
;
;   HistTotalInt
;
;	(2**32 ints)(  1  sec)(   1  hr)( 1 day)
;	----------------------------------------  = 248 days at 200Hz
;	            (200 ints)(3600 sec)(24 hrs)
;
;
;   HistTotalX, HistTotalY
;
;	(2**32 counts)(  1   inch)(    1   mile)
;       ----------------------------------------  = 169 miles at 400ppi
;		      (400 counts)(63360 inches)
;
;
;   HistTotalLeft, HistTotalRight, HistTotalButton2, HistTotalButton4
;
;	(2**32 state changes)			  = 4,294,967,296
;
;
;   HistTotalDist
;
;	(2**24 counts)(  1   inch)(    1   mile)
;       ----------------------------------------  = .66 miles at 400ppi
;		      (400 counts)(63360 inches)
;
;
;   HistArrayX	-- an array of 256 double words, one double word for each
;       mouse count.
;-----------------------------------------------------------------------
; NOTE: The next 13 variables must stay together in the same order
;

HistTotalInt	DD	0	; Total number of hardware interrupts
HistTotalX	DD	0	; Total raw X counts
HistTotalY	DD	0	; Total raw Y counts
HistTotalLeft	DD	0	; Total left button state changes
HistTotalRight	DD	0	; Total right button state changes
HistTotalButton2 DD     0       ; Total button 2 state changes
HistTotalButton4 DD     0       ; Total button 4 state changes
HistTotalDist	DD	0	; Total distance moved.  Low order byte is
				;  fractional part.
HistArrayX	DD 256 dup (0)	; Array of X and Y count histories.
HistArrayY	DD 256 dup (0)	;

HistOverflow	DB	0	; Non Zero if any values overflow

HistFuncIndex	DW	0	; Index into HistFuncCalls
HistFuncCalls	DB 2048 dup (0) ; Mouse function calls (i.e. AL when INT 33h
				;   called)

.ERRNZ  (($ - HistTotalInt) - ((8 * 4) + (2 * 256 * 4) + 1 + 2 + 2048))

HistLastRawButtons      db      0h      ; Ballpoint Raw button data
                                        ; from the previous interrupt.
                                        ; Used to check for state changes
                                        ; in buttons.  Format:
                                        ;   0 0 b1 b3 b2 b4 0 0 (b=button#)

endif	; HISTORICAL

;-----------------------------------------------------------------------
;
; The following variables are for the BallPoint device.
;
;-----------------------------------------------------------------------

ifdef	V820
SystemTime	dd	?		; Copy of current system time (40H:6CH)
					;  for Power Management

fBallPoint	db	FALSE		; Set to TRUE if BallPoint found
else	; NOT V820
fBallPoint	db	FALSE		; Set to TRUE if BallPoint found
fDragLock	db	FALSE		; TRUE if dragging mouse
DragKey		db	0h		; Scan code which enables dragging

RawButtons	db	0h		; State of hardware buttons at the 
					; last interrupt.  Format:
                                        ;   0 0 b1 b3 b2 b4 0 0 (b=button#)

BallPointButtonMask label word

SecondaryMask	db	10h		; Secondary button mask.
					; Bits 7, 6, 1, 0 must be 0
PrimaryMask	db	20h		; Primary button mask.
					; Bits 7, 6, 1, 0 must be 0
.ERRNZ		($ - BallPointButtonMask) - 2 ; Variables must be kept 
					; together in this order

MouseButtons	db	00100000b	; Switch 1 mask
		db	00001000b	; Switch 2 mask
		db	00010000b	; Switch 3 mask
		db	00000100b	; Switch 4 mask

RotationAngle	dw	0		; Angle in degrees to rotate BallPoint
					; motion.

;-----------------------------------------------------------------------
; The following variables are used to rotate the mouse motion (dX, dY).
; They are set by the function CalculateSinCos().  The remainders are
; used to keep small motions from being truncated to zero.
;-----------------------------------------------------------------------

x_cos_remainder	dw	0	; remainder of (dX)(cos_numerator)/denominator
y_cos_remainder	dw	0	; remainder of (dY)(cos_numerator)/denominator 
x_sin_remainder	dw	0	; remainder of (dX)(sin_numerator)/denominator
y_sin_remainder	dw	0	; remainder of (dY)(sin_numerator)/denominator 

cos_numerator	dw	255	; numerator of the cosine of the angle
sin_numerator	dw	0	; numerator of the   sine of the angle
denominator	dw	255	; denominator for both sine and cosine
endif	; NOT V820


SineTable	label	byte
				;  Deg  Sine     denominator  sin_numerator
				;------------------------------------------
	db	   0		;   0   0.0000000 * 255 =     0.00
	db	   4		;   1   0.0174524 * 255 =     4.45
	db	   9		;   2   0.0348995 * 255 =     8.90
	db	  13		;   3   0.0523360 * 255 =    13.35
	db	  18		;   4   0.0697566 * 255 =    17.79
	db	  22		;   5   0.0871558 * 255 =    22.22
	db	  27		;   6   0.1045286 * 255 =    26.65
	db	  31		;   7   0.1218695 * 255 =    31.08
	db	  35		;   8   0.1391733 * 255 =    35.49
	db	  40		;   9   0.1564346 * 255 =    39.89
	db	  44		;  10   0.1736484 * 255 =    44.28
	db	  49		;  11   0.1908092 * 255 =    48.66
	db	  53		;  12   0.2079119 * 255 =    53.02
	db	  57		;  13   0.2249513 * 255 =    57.36
	db	  62		;  14   0.2419222 * 255 =    61.69
	db	  66		;  15   0.2588193 * 255 =    66.00
	db	  70		;  16   0.2756377 * 255 =    70.29
	db	  75		;  17   0.2923720 * 255 =    74.55
	db	  79		;  18   0.3090173 * 255 =    78.80
	db	  83		;  19   0.3255685 * 255 =    83.02
	db	  87		;  20   0.3420205 * 255 =    87.22
	db	  91		;  21   0.3583683 * 255 =    91.38
	db	  96		;  22   0.3746070 * 255 =    95.52
	db	 100		;  23   0.3907316 * 255 =    99.64
	db	 104		;  24   0.4067371 * 255 =   103.72
	db	 108		;  25   0.4226187 * 255 =   107.77
	db	 112		;  26   0.4383716 * 255 =   111.78
	db	 116		;  27   0.4539910 * 255 =   115.77
	db	 120		;  28   0.4694721 * 255 =   119.72
	db	 124		;  29   0.4848101 * 255 =   123.63
	db	 128		;  30   0.5000005 * 255 =   127.50
	db	 131		;  31   0.5150386 * 255 =   131.33
	db	 135		;  32   0.5299198 * 255 =   135.13
	db	 139		;  33   0.5446396 * 255 =   138.88
	db	 143		;  34   0.5591935 * 255 =   142.59
	db	 146		;  35   0.5735770 * 255 =   146.26
	db	 150		;  36   0.5877858 * 255 =   149.89
	db	 153		;  37   0.6018156 * 255 =   153.46
	db	 157		;  38   0.6156621 * 255 =   156.99
	db	 160		;  39   0.6293210 * 255 =   160.48
	db	 164		;  40   0.6427882 * 255 =   163.91
	db	 167		;  41   0.6560597 * 255 =   167.30
	db	 171		;  42   0.6691312 * 255 =   170.63
	db	 174		;  43   0.6819990 * 255 =   173.91
	db	 177		;  44   0.6946590 * 255 =   177.14
	db	 180		;  45   0.7071074 * 255 =   180.31
	db	 183		;  46   0.7193404 * 255 =   183.43
	db	 186		;  47   0.7313543 * 255 =   186.50
	db	 190		;  48   0.7431455 * 255 =   189.50
	db	 192		;  49   0.7547102 * 255 =   192.45
	db	 195		;  50   0.7660451 * 255 =   195.34
	db	 198		;  51   0.7771466 * 255 =   198.17
	db	 201		;  52   0.7880114 * 255 =   200.94
	db	 204		;  53   0.7986362 * 255 =   203.65
	db	 206		;  54   0.8090176 * 255 =   206.30
	db	 209		;  55   0.8191527 * 255 =   208.88
	db	 211		;  56   0.8290382 * 255 =   211.40
	db	 214		;  57   0.8386712 * 255 =   213.86
	db	 216		;  58   0.8480487 * 255 =   216.25
	db	 219		;  59   0.8571679 * 255 =   218.58
	db	 221		;  60   0.8660260 * 255 =   220.84
	db	 223		;  61   0.8746203 * 255 =   223.03
	db	 225		;  62   0.8829482 * 255 =   225.15
	db	 227		;  63   0.8910071 * 255 =   227.21
	db	 229		;  64   0.8987946 * 255 =   229.19
	db	 231		;  65   0.9063083 * 255 =   231.11
	db	 233		;  66   0.9135460 * 255 =   232.95
	db	 235		;  67   0.9205054 * 255 =   234.73
	db	 236		;  68   0.9271844 * 255 =   236.43
	db	 238		;  69   0.9335809 * 255 =   238.06
	db	 240		;  70   0.9396931 * 255 =   239.62
	db	 241		;  71   0.9455190 * 255 =   241.11
	db	 243		;  72   0.9510570 * 255 =   242.52
	db	 244		;  73   0.9563052 * 255 =   243.86
	db	 245		;  74   0.9612621 * 255 =   245.12
	db	 246		;  75   0.9659262 * 255 =   246.31
	db	 247		;  76   0.9702961 * 255 =   247.43
	db	 248		;  77   0.9743704 * 255 =   248.46
	db	 249		;  78   0.9781479 * 255 =   249.43
	db	 250		;  79   0.9816275 * 255 =   250.32
	db	 251		;  80   0.9848080 * 255 =   251.13
	db	 252		;  81   0.9876886 * 255 =   251.86
	db	 253		;  82   0.9902683 * 255 =   252.52
	db	 253		;  83   0.9925464 * 255 =   253.10
	db	 254		;  84   0.9945221 * 255 =   253.60
	db	 254		;  85   0.9961948 * 255 =   254.03
	db	 254		;  86   0.9975642 * 255 =   254.38
	db	 255		;  87   0.9986296 * 255 =   254.65
	db	 255		;  88   0.9993909 * 255 =   254.84
	db	 255		;  89   0.9998477 * 255 =   254.96
	db	 255		;  90   1.0000000 * 255 =   255.00
.ERRNZ	 (($ - SineTable) - 91)

;
; Why and what is this bullshit used for?????
;

secret_message2		db	"*** This is "

secret_message1		db	"Copyright 1983-1992 Microsoft"
		db	" ***"

MouseStateVars	label	byte

ifdef	BetaVersion

if	sysdrv

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

	SVars	<MajVersion, MinVersion, offset MOUSE:secret_message2, \
		 MouseTypeNone, 0, 0, BetaVersion, offset MOUSE:StateList \
		>
else	; NOT sysdrv

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

	SVars	<MajVersion, MinVersion, offset MOUSE:secret_message2, \
		 MouseTypeNone, 0, 1, BetaVersion, offset MOUSE:StateList \
		>
endif	; NOT sysdrv

else	; NOT BetaVersion

if	sysdrv

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

	SVars	<MajVersion, MinVersion, offset MOUSE:secret_message2, \
		 MouseTypeNone, 0, 0, , offset MOUSE:StateList \
		>
else	; NOT sysdrv

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

	SVars	<MajVersion, MinVersion, offset MOUSE:secret_message2, \
		 MouseTypeNone, 0, 1, , offset MOUSE:StateList \
		>
endif	; NOT sysdrv

endif	; NOT BetaVersion

StateList	label	byte
Block1		label	byte

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

		SLItem	<offset MOUSE:Block2, SizeStBlock1, offset Mouse:StartStBlock1>

Block2		label	byte

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

		SLItem	<offset MOUSE:Block3, SizeStBlock2, offset Mouse:StartStBlock2>

Block3		label	byte

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

		SLItem	<offset MOUSE:Block4, SizeStBlock3, offset Mouse:StartStBlock3>

Block4		label	byte

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

		SLItem	<offset MOUSE:Block5, SizeStBlock4, offset Mouse:StartStBlock4>

Block5		label	byte

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

		SLItem	<offset MOUSE:Block6, SizeStBlock5, offset Mouse:StartStBlock5>

Block6		label	byte

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

		SLItem	<0, 0, 0>	; Used to be StartStBlock6
					; (Self modifying code in move3)

fSprite		db	FALSE		; TRUE if on Chips and Technologies
					; 82C452 VGA Sprite board
fSpriteSave	db	false		; Exact copy of [fSprite] or FALSE at
					; all times (used in dual display mode)
fUltraVision	db	FALSE		; TRUE if Personics UltraVision present
					; (Enhances resolution of EGA/VGA)
fVideo7		db	FALSE		; TRUE if on Video Seven Inc.'s
					; Fastwrite or VRAM VGA Board
fVideo7Save	db	false		; Exact copy of [fVideo7] or FALSE at
					; all times (used in dual display mode)

ifdef	V820
fNoSpriteVideo7	db	0FFh		; TRUE if sprite and video7 code
					;   is to be skipped
else	; NOT V820
fNoSpriteVideo7	db	FALSE		; TRUE if sprite and video7 code
					;   is to be skipped
endif	; NOT V820

if	HP

;HP_vectab_seg	dw	0		; Segment of HP vector table
HP_global_seg	dw	0		; Segment of HP global data area
HP_hw_vector_num db	0		; Vector number of above
HP_devtab		dw	7 dup (0)	; Device ID & mapping tables
HP_mse_ID		db	0		; Mouse range 68h - 6bh (pg.60)
HP_mse_dev_num		db	0		; HP-HIL device # (pg.122, 124)
HP_old_mse_parent	db	0		; Vector # for old PGID parent
HP_data_valid		db	0		; Flag to do processing
HP_delta_x		dw	0		; Movement data saved ..
HP_delta_y		dw	0		; ..across cpanel fakeout
HP_driver_header	dw	0aa10h, 22h, 0cch, 14h, 0, 6, 6, 0
				; 16 bytes to put at v_lhpmouse vector ds:0
endif	; HP

;
; Put new conditional data here
;

ifdef	Arabic
	include	aravar.inc
endif	; Arabic

SizeOfData	equ	($ - StartOfData)

ifdef	V820
RawButtons	db	0h		; State of hardware buttons at the 
					; last interrupt.  Format:
                                        ;   0 0 b1 b3 b2 b4 0 0 (b=button#)
fDragLock	db	FALSE		; TRUE if dragging mouse
DragKey		db	0h		; Scan code which enables dragging

BallPointButtonMask label word

SecondaryMask	db	10h		; Secondary button mask.
					; Bits 7, 6, 1, 0 must be 0
PrimaryMask	db	20h		; Primary button mask.
					; Bits 7, 6, 1, 0 must be 0
.ERRNZ		($ - BallPointButtonMask) - 2 ; Variables must be kept 
					; together in this order

MouseButtons	db	00100000b	; Switch 1 mask
		db	00001000b	; Switch 2 mask
		db	00010000b	; Switch 3 mask
		db	00000100b	; Switch 4 mask

RotationAngle	dw	0		; Angle in degrees to rotate BallPoint
					; motion.

x_cos_remainder	dw	0	; remainder of (dX)(cos_numerator)/denominator
y_cos_remainder	dw	0	; remainder of (dY)(cos_numerator)/denominator 
x_sin_remainder	dw	0	; remainder of (dX)(sin_numerator)/denominator
y_sin_remainder	dw	0	; remainder of (dY)(sin_numerator)/denominator 

cos_numerator	dw	255	; numerator of the cosine of the angle
sin_numerator	dw	0	; numerator of the   sine of the angle
denominator	dw	255	; denominator for both sine and cosine
endif	; V820

data	ends

	end



