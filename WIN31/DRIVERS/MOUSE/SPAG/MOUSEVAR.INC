data	segment word public 'DATA'

;
; E X T E R N A L S   variables from mousevar.asm
;

	extrn	CurveNames:byte

;
; Message & Language externals (in MOUSVARS.ASM)
;

	extrn	QuickInitStart:near, x_count:word, y_count:word
	extrn	RawXCount:word, RawYCount:word, p_button_press:word
	extrn	p_p_x:word, p_p_y:word, p_button_rel:word
	extrn	p_r_x:word, p_r_y:word, s_button_press:word, s_p_x:word
	extrn	s_p_y:word, s_button_rel:word, s_r_x:word, s_r_y:word
	extrn	virtual_x_min:word, virtual_y_min:word, int_mask:byte
	extrn	fConditionalOff:byte, SenTable:word, fEgaMode:byte
	extrn	AltUsrMasks:byte, virtual_x:word, virtual_y:word
	extrn	virtual_x_max:word, virtual_y_max:word
	extrn	XMickeyTo8PixelRatio:word, YMickeyTo8PixelRatio:word
	extrn	reg_minx:word, reg_miny:word, reg_maxx:word
	extrn	reg_maxy:word, int_cond:byte, user_proc:dword
	extrn	fInMouseCode:byte, fCursor:byte, fMouseBusy:byte
	extrn	TimerRate:byte, DelayTime1:byte, DelayTime2:byte
	extrn	ThreshNum:word, ThreshScale:word, ThrSclNum:byte
	extrn	x_scale:word, y_scale:word, RemainderXCounts:word
	extrn	RemainderYCounts:word, x_scale_num:byte, y_scale_num:byte
	extrn	shift_state:byte, button_state:byte, bank_shift:byte
	extrn	max_horizontal:word, max_vertical:word, MaxPhysicalVertical:word
	extrn	OddEven:word, bytes_per_line:word, screen_size:word
	extrn	charx:byte, chary:byte, UserCharX:byte, UserCharY:byte
	extrn	cellx_size:word, celly_size:word, bank_mask:byte
	extrn	SaveStateIndex:byte, EgaSaveState:byte, EgaGrphxSet:byte
	extrn	EgaModeReg:byte, EgaMiscReg:byte, fEgaOddEven:byte
	extrn	latch_loc:word, CardType:byte, fRetrace:byte, fVectra:byte
	extrn	fVGACode:byte, fVGACodeSave:byte, fMonoPresent:byte
	extrn	IntRoutine:word, TickCount:word, PacketData:byte, Byte_1:byte
	extrn	Byte_2:byte, Byte_3:byte, Byte_4:byte, PacketIndex:byte
	extrn	PacketSize:byte, fmsx:byte, ChipVersion:byte, fIBMDataValid:byte
	extrn	IBMDataX:word, IBMDataY:word, IBMDataStatus:word
	extrn	fLpen_on:byte, curht:word, curwd:word, fOldValid:byte
	extrn	cursize:word, cursor_and_mask:byte, cursor_xor_mask:byte
	extrn	fInverseCursor:byte, fEgaSYS:byte, cursor_save:word
	extrn	MousePortNum:byte
	extrn	cursor_hardware:word, text_and_mask:word, text_xor_mask:word
	extrn	fText:byte, XMickeyTo8PixelRemainder:word, y_cursor:word
	extrn	YMickeyTo8PixelRemainder:word, x_cursor:word, x_cell:word
	extrn	x_cur_center:word, y_cur_center:word, y_cell:word
	extrn	old_x_cell:word, old_y_cell:word, cExtraMovs:word
	extrn	mask_override:byte, old_x_cursor:word, old_y_cursor:word
	extrn	OffsetSaveArea:word, x_buffer:word, y_buffer:word
	extrn	bufht:word, MaxBufHeight:word, screen_pointer:word
	extrn	screen_seg:word, page_0_seg:word, page_seg_size:word
	extrn	active_page:word, vcbuf1:word, vcbuf2:word, io_base:word
	extrn	OffsetBuffer:word, fCursorLock:byte, fUserLock:byte
	extrn	videoMode:byte, fDisableINT10:byte, pVideoModeTable:word
	extrn	StoreAttr:byte, fShiftXMode:byte, SegmentBuffers:word
	extrn	move_x_cursor:word, move_y_cursor:word, old_screen:word
	extrn	fExist:word, vector:byte, mask_8259:byte, paintJr:byte
	extrn	fMseDisable:byte, MaskPort:word, fEricssonHiRes:byte
	extrn	AckPort:word, SizeStBlocks:word, rotation:byte
	extrn	MoveAction:word, PutAction:word, SubFuncJumpTable:word
	extrn	NumSubFunctions:abs, com_jmp:word, Max_Func:abs
	extrn	NumFunctions:abs, VideoModeTable:byte, VideoModeTableSize:abs
	extrn	StartOfStates:byte, LengthOfStates:abs, Orig_mask_8259:byte
	extrn	Win386_Startup_Info:near, RegData:near, egaint10Data:near
	extrn	int_10_vector:dword, int_33_vector:dword, int_2f_vector:dword
	extrn	Int10Vector:dword, int_HW_vector:dword, screen_buffer:byte
	extrn	NumOfSkippedInts:byte, narc_curs_cnt:byte
	extrn	MouseIniPath:byte

	extrn	int33handler:dword, int10handler:dword, HWintHandler:dword
	extrn	Current_int_10:word, Current_int_33:word, Current_HW_int:word
	extrn	Current_int_2F:word, ActiveSegment:word, int2Fhandler:dword
	extrn	ContinueVector:dword

if	Intl
	extrn	Language:word
endif	; Intl

ifdef	HISTORICAL
	extrn	HistTotalInt:dword, HistTotalX:dword, HistTotalY:dword
	extrn	HistTotalLeft:dword, HistTotalRight:dword, HistTotalDist:dword
	extrn	HistArrayX:dword, HistArrayY:dword, HistOverflow:byte
	extrn	HistFuncIndex:word, HistFuncCalls:byte, HistTotalInt:DWORD
	extrn	HistTotalButton2:dword, HistTotalButton4:dword,
	extrn	HistLastRawButtons:byte
endif	; HISTORICAL

ifdef	V820
	extrn	BasicAddr:dword
else	; NOT V820
	extrn	MousePages:word, EMM_Handle:word, BasicAddr:dword, fEMM:byte
	extrn	fSwapped_in:byte
endif	; NOT V820

if	AMSTRAD
	extrn	Current_int_09:word, int09handler:dword
endif	; AMSTRAD

if	HP
	extrn	Current_HP_int:word, HPinthandler:dword
endif	; HP

	extrn	DefaultCurve:byte, NumCounts:byte, ActiveCurve:byte
	extrn	AccelTablePtr:word, CountTablePtr:word, fUserCurves:byte
	extrn	DefaultCurveCounts:byte, EndDefaultCurveCounts:near
	extrn	DefaultCountTable:byte, CURVE_0_COUNTS:abs, CURVE_1_COUNTS:abs
	extrn	CURVE_2_COUNTS:abs, CURVE_3_COUNTS:abs, DefaultAccelTable:byte
	extrn	EndDefaultCountTable:near, EndDefaultAccelTable:near
	extrn	DefaultNamesTable:byte, NamesTable:byte
	extrn	CurveCounts:byte, CountTable:byte, AccelTable:byte

if	HP
	extrn	m_button_press:word, m_p_x:word, m_p_y:word, m_button_rel:word
	extrn	m_r_x:word, m_r_y:word, old_abs_x:word, old_abs_y:word
	extrn	fParent:byte, fSaveParent:byte, number_buttons:byte
	extrn	HP_devtab:word, HP_mse_ID:byte, HP_mse_dev_num:byte
	extrn	HP_old_mse_parent:byte, HP_data_valid:byte
	extrn	HP_delta_x:word, HP_delta_y:word, HP_driver_header:word
	extrn	HP_DS_Save:word, HP_hw_vector:dword, HP_hw_vector_num:byte
	extrn	HP_global_seg:word
endif	; HP

	extrn	fSprite:byte, fSpriteSave:byte
	extrn	fUltraVision:byte
	extrn	fVideo7:byte, fVideo7Save:byte
	extrn	fNoSpriteVideo7:byte, SuperVGAData:near
	extrn	MouseStateVars:byte, StateList:byte, secret_message2:near
	extrn	secret_message1:near

if	AMSTRAD
	extrn	int_09_vector:dword
endif	; AMSTRAD

	extrn	fBallPoint:byte, fDragLock:byte, DragKey:byte
	extrn	RawButtons:byte, BallPointButtonMask:word, SecondaryMask:byte
	extrn	PrimaryMask:byte, RotationAngle:word, x_cos_remainder:word
	extrn	y_cos_remainder:word, x_sin_remainder:word, y_sin_remainder:word
	extrn	cos_numerator:word, sin_numerator:word, denominator:word
	extrn	SineTable:byte, MouseButtons:byte

ifndef	V820
	extrn	XMScontrol:dword, fInHiMem:byte
endif	; NOT V820

ife	IBM
	extrn	PatchStart:near
endif	; NOT IBM

ifdef	LCD
	extrn	fLCDSolution:byte, Current_int_08:word, int08handler:dword
	extrn	int_08_vector:dword, LCDTimerCount:word, LCDTimerReset:word
	extrn	LCDThreshold:word, SmallCursor:word, LargeCursor:word
	extrn	fLCDColor:byte, fLCDGrow:byte, fLCDType:byte
	extrn	LCDGraphicsMask:word
endif	; LCD

	extrn	DosBox:byte, PhoenixBIOS:byte

if	VMMouse
	extrn	fVMCursorOn:byte
endif	; VMMouse

ifdef	V820
	extrn	SystemTime:dword
endif	; V820

ifdef	Arabic
	extrn	ArabicOn:byte, refreshflag:byte, spriteX_L:word, spriteY_L:word
	extrn	old_spriteX_L:word, old_spriteY_L:word, bconactive:byte
	extrn	screenlanguage:byte, crt_page_off:word, OldPhysicalPage:byte
	extrn	EnableINT10:byte, video_refresh:byte, amouse_status:byte
	extrn	Quick_C:byte, mickey_data:byte, old_int33:dword,
	extrn	old_int10:dword, PC_info:dword, input33:word, output33:word
	extrn	dwordtable:dword, FuncC3X_ptr:dword, ADOS_state:dword
	extrn	VidData_ptr:dword, Language_ptr:dword, Ticks_ptr:dword
	extrn	ComparePageSeg_ptr:dword, RowMasks_ptr:dword, DOPASS1_ptr:dword
	extrn	DOPASS2_ptr:dword, INITMODULES_ptr:dword, FixupCursor_ptr:dword
	extrn	RefreshScreen_ptr:dword, NeutralsZero_ptr:dword, RCtoCC_ptr:dword
	extrn	PhysToLogic_ptr:dword, GetPermutVect_ptr:dword
	extrn	CCCHARPAGE_ptr:dword, CCATTRPAGE_ptr:dword, RCATTRPAGE_ptr:dword
	extrn	LINELATIN_ptr:dword, LINSIZ_ptr:dword, ARAMODES_ptr:dword
	extrn	NEUTALLZERO_ptr:dword, dwordtablelen:abs, EventMask:byte
	extrn	EventHandler:dword, JmpTableOffset:word

	extrn	AraPatchStart:near, ArabicVideo:word
endif	; Arabic

data	ends
