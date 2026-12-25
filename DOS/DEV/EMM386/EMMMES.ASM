.386p
page 58,132
;******************************************************************************
	title	EMMMES - messages for EMM386
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp. 1986, 1987-1991
;   (C) Copyright COMPAQ Computer Corp. 1986, 1990, 1991
;
;   Title:	EMM386.EXE - MICROSOFT Expanded Memory Manager 386 Driver
;
;   Module:	EMMMES - messages for EMM386
;
;   Version:	2.00
;
;   Date:	May 24,1986
;
;   Author:	Steve Preston
;
;******************************************************************************
;
;	Change Log:
;
;	DATE	 REVISION	Description
;	-------- --------	--------------------------------------------
;	05/24/86 Original
;	06/26/86 0.02		changed version #.
;	06/28/86 0.02		Name changed from CEMM386 to CEMM (SBP).
;	07/06/86 0.04		changed version #.
;	07/06/86 0.04		changed assume to _DATA (SBP).
;	07/06/86 0.04		moved some messages to LAST (SBP).
;	07/08/86 0.04		Changed messages for incorrect machine (SBP).
;	07/09/86 0.05		changed version displayed version# to 3.20.
;	07/14/86 0.06		added extra warning info to CEMM OFF mode (SBP).
;	01/21/86 0.10		Changed version to 3.21 (GE).
;	05/13/87 2.00		Changed version to 3.23 and moved msgs from
;				DATA to R_CODE (SBP).
;	03/04/88 3.30 (*B)	Changed version to 3.30 for 80P9 support (RDV).
;	10/12/88 3.32 (*D)	VCPI added (DJM).
;	01/12/89 4.00 (*E)	User aborted install added. (RDV)
;
;	02/14/91 M010		Added WinInvPathMess message.
;
;******************************************************************************
.lfcond
	page
;******************************************************************************
;			P U B L I C   D E C L A R A T I O N S
;******************************************************************************
;
	public	InstallMess
	public	MemSizeMess
	public	NoEMSmess
	public	UMBstatusMess
	public	UMBavail
	public	UMBlargest
	public	UMBstart
	public	ISizeMess
	public	StatusMess
	public	LIMVerMess
	public	TotalPagesMess
	public	AvailPagesMess
	public	TotalHanMess
	public	AvailHanMess
	public	PFBAMess
	public	ActiveMess
	public	InactiveMess
	public	OFFMess
	public	AutoMess
	public	POE_Mess
	public	POE_Num
	public	POE_Len
	public	PEN_Mess
	public	PEN_Num
	public	PEN_Len
	public	EXCPE_Mess
	public	EXCPE_Num
	public	EXCPE_Len
	public	DMASIZE_Mess
	public	DMASIZE_Num
	public	DMASIZE_Len
	public	DMAMODE_Mess
	public	DMAMODE_Num
	public	DMAMODE_Len
	public	WINEMM_Mess
	public	InvParm
	public	InvPFBA
	public	InvMRA
	public	Adj_Size
	public	InsfMem
	public	Incorrect_DOS
	public	Incorrect_PRT
	public	Already_Inst
	public	PFWarning
	public	PF_not_3_2
	public	HMAonMsg
	public	UMBmemMsg
	public	OverlapWarn
	public	No_PF_Avail
	public	WeitekONMess
	public	WeitekOFFMess
	public	WeitekNAMess
	public	NoWeitek
	public	OF_not_there
	public	OF_vmode
	public	OF_rmode
	public	OF_inaccess
	public	OF_amode
	public	OF_verror
	public	OF_rerr
	public	OF_aerr
	public	OF_won_mode
	public	OF_woff_mode
	public	OF_won_err
	public	OF_woff_err
	public	OF_w_not_inst
	public	OF_w_inaccess
	public	OF_parmerr
	public	OF_invparm
	public	OF_proterr

	public	InitMessage
	public	Inv_DOS_msg
;;	public	Insf_Mem
	public	Any_key
	public	NoXMM
	public	OtherEMM
	public	BadXMM
	public	bad_mc_state
	public	UserAbortMsg
	public	WinBackfillMess
	public	WinInvPathMess		; M010
	public	MajVer
	public	MinVer1
	public	MinVer2
	public	DriverVersion

	page
;******************************************************************************
;			L O C A L   C O N S T A N T S
;******************************************************************************
;
	include ascii_sm.equ
	include vdmseg.inc

;******************************************************************************
;	R_CODE Segment messages
;******************************************************************************
;
R_CODE	segment
;=============================================================================
;==  NOTE: [DriverVersion] should reflect [InitMessage] version number.
;=============================================================================
MajVer		equ	4
MinVer1		equ	4
MinVer2		equ	4

DriverVersion	label	word
MajorVersion	db	MajVer
MinorVersion	db	MinVer1*10+MinVer2
;=============================================================================

;;Insf_Mem 	db	"EMM386 not installed - insufficient memory.",CR,LF
;;		db	CR,LF
;;		db	'$'


WINEMM_Mess	db	CR,LF
		db	"EMM386/Windows interface failure.  "
		db	"EMM386 will remain off.",CR,LF
		db	"$"

R_CODE	ends

R1_CODE	segment

POE_Mess	db	CR,LF
		db	"EMM386 Privileged operation error #"
POE_Num 	db	"xx -",CR,LF
		db	"Deactivate EMM386 and Continue (C) or reBoot (B)"
		db	" (C or B) ? "
POE_Len 	=	$-POE_Mess
		db	"$"

PEN_Mess	db	CR,LF
		db	"EMM386: Unrecoverable privileged operation error #"
PEN_Num 	db	"xx - press ENTER to reboot"
PEN_Len 	=	$-PEN_Mess
		db	"$"

EXCPE_Mess	db	CR,LF
		db	"EMM386 Exception error #"
EXCPE_Num	db	"xx - press ENTER to reboot"
EXCPE_Len	=	$-EXCPE_Mess
		db	"$"

DMASIZE_Mess	db	CR,LF
		db	"EMM386 DMA buffer is too small.  Add D="
DMASIZE_Num	db	"nn  parameter and reboot."
DMASIZE_Len	=	$-DMASIZE_Mess
		db	"$"

DMAMODE_Mess	db	CR,LF
		db	"EMM386: DMA mode not supported.  "
		db	"Press ENTER to reboot."
DMAMODE_Len	=	$-DMAMODE_Mess
		db	"$"
DMAMODE_Num	db	"xxx"


WinBackfillMess db	CR,LF
		db	"EMM386: Unable to start Enhanced Mode Windows "
		db	"due to base memory back fill.",CR,LF
		db	"$"

			; M010

WinInvPathMess  db	CR,LF
		db	"EMM386: Unable to start Enhanced Mode Windows due to invalid path ",CR,LF
		db	"        specification for EMM386.",CR,LF
		db	"$"

R1_CODE	ends


LAST	segment

Any_key 	db	"Press any key when ready..."
		db	0ah,0dh,'$'

Inv_DOS_msg	db	"EMM386 not installed - incorrect DOS version.",CR,LF
		db	CR,LF
		db	'$'

InitMessage	db	CR,LF
                db      "MICROSOFT Expanded Memory Manager 386  Version "
		db	MajVer+'0',".",MinVer1+'0',MinVer2+'0'
		db	CR,LF
                db      "Copyright Microsoft Corporation 1986, 1991"
		db	CR,LF
		db	CR,LF
		db	'$'

MemSizeMess	db	"  Available expanded memory . . . . . . . . "
ISizeMess	db	"      KB"
		db	CR,LF
		db	CR,LF
		db	"$"

NoEMSmess	db	"Expanded memory services unavailable. "
		db	CR,LF
		db	CR,LF
		db	"$"

StatusMess	db	"  LIM/EMS version . . . . . . . . . . . . .   "
LIMVerMess	db	"0.0"
		db	CR,LF
		db	"  Total expanded memory pages . . . . . . .  "
TotalPagesMess	db	"   0"
		db	CR,LF
		db	"  Available expanded memory pages . . . . .  "
AvailPagesMess	db	"   0"
		db	CR,LF
		db	"  Total handles . . . . . . . . . . . . . .  "
TotalHanMess	db	"   0"
		db	CR,LF
		db	"  Active handles  . . . . . . . . . . . . .  "
AvailHanMess	db	"   0"
		db	CR,LF
		db	"  Page frame segment  . . . . . . . . . . .  "
PFBAMess	db	"NONE  "
		db	CR,LF
		db	CR,LF
		db	"$"

UMBstatusMess	db	"  Total upper memory available  . . . . . .  "
UMBavail  	db	"     KB"
		db	CR,LF
		db	"  Largest Upper Memory Block available  . .  "
UMBlargest    	db	"     KB"
		db	CR,LF
		db	"  Upper memory starting address . . . . . .  "
UMBstart      	db	"      "
		db	CR,LF
		db	CR,LF
		db	"$"


InstallMess	db	"EMM386 successfully installed."
		db	CR,LF
		db	CR,LF
		db	"$"

ActiveMess	db	"EMM386 Active.",CR,LF
		db	CR,LF
		db	"$"

InactiveMess	db	"EMM386 Inactive.",CR,LF
		db	CR,LF
		db	"$"

OFFMess 	db	"EMM386 Inactive.",CR,LF
		db	"Expanded memory data is inaccessible until EMM386 is"
		db	" re-activated.",CR,LF
		db	CR,LF
		db	"$"

AutoMess	db	"EMM386 is in Auto mode.",CR,LF
		db	"$"

WeitekONMess	db	"Weitek Coprocessor support is enabled."
		db	CR,LF
		db	"$"

WeitekOFFMess	db	"Weitek Coprocessor support is disabled."
		db	CR,LF
		db	"$"

WeitekNAMess	db	"Weitek Coprocessor is inaccessible until EMM386 is"
		db	" re-activated.",CR,LF
		db	CR,LF
		db	"$"
;=============================================================================
;
; install error messages
;
;=============================================================================
InvParm 	db	"Invalid parameter specified.",CR,LF
		db	"$"

HMAonMsg	db	"[HMAon] is an invalid parameter on this machine."
		db	CR,LF
		db	CR,LF
		db	"$"

UMBmemMsg	db	"Insufficient memory for UMBs or virtual HMA."
		db	CR,LF
		db	CR,LF
		db	"$"

InvPFBA 	db	"Page Frame Base Address adjusted.",CR,LF
		db	"$"

InvMRA		db	"Mapping Register Address adjusted.",CR,LF
		db	"$"

Adj_Size	db	"Size of expanded memory pool adjusted.",CR,LF
		db	"$"

PFWarning	db	"WARNING: "
		db	"Option ROM or RAM detected within page frame."
		db	CR,LF
		db	CR,LF
		db	"$"

PF_not_3_2	db	"WARNING: "
		db	"EMM386 installed without a LIM 3.2 compatible "
		db	"Page Frame"
		db	CR,LF
		db	CR,LF
		db	"$"

OverlapWarn	db	"WARNING: "
		db	"User specified ranges overlap."
		db	CR,LF
		db	CR,LF
		db	"$"

NoWeitek	db	"WARNING: Weitek Coprocessor not installed."
		db	CR,LF
		db	CR,LF
		db	"$"

InsfMem 	db	"EMM386 not installed - insufficient memory.",CR,LF
		db	CR,LF
		db	"$"

Incorrect_DOS	db	"EMM386 not installed - incorrect DOS version.",CR,LF
		db	CR,LF
		db	"$"

Incorrect_PRT	db	"EMM386 not installed - incorrect machine type.",CR,LF
		db	CR,LF
		db	"$"

No_PF_Avail	db	"EMM386 not installed - "
		db	"unable to set page frame base address.",CR,LF
		db	CR,LF
		db	"$"

Already_Inst	db	"EMM386 already installed.",CR,LF
		db	CR,LF
		db	"$"

NoXMM		db	"EMM386 not installed - XMS manager not present.",CR,LF
		db	CR,LF
		db	"$"

BadXMM		db	"WARNING: "
		db	"This version of HIMEM.SYS may cause conflicts with EMM386."
		db	CR,LF,LF
		db	"$"

OtherEMM	db	"EMM386 not installed - other expanded memory manager detected.",CR,LF
		db	CR,LF
		db	"$"

DMAROMs		db	"WARNING: "
		db	"E000 page frame address not recommended."
		db	CR,LF,LF
		db	"$"
;=============================================================================
;	Messages for ON/OFF functions
;=============================================================================
OF_not_there	db	"EMM386 driver not installed.",CR,LF,"$"

OF_vmode	db	"EMM386 Active.",CR,LF,"$"

OF_rmode	db	"EMM386 Inactive.",CR,LF,"$"

OF_inaccess	db	"Expanded memory data is inaccessible until EMM386 is"
		db	" re-activated.",CR,LF,"$"

OF_amode	db	"EMM386 is in Auto mode.",CR,LF,"$"

OF_verror	db	"Unable to activate EMM386.",CR,LF,"$"

OF_rerr		db	"Unable to de-activate EMM386 as UMBs are being provided ",CR,LF,"and/or EMS is being used.",CR,LF,"$"

OF_aerr		db	"Unable to place EMM386 in Auto mode.",CR,LF,"$"

OF_won_mode	db	"Weitek Coprocessor support is enabled.",CR,LF,"$"  ;*B

OF_woff_mode	db	"Weitek Coprocessor support is disabled.",CR,LF,"$"

OF_won_err 	db	"Unable to enable Weitek Coprocessor support"
		db	CR,LF,"$"

OF_woff_err	db	"Unable to disable Weitek Coprocessor support"
		db	CR,LF,"$"

OF_w_not_inst	db	"Weitek Coprocessor not installed.",CR,LF,"$"

OF_w_inaccess	db	"Weitek Coprocessor is inaccessible until EMM386 is"
		db	" re-activated.",CR,LF,"$"

OF_parmerr 	db	"Turns on or off EMM386 expanded memory support."	
		db	CR,LF,CR,LF
		db	"EMM386 [ON | OFF | AUTO] [W=ON | W=OFF]"
		db	CR,LF,CR,LF
		db	"  ON | OFF | AUTO	Activates or suspends EMM386.EXE device driver,",CR,LF
		db	"                   	or places it in auto mode.",CR,LF
		db	"  W=ON | OFF		Turns on or off Weitek coprocessor support.",CR,LF,"$"

OF_proterr	db	"Unable to turn EMM386 ON - protected mode software already running.",CR,LF
		db	CR,LF
		db	"$"

OF_invparm 	db	"Invalid parameter - ", "$"

bad_mc_state	db	"EMM386 not installed - protected mode software already running.",CR,LF
		db	CR,LF
		db	"$"

UserAbortMsg    db      "EMM386 not installed - User requested abort.",CR,LF
		db	CR,LF
		db	"$"

LAST	ends
	end

