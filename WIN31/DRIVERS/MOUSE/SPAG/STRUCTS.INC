;
; S T R U C T U R E S
;

		; Structure used by calls from BASIC
BasicCall	struc

SavedBP		dw	?
StubRetAddr	dd	?
OurDS		dw	?
ReturnAddr	dd	?
A20_State	db	?
SavedBPStubs	dw	?
M4		dw	?
M3		dw	?
M2		dw	?
M1		dw	?

BasicCall	ends

ConditionalOff	struc

LeftX		dw	?
UpperY		dw	?
RightX		dw	?
LowerY		dw	?

ConditionalOff	ends

Win386_Startup_Info_Struc	STRUC

SIS_Version			db	3, 0
SIS_Next_Dev_Ptr		dd	?
SIS_Virt_Dev_File_Ptr		dd	0
SIS_Reference_Data		dd	?
SIS_Instance_Data_Off_Ptr	dw	?
SIS_Instance_Data_Seg_Ptr	dw	?

Win386_Startup_Info_Struc	ENDS

Instance_Item_Struc	STRUC

IIS_Off_Ptr	dw	?
IIS_Seg_Ptr	dw	?
IIS_Size	dw	?

Instance_Item_Struc	ENDS

		; Contents of stack when entering a mouse function call
		;   (all 16 bit regs)
stack_vars	struc

es_reg		dw	?
ds_reg		dw	?
bp_reg		dw	?
si_reg		dw	?
di_reg		dw	?
dx_reg		dw	?
cx_reg		dw	?
bx_reg		dw	?
ax_reg		dw	?

stack_vars	ends

		; Contents of stack when entering a mouse function call
		;   (ax, bx, cx, dx split into 8 bit regs)
stack_vars2	struc

es_reg2		dw	?
ds_reg2		dw	?
bp_reg2		dw	?
si_reg2		dw	?
di_reg2		dw	?
dl_reg		db	?
dh_reg		db	?
cl_reg		db	?
ch_reg		db	?
bl_reg		db	?
bh_reg		db	?
al_reg		db	?
ah_reg		db	?

stack_vars2	ends

.errnz	(SIZE stack_vars2) - (SIZE stack_vars)

SerPort 	struc

SPPort		dw	?		; Serial Port Number
SPIrq		db	?		; Serial IRQ Port
SPMask		db	?		; Serial Enable Mask

SerPort 	ends

;
; AltUsrMasks structure definitions
;

AltUsrStruc	struc

AltVect		dw	?		; Offset
AltSeg		dw	?		; Segment
AltMask		dw	?		; Mask
AltLock		db	?		; Semaphore

AltUsrStruc	ends

EgaSaveStruc	struc

EgaGrphxSave	db	9 dup (?)
EgaSaveMapMask	db	?

EgaSaveStruc	ends

if	sysdrv

REQUEST_HEADER	STRUC

RHLength	DB	?
UnitCode	DB	?
CommandCode	DB	?
Status		DW	?
Reserved	DB	8 DUP (?)

REQUEST_HEADER	ENDS

INIT		STRUC

REQ_HEADER	DB	SIZE REQUEST_HEADER DUP (?)
NumberOfUnits	DB	?
pEndResidentProgramCode DD ?
pBPB		DD	?
DriveNumber	DB	?

INIT		ENDS

endif	; sysdrv

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

SVars		struc

SVMajorVer	db	?		; Major version number
SVMinorVer	db	?		; Minor version number (1/100's)
SVCopyright	dw	?		; Pointer to copyright message
SVMouseType	db	?		; 0=none, 1=bus, 2=ser, 3=chip
SVMouseIrq	db	?		; IRQ number of mouse
SVMDrvType	db	?		; 1=COM, 0=SYS driver

ifdef	BetaVersion
SVMBetaVer	db	?		; Hundredth version for testing
else	; NOT BetaVersion
FillerByte	db	?		; Warning!!  Must keep offsets constant
endif	; NOT BetaVersion

SVStateList	dw	?		; Pointer to state info list

SVars		ends

;
;	Warning!!  This structure must maintain hardcoded offsets because
;	apps are relying on them.
;

SLItem		struc

SLNext		dw	?		; Points to next item, 0=end
SLSize		dw	?		; State info size, in bytes
SLStart		dw	?		; Points to start of state info

SLItem		ends

;
; Stack parameter access structure
;

_GrCurLoadPatParm struc

RetAddr1	dw	?
SrcAddr		dw	?
DestAddr 	dw	?
CurWidth	dw	?
CurLength	dw	?

_GrCurLoadPatParm ends

;
; Stack parameter access structure
;

_GrCurSetPosParm struc

RetAddr2	dw	?
xpos		dw	?
ypos		dw	?

_GrCurSetPosParm ends


IBMRegStruct	struc

IBM_off1	dw	?
IBM_seg1	dw	?
IBM_bp_reg1	dw	?
IBM_reserved1	dw	3 dup (?)
IBM_es_reg	dw	?
IBM_ds_reg	dw	?
IBM_bp_reg2	dw	?
IBM_si_reg	dw	?
IBM_di_reg	dw	?
IBM_dx_reg	dw	?
IBM_cx_reg	dw	?
IBM_bx_reg	dw	?
IBM_ax_reg	dw	?
IBM_reserved2	dw	?
IBM_bp_reg3	dw	?
IBM_off		dw	?
IBM_seg		dw	?
IBM_delta_z	dw	?
IBM_delta_y	dw	?
IBM_delta_x	dw	?
IBM_status_word	dw	?

IBMRegStruct	ends

ifdef	Arabic
;
; definition of the MOUSE_STRUCT structure in AMOUSE
;
mouse_struct    struc
	NeedX           db      ?       ; flag : force A-DOS to process logical X
	PhysicalX       dw      ?       ; int  : physical X passed to A-DOS (param.)
	PhysicalY       dw      ?       ; int  : physical Y passed to A-DOS (param.)
	LogicalX        dw      ?       ; int  : resulting logical X comming from A-DOS
mouse_struct    ends

;
; definition of the VIDEO_STRUCT structure in A-DOS
;
video_struct    struc
	MaxRows                 dw      ?       ; default 25
	MaxCols                 dw      ?       ; default 80
	VirtualPageSeg          dw      ?       ; default 0xb800
	PhysicalPageSeg         dw      ?       ; default 0xba00
	VirtualPage             db      ?       ; default 0
	PhysicalPage            db      ?       ; default 2
	DefaultPhysicalPage     db      ?       ; default 2
	VideoBase               dw      ?       ; default 0xb800

	MinVirtualCursor        dw      ?
	MaxVirtualCursor        dw      ?
	MaxPhysicalCursor       dw      ?
	MinPhysicalCursor       dw      ?

	ScrollOptimization      db      ?       ; default  1 (TRUE)
	VideoState              dw      ?       ; default  0
	NewCursorPos            dw      ?       ; default -1
	CursorInc               db      ?       ; default  0
	Display                 dw      ?       ; default  ?

	OldCursorPos            dw      ?       ; default  0
	OldCursorRow            dw      ?       ; default  0
	OldCrtcCursorPos        dw      ?       ; default -1
	NewCursorRow            dw      ?       ; default  0

	LineMaskEnabled         db      ?       ; default  0 (FALSE)
	DirectScreen            db      ?       ; default  1 (TRUE)

	PhysicalPageOfs         dw      ?       ; default  0
	HGC_HW_MouseOfs         dw      ?       ; default  0
	DefaultPhysicalPageSeg  dw      ?       ; default -1
video_struct    ends

endif	; Arabic
