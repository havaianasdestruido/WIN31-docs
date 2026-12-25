;---------------------------------------------------------------------------
;
;  A R A B I C  M O U S E  "D A T A"  S T A R T S  H E R E
;
;---------------------------------------------------------------------------

	public	ArabicOn, refreshflag, spriteX_L, spriteY_L, old_spriteX_L
	public	old_spriteY_L, bconactive, screenlanguage, crt_page_off
	public	OldPhysicalPage, EnableINT10, video_refresh, amouse_status
	public	Quick_C, mickey_data, old_int33, old_int10, PC_info, input33
	public	output33, dwordtable, FuncC3X_ptr, ADOS_state, VidData_ptr
	public	Language_ptr, Ticks_ptr, ComparePageSeg_ptr, RowMasks_ptr
	public	DOPASS1_ptr, DOPASS2_ptr, INITMODULES_ptr, FixupCursor_ptr
	public	RefreshScreen_ptr, NeutralsZero_ptr, RCtoCC_ptr
	public	PhysToLogic_ptr, GetPermutVect_ptr, CCCHARPAGE_ptr
	public	CCATTRPAGE_ptr, RCATTRPAGE_ptr, LINELATIN_ptr, LINSIZ_ptr
	public	ARAMODES_ptr, NEUTALLZERO_ptr, dwordtablelen
	public	EventMask, EventHandler, JmpTableOffset

	public	AraPatchStart, ArabicVideo


ArabicOn        db      0

refreshflag     db      1               ; if TRUE ( != 0) force a refresh of the X pos.
spriteX_L       dw      640/2           ; logical sprite X position (default is center)
spriteY_L       dw      200/2           ; logical sprite Y position
old_spriteX_L   dw      640/2           ; old logical sprite X position
old_spriteY_L   dw      200/2           ; old logical sprite Y position
bconactive      db      false           ; A-DOS active local status....
screenlanguage  db      latin_lang      ; default language is LATIN...
crt_page_off    dw      2000h           ; offset due to the CRT page active (physical page)
OldPhysicalPage db      -1              ; keep track of the current physical page
EnableINT10     db      false           ; flag used to indicate if we have to re-enabled INT10
video_refresh   db      false           ; flag used to indicate if we have to refresh the video
amouse_status   db      false           ; flag used to indicate the arabic mouse presence
Quick_C         db      false           ; flag used to indicate the Quick "C" operation !

mickey_data     db      0               ; NeedX     : force A-DOS to process logical X
		dw      640/2           ; PhysicalX : physical X passed to A-DOS (param.)
		dw      200/2           ; PhysicalY : physical Y passed to A-DOS (param.)
		dw      640/2           ; LogicalX  : resulting logical X comming from A-DOS

old_int33       dd      null            ; OLD interrupt #33 vector
old_int10       dd      null            ; OLD interrupt #10 vector
PC_info         dd      (bios_seg shl 16) ; far Ptr to BIOS data area table...

JmpTableOffset	dw	?		; Offset into INT 33 tables

ife	IBM
AraPatchStart	equ	$
endif	; NOT IBM
;
;  input33/output33: function call table used to parse the INT33 registers
;                    at the INPUT and the OUTPUT of the INT33 ISR !
;
input33         dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:inputf04,  MOUSE:DoLittle   ; call #0  to  #5
		dw      MOUSE:DoLittle,  MOUSE:inputf07,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #6  to  #11
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:inputf16,  MOUSE:DoLittle   ; call #12 to  #17
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #18 to  #23
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #24 to  #29
		dw      MOUSE:DoLittle,  MOUSE:inputf31,  MOUSE:inputf32,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #30 to  #35
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #36 to  #41
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #42 to  #47
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #48 to  #53

output33        dw      MOUSE:outputf00, MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:outputf03, MOUSE:outputf04, MOUSE:DoLittle   ; call #0  to  #5
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:outputf10, MOUSE:outputf11  ; call #6  to  #11
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #12 to  #17
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #18 to  #23
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #24 to  #29
		dw      MOUSE:DoLittle,  MOUSE:outputf31, MOUSE:outputf32, MOUSE:outputf33, MOUSE:DoLittle,  MOUSE:DoLittle   ; call #30 to  #35
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #36 to  #41
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #42 to  #47
		dw      MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle,  MOUSE:DoLittle   ; call #48 to  #53

ArabicVideo	dw	MOUSE:update_video
ife	IBM
AraPatchLength	equ	($ - AraPatchStart)

.ERRNZ		AraPatchLength - OpAraPatchLength ; Keep variables together
endif	; NOT IBM

;
; NOTE: The following table must remain intact !
;       (Filled by A-DOS !)
;
dwordtable label dword
	FuncC3X_ptr         dd    null          ; #00 far Ptr onto the function caller (for the functions remaining to A-DOS)
	ADOS_state          dd    null          ; #01 far Ptr to A-DOS status variable                : byte
	VidData_ptr         dd    null          ; #02 far Ptr to A-DOS "video_struct"                 : structure
	Language_ptr        dd    null          ; #03 far Ptr to A-DOS language direction array       : array of bytes (4 bytes)
	Ticks_ptr           dd    null          ; #04 far Ptr to A-DOS timer ticks counter            : byte
	ComparePageSeg_ptr  dd    null          ; #05 far Ptr to A-DOS compare page segment                            (NOTE: double indirection)
	RowMasks_ptr        dd    null          ; #06 far Ptr to A-DOS fields structure array         : array of bytes (NOTE: double indirection)
	DOPASS1_ptr         dd    null          ; #07 far Ptr to PLASMA pass #1 routine               : function
	DOPASS2_ptr         dd    null          ; #08 far Ptr to PLASMA pass #2 routine               : function
	INITMODULES_ptr     dd    null          ; #09 far Ptr to PLASMA INITIALIZATION routine        : function
	FixupCursor_ptr     dd    null          ; #0A far Ptr to A-DOS "FixupCursor" routine          : function
	RefreshScreen_ptr   dd    null          ; #0B far Ptr to A-DOS "RefreshScreen" routine        : function
	NeutralsZero_ptr    dd    null          ; #0C far Ptr to A-DOS "neutrals zero" array          : array of bytes (4 bytes)
	RCtoCC_ptr          dd    null          ; #0D far Ptr to A-DOS "RCtoCC" routine               : function
	PhysToLogic_ptr     dd    null          ; #0E far Ptr to A-DOS "PhysicalToLogical" routine    : function
	GetPermutVect_ptr   dd    null          ; #0F far Ptr to A-DOS "GetPermutationVector" routine : function

	CCCHARPAGE_ptr      dd    null          ; #10 far Ptr to PLASMA CCCHARPAGE                    : array of bytes
	CCATTRPAGE_ptr      dd    null          ; #11 far Ptr to PLASMA CCATTRPAGE                    : array of bytes
	RCATTRPAGE_ptr      dd    null          ; #12 far Ptr to PLASMA RCATTRPAGE                    : array of bytes
	LINELATIN_ptr       dd    null          ; #13 far Ptr to PLASMA LINELATIN                     : byte
	LINSIZ_ptr          dd    null          ; #14 far Ptr to PLASMA LINE SIZE                     : byte
	ARAMODES_ptr        dd    null          ; #15 far Ptr to PLASMA ARAMODES [1..5]               : array of bytes
	NEUTALLZERO_ptr     dd    null          ; #16 far Ptr to PLASMA Neutrals All Zero             : byte
	Reserved1           dd    null          ; #17 reserved !
	Reserved2           dd    null          ; #18 reserved !
	Reserved3           dd    null          ; #19 reserved !
	Reserved4           dd    null          ; #1A reserved !
dwordtablelen equ ($ - dwordtable)/4

;
; Event masks/functions tables (array of masks/functions indexed by event).
;
EventMask  label byte
	db      EVENT_NONE      ; EVENT 0 - Clock Tick
	db      EVENT_NONE      ; EVENT 1 - Physical page write
	db      EVENT_NONE      ; EVENT 2 - Row mask modification
	db      EVENT_NONE      ; EVENT 3 - Screen direction change
	db      ID_DIRECTION_UPDATE
	db      ID_ROWMASK_UPDATE
	db      ID_PAGE_UPDATE
	db      ID_CLOCKTICK
NUMEVENTS equ ($ - EventMask)

EventHandler  label dword
	dd      NUMEVENTS dup (?)

