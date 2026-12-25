PAGE	56,132
;******************************************************************************
TITLE	SHELLTRN -- Messages for SHELL
;******************************************************************************
;
;   (C) Copyright MICROSOFT Corp., 1988-1990
;
;   Title:	Messages for shell device
;
;   Version:	3.00
;
;   Date:	1-30-89
;
;   Author:	ARR
;
;******************************************************************************
;
;   Change log:
;
;     DATE    REVISION			DESCRIPTION
;   --------  --------	-------------------------------------------------------
;   30-Jan-1989 ARR	Original
;
;==============================================================================
;******************************************************************************
;
;******************************************************************************
	.386p

	INCLUDE VMM.Inc
	INCLUDE Debug.Inc
	INCLUDE SHELL.Inc

VxD_DATA_SEG

BeginMsg
;
; The following is the messages for the on screen contention dialog.
;
;   The "on screen" form is only used when the situation prevents presentation
;   as a windows VMDOSAPP contention dialog.
;
;	TITLE(Conten_Title)
;
;	PRINTSTRING(Conten_StrB)
;	PRINTSTRING(Contender VM name)
;	PRINTSTRING(Conten_StrB2)
;	PRINTSTRING(device name)
;	PRINTSTRING(Conten_StrB3)
;	PRINTSTRING(Owner VM Name)
;	PRINTSTRING(Conten_StrB4)
;	PRINTSTRING(Contender VM name)
;	PRINTSTRING(Conten_StrB5)
;	While c = GetChar != YesChar and c != NoChar
;	EndWhile

	public	Conten_Title
	public	Conten_StrB,Conten_StrB2,Conten_StrB3,Conten_StrB4,Conten_StrB5

Conten_Title LABEL BYTE
	db	"Device Conflict",0

Conten_StrB LABEL BYTE
	db	"'",0

Conten_StrB2 LABEL BYTE
	db	"' is attempting to use the ",0

Conten_StrB3 LABEL BYTE
	db	" device, which '",0

Conten_StrB4 LABEL BYTE
	db	"' is currently using. Do you want '",0

Conten_StrB5 LABEL BYTE
	db	"' to take control of the device?",0



	public	DblCRLFMsg,CRLFMsg,Default_Key
	public	PromptMsgTable,PromptTable,DefaultTable,RespTransTable
	public	HangSYSPrompt

;
; The following is the messages for the on screen message boxes.
;
; For the DOS shell, the form is always on screen.
;
; For the WINDOWS shell, the "on screen" form is only used when the
;   situation prevents presentation as a windows VMDOSAPP message box.
;
; Form is:
;	PRINTSTRING(DblCRLFMsg)
;	If Caption text
;	     Compute centering space count and print
;	     PRINTSTRING(Caption text)
;	     PRINTSTRING(DblCRLFMsg)
;	EndIf
;	PRINTSTRING(Message Text)
;	PRINTSTRING(DblCRLFMsg)
;	PRINTSTRING(PromptMsgTable[BoxTypeIndex])
;	PRINTSTRING(DefaultTable[BoxTypeIndex][DefaultChar])
;	DefaultResponse = DefaultTable[BoxTypeIndex][DefaultChar]
;	While c = GetChar is not in PromptTable[BoxTypeIndex] and c != CR
;	EndWhile
;	If c == CR
;	    c = DefaultResponse
;	EndIf
;	PRINTSTRING(DefaultTable[BoxTypeIndex][c])
;	PRINTSTRING(DblCRLFMsg)
;	Response = RespTransTable[BoxTypeIndex][c]
;

DblCRLFMsg	db	13,10
CRLFMsg 	db	13,10,0

;
; The string below is the special prompt for the MB_HANGSYS style
;
HangSYSPrompt	db	"System halted.",0

;   The following lines are centered based on an initial column of 10 and
;   a line length of 60 characters.

OKMsg		db	"                      Press any key to continue ",0
OKCancelMsg	db	"                Press ENTER for OK or ESC to Cancel: ",0
ARIMsg		db	"            Press A to Abort, R to Retry, or I to Ignore: ",0
YesNoCancelMsg	db	"            Press Y for Yes, N for No, or ESC to Cancel: ",0
YesNoMsg	db	"                    Press Y for Yes or N for No: ",0
RetryCancelMsg	db	"                 Press R to Retry or ESC to Cancel: ",0

PromptMsgTable	label dword
	dd	offset32 OkMsg		; 0
	dd	offset32 OkCancelMsg	; 1
	dd	offset32 ARIMsg 	; 2
	dd	offset32 YesNoCancelMsg ; 3
	dd	offset32 YesNoMsg	; 4
	dd	offset32 RetryCancelMsg ; 5

OkPrmpts		db	0

OkCancelPrmpts	label byte
ENTScan1		db	1Ch
ESCScan1		db	01h
			db	0

ARIPrmpts	label byte
ABORTScan1		db	1Eh
RETRYScan1		db	13h
IGNORScan1		db	17h
			db	0

YesNoCancelPrmpts label byte
YESScan1		db	15h
NOScan1 		db	31h
ESCScan2		db	01h
			db	0

YesNoPrmpts label byte
YESScan2		db	15h
NOScan2 		db	31h
			db	0

RetryCancelPrmpts label byte
RETRYSCan2		db	13h
ESCScan3		db	01h
			db	0

PromptTable  label dword
	dd	offset32 OkPrmpts		; 0
	dd	offset32 OkCancelPrmpts 	; 1
	dd	offset32 ARIPrmpts		; 2
	dd	offset32 YesNoCancelPrmpts	; 3
	dd	offset32 YesNoPrmpts		; 4
	dd	offset32 RetryCancelPrmpts	; 5

OkName			db	  "OK",0
AbortName		db	  "Abort",0
RetryName		db	  "Retry",0
IgnName 		db	  "Ignore",0
YesName 		db	  "Yes",0
NoName			db	  "No",0
CanName 		db	  "Cancel",0


Default_Key		db  1Ch 		; RETURN selects default

OkDefTable		db  0

OkCancelDefTable	db  2
ENTScan2		db  1Ch,"OK",0
ENTSCan3		db  1Ch,"OK",0

ARIDefTable		db  3
ABORTScan2		db  1Eh,"A",0
RETRYScan3		db  13h,"R",0
IGNORScan2		db  17h,"I",0

YesNoCancelDefTable	db  3
YESScan3		db  15h,"Y",0
NOScan3 		db  31h,"N",0
ESCScan4		db  01h,"Cancel",0

YesNoDefTable		db  2
YESScan4		db  15h,"Y",0
NOScan4 		db  31h,"N",0

RetryCancelDefTable	db  2
RETRYScan4		db  13h,"R",0
ESCScan5		db  01h,"Cancel",0

DefaultTable  label dword
	dd	offset32 OkDefTable		; 0
	dd	offset32 OkCancelDefTable	; 1
	dd	offset32 ARIDefTable		; 2
	dd	offset32 YesNoCancelDefTable	; 3
	dd	offset32 YesNoDefTable		; 4
	dd	offset32 RetryCancelDefTable	; 5



OkRespTran  label byte
ENTScan4		db	1Ch,IDOK
			dd	0
			db	0

OkCancelRespTran label byte
ENTScan5		db	1Ch,IDOK
			dd	offset32 OkName
ESCScan6		db	01h,IDCANCEL
			dd	offset32 CanName
			db	0

ARIRespTran label byte
ABORTScan3		db	1Eh,IDABORT
			dd	offset32 AbortName
RETRYScan5		db	13h,IDRETRY
			dd	offset32 RetryName
IGNORScan3		db	17h,IDIGNORE
			dd	offset32 IgnName
			db	0

YesNoCancelRespTran label byte
YESScan5		db	15h,IDYES
			dd	offset32 YesName
NOScan5 		db	31h,IDNO
			dd	offset32 NoName
ESCScan7		db	01h,IDCANCEL
			dd	offset32 CanName
			db	0

YesNoRespTran label byte
YESScan6		db	15h,IDYES
			dd	offset32 YesName
NOScan6 		db	31h,IDNO
			dd	offset32 NoName
			db	0

RetryCancelRespTran label byte
RETRYScan6		db	13h,IDRETRY
			dd	offset32 RetryName
ESCScan8		db	01h,IDCANCEL
			dd	offset32 CanName
			db	0

RespTransTable	label dword
	dd	offset32 OkRespTran		; 0
	dd	offset32 OkCancelRespTran	; 1
	dd	offset32 ARIRespTran		; 2
	dd	offset32 YesNoCancelRespTran	; 3
	dd	offset32 YesNoRespTran		; 4
	dd	offset32 RetryCancelRespTran	; 5

;
; The following table is a special translation table for EXTENDED KEYS.
; The AT 101 key extended keyboard has TWO Enter keys, the main one, and
; the one over on the num pad. We would like both of them to work.
;
; This table is used as follows. If VKD_Get_Msg_Key returns with the
; MK_Extended flag set, the scan code is looked up in this table and
; changed to the indicated scan code. If the key is not in this table
; it is an illegal extended char.
;
; Table:
;	dd count	; Count of words in table excluding this dword
;	dw count dup(0)
;
;   for each of the words, the low byte is the extended scan code, the
;   high byte is the scan code to replace it with.
;
	public	ShellExtScanTransTable
ShellExtScanTransTable label byte
	    dd	    1
ENTScan6    db	    1Ch     ; Extended ENTER scan code
ENTScan7    db	    1Ch     ;	maps to itself.

;
; This is the message printed by the TSR pop-up support of the SHELL
;   when a TSR is detected in a VM
;
	public	TSR_Instruct
TSR_Instruct LABEL BYTE
    db	0Ah, 0Dh
    db	0C9h, 76 dup (0CDh), 0BBh, 0Ah, 0Dh
    db	0BAh, "                  MICROSOFT WINDOWS POP-UP PROGRAM SUPPORT                  ", 0BAh, 0Ah, 0Dh
    db  0BAh, 76 dup (0C4h), 0BAh, 0Ah, 0Dh
    db	0BAh, "      Your pop-up program is ready to run. When you have finished using     ", 0BAh, 0Ah, 0Dh
    db	0BAh, "      it, press Ctrl+C to close this window and return to Windows.          ", 0BAh, 0Ah, 0Dh
    db	0C8h, 76 dup (0CDh), 0BCh
    db	"$"


	public	Win86_Exec_Mem_Error,Win86_Load_Error_MsgGen
	public	Win86_Load_Error_MsgFnF
	public	Win86_Load_Error_MsgPnF
	public	Win86_Load_Error_MsgOF
	public	Win86_Load_Error_MsgAcc
	public	Win86_Load_Error_MsgInv
	public	Win86_Load_Error_MsgShr
;
; This is the message printed when insufficient memory to load KRNL386.EXE
;
Win86_Exec_Mem_Error LABEL BYTE
	db	"Either memory is insufficient to run KRNL386.EXE or the value of the",0Dh,0Ah
	db	"Windowmemsize entry in the SYSTEM.INI file is too large.",0Dh,0Ah
	db	"You need to run the Setup program again.",0

;
; These are the possible messages printed when KRNL386.EXE was not found
;
Win86_Load_Error_MsgGen LABEL BYTE
	db	"Cannot find or load required file KRNL386.EXE.", 0
Win86_Load_Error_MsgFnF LABEL BYTE
	db	"Cannot find or load required file KRNL386.EXE. The file was not found.", 0
Win86_Load_Error_MsgPnF LABEL BYTE
	db	"Cannot find or load required file KRNL386.EXE. The path was not found.", 0
Win86_Load_Error_MsgOF	LABEL BYTE
	db	"Cannot find or load required file KRNL386.EXE. There are not enough file handles.", 0
Win86_Load_Error_MsgAcc LABEL BYTE
	db	"Cannot find or load required file KRNL386.EXE. Access to the file was denied.", 0
Win86_Load_Error_MsgInv LABEL BYTE
	db	"Cannot find or load required file KRNL386.EXE. The file has an invalid EXE format.", 0
Win86_Load_Error_MsgShr LABEL BYTE
	db	"Cannot find or load required file KRNL386.EXE. There was a sharing violation.", 0

	public	CantALT_SPACE_Msg,CantALT_ENTER_Msg
;
; This is the message printed when ALT-SPACE Hot key is hit but
;	AllVMsExclusive=TRUE
;
CantALT_SPACE_Msg LABEL BYTE
	db	"The ALT+SPACEBAR shortcut key is disabled because the "
	db	"AllVMsExclusive entry in SYSTEM.INI is set to True. "
	db	"To open the Control Menu for an application running "
	db	"in a full screen, first switch to Windows using "
	db	"ALT+TAB or ALT+ESC and then use the Control Menu "
	db	"from the application's icon.", 0

;
; This is the message printed when ALT-ENTER Hot key is hit but
;	AllVMsExclusive=TRUE
;
CantALT_ENTER_Msg LABEL BYTE
	db	"You can run this application only in a full screen because "
	db	"the AllVMsExclusive entry in SYSTEM.INI is set to True.", 0

	public	WindowsVMName
;
; This is the Title for the Windows VM on Contention and Message services
;
WindowsVMName	label byte
	db	"Windows",0

EndMsg
VxD_DATA_ENDS

VxD_IDATA_SEG

BeginMsg

;
; The following table assists the shell in translating the above tables which
;   contain SCAN codes. The table is of this form:
;
;	dd	<number of translation tables that follow>
;	translation tables
;
;   A translation table exsists for each scan code that needs to be translated.
;   It is used to determine the INT 16h ASCII <-> SCAN CODE mapping.
;   The translation tables are of this form:
;	db	# of ASCII characters that follow
;	db	ASCII character that is a key we need the scan code for.
;	db	... More ASCII codes. The number of these is specified by the
;		      byte preceeding this sub table.
;		      Typically this specifies all case variants
;		      for the key. For example 'Y' and 'y' are two variant ASCII
;		      forms for the Y keycap.
;
;	db	0 these NUL bytes are used to pad out so that the following
;	...	      DWORD offset table is DWORD ALIGNED (these are optional)
;
;	db	# of locations which need the scan code put in to perform the
;		   translation. This is the size of the following DWORD table
;	dd	offset32 Label A pointer to a byte location in the above tables
;				where the scan code for the key is to be placed.
;	dd	offset32 .... The number of these is specified by the byte
;				preceeding this sub table.
;
;
; The FirstScanCode and LastScanCode variables define the range of scan codes to
;    test. For a given country, these need to be set such that things work on
;    all possible keyboards used in that country.
;
; NOTE THAT THE ENTIRE OPERATION OF THIS TRANSLATION TABLE CAN BE DISABLED
;    WITH THE TRANSLATESCANS SYSTEM.INI VARIABLE. This is allowed because
;    the translation operation can be rather slow. In the case where disable
;    is allowed the Scan code positions in the above table MUST CONTAIN A
;    DEFAULT SCAN CODE VALUE.
;
; The DefTranScan variable is the DEFAULT setting for the TRANSLATESCANS
;    system.ini variable. Setting it to 0 means that a user who wants the
;    translation operation of the ShellMsgScanTransTable to be performed
;    must put TRANSLATESCANS=YES in system.ini. Setting it to 1 means
;    that a user who doesn't want the translation operation of the
;    ShellMsgScanTransTable must put TRANSLATESCANS=NO in system.ini.
;    Setting it to 2 means that the operation of the ShellMsgScanTransTable
;    is DISABLED and the user cannot override this via TRANSLATESCANS
;    settings in system.ini. Setting it to 3 means that the operation of
;    the ShellMsgScanTransTable is ENABLED and the user cannot override
;    this via TRANSLATESCANS settings in system.ini.
;
;	0 - Default is DISABLED user can override via TRANSLATESCANS
;	1 - Default is ENABLED user can override via TRANSLATESCANS
;	2 - DISABLED user CANNOT override via TRANSLATESCANS
;	3 - ENABLED user CANNOT override via TRANSLATESCANS
;

FirstScanCode	db	01h	; For IBM in USA start with scan code for ESC
LastScanCode	db	35h	; For IBM in USA end with scan code for 'N'

DefTranScan	db	0

;
; SYSTEM.INI string
;
TranScanVar	db	"TRANSLATESCANS",0

BeginDoc
;
;   Two system.ini strings used to control the color of message mode screens.
;   Both values are decimal integer numbers that specify the standard VGA
;   attributes for the color.  0 is black F is white.  Values are standard
;   VGA attributes.
;	MessageTextColor=xx		; Default is F (white)
;	MessageBackColor=xx		; Default is 0 (black)
;
MsgFgndColorIni db "MessageTextColor", 0
MsgBackColorIni db "MessageBackColor", 0
EndDoc



ALIGN 4
	public	ShellMsgScanTransTable,FirstScanCode,LastScanCode,DefTranScan
	public	TranScanVar
	public	MsgFgndColorIni
	public	MsgBackColorIni

ShellMsgScanTransTable label byte
	dd	7
;
; Translation of A (Abort)
;
	db	2
	db	'A'
	db	'a'
	db	(offset32 EndTranA - offset32 StartTranA)/4
StartTranA label dword
	dd	offset32 ABORTScan1
	dd	offset32 ABORTScan2
	dd	offset32 ABORTScan3
EndTranA label dword

;
; Translation of R (Retry)
;
	db	2
	db	'R'
	db	'r'
	db	(offset32 EndTranR - offset32 StartTranR)/4
StartTranR label dword
	dd	offset32 RETRYScan1
	dd	offset32 RETRYScan2
	dd	offset32 RETRYScan3
	dd	offset32 RETRYScan4
	dd	offset32 RETRYScan5
	dd	offset32 RETRYScan6
EndTranR label dword

;
; Translation of I (Ignore)
;
	db	2
	db	'I'
	db	'i'
	db	(offset32 EndTranI - offset32 StartTranI)/4
StartTranI label dword
	dd	offset32 IGNORScan1
	dd	offset32 IGNORScan2
	dd	offset32 IGNORScan3
EndTranI label dword

;
; Translation of Y (Yes)
;
	db	2
	db	'Y'
	db	'y'
	db	(offset32 EndTranY - offset32 StartTranY)/4
StartTranY label dword
	dd	offset32 YESScan1
	dd	offset32 YESScan2
	dd	offset32 YESScan3
	dd	offset32 YESScan4
	dd	offset32 YESScan5
	dd	offset32 YESScan6
EndTranY label dword

;
; Translation of N (No)
;
	db	2
	db	'N'
	db	'n'
	db	(offset32 EndTranN - offset32 StartTranN)/4
StartTranN label dword
	dd	offset32 NOScan1
	dd	offset32 NOScan2
	dd	offset32 NOScan3
	dd	offset32 NOScan4
	dd	offset32 NOScan5
	dd	offset32 NOScan6
EndTranN label dword

;
; Translation of ESC (Cancel)
;
	db	1
	db	1Bh
	db	0		; Pad out to DWORD
	db	(offset32 EndTranESC - offset32 StartTranESC)/4
StartTranESC label dword
	dd	offset32 ESCScan1
	dd	offset32 ESCScan2
	dd	offset32 ESCScan3
	dd	offset32 ESCScan4
	dd	offset32 ESCScan5
	dd	offset32 ESCScan6
	dd	offset32 ESCScan7
	dd	offset32 ESCScan8
EndTranESC label dword

;
; Translation of ENTER (default select)
;
	db	1
	db	0Dh
	db	0		; Pad out to DWORD
	db	(offset32 EndTranENT - offset32 StartTranENT)/4
StartTranENT label dword
	dd	offset32 ENTScan1
	dd	offset32 ENTScan2
	dd	offset32 ENTScan3
	dd	offset32 ENTScan4
	dd	offset32 ENTScan5
    ;
    ; The next two are for the extended ENTER mapping for the num pad
    ; Enter key. NOTE that it is assumed that the regular ENTER and
    ; extended ENTER have the same scan code. If this is not the case,
    ; a separate translation of this key will have to be set up in this
    ; table.
    ;
	dd	offset32 ENTScan6
	dd	offset32 ENTScan7
	dd	offset32 Default_Key
EndTranENT label dword

EndMsg

VxD_IDATA_ENDS

VxD_CODE_SEG

VxD_CODE_ENDS

	END
